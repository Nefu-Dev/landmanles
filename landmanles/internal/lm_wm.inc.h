/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 17 : Window manager - one window = one isolated namespace
 *
 * Rationale: a single lm_ctx owns one document arena + one layout arena.  To
 * isolate windows we give every window its OWN lm_ctx, carved from a private
 * static block (lm_create(NULL,0) would share the single global pool, which is
 * exactly what we must avoid here).  Because no pointer is shared between two
 * windows, a window that fails (allocation error, parse error, or a simulated
 * crash reported through lm_wm_fault) can be quarantined: we only paint a
 * hatched placeholder and never touch its ctx again.  The remaining windows
 * keep rendering unaffected.
 *
 * Rendering: windows are composited back-to-front in insertion order.  A
 * window either targets its own offscreen RGBA buffer (scaled 1:1, clipped to
 * its frame) or, when pixels == NULL, renders directly into the composite
 * surface at its frame offset.
 *
 * Input: the mouse position is translated into window-local coordinates; the
 * keyboard goes only to the window under the cursor.  A window that is not
 * under the cursor receives no buttons / keys, so focus never leaks across
 * namespaces.
 *
 * Memory: LM_MAX_WINDOWS windows per manager, LM_WM_MEM_BYTES each, and
 * LM_MAX_WM managers; tune these down on bare metal.
 * ==========================================================================*/

static lm_window_manager lm__wm_pool[LM_MAX_WM];
static uint8_t lm__wm_mem[LM_MAX_WM * LM_MAX_WINDOWS][LM_WM_MEM_BYTES];

static int lm__wm_slot_of(const lm_window_manager* m) {
    int i = (int)(m - lm__wm_pool);
    if (i < 0 || i >= LM_MAX_WM) return -1;
    return i;
}

lm_window_manager* lm_wm_create(uint32_t* out, int w, int h, int stride) {
    if (!out || w <= 0 || h <= 0) return NULL;
    for (int i = 0; i < LM_MAX_WM; i++) {
        if (lm__wm_pool[i].out == NULL) {
            lm_window_manager* m = &lm__wm_pool[i];
            lm_memset_(m, 0, sizeof(*m));
            m->out = out;
            m->out_w = w;
            m->out_h = h;
            m->out_stride = stride > 0 ? stride : w;
            m->lm_color = 0x0E1018FFu;
            m->bounce_damp = 0.8f;
            m->drag_index = -1;
            m->focus = -1;
            return m;
        }
    }
    return NULL;
}

static void lm__wm_drop_ctx(lm_window* win) {
    if (win->ctx) {
        lm_destroy(win->ctx);
        win->ctx = NULL;
    }
}

int lm_wm_add(lm_window_manager* m, const char* title, lm_rect frame,
              const char* html, const char* css,
              uint32_t* pixels, int bw, int bh, int bstride) {
    if (!m || m->out == NULL) return -1;
    if (m->count >= LM_MAX_WINDOWS) return -1;
    int slot = lm__wm_slot_of(m);
    if (slot < 0) return -1;
    int i = m->count++;
    lm_window* win = &m->wins[i];
    lm_memset_(win, 0, sizeof(*win));
    /* clamp the frame to the composite surface */
    float x0 = frame.x, y0 = frame.y;
    float x1 = frame.x + frame.w, y1 = frame.y + frame.h;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > (float)m->out_w) x1 = (float)m->out_w;
    if (y1 > (float)m->out_h) y1 = (float)m->out_h;
    if (x1 - x0 < 1.0f) x1 = x0 + 1.0f;
    if (y1 - y0 < 1.0f) y1 = y0 + 1.0f;
    win->frame.x = x0;
    win->frame.y = y0;
    win->frame.w = x1 - x0;
    win->frame.h = y1 - y0;
    win->title = title;
    win->visible = 1;
    win->z = i;
    win->saved_frame = win->frame;
    win->pixels = pixels;
    win->buf_w = bw;
    win->buf_h = bh;
    win->buf_stride = bstride > 0 ? bstride : bw;
    win->html = html;
    win->css = css;
    win->mem = lm__wm_mem[slot * LM_MAX_WINDOWS + i];

    /* private namespace: dedicated static arena, never the global pool */
    uint8_t* mem = win->mem;
    lm_ctx* ctx = lm_create(mem, LM_WM_MEM_BYTES);
    if (!ctx) {
        /* allocation failed: quarantine just this window */
        win->faulted = 1;
        return i;
    }
    win->ctx = ctx;
    lm_set_viewport(ctx, (int)win->frame.w, (int)win->frame.h);
    if (!lm_load(ctx, html ? html : "<body></body>", css)) {
        /* could not build this document: quarantine it, others unaffected */
        lm__wm_drop_ctx(win);
        win->faulted = 1;
        return i;
    }
    return i;
}

