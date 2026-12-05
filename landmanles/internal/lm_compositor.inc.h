/* Internal implementation fragment. Include only through landmanles.h. */
/* 2px inner border around a window frame */
static void lm__wm_border(uint32_t* out, int ow, int oh, int ostride,
                          const lm_rect* f, uint32_t color, int t) {
    int fx0 = (int)f->x, fy0 = (int)f->y;
    int fx1 = (int)(f->x + f->w), fy1 = (int)(f->y + f->h);
    for (int k = 0; k < t; k++) {
        int yy = fy0 + k, yy2 = fy1 - 1 - k;
        if (yy >= 0 && yy < oh) {
            for (int x = fx0; x < fx1; x++) {
                if (x >= 0 && x < ow) out[(size_t)yy * ostride + x] = color;
            }
        }
        if (yy2 >= 0 && yy2 < oh && yy2 != yy) {
            for (int x = fx0; x < fx1; x++) {
                if (x >= 0 && x < ow) out[(size_t)yy2 * ostride + x] = color;
            }
        }
        int xx = fx0 + k, xx2 = fx1 - 1 - k;
        if (xx >= 0 && xx < ow) {
            for (int y = fy0; y < fy1; y++) {
                if (y >= 0 && y < oh) out[(size_t)y * ostride + xx] = color;
            }
        }
        if (xx2 >= 0 && xx2 < ow && xx2 != xx) {
            for (int y = fy0; y < fy1; y++) {
                if (y >= 0 && y < oh) out[(size_t)y * ostride + xx2] = color;
            }
        }
    }
}

/* ---- shared crash-recovery card (used by windows and tasks) -------------
 * A quarantined namespace paints a dark red hatch, then a centered card:
 *
 *      Namespace crashed
 *      isolated, neighbours alive
 *      [ Restart ]  [ Close ]
 *
 * lm__recovery_act() mirrors the geometry so a click can be decoded without
 * building a DOM.  Returns 1 for Restart, 2 for Close, 0 elsewhere. */
static float lm__recovery_text_w(const char* s, float fs) {
    float em = fs / 8.0f, w = 0.0f;
    for (int i = 0; s[i]; i++)
        w += (float)lm_glyph_advance_units((uint32_t)(unsigned char)s[i]) * em;
    return w;
}

static void lm__recovery_rects(lm_rect f, lm_rect* panel, lm_rect* br, lm_rect* bc) {
    float pw = 268.0f, ph = 148.0f;
    if (pw > f.w - 8.0f) pw = f.w - 8.0f;
    if (ph > f.h - 8.0f) ph = f.h - 8.0f;
    if (pw < 60.0f) pw = f.w;
    if (ph < 40.0f) ph = f.h;
    panel->x = f.x + (f.w - pw) * 0.5f;
    panel->y = f.y + (f.h - ph) * 0.5f;
    panel->w = pw;
    panel->h = ph;
    float bw = (pw - 36.0f) * 0.5f;
    float bh = 34.0f;
    if (bw < 20.0f) bw = (pw - 24.0f) * 0.5f;
    if (bh > ph - 56.0f) bh = ph * 0.28f;
    br->x = panel->x + 12.0f;
    br->y = panel->y + ph - 12.0f - bh;
    br->w = bw;
    br->h = bh;
    bc->x = br->x + bw + 12.0f;
    bc->y = br->y;
    bc->w = bw;
    bc->h = bh;
}

static int lm__recovery_act(lm_rect f, float x, float y) {
    lm_rect panel, br, bc;
    lm__recovery_rects(f, &panel, &br, &bc);
    if (x >= br.x && x < br.x + br.w && y >= br.y && y < br.y + br.h) return 1;
    if (x >= bc.x && x < bc.x + bc.w && y >= bc.y && y < bc.y + bc.h) return 2;
    return 0;
}

