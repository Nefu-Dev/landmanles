/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 18 : Task namespace (task::add) - split-screen / overlay compositor
 *
 * Each lm_task is a process: its own lm_ctx, its own arena, its own widgets.
 * A screen arranges them with SPLIT_H / SPLIT_V / TILE / OVERLAY / FIXED and
 * composites them back-to-front by z.  Tasks may render at a different
 * internal resolution than their frame (AUTO when res_w/res_h are 0): the
 * compositor scales the result, so a small MCU panel can render a task at
 * 160x120 and stretch it to the tile, while a desktop demo can supersample.
 * As with windows, a faulted task is hatched out and never entered again.
 * ==========================================================================*/

static lm_task_screen lm__task_pool[LM_MAX_TASK_SCREENS];
static uint8_t lm__task_mem[LM_MAX_TASK_SCREENS * LM_MAX_TASKS][LM_TASK_MEM_BYTES];
static uint32_t lm__task_scratch[LM_TASK_SCRATCH_W * LM_TASK_SCRATCH_H];

static int lm__task_slot_of(const lm_task_screen* s) {
    int i = (int)(s - lm__task_pool);
    if (i < 0 || i >= LM_MAX_TASK_SCREENS) return -1;
    return i;
}

lm_task_screen* lm_task_create(uint32_t* out, int w, int h, int stride) {
    if (!out || w <= 0 || h <= 0) return NULL;
    for (int i = 0; i < LM_MAX_TASK_SCREENS; i++) {
        if (lm__task_pool[i].out == NULL) {
            lm_task_screen* s = &lm__task_pool[i];
            lm_memset_(s, 0, sizeof(*s));
            s->out = out;
            s->out_w = w;
            s->out_h = h;
            s->out_stride = stride > 0 ? stride : w;
            s->lm_color = 0x0E1018FFu;
            return s;
        }
    }
    return NULL;
}

static void lm__task_drop_ctx(lm_task* t) {
    if (t->ctx) {
        lm_destroy(t->ctx);
        t->ctx = NULL;
    }
}

static void lm__task_clamp_frame(const lm_task_screen* s, lm_rect* f) {
    float x0 = f->x, y0 = f->y;
    float x1 = f->x + f->w, y1 = f->y + f->h;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > (float)s->out_w) x1 = (float)s->out_w;
    if (y1 > (float)s->out_h) y1 = (float)s->out_h;
    if (x1 - x0 < 1.0f) x1 = x0 + 1.0f;
    if (y1 - y0 < 1.0f) y1 = y0 + 1.0f;
    f->x = x0;
    f->y = y0;
    f->w = x1 - x0;
    f->h = y1 - y0;
}