void lm_wm_set_visible(lm_window_manager* m, int i, int v) {
    if (!m || i < 0 || i >= m->count) return;
    m->wins[i].visible = v ? 1 : 0;
}

void lm_wm_set_background(lm_window_manager* m, uint32_t rgba) {
    if (!m) return;
    m->lm_color = rgba;
    m->lm_img = NULL;
    m->lm_img_w = m->lm_img_h = 0;
}

void lm_wm_set_background_image(lm_window_manager* m, const uint32_t* px, int w, int h) {
    if (!m) return;
    if (!px || w <= 0 || h <= 0) { m->lm_img = NULL; m->lm_img_w = m->lm_img_h = 0; return; }
    m->lm_img = px;
    m->lm_img_w = w;
    m->lm_img_h = h;
}

int lm_wm_restart(lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return 0;
    lm_window* win = &m->wins[i];
    lm__wm_drop_ctx(win);
    if (!win->mem) return 0;
    lm_ctx* ctx = lm_create(win->mem, LM_WM_MEM_BYTES);
    if (!ctx) { win->faulted = 1; return 0; }
    win->ctx = ctx;
    lm_set_viewport(ctx, (int)win->frame.w, (int)win->frame.h);
    if (!lm_load(ctx, win->html ? win->html : "<body></body>", win->css)) {
        lm__wm_drop_ctx(win);
        win->faulted = 1;
        return 0;
    }
    win->faulted = 0;
    win->visible = 1;
    return 1;
}

void lm_wm_close(lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return;
    m->wins[i].visible = 0;
    lm__wm_drop_ctx(&m->wins[i]);
}

void lm_wm_fault(lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return;
    lm_window* win = &m->wins[i];
    win->faulted = 1;
    /* release the namespace so a broken context can never be entered again */
    lm__wm_drop_ctx(win);
}

void lm_wm_clear_fault(lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return;
    m->wins[i].faulted = 0;
}

int lm_wm_healthy(const lm_window_manager* m) {
    if (!m) return 0;
    int n = 0;
    for (int i = 0; i < m->count; i++) {
        if (!m->wins[i].faulted && m->wins[i].ctx) n++;
    }
    return n;
}

int lm_wm_hit(const lm_window_manager* m, float x, float y) {
    if (!m) return -1;
    int best = -1, bestz = -0x7fffffff;
    for (int i = 0; i < m->count; i++) {
        const lm_window* win = &m->wins[i];
        if (!win->visible || win->faulted || win->minimized) continue;
        if (x >= win->frame.x && x < win->frame.x + win->frame.w &&
            y >= win->frame.y && y < win->frame.y + win->frame.h) {
            if (win->z > bestz) { bestz = win->z; best = i; }
        }
    }
    return best;
}

/* quarantined window: recovery card with Restart / Close */
static void lm__wm_draw_fault(lm_window_manager* m, const lm_rect* f) {
    lm__recovery_card(m->out, m->out_w, m->out_h, m->out_stride, *f);
}