static void lm__recovery_card(uint32_t* out, int ow, int oh, int ostride, lm_rect f) {
    int fx0 = (int)f.x, fy0 = (int)f.y;
    int fx1 = (int)(f.x + f.w), fy1 = (int)(f.y + f.h);
    if (fx0 < 0) fx0 = 0;
    if (fy0 < 0) fy0 = 0;
    if (fx1 > ow) fx1 = ow;
    if (fy1 > oh) fy1 = oh;
    for (int y = fy0; y < fy1; y++) {
        uint32_t* row = out + (size_t)y * ostride;
        for (int x = fx0; x < fx1; x++)
            row[x] = (((x + y) >> 3) & 1) ? 0x1B0F12FFu : 0x2A1418FFu;
    }
    lm_rect panel, br, bc;
    lm__recovery_rects(f, &panel, &br, &bc);
    lm_canvas cv;
    lm_canvas_init(&cv, out, ow, oh, ostride);
    float rad[4] = { 10.0f, 10.0f, 10.0f, 10.0f };
    lm_fill_round_rect(&cv, panel, rad, lm_rgba_make(27, 34, 48, 255));
    float bw4[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    lm_draw_border(&cv, panel, rad, bw4, lm_rgba_make(180, 60, 48, 255));
    float fs = panel.w > 220.0f ? 15.0f : 12.0f;
    if (fs > panel.h * 0.12f) fs = panel.h * 0.12f;
    if (fs < 8.0f) fs = 8.0f;
    {
        const char* t1 = "Namespace crashed";
        const char* t2 = "isolated - neighbours alive";
        lm_draw_text(&cv, panel.x + 16.0f, panel.y + fs + 10.0f,
                     t1, (int)lm_strlen_(t1), fs,
                     lm_rgba_make(240, 244, 250, 255), 1, 0, 0);
        if (panel.h > 100.0f) {
            lm_draw_text(&cv, panel.x + 16.0f, panel.y + fs * 2.0f + 16.0f,
                         t2, (int)lm_strlen_(t2), fs * 0.68f,
                         lm_rgba_make(148, 163, 184, 255), 0, 0, 0);
        }
    }
    float brad[4] = { 7.0f, 7.0f, 7.0f, 7.0f };
    lm_fill_round_rect(&cv, br, brad, lm_rgba_make(37, 99, 235, 255));
    lm_fill_round_rect(&cv, bc, brad, lm_rgba_make(51, 65, 85, 255));
    float bf = br.h * 0.4f;
    if (bf > 12.0f) bf = 12.0f;
    if (bf < 7.0f) bf = 7.0f;
    float baseline = br.y + br.h * 0.5f + bf * 0.36f;
    const char* s1 = "Restart";
    const char* s2 = "Close";
    lm_draw_text(&cv, br.x + (br.w - lm__recovery_text_w(s1, bf)) * 0.5f, baseline,
                 s1, (int)lm_strlen_(s1), bf, lm_rgba_make(255, 255, 255, 255), 0, 0, 0);
    lm_draw_text(&cv, bc.x + (bc.w - lm__recovery_text_w(s2, bf)) * 0.5f, baseline,
                 s2, (int)lm_strlen_(s2), bf, lm_rgba_make(226, 232, 240, 255), 0, 0, 0);
    lm__wm_border(out, ow, oh, ostride, &f, 0xC0392BFFu, 2);
}

/* wallpaper: scale-to-cover, nearest sampling */
static void lm__draw_wallpaper(uint32_t* out, int ow, int oh, int ostride,
                               const uint32_t* img, int iw, int ih) {
    if (!img || iw <= 0 || ih <= 0) return;
    float sx = (float)ow / (float)iw;
    float sy = (float)oh / (float)ih;
    float s = sx > sy ? sx : sy;
    float ox = ((float)ow - (float)iw * s) * 0.5f;
    float oy = ((float)oh - (float)ih * s) * 0.5f;
    for (int y = 0; y < oh; y++) {
        int src_y = (int)(((float)y - oy) / s);
        if (src_y < 0) src_y = 0;
        if (src_y >= ih) src_y = ih - 1;
        const uint32_t* srow = img + (size_t)src_y * iw;
        uint32_t* drow = out + (size_t)y * ostride;
        for (int x = 0; x < ow; x++) {
            int src_x = (int)(((float)x - ox) / s);
            if (src_x < 0) src_x = 0;
            if (src_x >= iw) src_x = iw - 1;
            drow[x] = srow[src_x];
        }
    }
}

/* ============================================================================
 * Section 19 : External GUI surfaces (LVGL, emWin, u8g2, any framebuffer)
 *
 * Hosts a foreign toolkit's framebuffer inside Landmanles. Format conversion and
 * nearest-neighbour scaling happen during composite; pointer/key events are
 * mapped back into the surface's own pixel grid for the toolkit's input driver.
 * ==========================================================================*/

static uint32_t lm__surf_px(const lm_surface* s, int x, int y) {
    switch (s->format) {
    case BG_SURF_BGRA8888: {
        uint32_t v = ((const uint32_t*)s->px)[(size_t)y * s->stride_px + x];
        return ((v >> 16) & 0xFFu) << 24 | ((v >> 8) & 0xFFu) << 16 |
               (v & 0xFFu) << 8 | ((v >> 24) & 0xFFu);
    }
    case BG_SURF_RGB888: {
        const unsigned char* p = (const unsigned char*)s->px +
                                 ((size_t)y * s->stride_px + x) * 3;
        return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
               ((uint32_t)p[2] << 8) | 0xFFu;
    }
    case BG_SURF_RGB565: {
        uint32_t v = ((const uint16_t*)s->px)[(size_t)y * s->stride_px + x];
        uint32_t r = ((v >> 11) & 0x1Fu) * 255u / 31u;
        uint32_t g = ((v >> 5) & 0x3Fu) * 255u / 63u;
        uint32_t b = (v & 0x1Fu) * 255u / 31u;
        return (r << 24) | (g << 16) | (b << 8) | 0xFFu;
    }
    default:
        return ((const uint32_t*)s->px)[(size_t)y * s->stride_px + x];
    }
}

static void lm__surface_blit(uint32_t* out, int ow, int oh, int ostride,
                             const lm_surface* s, int ox, int oy,
                             const lm_rect* clip) {
    if (!s || !s->vis || !s->px || s->w <= 0 || s->h <= 0) return;
    int dw = (int)s->rect.w, dh = (int)s->rect.h;
    if (dw <= 0 || dh <= 0) return;
    int dx0 = ox + (int)s->rect.x, dy0 = oy + (int)s->rect.y;
    int x0 = dx0, y0 = dy0, x1 = dx0 + dw, y1 = dy0 + dh;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > ow) x1 = ow;
    if (y1 > oh) y1 = oh;
    if (clip) {
        int cx0 = (int)clip->x, cy0 = (int)clip->y;
        int cx1 = (int)(clip->x + clip->w), cy1 = (int)(clip->y + clip->h);
        if (x0 < cx0) x0 = cx0;
        if (y0 < cy0) y0 = cy0;
        if (x1 > cx1) x1 = cx1;
        if (y1 > cy1) y1 = cy1;
    }
    if (x0 >= x1 || y0 >= y1) return;
    float a = s->opacity;
    if (a < 0.0f) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    int ia = (int)(a * 255.0f + 0.5f);
    for (int y = y0; y < y1; y++) {
        int sy = (y - dy0) * s->h / dh;
        uint32_t* drow = out + (size_t)y * ostride;
        for (int x = x0; x < x1; x++) {
            int sx = (x - dx0) * s->w / dw;
            uint32_t v = lm__surf_px(s, sx, sy);
            int sa = (int)((v & 0xFFu) * ia / 255u);
            if (sa >= 255) { drow[x] = (v & 0xFFFFFF00u) | 0xFFu; continue; }
            if (sa <= 0) continue;
            uint32_t d = drow[x];
            int sr = (int)((v >> 24) & 0xFF), sg = (int)((v >> 16) & 0xFF), sb = (int)((v >> 8) & 0xFF);
            int dr = (int)((d >> 24) & 0xFF), dg = (int)((d >> 16) & 0xFF), db = (int)((d >> 8) & 0xFF);
            int inv = 255 - sa;
            uint32_t r = (uint32_t)((sr * sa + dr * inv) / 255);
            uint32_t g = (uint32_t)((sg * sa + dg * inv) / 255);
            uint32_t b = (uint32_t)((sb * sa + db * inv) / 255);
            drow[x] = (r << 24) | (g << 16) | (b << 8) | 0xFFu;
        }
    }
}