/* Recompute frames of automatic layouts. */
static void lm__task_layout(lm_task_screen* s) {
    int sh = 0, sv = 0, st = 0;
    for (int i = 0; i < s->count; i++) {
        const lm_task* t = &s->tasks[i];
        if (!t->visible) continue;
        if (t->mode == BG_TASK_SPLIT_H) sh++;
        else if (t->mode == BG_TASK_SPLIT_V) sv++;
        else if (t->mode == BG_TASK_TILE) st++;
    }
    int sh_i = 0, sv_i = 0, st_i = 0;
    if (st > 0) {
        float ratio = (float)s->out_w / (float)(s->out_h > 0 ? s->out_h : 1);
        float want = lm_sqrtf_((float)st * ratio);
        int cols = (int)(want + 0.5f);
        if (cols < 1) cols = 1;
        if (cols > st) cols = st;
        int rows = (st + cols - 1) / cols;
        int cw = s->out_w / cols;
        int ch = s->out_h / rows;
        for (int i = 0; i < s->count; i++) {
            lm_task* t = &s->tasks[i];
            if (!t->visible || t->mode != BG_TASK_TILE) continue;
            int r = st_i / cols, c = st_i % cols;
            t->frame.x = (float)(c * cw);
            t->frame.y = (float)(r * ch);
            t->frame.w = (float)cw;
            t->frame.h = (float)ch;
            st_i++;
        }
    }
    if (sh > 0) {
        int cw = s->out_w / sh;
        for (int i = 0; i < s->count; i++) {
            lm_task* t = &s->tasks[i];
            if (!t->visible || t->mode != BG_TASK_SPLIT_H) continue;
            t->frame.x = (float)(sh_i * cw);
            t->frame.y = 0.0f;
            t->frame.w = (float)cw;
            t->frame.h = (float)s->out_h;
            sh_i++;
        }
    }
    if (sv > 0) {
        int ch = s->out_h / sv;
        for (int i = 0; i < s->count; i++) {
            lm_task* t = &s->tasks[i];
            if (!t->visible || t->mode != BG_TASK_SPLIT_V) continue;
            t->frame.x = 0.0f;
            t->frame.y = (float)(sv_i * ch);
            t->frame.w = (float)s->out_w;
            t->frame.h = (float)ch;
            sv_i++;
        }
    }
    for (int i = 0; i < s->count; i++) {
        lm_task* t = &s->tasks[i];
        if (!t->visible) continue;
        if (t->mode == BG_TASK_OVERLAY && (t->frame.w <= 0.0f || t->frame.h <= 0.0f)) {
            t->frame = (lm_rect){ 0.0f, 0.0f, (float)s->out_w, (float)s->out_h };
        }
        if (t->mode == BG_TASK_FIXED) lm__task_clamp_frame(s, &t->frame);
    }
}

int lm_task_add(lm_task_screen* s, const char* name,
                const char* html, const char* css,
                lm_task_mode mode, lm_rect frame) {
    if (!s || s->out == NULL) return -1;
    if (s->count >= LM_MAX_TASKS) return -1;
    int slot = lm__task_slot_of(s);
    if (slot < 0) return -1;
    int i = s->count++;
    lm_task* t = &s->tasks[i];
    lm_memset_(t, 0, sizeof(*t));
    t->name = name;
    t->mode = mode;
    t->frame = frame;
    t->visible = 1;
    t->opacity = 1.0f;
    t->z = (mode == BG_TASK_OVERLAY) ? 10 : 0;
    if (mode != BG_TASK_FIXED && mode != BG_TASK_OVERLAY) t->frame = (lm_rect){ 0, 0, 0, 0 };
    if (mode == BG_TASK_FIXED) lm__task_clamp_frame(s, &t->frame);
    t->html = html;
    t->css = css;

    uint8_t* mem = lm__task_mem[slot * LM_MAX_TASKS + i];
    t->mem = mem;
    lm_ctx* ctx = lm_create(mem, LM_TASK_MEM_BYTES);
    if (!ctx) { t->faulted = 1; return i; }
    t->ctx = ctx;
    if (!lm_load(ctx, html ? html : "<body></body>", css)) {
        lm__task_drop_ctx(t);
        t->faulted = 1;
        return i;
    }
    lm__task_layout(s);
    lm_set_viewport(ctx, (int)t->frame.w, (int)t->frame.h);
    return i;
}

void lm_task_set_mode(lm_task_screen* s, int i, lm_task_mode mode) {
    if (!s || i < 0 || i >= s->count) return;
    s->tasks[i].mode = mode;
    lm__task_layout(s);
}

void lm_task_set_frame(lm_task_screen* s, int i, lm_rect frame) {
    if (!s || i < 0 || i >= s->count) return;
    lm_task* t = &s->tasks[i];
    t->mode = BG_TASK_FIXED;
    t->frame = frame;
    lm__task_clamp_frame(s, &t->frame);
}

void lm_task_set_resolution(lm_task_screen* s, int i, int w, int h) {
    if (!s || i < 0 || i >= s->count) return;
    if (w < 0) w = 0;
    if (h < 0) h = 0;
    s->tasks[i].res_w = w;
    s->tasks[i].res_h = h;
}

void lm_task_set_opacity(lm_task_screen* s, int i, float a) {
    if (!s || i < 0 || i >= s->count) return;
    if (a < 0.0f) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    s->tasks[i].opacity = a;
}