/* ---- window drag + bounce physics -------------------------------------- */
static void lm__wm_drag(lm_window_manager* m, const lm_input* in, float dt) {
    if (!m || !in) return;
    if (dt <= 0.0f) dt = 1.0f / 60.0f;
    if ((in->mouse_pressed & 1u) && m->drag_index < 0) {
        int i = lm_wm_hit(m, in->mouse_x, in->mouse_y);
        if (i >= 0) {
            lm_window* w = &m->wins[i];
            if (w->visible && !w->faulted && in->mouse_y >= w->frame.y &&
                in->mouse_y < w->frame.y + 30.0f) {
                m->drag_index = i;
                w->dragging = 1;
                w->drag_dx = in->mouse_x - w->frame.x;
                w->drag_dy = in->mouse_y - w->frame.y;
                w->vx = w->vy = 0.0f;
                m->drag_vx = m->drag_vy = 0.0f;
            }
        }
    }
    if (m->drag_index >= 0) {
        lm_window* w = &m->wins[m->drag_index];
        if (in->mouse_down & 1u) {
            float nx = in->mouse_x - w->drag_dx;
            float ny = in->mouse_y - w->drag_dy;
            float maxx = (float)(m->out_w - (int)w->frame.w);
            float maxy = (float)(m->out_h - (int)w->frame.h);
            if (maxx < 0.0f) maxx = 0.0f;
            if (maxy < 0.0f) maxy = 0.0f;
            if (nx < 0.0f) nx = 0.0f;
            if (nx > maxx) nx = maxx;
            if (ny < 0.0f) ny = 0.0f;
            if (ny > maxy) ny = maxy;
            m->drag_vx = m->drag_vx * 0.6f + ((nx - w->frame.x) / dt) * 0.4f;
            m->drag_vy = m->drag_vy * 0.6f + ((ny - w->frame.y) / dt) * 0.4f;
            w->frame.x = nx;
            w->frame.y = ny;
        } else {
            w->dragging = 0;
            w->vx = m->bounce ? m->drag_vx : 0.0f;
            w->vy = m->bounce ? m->drag_vy : 0.0f;
            m->drag_index = -1;
        }
    }
}

static void lm__wm_physics(lm_window_manager* m, float dt) {
    if (!m || !m->bounce || dt <= 0.0f) return;
    for (int i = 0; i < m->count; i++) {
        lm_window* w = &m->wins[i];
        if (!w->visible || w->faulted || w->dragging) continue;
        if (w->vx == 0.0f && w->vy == 0.0f) continue;
        w->frame.x += w->vx * dt;
        w->frame.y += w->vy * dt;
        float maxx = (float)(m->out_w - (int)w->frame.w);
        float maxy = (float)(m->out_h - (int)w->frame.h);
        if (maxx < 0.0f) maxx = 0.0f;
        if (maxy < 0.0f) maxy = 0.0f;
        if (w->frame.x < 0.0f) { w->frame.x = 0.0f; w->vx = -w->vx * m->bounce_damp; }
        else if (w->frame.x > maxx) { w->frame.x = maxx; w->vx = -w->vx * m->bounce_damp; }
        if (w->frame.y < 0.0f) { w->frame.y = 0.0f; w->vy = -w->vy * m->bounce_damp; }
        else if (w->frame.y > maxy) { w->frame.y = maxy; w->vy = -w->vy * m->bounce_damp; }
        float f = 1.0f / (1.0f + 1.1f * dt);
        w->vx *= f; w->vy *= f;
        if (w->vx < 5.0f && w->vx > -5.0f) w->vx = 0.0f;
        if (w->vy < 5.0f && w->vy > -5.0f) w->vy = 0.0f;
    }
    /* pairwise AABB elastic collisions (axis of least penetration) */
    for (int i = 0; i < m->count; i++) {
        lm_window* a = &m->wins[i];
        if (!a->visible || a->faulted) continue;
        for (int j = i + 1; j < m->count; j++) {
            lm_window* b = &m->wins[j];
            if (!b->visible || b->faulted) continue;
            float ox = (a->frame.x + a->frame.w < b->frame.x + b->frame.w)
                     ? a->frame.x + a->frame.w - b->frame.x
                     : b->frame.x + b->frame.w - a->frame.x;
            float oy = (a->frame.y + a->frame.h < b->frame.y + b->frame.h)
                     ? a->frame.y + a->frame.h - b->frame.y
                     : b->frame.y + b->frame.h - a->frame.y;
            if (ox <= 0.0f || oy <= 0.0f) continue;
            float acx = a->frame.x + a->frame.w * 0.5f;
            float bcx = b->frame.x + b->frame.w * 0.5f;
            float acy = a->frame.y + a->frame.h * 0.5f;
            float bcy = b->frame.y + b->frame.h * 0.5f;
            if (ox < oy) {
                float s = acx < bcx ? 1.0f : -1.0f;
                a->frame.x -= ox * 0.5f * s;
                b->frame.x += ox * 0.5f * s;
                if ((acx < bcx && a->vx > 0.0f) || (acx > bcx && a->vx < 0.0f)) {
                    float av = a->vx;
                    a->vx = -av * m->bounce_damp;
                    b->vx += av * 0.7f;
                } else if ((bcx < acx && b->vx > 0.0f) || (bcx > acx && b->vx < 0.0f)) {
                    float bv = b->vx;
                    b->vx = -bv * m->bounce_damp;
                    a->vx += bv * 0.7f;
                }
            } else {
                float s = acy < bcy ? 1.0f : -1.0f;
                a->frame.y -= oy * 0.5f * s;
                b->frame.y += oy * 0.5f * s;
                if ((acy < bcy && a->vy > 0.0f) || (acy > bcy && a->vy < 0.0f)) {
                    float av = a->vy;
                    a->vy = -av * m->bounce_damp;
                    b->vy += av * 0.7f;
                } else if ((bcy < acy && b->vy > 0.0f) || (bcy > acy && b->vy < 0.0f)) {
                    float bv = b->vy;
                    b->vy = -bv * m->bounce_damp;
                    a->vy += bv * 0.7f;
                }
            }
        }
    }
}