/* Map a screen point into a surface; returns 1 when inside. */
static int lm__surface_point(const lm_surface* s, int ox, int oy,
                             float mx, float my, float* sx, float* sy) {
    if (!s || !s->vis || s->w <= 0 || s->h <= 0) return 0;
    float x = mx - (float)(ox + (int)s->rect.x);
    float y = my - (float)(oy + (int)s->rect.y);
    if (x < 0.0f || y < 0.0f || x >= s->rect.w || y >= s->rect.h) return 0;
    *sx = x * (float)s->w / s->rect.w;
    *sy = y * (float)s->h / s->rect.h;
    return 1;
}

/* Forward one input frame to a surface; returns 1 when it claims the pointer. */
static int lm__surface_input(lm_surface* s, int ox, int oy, const lm_input* in,
                             int* key_used) {
    float sx = 0.0f, sy = 0.0f;
    int inside = lm__surface_point(s, ox, oy, in->mouse_x, in->mouse_y, &sx, &sy);
    if (inside) {
        s->last_x = sx;
        s->last_y = sy;
        if (s->input)
            s->input(s, sx, sy, in->mouse_down & 1, in->mouse_pressed & 1,
                     in->mouse_released & 1, in->wheel, s->user);
        if (s->key && !*key_used) {
            for (int k = 0; k < in->key_count; k++) {
                s->key(s, in->keys[k].key, in->keys[k].mods, s->user);
                *key_used = 1;
            }
        }
        s->last_down = in->mouse_down & 1;
        return 1;
    }
    if (s->last_down && (in->mouse_released & 1)) {
        if (s->input)
            s->input(s, s->last_x, s->last_y, 0, 0, 1, 0.0f, s->user);
        s->last_down = 0;
    }
    return 0;
}