void lm_task_set_visible(lm_task_screen* s, int i, int v) {
    if (!s || i < 0 || i >= s->count) return;
    s->tasks[i].visible = v ? 1 : 0;
    lm__task_layout(s);
}

void lm_task_set_z(lm_task_screen* s, int i, int z) {
    if (!s || i < 0 || i >= s->count) return;
    s->tasks[i].z = z;
}

void lm_task_set_background(lm_task_screen* s, uint32_t rgba) {
    if (!s) return;
    s->lm_color = rgba;
    s->lm_img = NULL;
    s->lm_img_w = s->lm_img_h = 0;
}

void lm_task_set_background_image(lm_task_screen* s, const uint32_t* px, int w, int h) {
    if (!s) return;
    if (!px || w <= 0 || h <= 0) { s->lm_img = NULL; s->lm_img_w = s->lm_img_h = 0; return; }
    s->lm_img = px;
    s->lm_img_w = w;
    s->lm_img_h = h;
}

void lm_task_fault(lm_task_screen* s, int i) {
    if (!s || i < 0 || i >= s->count) return;
    s->tasks[i].faulted = 1;
    lm__task_drop_ctx(&s->tasks[i]);
}

int lm_task_restart(lm_task_screen* s, int i) {
    if (!s || i < 0 || i >= s->count) return 0;
    lm_task* t = &s->tasks[i];
    lm__task_drop_ctx(t);
    if (!t->mem) return 0;
    lm_ctx* ctx = lm_create(t->mem, LM_TASK_MEM_BYTES);
    if (!ctx) { t->faulted = 1; return 0; }
    t->ctx = ctx;
    lm__task_layout(s);
    lm_set_viewport(ctx, (int)t->frame.w, (int)t->frame.h);
    if (!lm_load(ctx, t->html ? t->html : "<body></body>", t->css)) {
        lm__task_drop_ctx(t);
        t->faulted = 1;
        return 0;
    }
    t->faulted = 0;
    t->visible = 1;
    t->uptime = 0.0f;
    lm__task_layout(s);
    return 1;
}

void lm_task_close(lm_task_screen* s, int i) {
    if (!s || i < 0 || i >= s->count) return;
    s->tasks[i].visible = 0;
    lm__task_drop_ctx(&s->tasks[i]);
    lm__task_layout(s);
}

void lm_task_kill(lm_task_screen* s, int i) {
    if (!s || i < 0 || i >= s->count) return;
    lm_task* t = &s->tasks[i];
    lm__task_drop_ctx(t);
    t->faulted = 0;
    t->visible = 0;
    t->name = NULL;
    lm__task_layout(s);
}

int lm_task_healthy(const lm_task_screen* s) {
    if (!s) return 0;
    int n = 0;
    for (int i = 0; i < s->count; i++) {
        if (!s->tasks[i].faulted && s->tasks[i].ctx) n++;
    }
    return n;
}

int lm_task_hit(const lm_task_screen* s, float x, float y) {
    if (!s) return -1;
    int best = -1, best_z = -2147483647;
    for (int i = 0; i < s->count; i++) {
        const lm_task* t = &s->tasks[i];
        if (!t->visible || t->faulted || !t->ctx) continue;
        if (x < t->frame.x || x >= t->frame.x + t->frame.w ||
            y < t->frame.y || y >= t->frame.y + t->frame.h) continue;
        if (t->z >= best_z) { best_z = t->z; best = i; }
    }
    return best;
}

lm_rect lm_task_rect(const lm_task_screen* s, int i) {
    if (!s || i < 0 || i >= s->count) return (lm_rect){ 0, 0, 0, 0 };
    return s->tasks[i].frame;
}

int lm_task_get(const lm_task_screen* s, lm_task_info* out, int max) {
    if (!s || !out || max <= 0) return 0;
    int n = 0;
    for (int i = 0; i < s->count && n < max; i++) {
        const lm_task* t = &s->tasks[i];
        if (!t->name) continue;
        out[n].name = t->name;
        out[n].index = i;
        out[n].uptime = t->uptime;
        out[n].running = (t->ctx && t->visible && !t->faulted) ? 1 : 0;
        n++;
    }
    return n;
}