void lm_wm_set_bounce(lm_window_manager* m, int on) {
    if (!m) return;
    m->bounce = on ? 1 : 0;
    if (!on) for (int i = 0; i < m->count; i++) m->wins[i].vx = m->wins[i].vy = 0.0f;
}

void lm_wm_set_crt(lm_window_manager* m, int strength) {
    if (!m) return;
    if (strength < 0) strength = 0;
    if (strength > 255) strength = 255;
    m->crt = strength;
}

void lm_wm_set_velocity(lm_window_manager* m, int i, float vx, float vy) {
    if (!m || i < 0 || i >= m->count) return;
    m->wins[i].vx = vx;
    m->wins[i].vy = vy;
}

void lm_wm_glitch(lm_window_manager* m, uint32_t seed) {
    if (!m) return;
    m->glitch = 1;
    m->glitch_seed = seed ? seed : 0xC0FFEEu;
}


/* ---- desktop shell helpers --------------------------------------------- */
static void lm__wm_fill(uint32_t* out, int ow, int oh, int ostride,
                        int x0, int y0, int x1, int y1, uint32_t col) {
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > ow) x1 = ow;
    if (y1 > oh) y1 = oh;
    for (int y = y0; y < y1; y++) {
        uint32_t* row = out + (size_t)y * ostride;
        for (int x = x0; x < x1; x++) row[x] = col;
    }
}

static void lm__wm_lock_overlay(lm_window_manager* m) {
    for (int y = 0; y < m->out_h; y++) {
        uint32_t* row = m->out + (size_t)y * m->out_stride;
        for (int x = 0; x < m->out_w; x++) {
            uint32_t c = row[x];
            unsigned r = ((c >> 24) & 255u) / 4;
            unsigned g = ((c >> 16) & 255u) / 4;
            unsigned b = ((c >> 8) & 255u) / 4;
            row[x] = (r << 24) | (g << 16) | (b << 8) | 255u;
        }
    }
    int cx = m->out_w / 2, cy = m->out_h / 2;
    lm__wm_fill(m->out, m->out_w, m->out_h, m->out_stride, cx - 44, cy - 26, cx + 44, cy + 38, 0x1E293BFFu);
    lm__wm_fill(m->out, m->out_w, m->out_h, m->out_stride, cx - 44, cy - 26, cx + 44, cy - 22, 0x3B82F6FFu);
    /* shackle */
    lm__wm_fill(m->out, m->out_w, m->out_h, m->out_stride, cx - 26, cy - 52, cx + 26, cy - 42, 0x93C5FDFFu);
    lm__wm_fill(m->out, m->out_w, m->out_h, m->out_stride, cx - 26, cy - 52, cx - 16, cy - 22, 0x93C5FDFFu);
    lm__wm_fill(m->out, m->out_w, m->out_h, m->out_stride, cx + 16, cy - 52, cx + 26, cy - 22, 0x93C5FDFFu);
    /* keyhole */
    lm__wm_fill(m->out, m->out_w, m->out_h, m->out_stride, cx - 5, cy - 4, cx + 5, cy + 10, 0x0B1220FFu);
    lm__wm_fill(m->out, m->out_w, m->out_h, m->out_stride, cx - 3, cy + 8, cx + 3, cy + 20, 0x0B1220FFu);
}