void lm_surface_init(lm_surface* s, const void* px, int w, int h,
                     int stride_px, int format) {
    if (!s) return;
    lm_memset_(s, 0, sizeof(*s));
    s->px = px;
    s->w = w;
    s->h = h;
    s->stride_px = stride_px > 0 ? stride_px : w;
    s->format = format;
    s->vis = 1;
    s->owner = -1;
    s->opacity = 1.0f;
}

void lm_surface_set_rect(lm_surface* s, lm_rect r) { if (s) s->rect = r; }
void lm_surface_set_owner(lm_surface* s, int owner) { if (s) s->owner = owner; }
void lm_surface_set_visible(lm_surface* s, int v) { if (s) s->vis = v ? 1 : 0; }
void lm_surface_set_z(lm_surface* s, int z) { if (s) s->z = z; }

void lm_surface_set_opacity(lm_surface* s, float a) {
    if (!s) return;
    if (a < 0.0f) a = 0.0f;
    if (a > 1.0f) a = 1.0f;
    s->opacity = a;
}

void lm_surface_on_input(lm_surface* s, lm_surface_input_fn fn, void* user) {
    if (!s) return;
    s->input = fn;
    s->user = user;
}

void lm_surface_on_key(lm_surface* s, lm_surface_key_fn fn, void* user) {
    if (!s) return;
    s->key = fn;
    if (!s->input) s->user = user;
}

int lm_wm_add_surface(lm_window_manager* m, lm_surface* s) {
    if (!m || !s || m->surface_count >= LM_MAX_SURFACES) return -1;
    int i = m->surface_count++;
    m->surfaces[i] = s;
    return i;
}

int lm_task_add_surface(lm_task_screen* s, lm_surface* surf) {
    if (!s || !surf || s->surface_count >= LM_MAX_SURFACES) return -1;
    int i = s->surface_count++;
    s->surfaces[i] = surf;
    return i;
}