int lm_task_kill_name(lm_task_screen* s, const char* name) {
    if (!s || !name) return -1;
    for (int i = 0; i < s->count; i++) {
        const char* a = s->tasks[i].name;
        if (!a) continue;
        const char* b = name;
        while (*a && *a == *b) { a++; b++; }
        if (*a == 0 && *b == 0) { lm_task_kill(s, i); return i; }
    }
    return -1;
}

static void lm__task_draw_fault(lm_task_screen* s, const lm_rect* f) {
    lm__recovery_card(s->out, s->out_w, s->out_h, s->out_stride, *f);
}

void lm_task_frame(lm_task_screen* s, const lm_input* in, float dt) {
    if (!s || !s->out) return;
    lm_input zero;
    lm_memset_(&zero, 0, sizeof(zero));
    const lm_input* src = in ? in : &zero;
    lm__task_layout(s);
    for (int ti = 0; ti < s->count; ti++) {
        lm_task* tt = &s->tasks[ti];
        if (tt->ctx && tt->visible && !tt->faulted && dt > 0.0f) tt->uptime += dt;
    }
    /* desktop: wallpaper (cover) or flat color */
    if (s->lm_img && s->lm_img_w > 0 && s->lm_img_h > 0) {
        lm__draw_wallpaper(s->out, s->out_w, s->out_h, s->out_stride,
                           s->lm_img, s->lm_img_w, s->lm_img_h);
    } else {
        for (int y = 0; y < s->out_h; y++) {
            uint32_t* row = s->out + (size_t)y * s->out_stride;
            for (int x = 0; x < s->out_w; x++) row[x] = s->lm_color;
        }
    }
    /* paint order: ascending z, stable for equal z */
    int order[LM_MAX_TASKS];
    int n = 0;
    for (int i = 0; i < s->count; i++) if (s->tasks[i].visible) order[n++] = i;
    for (int a = 1; a < n; a++) {
        int key = order[a], b = a - 1;
        while (b >= 0 && s->tasks[order[b]].z > s->tasks[key].z) {
            order[b + 1] = order[b];
            b--;
        }
        order[b + 1] = key;
    }
    int hit = lm_task_hit(s, src->mouse_x, src->mouse_y);
    lm_input tfiltered;
    /* external surfaces claim input before the HTML tasks do */
    {
        int surf_claimed = 0, key_used = 0;
        for (int q = s->surface_count - 1; q >= 0; q--) {
            lm_surface* sf = s->surfaces[q];
            if (!sf || !sf->vis) continue;
            int ox = 0, oy = 0;
            if (sf->owner >= 0) {
                if (sf->owner >= s->count) continue;
                lm_task* ot = &s->tasks[sf->owner];
                if (!ot->visible || ot->faulted) continue;
                ox = (int)ot->frame.x;
                oy = (int)ot->frame.y;
            }
            if (lm__surface_input(sf, ox, oy, src, &key_used)) { surf_claimed = 1; break; }
        }
        if (surf_claimed) {
            tfiltered = *src;
            tfiltered.mouse_down = tfiltered.mouse_pressed = tfiltered.mouse_released = 0;
            tfiltered.wheel = 0.0f;
            tfiltered.key_count = 0;
            src = &tfiltered;
            hit = -1;
        }
    }
    for (int k = 0; k < n; k++) {
        int i = order[k];
        lm_task* t = &s->tasks[i];
        if (t->faulted || !t->ctx) {
            lm__task_draw_fault(s, &t->frame);
            if (src->mouse_pressed & 1u) {
                int act = lm__recovery_act(t->frame, src->mouse_x, src->mouse_y);
                if (act == 1) lm_task_restart(s, i);
                else if (act == 2) lm_task_close(s, i);
            }
            continue;
        }
        int fx = (int)t->frame.x, fy = (int)t->frame.y;
        int fw = (int)t->frame.w, fh = (int)t->frame.h;
        if (fw <= 0 || fh <= 0) continue;
        int rw = t->res_w > 0 ? t->res_w : fw;
        int rh = t->res_h > 0 ? t->res_h : fh;
        if (rw < 1) rw = 1;
        if (rh < 1) rh = 1;
        if (rw > LM_TASK_SCRATCH_W) rw = LM_TASK_SCRATCH_W;
        if (rh > LM_TASK_SCRATCH_H) rh = LM_TASK_SCRATCH_H;
        /* private input, mapped from screen space into render space */
        lm_input local = *src;
        local.mouse_x = (src->mouse_x - t->frame.x) * (float)rw / (float)fw;
        local.mouse_y = (src->mouse_y - t->frame.y) * (float)rh / (float)fh;
        local.viewport_w = rw;
        local.viewport_h = rh;
        if (i != hit || t->opacity <= 0.001f) {
            local.mouse_down = 0;
            local.mouse_pressed = 0;
            local.mouse_released = 0;
            local.wheel = 0.0f;
            local.key_count = 0;
        }
        if (rw == fw && rh == fh && t->opacity >= 0.999f) {
            uint32_t* target = s->out + (size_t)fy * s->out_stride + fx;
            lm_frame(t->ctx, &local, dt, target, fw, fh, s->out_stride);
        } else {
            lm_frame(t->ctx, &local, dt, lm__task_scratch, rw, rh, rw);
            float a = t->opacity;
            if (a > 1.0f) a = 1.0f;
            if (a < 0.0f) a = 0.0f;
            int ia = (int)(a * 255.0f + 0.5f);
            for (int y = 0; y < fh; y++) {
                int dy = fy + y;
                if (dy < 0 || dy >= s->out_h) continue;
                int sy = y * rh / fh;
                const uint32_t* srow = lm__task_scratch + (size_t)sy * rw;
                uint32_t* drow = s->out + (size_t)dy * s->out_stride;
                for (int x = 0; x < fw; x++) {
                    int dx = fx + x;
                    if (dx < 0 || dx >= s->out_w) continue;
                    int sx = x * rw / fw;
                    uint32_t v = srow[sx];
                    if (ia >= 255) { drow[dx] = v; continue; }
                    uint32_t d = drow[dx];
                    int sr = (int)((v >> 24) & 0xFF), sg = (int)((v >> 16) & 0xFF), sb = (int)((v >> 8) & 0xFF);
                    int dr = (int)((d >> 24) & 0xFF), dg = (int)((d >> 16) & 0xFF), db = (int)((d >> 8) & 0xFF);
                    int inv = 255 - ia;
                    uint32_t r = (uint32_t)((sr * ia + dr * inv) / 255);
                    uint32_t g = (uint32_t)((sg * ia + dg * inv) / 255);
                    uint32_t b = (uint32_t)((sb * ia + db * inv) / 255);
                    drow[dx] = (r << 24) | (g << 16) | (b << 8) | 0xFFu;
                }
            }
        }
        /* external toolkit fused into this task, clipped to its frame */
        for (int q = 0; q < s->surface_count; q++) {
            lm_surface* sf = s->surfaces[q];
            if (sf && sf->owner == i && sf->vis)
                lm__surface_blit(s->out, s->out_w, s->out_h, s->out_stride,
                                 sf, fx, fy, &t->frame);
        }
    }
    /* screen-level surfaces above every task */
    for (int q = 0; q < s->surface_count; q++) {
        lm_surface* sf = s->surfaces[q];
        if (sf && sf->owner == -1 && sf->vis)
            lm__surface_blit(s->out, s->out_w, s->out_h, s->out_stride, sf, 0, 0, NULL);
    }
}

void lm_task_destroy(lm_task_screen* s) {
    if (!s) return;
    for (int i = 0; i < s->count; i++) lm__task_drop_ctx(&s->tasks[i]);
    lm_memset_(s, 0, sizeof(*s));
    s->out = NULL;
}