static void lm__wm_cursor(lm_window_manager* m, float mx, float my) {
    int x = (int)mx, y = (int)my;
    for (int j = 0; j < 14; j++) {
        int len = j < 9 ? j + 1 : 14 - j;
        if (len < 1) len = 1;
        for (int i = 0; i < len; i++) {
            int px = x + i, py = y + j;
            if (px < 0 || py < 0 || px >= m->out_w || py >= m->out_h) continue;
            uint32_t* d = m->out + (size_t)py * m->out_stride + px;
            int border = (j == 0 || i == 0 || i == len - 1);
            *d = border ? 0x000000FFu : 0xFFFFFFFFu;
        }
    }
    for (int j = 0; j < 5; j++)
        for (int i = 0; i < 2; i++) {
            int px = x + 3 + i, py = y + 11 + j;
            if (px < 0 || py < 0 || px >= m->out_w || py >= m->out_h) continue;
            m->out[(size_t)py * m->out_stride + px] = 0xFFFFFFFFu;
        }
}

static void lm__wm_taskbar_rect(const lm_window_manager* m, int i, lm_rect* r) {
    r->x = 64.0f + (float)i * 110.0f;
    r->y = (float)(m->out_h - LM_WM_TASKBAR_H + 6);
    r->w = 104.0f;
    r->h = 24.0f;
}

static int lm__wm_taskbar_pick(const lm_window_manager* m, float x, float y) {
    if (!m || !m->taskbar) return -1;
    if (y < (float)(m->out_h - LM_WM_TASKBAR_H)) return -1;
    for (int i = 0; i < m->count; i++) {
        lm_rect r;
        lm__wm_taskbar_rect(m, i, &r);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return i;
    }
    return -1;
}

static void lm__wm_taskbar_draw(lm_window_manager* m) {
    if (!m || !m->taskbar) return;
    int y0 = m->out_h - LM_WM_TASKBAR_H;
    lm_canvas cv;
    lm_canvas_init(&cv, m->out, m->out_w, m->out_h, m->out_stride);
    lm_fill_rect(&cv, (lm_rect){ 0, (float)y0, (float)m->out_w,
                                 (float)LM_WM_TASKBAR_H },
                 lm_rgba_make(8, 12, 22, 238));
    lm_fill_rect(&cv, (lm_rect){ 0, (float)y0, (float)m->out_w, 1.0f },
                 lm_rgba_make(59, 130, 246, 90));
    float rad[4] = { 6.0f, 6.0f, 6.0f, 6.0f };
    lm_rect st = { 8.0f, (float)y0 + 6.0f, 48.0f, 24.0f };
    lm_fill_round_rect(&cv, st, rad, lm_rgba_make(37, 99, 235, 255));
    lm_draw_text(&cv, st.x + 13.0f, st.y + 16.0f, "LM", 2, 11.0f,
                 lm_rgba_make(255, 255, 255, 255), 0, 0, 0);
    for (int i = 0; i < m->count; i++) {
        lm_window* w = &m->wins[i];
        lm_rect r;
        lm__wm_taskbar_rect(m, i, &r);
        int act = (m->focus == i && !w->minimized);
        uint32_t bg = w->faulted ? 0x3A1820FFu :
                      (act ? 0x1E3A5FFFu : 0x141E30FFu);
        lm_fill_round_rect(&cv, r, rad, lm_rgba_make(
            (uint8_t)(bg >> 24), (uint8_t)(bg >> 16),
            (uint8_t)(bg >> 8), 255));
        uint32_t dot = w->faulted ? 0xEF4444FFu :
                       (w->minimized ? 0x64748BFFu : 0x22C55EFFu);
        float dotrad[4] = { 3.0f, 3.0f, 3.0f, 3.0f };
        lm_fill_round_rect(&cv, (lm_rect){ r.x + 8.0f, r.y + 9.0f, 6.0f, 6.0f },
                           dotrad,
                           lm_rgba_make((uint8_t)(dot >> 24),
                                        (uint8_t)(dot >> 16),
                                        (uint8_t)(dot >> 8), 255));
        const char* t = w->title ? w->title : "window";
        int n = (int)lm_strlen_(t);
        char label[24];
        if (n > 23) n = 23;
        for (int k = 0; k < n; k++) label[k] = t[k];
        label[n] = 0;
        while (n > 1 && lm__recovery_text_w(label, 10.5f) > r.w - 26.0f) {
            label[--n] = 0;
        }
        lm_draw_text(&cv, r.x + 20.0f, r.y + 16.0f, label, n, 10.5f,
                     w->minimized ? lm_rgba_make(148, 163, 184, 255)
                                  : lm_rgba_make(226, 232, 240, 255),
                     0, 0, 0);
    }
    int secs = (int)m->clock;
    if (secs < 0) secs = 0;
    int mm = (secs / 60) % 100, ss = secs % 60;
    char clk[8];
    clk[0] = (char)('0' + mm / 10); clk[1] = (char)('0' + mm % 10);
    clk[2] = ':';
    clk[3] = (char)('0' + ss / 10); clk[4] = (char)('0' + ss % 10);
    clk[5] = 0;
    lm_draw_text(&cv, (float)(m->out_w - 48), (float)y0 + 22.0f,
                 clk, 5, 12.0f, lm_rgba_make(148, 163, 184, 255), 0, 0, 0);
}