/* Window-manager glue: draw surfaces owned by `owner` (-1 = desktop), and
 * forward input to the topmost hit surface. Returns 1 if a surface claimed it. */
static void lm__wm_surfaces_draw(lm_window_manager* m, int owner, int ox, int oy,
                                 const lm_rect* clip) {
    for (int i = 0; i < m->surface_count; i++) {
        lm_surface* s = m->surfaces[i];
        if (s && s->owner == owner && s->vis)
            lm__surface_blit(m->out, m->out_w, m->out_h, m->out_stride, s, ox, oy, clip);
    }
}

static int lm__wm_surfaces_input(lm_window_manager* m, const lm_input* in) {
    int key_used = 0;
    for (int i = m->surface_count - 1; i >= 0; i--) {
        lm_surface* s = m->surfaces[i];
        if (!s || !s->vis) continue;
        int ox = 0, oy = 0;
        if (s->owner >= 0) {
            if (s->owner >= m->count) continue;
            lm_window* w = &m->wins[s->owner];
            if (!w->visible) continue;
            ox = (int)w->frame.x;
            oy = (int)w->frame.y;
        }
        if (lm__surface_input(s, ox, oy, in, &key_used)) return 1;
    }
    return 0;
}


/* ---- CRT / glitch post-processing -------------------------------------- */
/* integer scale by k/256 (no floating point, bare-metal friendly) */
static uint32_t lm__rgb_scale(uint32_t c, unsigned k) {
    unsigned r = ((((c >> 24) & 255u) * k) + 128u) >> 8;
    unsigned g = ((((c >> 16) & 255u) * k) + 128u) >> 8;
    unsigned b = ((((c >> 8) & 255u) * k) + 128u) >> 8;
    return (r << 24) | (g << 16) | (b << 8) | (c & 255u);
}

void lm_screen_crt(uint32_t* px, int w, int h, int stride, int strength) {
    if (!px || w < 4 || h < 1) return;
    if (strength < 0) strength = 0;
    if (strength > 255) strength = 255;
    if (strength == 0) return;
    unsigned k = 255u - (unsigned)((strength * 60) / 255);
    uint32_t rng = 0x9E3779B9u ^ (uint32_t)(w * 131 + h * 17);
    for (int y = 0; y < h; y++) {
        uint32_t* row = px + (size_t)y * stride;
        /* chroma split: R from x-2, B from x+2 (in-place, direction-safe) */
        for (int x = w - 1; x >= 2; x--)
            row[x] = (row[x] & 0x00FFFFFFu) | (row[x - 2] & 0xFF000000u);
        for (int x = 0; x < w - 2; x++)
            row[x] = (row[x] & 0xFF00FFFFu) | (row[x + 2] & 0x0000FF00u);
        /* scanlines */
        if (y & 1) for (int x = 0; x < w; x++) row[x] = lm__rgb_scale(row[x], k);
        /* sparse noise */
        if (strength > 30) {
            for (int x = 0; x < w; x++) {
                rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
                if ((rng & 511u) < 3u) row[x] ^= 0x00202020u;
            }
        }
    }
}

void lm_screen_glitch(uint32_t* px, int w, int h, int stride, uint32_t seed) {
    if (!px || w < 8 || h < 1) return;
    uint32_t rng = seed ? seed : 0xC0FFEEu;
    for (int y = 0; y < h; y++) {
        uint32_t* row = px + (size_t)y * stride;
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        if ((rng % 89u) < 7u) {
            int dx = (int)((rng >> 8) % 8u);
            for (int k = 0; k < dx; k++) {
                uint32_t t = row[w - 1];
                for (int x = w - 1; x > 0; x--) row[x] = row[x - 1];
                row[0] = t;
            }
        }
        if ((rng & 7u) == 0u) {
            int len = 4 + (int)((rng >> 4) % 48u);
            int x0 = (int)((rng >> 9) % (unsigned)w);
            for (int k = 0; k < len && x0 + k < w; k++) row[x0 + k] ^= 0x00FFFFFFu;
        }
    }
}