void lm_wm_raise(lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return;
    int top = 0;
    for (int k = 0; k < m->count; k++) if (m->wins[k].z > top) top = m->wins[k].z;
    m->wins[i].z = top + 1;
    m->focus = i;
}

void lm_wm_set_z(lm_window_manager* m, int i, int z) {
    if (!m || i < 0 || i >= m->count) return;
    m->wins[i].z = z;
}

int lm_wm_focused(const lm_window_manager* m) {
    return m ? m->focus : -1;
}

void lm_wm_minimize(lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return;
    m->wins[i].minimized = 1;
    m->wins[i].dragging = 0;
    m->wins[i].vx = m->wins[i].vy = 0.0f;
    if (m->focus == i) m->focus = -1;
}

void lm_wm_restore(lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return;
    lm_window* w = &m->wins[i];
    if (w->maximized) {
        w->frame = w->saved_frame;
        w->maximized = 0;
    }
    w->minimized = 0;
    w->visible = 1;
    if (w->ctx) lm_set_viewport(w->ctx, (int)w->frame.w, (int)w->frame.h);
    lm_wm_raise(m, i);
}

void lm_wm_maximize(lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return;
    lm_window* w = &m->wins[i];
    if (w->maximized) { lm_wm_restore(m, i); return; }
    w->saved_frame = w->frame;
    w->frame.x = 6.0f;
    w->frame.y = 6.0f;
    w->frame.w = (float)(m->out_w - 12);
    w->frame.h = (float)(m->out_h - 12 -
                         (m->taskbar ? LM_WM_TASKBAR_H : 0));
    if (w->frame.h < 80.0f) w->frame.h = 80.0f;
    w->maximized = 1;
    w->minimized = 0;
    if (w->ctx) lm_set_viewport(w->ctx, (int)w->frame.w, (int)w->frame.h);
    lm_wm_raise(m, i);
}

void lm_wm_toggle_maximize(lm_window_manager* m, int i) {
    lm_wm_maximize(m, i);
}

int lm_wm_is_minimized(const lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return 0;
    return m->wins[i].minimized;
}

void lm_wm_resize(lm_window_manager* m, int i, int w, int h) {
    if (!m || i < 0 || i >= m->count) return;
    if (w < 160) w = 160;
    if (h < 120) h = 120;
    if (w > m->out_w) w = m->out_w;
    if (h > m->out_h) h = m->out_h;
    lm_window* win = &m->wins[i];
    win->frame.w = (float)w;
    win->frame.h = (float)h;
    if (win->frame.x + win->frame.w > (float)m->out_w)
        win->frame.x = (float)m->out_w - (float)w;
    if (win->frame.y + win->frame.h > (float)m->out_h)
        win->frame.y = (float)m->out_h - (float)h;
    if (win->frame.x < 0.0f) win->frame.x = 0.0f;
    if (win->frame.y < 0.0f) win->frame.y = 0.0f;
    win->maximized = 0;
    win->minimized = 0;
    if (win->ctx) lm_set_viewport(win->ctx, w, h);
}

void lm_wm_set_taskbar(lm_window_manager* m, int on) {
    if (m) m->taskbar = on ? 1 : 0;
}

int lm_wm_taskbar_height(const lm_window_manager* m) {
    return (m && m->taskbar) ? LM_WM_TASKBAR_H : 0;
}

int lm_wm_is_maximized(const lm_window_manager* m, int i) {
    if (!m || i < 0 || i >= m->count) return 0;
    return m->wins[i].maximized;
}

void lm_wm_set_cursor(lm_window_manager* m, int on) {
    if (m) m->cursor = on ? 1 : 0;
}

void lm_wm_set_lock(lm_window_manager* m, int locked) {
    if (m) m->locked = locked ? 1 : 0;
}

int lm_wm_is_locked(const lm_window_manager* m) {
    return m ? m->locked : 0;
}

void lm_wm_frame(lm_window_manager* m, const lm_input* in, float dt) {
    if (!m || !m->out) return;
    lm_input zero;
    lm_memset_(&zero, 0, sizeof(zero));
    const lm_input* src = in ? in : &zero;
    m->clock += dt > 0.0f ? dt : 0.0f;
    if (m->locked) {
        lm__wm_lock_overlay(m);
        if (m->cursor) lm__wm_cursor(m, src->mouse_x, src->mouse_y);
        return;
    }
    /* desktop: wallpaper image (scaled to cover) or flat color */
    if (m->lm_img && m->lm_img_w > 0 && m->lm_img_h > 0) {
        lm__draw_wallpaper(m->out, m->out_w, m->out_h, m->out_stride,
                           m->lm_img, m->lm_img_w, m->lm_img_h);
    } else {
        for (int y = 0; y < m->out_h; y++) {
            uint32_t* row = m->out + (size_t)y * m->out_stride;
            for (int x = 0; x < m->out_w; x++) row[x] = m->lm_color;
        }
    }
    /* external toolkits first: topmost surface under the cursor claims input */
    int surf_claimed = lm__wm_surfaces_input(m, src);
    lm_input filtered;
    if (surf_claimed) {
        filtered = *src;
        filtered.mouse_down = filtered.mouse_pressed = filtered.mouse_released = 0;
        filtered.wheel = 0.0f;
        filtered.key_count = 0;
        src = &filtered;
    }
    int hit = lm_wm_hit(m, src->mouse_x, src->mouse_y);
    if (surf_claimed) hit = -1;
    int taskbar_y = m->taskbar ? (m->out_h - LM_WM_TASKBAR_H) : m->out_h;
    if (src->mouse_y >= (float)taskbar_y) hit = -1;
    /* shell hotkeys: Alt+Tab cycles, Alt+F4 closes, Ctrl+Shift+G glitches */
    int swallow = 0;
    for (int k = 0; k < src->key_count; k++) {
        const lm_key_event* ev = &src->keys[k];
        if (ev->key == BG_KEY_TAB && (ev->mods & BG_MOD_ALT)) {
            int start = m->focus;
            for (int s2 = 1; s2 <= m->count; s2++) {
                int idx = (start + s2) % (m->count > 0 ? m->count : 1);
                if (m->wins[idx].visible && !m->wins[idx].minimized && !m->wins[idx].faulted) {
                    lm_wm_raise(m, idx);
                    break;
                }
            }
            swallow = 1;
        } else if (ev->key == BG_KEY_F4 && (ev->mods & BG_MOD_ALT)) {
            int t = m->focus >= 0 ? m->focus : hit;
            if (t >= 0) lm_wm_close(m, t);
            swallow = 1;
        } else if (ev->key == BG_KEY_G && (ev->mods & BG_MOD_CTRL) && (ev->mods & BG_MOD_SHIFT)) {
            lm_wm_glitch(m, 0xC0FFEEu + (uint32_t)m->count * 7919u);
            swallow = 1;
        }
    }
    lm_input keyf;
    if (swallow) {
        keyf = *src;
        keyf.key_count = 0;
        src = &keyf;
    }
    /* taskbar: click a button to focus, minimize or restore */
    if (m->taskbar && (src->mouse_pressed & 1u) &&
        src->mouse_y >= (float)taskbar_y) {
        int tb = lm__wm_taskbar_pick(m, src->mouse_x, src->mouse_y);
        if (tb >= 0) {
            lm_window* tw = &m->wins[tb];
            if (tw->minimized || !tw->visible) lm_wm_restore(m, tb);
            else if (m->focus == tb) lm_wm_minimize(m, tb);
            else lm_wm_raise(m, tb);
        } else if (src->mouse_x >= 8.0f && src->mouse_x < 56.0f &&
                   src->mouse_y < (float)taskbar_y + 30) {
            int start = m->focus;
            for (int s2 = 1; s2 <= m->count; s2++) {
                int idx = (start + s2) % (m->count > 0 ? m->count : 1);
                if (m->wins[idx].visible && !m->wins[idx].faulted) {
                    if (m->wins[idx].minimized) lm_wm_restore(m, idx);
                    else lm_wm_raise(m, idx);
                    break;
                }
            }
        }
        hit = -1;
    }
    /* click raises; double-click on the title bar toggles maximize */
    if ((src->mouse_pressed & 1u) && hit >= 0) {
        lm_wm_raise(m, hit);
        lm_window* hw = &m->wins[hit];
        if (src->mouse_y >= hw->frame.y && src->mouse_y < hw->frame.y + 30.0f) {
            if (m->last_title_win == hit && (m->clock - m->last_title_click) < 0.4f)
                lm_wm_toggle_maximize(m, hit);
            m->last_title_win = hit;
            m->last_title_click = m->clock;
        }
    }
    lm__wm_drag(m, src, dt);
    lm__wm_physics(m, dt);
    int order[LM_MAX_WINDOWS];
    int on = 0;
    for (int k = 0; k < m->count; k++)
        if (m->wins[k].visible && !m->wins[k].minimized) order[on++] = k;
    for (int a = 1; a < on; a++) {
        int v = order[a], b = a - 1;
        while (b >= 0 && m->wins[order[b]].z > m->wins[v].z) { order[b + 1] = order[b]; b--; }
        order[b + 1] = v;
    }
    for (int oi = 0; oi < on; oi++) {
        int i = order[oi];
        lm_window* win = &m->wins[i];
        if (win->faulted || !win->ctx) {
            lm__wm_draw_fault(m, &win->frame);
            if (src->mouse_pressed & 1u) {
                int act = lm__recovery_act(win->frame, src->mouse_x, src->mouse_y);
                if (act == 1) lm_wm_restart(m, i);
                else if (act == 2) lm_wm_close(m, i);
            }
            continue;
        }
        int fx = (int)win->frame.x, fy = (int)win->frame.y;
        int fw = (int)win->frame.w, fh = (int)win->frame.h;
        if (fw <= 0 || fh <= 0) continue;
        /* private input: translated to window-local space, gated by focus */
        lm_input local = *src;
        local.mouse_x = src->mouse_x - (float)fx;
        local.mouse_y = src->mouse_y - (float)fy;
        local.viewport_w = fw;
        local.viewport_h = fh;
        if (i != hit) {
            local.mouse_down = 0;
            local.mouse_pressed = 0;
            local.mouse_released = 0;
            local.wheel = 0.0f;
            local.key_count = 0;
        }
        uint32_t* target;
        int tw, th, tstride, direct;
        if (win->pixels && win->buf_w > 0 && win->buf_h > 0) {
            target = win->pixels;
            tw = win->buf_w;
            th = win->buf_h;
            tstride = win->buf_stride;
            direct = 0;
        } else {
            target = m->out + (size_t)fy * m->out_stride + fx;
            tw = fw;
            th = fh;
            tstride = m->out_stride;
            direct = 1;
        }
        if (th > fh) th = fh;
        if (tw > fw) tw = fw;
        lm_frame(win->ctx, &local, dt, target, tw, th, tstride);
        if (!direct) {
            int n = tw;
            if (fx + n > m->out_w) n = m->out_w - fx;
            for (int y = 0; y < th; y++) {
                int dy = fy + y;
                if (dy < 0 || dy >= m->out_h) continue;
                const uint32_t* s = win->pixels + (size_t)y * tstride;
                uint32_t* d = m->out + (size_t)dy * m->out_stride + fx;
                for (int x = 0; x < n; x++) d[x] = s[x];
            }
        }
        lm__wm_border(m->out, m->out_w, m->out_h, m->out_stride,
                      &win->frame, 0x3B82F6FFu, 2);
        /* fuse external toolkits attached to this window, clipped to it */
        lm__wm_surfaces_draw(m, i, fx, fy, &win->frame);
    }
    /* screen-level surfaces sit above all windows */
    lm__wm_surfaces_draw(m, -1, 0, 0, NULL);
    lm__wm_taskbar_draw(m);
    if (m->glitch) {
        lm_screen_glitch(m->out, m->out_w, m->out_h, m->out_stride, m->glitch_seed);
        m->glitch = 0;
    }
    if (m->crt > 0) lm_screen_crt(m->out, m->out_w, m->out_h, m->out_stride, m->crt);
    if (m->cursor) lm__wm_cursor(m, src->mouse_x, src->mouse_y);
}

void lm_wm_destroy(lm_window_manager* m) {
    if (!m) return;
    for (int i = 0; i < m->count; i++) lm__wm_drop_ctx(&m->wins[i]);
    lm_memset_(m, 0, sizeof(*m));
    m->out = NULL;
}

