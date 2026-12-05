/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 12 : Paint
 * ==========================================================================*/

static lm_rgba lm_accent_color(lm_node* n) {
    if (n->st.outline_color.a > 0) return n->st.outline_color;
    return lm_rgba_make(79, 70, 229, 255);
}

static float lm_ease_apply(float t, int ease) {
    t = lm_clampf(t, 0.0f, 1.0f);
    if (ease == BG_EASE_IN) return t * t * t;
    if (ease == BG_EASE_OUT) {
        float u = 1.0f - t;
        return 1.0f - u * u * u;
    }
    if (ease == BG_EASE_IN_OUT) {
        return t < 0.5f ? 4.0f * t * t * t : 1.0f - 4.0f * (1.0f - t) * (1.0f - t) * (1.0f - t);
    }
    return t;
}

static void lm_sync_anim(lm_ctx* c, lm_node* n) {
    lm_style* s = &n->st;
    if (!(n->flags & BG_NF_ANIM_INIT)) {
        n->av_opacity = s->opacity;
        n->av_bg = s->lm_color;
        n->av_fg = s->color;
        n->av_border = s->border_color;
        for (int i = 0; i < 4; i++) n->av_radius[i] = s->radius[i];
        n->av_tx = s->tx;
        n->av_ty = s->ty;
        n->av_scale = s->scale_x;
        n->av_rotate = s->rotate;
        n->flags |= BG_NF_ANIM_INIT;
        return;
    }
    if (s->trans_dur <= 0.0f) {
        n->av_opacity = s->opacity;
        n->av_bg = s->lm_color;
        n->av_fg = s->color;
        n->av_border = s->border_color;
        for (int i = 0; i < 4; i++) n->av_radius[i] = s->radius[i];
        n->av_tx = s->tx;
        n->av_ty = s->ty;
        n->av_scale = s->scale_x;
        n->av_rotate = s->rotate;
        return;
    }
    float k = c->dt / (s->trans_dur * 0.35f + c->dt);
    k = lm_clampf(k * 2.2f, 0.0f, 1.0f);
    k = lm_ease_apply(k, s->trans_ease == BG_EASE_LINEAR ? BG_EASE_LINEAR : BG_EASE_OUT);
    if (s->trans_props & BG_TRANS_OPACITY) {
        n->av_opacity = lm_lerpf(n->av_opacity, s->opacity, k);
        if (lm_absf(n->av_opacity - s->opacity) < 0.002f) n->av_opacity = s->opacity;
    } else n->av_opacity = s->opacity;
    if (s->trans_props & BG_TRANS_BG) {
        n->av_bg = lm_rgba_lerp(n->av_bg, s->lm_color, k);
        if (lm_color_eq(n->av_bg, s->lm_color)) n->av_bg = s->lm_color;
    } else n->av_bg = s->lm_color;
    if (s->trans_props & BG_TRANS_FG) {
        n->av_fg = lm_rgba_lerp(n->av_fg, s->color, k);
        if (lm_color_eq(n->av_fg, s->color)) n->av_fg = s->color;
    } else n->av_fg = s->color;
    if (s->trans_props & BG_TRANS_BORDER) {
        n->av_border = lm_rgba_lerp(n->av_border, s->border_color, k);
        if (lm_color_eq(n->av_border, s->border_color)) n->av_border = s->border_color;
    } else n->av_border = s->border_color;
    if (s->trans_props & BG_TRANS_RADIUS) {
        for (int i = 0; i < 4; i++) {
            n->av_radius[i] = lm_lerpf(n->av_radius[i], s->radius[i], k);
            if (lm_absf(n->av_radius[i] - s->radius[i]) < 0.3f) n->av_radius[i] = s->radius[i];
        }
    } else {
        for (int i = 0; i < 4; i++) n->av_radius[i] = s->radius[i];
    }
    if (s->trans_props & BG_TRANS_TRANSFORM) {
        n->av_tx = lm_lerpf(n->av_tx, s->tx, k);
        n->av_ty = lm_lerpf(n->av_ty, s->ty, k);
        n->av_scale = lm_lerpf(n->av_scale, s->scale_x, k);
        n->av_rotate = lm_lerpf(n->av_rotate, s->rotate, k);
    } else {
        n->av_tx = s->tx;
        n->av_ty = s->ty;
        n->av_scale = s->scale_x;
        n->av_rotate = s->rotate;
    }
}

static void lm_paint_runs(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    for (int i = 0; i < n->run_count; i++) {
        lm_text_run* r = &n->runs[i];
        if (!n->text || r->len <= 0) continue;
        float fs = n->st.font_size;
        float baseline = r->y + lm_text_ascent(fs);
        lm_rgba col = n->st.color;
        char tmp[512];
        const char* src = n->text + r->start;
        int len = r->len;
        if (n->st.text_transform != BG_TT_NONE && len < 511) {
            int upper = n->st.text_transform == BG_TT_UPPER;
            int lower = n->st.text_transform == BG_TT_LOWER;
            for (int k = 0; k < len; k++) {
                char ch = src[k];
                if (upper) ch = (char)lm_toupper_((unsigned char)ch);
                else if (lower) ch = (char)lm_tolower_((unsigned char)ch);
                tmp[k] = ch;
            }
            tmp[len] = 0;
            src = tmp;
        }
        if (n->st.display == BG_DISPLAY_NONE) continue;
        lm_draw_text(cv, r->x, baseline, src, len, fs, col,
                     n->st.bold, n->st.italic, lm_style_letter_spacing(&n->st));
        if (n->st.underline || n->st.strike) {
            lm_draw_text_deco(cv, r->x, baseline, r->w, fs,
                              n->st.underline, n->st.strike, col);
        }
    }
}

static int lm_option_count(lm_node* sel) {
    int count = 0;
    if (!sel) return 0;
    for (lm_node* ch = sel->first; ch; ch = ch->next) {
        if (ch->type == BG_NODE_ELEMENT && ch->tag == BG_TAG_OPTION) count++;
    }
    return count;
}

static lm_node* lm_option_at(lm_node* sel, int index) {
    int i = 0;
    for (lm_node* ch = sel->first; ch; ch = ch->next) {
        if (ch->type == BG_NODE_ELEMENT && ch->tag == BG_TAG_OPTION) {
            if (i == index) return ch;
            i++;
        }
    }
    return NULL;
}

static const char* lm_option_text(lm_node* opt, char* buf, int cap) {
    const char* v = lm_attr_get(opt, "value");
    if (v && *v) { lm_strlcpy_(buf, v, (size_t)cap); return buf; }
    int used = 0;
    buf[0] = 0;
    lm_node_collect_text(opt, buf, cap, &used);
    return buf;
}

static void lm_selected_option(lm_node* sel, char* buf, int cap) {
    buf[0] = 0;
    for (lm_node* ch = sel->first; ch; ch = ch->next) {
        if (ch->type == BG_NODE_ELEMENT && ch->tag == BG_TAG_OPTION &&
            (ch->flags & BG_NF_CHECKED)) {
            lm_option_text(ch, buf, cap);
            return;
        }
    }
    lm_node* first = lm_option_at(sel, 0);
    if (first) lm_option_text(first, buf, cap);
}

/* ============================================================================
 * Glassmorphism, raster images, task tree, low-power
 * (public API for these is documented in the header section above)
 * ==========================================================================*/

#ifndef LM_GLASS_MAX
#define LM_GLASS_MAX 2048
#endif
static uint32_t lm__glass_buf[LM_GLASS_MAX];

void lm_set_low_power(lm_ctx* ctx, int on) {
    if (ctx) ctx->low_power = on ? 1 : 0;
}
int lm_low_power(lm_ctx* ctx) { return ctx ? ctx->low_power : 1; }

/* Clamp a device-space rect to the canvas and the active clip rect. */
static int lm_glass_clip(lm_canvas* cv, lm_rect in,
                         int* x0, int* y0, int* x1, int* y1) {
    int ax0 = (int)lm_floorf(in.x + 0.5f);
    int ay0 = (int)lm_floorf(in.y + 0.5f);
    int ax1 = (int)lm_ceilf(in.x + in.w - 0.5f);
    int ay1 = (int)lm_ceilf(in.y + in.h - 0.5f);
    if (ax0 < cv->clip_x0) ax0 = cv->clip_x0;
    if (ay0 < cv->clip_y0) ay0 = cv->clip_y0;
    if (ax1 > cv->clip_x1) ax1 = cv->clip_x1;
    if (ay1 > cv->clip_y1) ay1 = cv->clip_y1;
    if (ax0 < 0) ax0 = 0;
    if (ay0 < 0) ay0 = 0;
    if (ax1 > cv->w) ax1 = cv->w;
    if (ay1 > cv->h) ay1 = cv->h;
    *x0 = ax0; *y0 = ay0; *x1 = ax1; *y1 = ay1;
    return ax1 > ax0 && ay1 > ay0;
}

/* Separable box blur over the device region [x0,x1) x [y0,y1) of cv->px.
 * RGB channels are blurred; alpha is forced opaque (the backdrop is solid). */
static void lm_glass_blur(lm_canvas* cv, int x0, int y0, int x1, int y1, int rad) {
    if (rad < 1) rad = 1;
    int n = 2 * rad + 1;
    /* horizontal pass */
    for (int y = y0; y < y1; y++) {
        uint32_t* row = &cv->px[(size_t)y * (size_t)cv->stride];
        int sr = 0, sg = 0, sb = 0;
        for (int k = -rad; k <= rad; k++) {
            int xx = x0 + k;
            if (xx < x0) xx = x0;
            if (xx >= x1) xx = x1 - 1;
            uint32_t v = row[xx];
            sr += (int)((v >> 24) & 0xFF);
            sg += (int)((v >> 16) & 0xFF);
            sb += (int)((v >> 8) & 0xFF);
        }
        for (int x = x0; x < x1; x++) {
            lm__glass_buf[x - x0] = ((uint32_t)(sr / n) << 24) |
                                    ((uint32_t)(sg / n) << 16) |
                                    ((uint32_t)(sb / n) << 8) | 0xFFu;
            int xa = x + rad + 1; if (xa >= x1) xa = x1 - 1;
            int xr = x - rad;     if (xr < x0) xr = x0;
            uint32_t va = row[xa], vr = row[xr];
            sr += (int)((va >> 24) & 0xFF) - (int)((vr >> 24) & 0xFF);
            sg += (int)((va >> 16) & 0xFF) - (int)((vr >> 16) & 0xFF);
            sb += (int)((va >> 8) & 0xFF) - (int)((vr >> 8) & 0xFF);
        }
        for (int x = x0; x < x1; x++) row[x] = lm__glass_buf[x - x0];
    }
    /* vertical pass */
    for (int x = x0; x < x1; x++) {
        int sr = 0, sg = 0, sb = 0;
        for (int k = -rad; k <= rad; k++) {
            int yy = y0 + k;
            if (yy < y0) yy = y0;
            if (yy >= y1) yy = y1 - 1;
            uint32_t v = cv->px[(size_t)yy * (size_t)cv->stride + (size_t)x];
            sr += (int)((v >> 24) & 0xFF);
            sg += (int)((v >> 16) & 0xFF);
            sb += (int)((v >> 8) & 0xFF);
        }
        for (int y = y0; y < y1; y++) {
            lm__glass_buf[y - y0] = ((uint32_t)(sr / n) << 24) |
                                    ((uint32_t)(sg / n) << 16) |
                                    ((uint32_t)(sb / n) << 8) | 0xFFu;
            int ya = y + rad + 1; if (ya >= y1) ya = y1 - 1;
            int yr = y - rad;     if (yr < y0) yr = y0;
            uint32_t va = cv->px[(size_t)ya * (size_t)cv->stride + (size_t)x];
            uint32_t vr = cv->px[(size_t)yr * (size_t)cv->stride + (size_t)x];
            sr += (int)((va >> 24) & 0xFF) - (int)((vr >> 24) & 0xFF);
            sg += (int)((va >> 16) & 0xFF) - (int)((vr >> 16) & 0xFF);
            sb += (int)((va >> 8) & 0xFF) - (int)((vr >> 8) & 0xFF);
        }
        for (int y = y0; y < y1; y++)
            cv->px[(size_t)y * (size_t)cv->stride + (size_t)x] = lm__glass_buf[y - y0];
    }
}

void lm_fill_glass(lm_ctx* ctx, lm_rect r, float radius, float tint_alpha, int blur) {
    if (!ctx || r.w <= 0.0f || r.h <= 0.0f) return;
    lm_canvas* cv = &ctx->canvas;
    int x0, y0, x1, y1;
    if (!lm_glass_clip(cv, r, &x0, &y0, &x1, &y1)) return;
    if (x1 - x0 > LM_GLASS_MAX) x1 = x0 + LM_GLASS_MAX;
    if (y1 - y0 > LM_GLASS_MAX) y1 = y0 + LM_GLASS_MAX;
    int rad = blur;
    if (rad < 1) rad = 1;
    if (ctx->low_power) rad = (rad + 1) / 2;   /* cheaper kernel in low power */
    lm_glass_blur(cv, x0, y0, x1, y1, rad);
    float rr[4];
    for (int i = 0; i < 4; i++) rr[i] = radius;
    int ta = (int)(lm_clampf(tint_alpha, 0.0f, 1.0f) * 255.0f + 0.5f);
    lm_fill_round_rect(cv, r, rr, lm_rgba_make(255, 255, 255, ta));
    /* bright glass edge */
    lm_draw_border(cv, r, rr, BG_F4(1, 1, 1, 1), lm_rgba_make(255, 255, 255, 110));
}

void lm_set_image(lm_ctx* ctx, lm_node* n, const uint32_t* rgba, int w, int h) {
    if (!ctx || !n) return;
    n->img_px = rgba;
    n->img_w = (rgba && w > 0) ? w : 0;
    n->img_h = (rgba && h > 0) ? h : 0;
    ctx->layout_dirty = 1;
}

static void lm_widget_image(lm_canvas* cv, lm_node* n) {
    lm_rect r = n->content;
    if (r.w <= 0.0f || r.h <= 0.0f) return;
    if (!n->img_px || n->img_w <= 0 || n->img_h <= 0) {
        lm_fill_round_rect(cv, r, BG_F4(4, 4, 4, 4), lm_rgba_make(148, 163, 184, 36));
        return;
    }
    int iw = n->img_w, ih = n->img_h;
    int px0 = (int)lm_floorf(r.x + 0.5f), py0 = (int)lm_floorf(r.y + 0.5f);
    int pw = (int)(r.w + 0.5f), ph = (int)(r.h + 0.5f);
    for (int py = 0; py < ph; py++) {
        float sy = ((float)py + 0.5f) / (float)ph * (float)ih - 0.5f;
        int y0 = (int)lm_floorf(sy); if (y0 < 0) y0 = 0;
        int y1 = y0 + 1; if (y1 >= ih) y1 = ih - 1;
        float fy = sy - (float)y0; if (fy < 0.0f) fy = 0.0f; if (fy > 1.0f) fy = 1.0f;
        for (int px = 0; px < pw; px++) {
            float sx = ((float)px + 0.5f) / (float)pw * (float)iw - 0.5f;
            int x0 = (int)lm_floorf(sx); if (x0 < 0) x0 = 0;
            int x1 = x0 + 1; if (x1 >= iw) x1 = iw - 1;
            float fx = sx - (float)x0; if (fx < 0.0f) fx = 0.0f; if (fx > 1.0f) fx = 1.0f;
            uint32_t v00 = n->img_px[(size_t)y0 * (size_t)iw + (size_t)x0];
            uint32_t v10 = n->img_px[(size_t)y0 * (size_t)iw + (size_t)x1];
            uint32_t v01 = n->img_px[(size_t)y1 * (size_t)iw + (size_t)x0];
            uint32_t v11 = n->img_px[(size_t)y1 * (size_t)iw + (size_t)x1];
            float r0 = (float)((v00 >> 24) & 0xFF) * (1.0f - fx) + (float)((v10 >> 24) & 0xFF) * fx;
            float r1 = (float)((v01 >> 24) & 0xFF) * (1.0f - fx) + (float)((v11 >> 24) & 0xFF) * fx;
            float g0 = (float)((v00 >> 16) & 0xFF) * (1.0f - fx) + (float)((v10 >> 16) & 0xFF) * fx;
            float g1 = (float)((v01 >> 16) & 0xFF) * (1.0f - fx) + (float)((v11 >> 16) & 0xFF) * fx;
            float b0 = (float)((v00 >> 8) & 0xFF) * (1.0f - fx) + (float)((v10 >> 8) & 0xFF) * fx;
            float b1 = (float)((v01 >> 8) & 0xFF) * (1.0f - fx) + (float)((v11 >> 8) & 0xFF) * fx;
            lm_rgba col;
            col.r = (uint8_t)(r0 * (1.0f - fy) + r1 * fy + 0.5f);
            col.g = (uint8_t)(g0 * (1.0f - fy) + g1 * fy + 0.5f);
            col.b = (uint8_t)(b0 * (1.0f - fy) + b1 * fy + 0.5f);
            col.a = 255;
            lm_blend_px(cv, px0 + px, py0 + py, col, 1.0f);
        }
    }
}

/* ---- QOI decoder -------------------------------------------------------- */
#ifndef LM_NO_QOI
static uint32_t lm__qoi_u32(const unsigned char* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
int lm_qoi_info(const void* data, size_t len, lm_qoi_desc* out) {
    const unsigned char* b = (const unsigned char*)data;
    if (!b || !out || len < 14) return 0;
    if (b[0] != 'q' || b[1] != 'o' || b[2] != 'i' || b[3] != 'f') return 0;
    uint32_t w = lm__qoi_u32(b + 4), h = lm__qoi_u32(b + 8);
    if (!w || !h || w > 8192u || h > 8192u) return 0;
    if ((uint64_t)w * (uint64_t)h > 0x7fffffffu) return 0;
    out->width = w;
    out->height = h;
    out->channels = b[12];
    out->colorspace = b[13];
    return 1;
}
int lm_qoi_decode(const void* data, size_t len, uint32_t* out, size_t out_cap,
                  lm_qoi_desc* info) {
    lm_qoi_desc qi;
    if (!lm_qoi_info(data, len, &qi)) return 0;
    size_t total = (size_t)qi.width * (size_t)qi.height;
    if (!out || out_cap < total) return 0;
    const unsigned char* b = (const unsigned char*)data;
    const unsigned char* p = b + 14;
    const unsigned char* end = b + len;
    uint32_t index[64];
    for (int i = 0; i < 64; i++) index[i] = 0;
    int r = 0, g = 0, bl = 0, a = 255;
    int run = 0;
    size_t i = 0;
    while (i < total) {
        if (run > 0) {
            run--;
        } else {
            if (p >= end) break;
            int op = *p++;
            if (op == 0xFE) {
                if (p + 3 > end) break;
                r = p[0]; g = p[1]; bl = p[2]; p += 3;
            } else if (op == 0xFF) {
                if (p + 4 > end) break;
                r = p[0]; g = p[1]; bl = p[2]; a = p[3]; p += 4;
            } else if ((op & 0xC0) == 0x00) {
                uint32_t v = index[op & 0x3F];
                r = (int)((v >> 24) & 255);
                g = (int)((v >> 16) & 255);
                bl = (int)((v >> 8) & 255);
                a = (int)(v & 255);
            } else if ((op & 0xC0) == 0x40) {
                r += ((op >> 4) & 3) - 2;
                g += ((op >> 2) & 3) - 2;
                bl += (op & 3) - 2;
            } else if ((op & 0xC0) == 0x80) {
                if (p >= end) break;
                int b2 = *p++;
                int dg = (op & 0x3F) - 32;
                r += dg + ((b2 >> 4) & 0x0F) - 8;
                g += dg;
                bl += dg + (b2 & 0x0F) - 8;
            } else {
                run = op & 0x3F;
            }
            r &= 255; g &= 255; bl &= 255; a &= 255;
            index[(r * 3 + g * 5 + bl * 7 + a * 11) & 63] =
                ((uint32_t)r << 24) | ((uint32_t)g << 16) |
                ((uint32_t)bl << 8) | (uint32_t)a;
        }
        out[i++] = ((uint32_t)r << 24) | ((uint32_t)g << 16) |
                   ((uint32_t)bl << 8) | (uint32_t)a;
    }
    if (i != total) return 0;
    if (info) *info = qi;
    return 1;
}
#endif /* LM_NO_QOI */

/* ---- Task tree ---------------------------------------------------------- */
static int lm_tree_has_kids(lm_node* n) {
    for (lm_node* ch = n->first; ch; ch = ch->next)
        if (ch->type == BG_NODE_ELEMENT && ch->tag == BG_TAG_TREENODE) return 1;
    return 0;
}
/* Collect only the direct text children of a treenode as its label. */
static int lm_tree_label(lm_node* n, char* out, int cap) {
    int k = 0;
    for (lm_node* ch = n->first; ch; ch = ch->next) {
        if (ch->type == BG_NODE_TEXT && ch->text) {
            for (const char* p = ch->text; *p && k < cap - 1; p++) {
                char c = *p;
                if (c == '\n' || c == '\r' || c == '\t') c = ' ';
                out[k++] = c;
            }
        }
    }
    while (k > 0 && out[k - 1] == ' ') k--;
    out[k] = 0;
    return k;
}
static void lm_tree_rows(lm_ctx* c, lm_node* parent, float x, float* y,
                         float row_h, int depth, float fs) {
    lm_canvas* cv = &c->canvas;
    for (lm_node* ch = parent->first; ch; ch = ch->next) {
        if (ch->type != BG_NODE_ELEMENT || ch->tag != BG_TAG_TREENODE) continue;
        if (ch->st.display == BG_DISPLAY_NONE) continue;
        float cy = *y + row_h * 0.5f;
        float ind = x + (float)depth * 18.0f;
        int collapsed = lm_has_class(ch, "collapsed");
        int kids = lm_tree_has_kids(ch);
        if (kids) {
            lm_rgba cc = lm_rgba_make(100, 116, 139, 255);
            if (collapsed) lm_fill_triangle(cv, ind + 2.0f, cy - 3.5f, ind + 2.0f, cy + 3.5f, ind + 7.0f, cy, cc);
            else lm_fill_triangle(cv, ind + 1.5f, cy - 2.0f, ind + 7.5f, cy - 2.0f, ind + 4.5f, cy + 3.0f, cc);
        }
        float dx = ind + 14.0f;
        const char* state = lm_attr_get(ch, "state");
        if (state && lm_streq_(state, "done")) {
            lm_fill_circle(cv, dx + 5.0f, cy, 5.2f, lm_rgba_make(52, 211, 153, 255));
            lm_draw_icon(cv, (lm_rect){dx, cy - 5.0f, 10.0f, 10.0f}, BG_ICON_CHECK, lm_rgba_white(), 2.2f);
        } else if (state && lm_streq_(state, "active")) {
            lm_draw_ring(cv, dx + 5.0f, cy, 4.8f, 2.0f, lm_rgba_make(110, 168, 254, 255));
            lm_fill_circle(cv, dx + 5.0f, cy, 2.0f, lm_rgba_make(110, 168, 254, 255));
        } else {
            lm_draw_ring(cv, dx + 5.0f, cy, 4.8f, 2.0f, lm_rgba_make(148, 163, 184, 200));
        }
        float tx = dx + 16.0f;
        const char* icon = lm_attr_get(ch, "icon");
        if (icon) {
            int id = lm_icon_by_name(icon);
            if (id > 0) {
                lm_draw_icon(cv, (lm_rect){tx, cy - 8.0f, 16.0f, 16.0f}, id,
                             lm_rgba_make(110, 168, 254, 255), 2.0f);
                tx += 22.0f;
            }
        }
        char buf[192];
        int used = lm_tree_label(ch, buf, sizeof(buf));
        if (used > 0) {
            lm_rgba tc = ch->st.color;
            if (lm_has_class(ch, "muted")) tc = lm_rgba_make(148, 163, 184, 255);
            lm_draw_text(cv, tx, cy + fs * 0.36f, buf, used, fs, tc,
                         lm_has_class(ch, "strong") ? 1 : 0, 0, 0);
        }
        *y += row_h;
        if (!collapsed) lm_tree_rows(c, ch, x, y, row_h, depth + 1, fs);
    }
}
static void lm_widget_tree(lm_ctx* c, lm_node* root) {
    lm_rect r = root->content;
    if (r.w <= 0.0f || r.h <= 0.0f) return;
    float row_h = lm_attr_float(root, "row", 28.0f);
    float fs = lm_attr_float(root, "fs", 12.0f);
    float y = r.y;
    lm_tree_rows(c, root, r.x + 2.0f, &y, row_h, 0, fs);
}

static void lm_widget_ttf(lm_ctx* c, lm_node* n) {
    lm_rect r = n->content;
    if (r.w <= 0.0f || r.h <= 0.0f) return;
    const char* font = lm_attr_get(n, "font");
    float px = lm_attr_float(n, "size", 28.0f);
    char buf[256];
    int used = 0;
    for (lm_node* ch = n->first; ch && used < (int)sizeof(buf) - 1; ch = ch->next)
        if (ch->type == BG_NODE_TEXT && ch->text)
            for (const char* p = ch->text; *p && used < (int)sizeof(buf) - 1; p++)
                buf[used++] = *p;
    buf[used] = 0;
    if (used <= 0) return;
    /* no font attribute -> first global font (see lm_load_ttf_global) */
    lm_draw_ttf_rgba(c, font, r.x, r.y + px * 0.82f, buf, used, px, n->st.color);
}

static void lm_widget_checkbox(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    lm_rgba accent = lm_accent_color(n);
    if (n->flags & BG_NF_CHECKED) {
        lm_rect r = n->box;
        float rad = lm_clampf(n->st.radius[0], 0.0f, LM_MIN(r.w, r.h) * 0.5f);
        if (n->tag == BG_TAG_INPUT && n->input_type == 5) {
            lm_fill_circle(cv, r.x + r.w * 0.5f, r.y + r.h * 0.5f,
                           LM_MIN(r.w, r.h) * 0.5f, accent);
            lm_fill_circle(cv, r.x + r.w * 0.5f, r.y + r.h * 0.5f,
                           LM_MIN(r.w, r.h) * 0.24f, lm_rgba_white());
        } else {
            lm_fill_round_rect(cv, r, BG_F4(rad, rad, rad, rad), accent);
            float pad = r.w * 0.22f;
            lm_draw_icon(cv, (lm_rect){r.x + pad, r.y + pad, r.w - pad * 2, r.h - pad * 2},
                         BG_ICON_CHECK, lm_rgba_white(), 3.2f);
        }
    } else {
        if (n->tag == BG_TAG_INPUT && n->input_type == 5) {
            lm_fill_circle(cv, n->box.x + n->box.w * 0.5f, n->box.y + n->box.h * 0.5f,
                           LM_MIN(n->box.w, n->box.h) * 0.5f, lm_rgba_white());
        }
    }
}

static void lm_widget_range(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    lm_rgba accent = lm_accent_color(n);
    float track_h = 6.0f;
    float y = n->box.y + n->box.h * 0.5f - track_h * 0.5f;
    lm_rect track;
    track.x = n->box.x + 8;
    track.y = y;
    track.w = n->box.w - 16;
    track.h = track_h;
    lm_fill_round_rect(cv, track, BG_F4(3, 3, 3, 3), lm_rgba_make(226, 232, 240, 255));
    float span = n->vmax - n->vmin;
    float t = span > 0.0f ? (n->vvalue - n->vmin) / span : 0.0f;
    t = lm_clampf(t, 0.0f, 1.0f);
    lm_rect fill = track;
    fill.w = track.w * t;
    if (fill.w > 0.0f) {
        lm_fill_round_rect(cv, fill, BG_F4(3, 3, 3, 3), accent);
    }
    float thumb_x = track.x + track.w * t;
    float thumb_y = n->box.y + n->box.h * 0.5f;
    lm_fill_circle(cv, thumb_x, thumb_y + 2.0f, 10.0f, lm_rgba_make(15, 23, 42, 40));
    lm_fill_circle(cv, thumb_x, thumb_y, 9.0f, lm_rgba_white());
    lm_draw_ring(cv, thumb_x, thumb_y, 9.0f, 2.0f, accent);
}

static void lm_widget_switch(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    lm_rgba accent = lm_accent_color(n);
    int on = (n->flags & BG_NF_CHECKED) != 0;
    lm_rect r = n->box;
    float rad = r.h * 0.5f;
    lm_rgba track = on ? accent : lm_rgba_make(203, 213, 225, 255);
    lm_fill_round_rect(cv, r, BG_F4(rad, rad, rad, rad), track);
    float knob = r.h - 6.0f;
    float kx = on ? (r.x + r.w - knob - 3.0f) : (r.x + 3.0f);
    lm_fill_circle(cv, kx + knob * 0.5f, r.y + r.h * 0.5f + 1.0f, knob * 0.5f,
                   lm_rgba_make(15, 23, 42, 35));
    lm_fill_circle(cv, kx + knob * 0.5f, r.y + r.h * 0.5f, knob * 0.5f, lm_rgba_white());
}

static void lm_widget_input_text(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    if (n->input_type == 8) return;
    lm_canvas saved;
    lm_canvas_save(cv, &saved);
    lm_canvas_set_clip_rect(cv, n->content);
    float fs = n->st.font_size;
    float lh = lm_style_line_height(&n->st);
    const char* text = n->value ? n->value : "";
    int len = (int)lm_strlen_(text);
    int focused = (c->focus == n);
    lm_rgba col = n->st.color;
    float x = n->content.x;
    float y = n->box.y + (n->box.h - lh) * 0.5f;
    float baseline = y + (lh - fs) * 0.5f + lm_text_ascent(fs);
    if (len == 0) {
        const char* ph = lm_attr_get(n, "placeholder");
        if (ph && *ph) {
            lm_draw_text(cv, x, baseline, ph, (int)lm_strlen_(ph), fs,
                         lm_rgba_make(148, 163, 184, 255), 0, 0, 0);
        }
    } else if (n->input_type == 1) {
        char stars[128];
        int count = lm_utf8_count(text, len);
        if (count > 127) count = 127;
        for (int i = 0; i < count; i++) stars[i] = '*';
        stars[count] = 0;
        lm_draw_text(cv, x, baseline, stars, count, fs, col, n->st.bold, 0, 0);
    } else {
        lm_draw_text(cv, x, baseline, text, len, fs, col, n->st.bold, 0, 0);
    }
    if (focused) {
        int caret = n->caret;
        if (caret < 0) caret = 0;
        if (caret > len) caret = len;
        float prefix_h = lm_text_advance(text, caret, fs, 0.0f, 1);
        float caret_x = x + prefix_h;
        if (((int)(c->time * 2.0f)) % 2 == 0) {
            lm_fill_rect(cv, (lm_rect){caret_x, y + 6.0f, 1.5f, lh - 12.0f}, col);
        }
    }
    lm_canvas_restore(cv, &saved);
}

static void lm_widget_textarea(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    if (!n->value) return;
    lm_canvas saved;
    lm_canvas_save(cv, &saved);
    lm_canvas_set_clip_rect(cv, n->content);
    float fs = n->st.font_size;
    float lh = lm_style_line_height(&n->st);
    const char* text = n->value;
    int len = (int)lm_strlen_(text);
    float x = n->content.x;
    float y = n->content.y + 2.0f;
    int line_start = 0;
    int line_no = 0;
    for (int i = 0; i <= len; i++) {
        if (i == len || text[i] == '\n') {
            int seg_len = i - line_start;
            if (seg_len > 0) {
                lm_draw_text(cv, x, y + lm_text_ascent(fs), text + line_start, seg_len,
                             fs, n->st.color, n->st.bold, 0, 0);
            }
            if (c->focus == n && n->caret >= line_start && n->caret <= i) {
                float prefix_h = lm_text_advance(text + line_start, n->caret - line_start,
                                                 fs, 0, 1);
                if (((int)(c->time * 2.0f)) % 2 == 0) {
                    lm_fill_rect(cv, (lm_rect){x + prefix_h, y + 2.0f, 1.5f, lh - 4.0f},
                                 n->st.color);
                }
            }
            y += lh;
            line_no++;
            line_start = i + 1;
        }
    }
    (void)line_no;
    lm_canvas_restore(cv, &saved);
}

static void lm_widget_select(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    char text[256];
    lm_selected_option(n, text, sizeof(text));
    float fs = n->st.font_size;
    float lh = lm_style_line_height(&n->st);
    float baseline = n->box.y + (n->box.h - lh) * 0.5f + (lh - fs) * 0.5f + lm_text_ascent(fs);
    lm_canvas saved;
    lm_canvas_save(cv, &saved);
    lm_canvas_set_clip_rect(cv, n->content);
    lm_draw_text(cv, n->content.x, baseline, text, (int)lm_strlen_(text), fs,
                 n->st.color, 0, 0, 0);
    lm_canvas_restore(cv, &saved);
    lm_draw_icon(cv, (lm_rect){n->box.x + n->box.w - 28.0f,
                               n->box.y + n->box.h * 0.5f - 9.0f, 18, 18},
                 BG_ICON_CHEVRON_DOWN, lm_rgba_make(100, 116, 139, 255), 2.0f);
}

static void lm_widget_progress(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    lm_rgba accent = lm_accent_color(n);
    float span = n->vmax - n->vmin;
    float t = span > 0.0f ? (n->vvalue - n->vmin) / span : 0.0f;
    t = lm_clampf(t, 0.0f, 1.0f);
    lm_rect r = n->box;
    float rad = lm_clampf(r.h * 0.5f, 0.0f, 999.0f);
    lm_fill_round_rect(cv, r, BG_F4(rad, rad, rad, rad),
                       lm_rgba_make(226, 232, 240, 255));
    if (t > 0.0f) {
        lm_rect fill = r;
        fill.w = r.w * t;
        if (fill.w < r.h) fill.w = r.h;
        lm_fill_round_rect(cv, fill, BG_F4(rad, rad, rad, rad), accent);
    }
}

static int lm_chart_values(lm_node* n, float* vals, int cap) {
    const char* data = lm_attr_get(n, "data");
    char buf[512];
    if (!data || !*data) {
        int used = 0;
        buf[0] = 0;
        lm_node_collect_text(n, buf, sizeof(buf), &used);
        data = buf;
    }
    int count = 0;
    const char* p = data;
    while (*p && count < cap) {
        while (*p && !lm_is_digit((unsigned char)*p) && *p != '-' && *p != '.') p++;
        if (!*p) break;
        const char* end = NULL;
        float v = lm_atof_(p, &end);
        vals[count++] = v;
        p = end ? end : p + 1;
    }
    return count;
}

/* Pie / donut chart. Values come from the `data` attribute; segment colors come
 * from an optional comma-separated `colors` attribute, otherwise a built-in
 * palette is used. A donut draws the total in its center. */
static void lm_draw_pie(lm_canvas* cv, lm_node* n, float* vals, int count,
                        int donut, lm_rgba accent) {
    (void)accent;
    lm_rect r = n->content;
    float cx = r.x + r.w * 0.5f;
    float cy = r.y + r.h * 0.5f;
    float r_out = LM_MIN(r.w, r.h) * 0.42f;
    if (r_out < 6.0f) r_out = 6.0f;

    /* optional custom palette from `colors="#a,#b,#c"` */
    lm_rgba cols[16];
    int ncol = 0;
    const char* cs = lm_attr_get(n, "colors");
    if (cs) {
        const char* p = cs;
        while (*p && ncol < 16) {
            while (*p == ' ' || *p == ',') p++;
            if (!*p) break;
            const char* q = p;
            while (*q && *q != ',' && *q != ' ') q++;
            char tok[32];
            int k = 0;
            while (p < q && k < 31) tok[k++] = *p++;
            tok[k] = 0;
            lm_rgba cc;
            if (lm_parse_color(tok, &cc)) cols[ncol++] = cc;
            p = q;
        }
    }
    static const lm_rgba pal[] = {
        {0x6e, 0xa8, 0xfe, 255}, {0x8b, 0x5c, 0xf6, 255}, {0x34, 0xd3, 0x99, 255},
        {0xfb, 0xbf, 0x24, 255}, {0xf8, 0x71, 0x71, 255}, {0x22, 0xd3, 0xee, 255},
        {0xf4, 0x72, 0xb6, 255}, {0xa3, 0xe6, 0x35, 255}
    };
    int npal = (int)(sizeof(pal) / sizeof(pal[0]));

    float total = 0.0f;
    for (int i = 0; i < count; i++) if (vals[i] > 0.0f) total += vals[i];
    if (total <= 0.0f) total = 1.0f;

    float r_in = donut ? r_out * 0.60f : 0.0f;
    float a0 = -BG_PI * 0.5f; /* start at 12 o'clock */
    for (int i = 0; i < count; i++) {
        if (vals[i] <= 0.0f) continue;
        float frac = vals[i] / total;
        float span = frac * BG_TAU;
        if (span > BG_TAU) span = BG_TAU;
        lm_rgba col = (ncol > 0) ? cols[i % ncol] : pal[i % npal];
        lm_fill_sector_ring(cv, cx, cy, r_in, r_out, a0, a0 + span, col);
        a0 += span;
    }
    if (donut) {
        char buf[16];
        int k = 0;
        int v = (int)(total + 0.5f);
        if (v <= 0) buf[k++] = '0';
        else {
            char rev[12];
            int rr = 0;
            while (v > 0 && rr < 11) { rev[rr++] = (char)('0' + v % 10); v /= 10; }
            while (rr > 0) buf[k++] = rev[--rr];
        }
        buf[k] = 0;
        float fs = r_out * 0.32f;
        if (fs < 8.0f) fs = 8.0f;
        float tw = lm_text_advance(buf, k, fs, 0, 0);
        lm_draw_text(cv, cx - tw * 0.5f, cy + fs * 0.35f, buf, k, fs,
                     n->st.color, 1, 0, 0);
    }
}

/* ---- Extra chart renderers: sparkline / heatmap / radar / hbar ----------
 * All read from the shared `data` attribute (numeric, comma separated) and
 * an optional `labels` / `cols` attribute, so they reuse the chart values.
 * -----------------------------------------------------------------------*/

/* Copy the idx-th comma-separated token of an attribute; surrounding spaces
 * are trimmed. Returns 1 when the token exists. */
static int lm_chart_token(lm_node* n, const char* attr, int idx,
                          const char** out, int* outlen) {
    const char* s = lm_attr_get(n, attr);
    if (!s) return 0;
    int cur = 0;
    const char* p = s;
    for (;;) {
        while (*p == ' ') p++;
        const char* start = p;
        while (*p && *p != ',') p++;
        const char* end = p;
        while (end > start && end[-1] == ' ') end--;
        if (cur == idx) { *out = start; *outlen = (int)(end - start); return 1; }
        if (!*p) break;
        p++; cur++;
    }
    return 0;
}

static void lm_draw_sparkline(lm_canvas* cv, lm_node* n, float* vals, int count,
                              lm_rgba accent) {
    lm_rect r = n->content;
    r.x += 2.0f; r.y += 6.0f; r.w -= 4.0f; r.h -= 12.0f;
    if (r.w < 6.0f || r.h < 6.0f || count < 2) return;
    float mn = vals[0], mx = vals[0];
    for (int i = 1; i < count; i++) {
        if (vals[i] < mn) mn = vals[i];
        if (vals[i] > mx) mx = vals[i];
    }
    if (mx - mn < 1e-6f) mx = mn + 1.0f;
    float span = mx - mn;
    float step = r.w / (float)(count - 1);
    for (int i = 0; i < count - 1; i++) {
        float x0 = r.x + step * (float)i;
        float x1 = r.x + step * (float)(i + 1);
        float y0 = r.y + r.h - r.h * ((vals[i] - mn) / span);
        float y1 = r.y + r.h - r.h * ((vals[i + 1] - mn) / span);
        lm_fill_triangle(cv, x0, y0, x1, y1, x0, r.y + r.h,
                         lm_rgba_alpha(accent, 0.16f));
        lm_fill_triangle(cv, x1, y1, x1, r.y + r.h, x0, r.y + r.h,
                         lm_rgba_alpha(accent, 0.16f));
    }
    for (int i = 0; i < count - 1; i++) {
        float x0 = r.x + step * (float)i;
        float x1 = r.x + step * (float)(i + 1);
        float y0 = r.y + r.h - r.h * ((vals[i] - mn) / span);
        float y1 = r.y + r.h - r.h * ((vals[i + 1] - mn) / span);
        lm_draw_line(cv, x0, y0, x1, y1, 2.0f, accent);
    }
    float lx = r.x + step * (float)(count - 1);
    float ly = r.y + r.h - r.h * ((vals[count - 1] - mn) / span);
    lm_fill_circle(cv, lx, ly, 2.6f, lm_rgba_white());
    lm_draw_ring(cv, lx, ly, 2.6f, 1.6f, accent);
}

static void lm_draw_heatmap(lm_canvas* cv, lm_node* n, float* vals, int count,
                            lm_rgba accent) {
    lm_rect r = n->content;
    r.x += 2.0f; r.y += 6.0f; r.w -= 4.0f; r.h -= 12.0f;
    if (r.w < 8.0f || r.h < 8.0f || count < 1) return;
    int cols = lm_attr_int(n, "cols", 7);
    if (cols < 1) cols = 1;
    if (cols > 64) cols = 64;
    int rows = (count + cols - 1) / cols;
    if (rows < 1) rows = 1;
    float cell = LM_MIN(r.w / (float)cols, r.h / (float)rows);
    if (cell < 2.0f) cell = 2.0f;
    float gx = r.x + (r.w - cell * (float)cols) * 0.5f;
    float gy = r.y + (r.h - cell * (float)rows) * 0.5f;
    float mn = vals[0], mx = vals[0];
    for (int i = 1; i < count; i++) {
        if (vals[i] < mn) mn = vals[i];
        if (vals[i] > mx) mx = vals[i];
    }
    if (mx - mn < 1e-6f) mx = mn + 1.0f;
    float gap = 2.0f;
    float rad = cell * 0.22f;
    if (rad > 4.0f) rad = 4.0f;
    for (int i = 0; i < count; i++) {
        int cxi = i % cols, cyi = i / cols;
        float t = lm_clampf((vals[i] - mn) / (mx - mn), 0.0f, 1.0f);
        lm_rect cr;
        cr.x = gx + (float)cxi * cell + gap * 0.5f;
        cr.y = gy + (float)cyi * cell + gap * 0.5f;
        cr.w = cell - gap; if (cr.w < 1.0f) cr.w = 1.0f;
        cr.h = cell - gap; if (cr.h < 1.0f) cr.h = 1.0f;
        lm_fill_round_rect(cv, cr, BG_F4(rad, rad, rad, rad),
                           lm_rgba_alpha(accent, 0.12f + 0.88f * t));
    }
}

static void lm_draw_radar(lm_canvas* cv, lm_node* n, float* vals, int count,
                          lm_rgba accent) {
    lm_rect r = n->content;
    float cx = r.x + r.w * 0.5f;
    float cy = r.y + r.h * 0.5f + 2.0f;
    float rad = LM_MIN(r.w, r.h) * 0.40f;
    if (rad < 10.0f || count < 3) return;
    float mx = vals[0];
    for (int i = 1; i < count; i++) if (vals[i] > mx) mx = vals[i];
    if (mx <= 0.0f) mx = 1.0f;
    /* concentric rings */
    for (int g = 1; g <= 4; g++) {
        float rr = rad * (float)g / 4.0f;
        for (int i = 0; i < count; i++) {
            float a0 = -BG_PI * 0.5f + BG_TAU * (float)i / (float)count;
            float a1 = -BG_PI * 0.5f + BG_TAU * (float)(i + 1) / (float)count;
            lm_draw_line(cv, cx + lm_cosf(a0) * rr, cy + lm_sinf(a0) * rr,
                         cx + lm_cosf(a1) * rr, cy + lm_sinf(a1) * rr,
                         1.0f, lm_rgba_make(148, 163, 184, 60));
        }
    }
    /* spokes and axis labels */
    const char* lp = NULL;
    int ll = 0;
    for (int i = 0; i < count; i++) {
        float a = -BG_PI * 0.5f + BG_TAU * (float)i / (float)count;
        lm_draw_line(cv, cx, cy, cx + lm_cosf(a) * rad, cy + lm_sinf(a) * rad,
                     1.0f, lm_rgba_make(148, 163, 184, 70));
        if (lm_chart_token(n, "labels", i, &lp, &ll) && ll > 0) {
            float fs = 9.0f;
            float tw = lm_text_advance(lp, ll, fs, 0, 0);
            float lx = cx + lm_cosf(a) * (rad + 11.0f) - tw * 0.5f;
            float ly = cy + lm_sinf(a) * (rad + 11.0f) + fs * 0.35f;
            lm_draw_text(cv, lx, ly, lp, ll, fs,
                         lm_rgba_make(148, 163, 184, 235), 0, 0, 0);
        }
    }
    /* filled polygon */
    for (int i = 0; i < count; i++) {
        float a0 = -BG_PI * 0.5f + BG_TAU * (float)i / (float)count;
        float a1 = -BG_PI * 0.5f + BG_TAU * (float)(i + 1) / (float)count;
        float r0 = rad * lm_clampf(vals[i] / mx, 0.0f, 1.0f);
        float r1 = rad * lm_clampf(vals[(i + 1) % count] / mx, 0.0f, 1.0f);
        lm_fill_triangle(cv, cx, cy,
                         cx + lm_cosf(a0) * r0, cy + lm_sinf(a0) * r0,
                         cx + lm_cosf(a1) * r1, cy + lm_sinf(a1) * r1,
                         lm_rgba_alpha(accent, 0.22f));
    }
    for (int i = 0; i < count; i++) {
        float a0 = -BG_PI * 0.5f + BG_TAU * (float)i / (float)count;
        float a1 = -BG_PI * 0.5f + BG_TAU * (float)(i + 1) / (float)count;
        float r0 = rad * lm_clampf(vals[i] / mx, 0.0f, 1.0f);
        float r1 = rad * lm_clampf(vals[(i + 1) % count] / mx, 0.0f, 1.0f);
        lm_draw_line(cv, cx + lm_cosf(a0) * r0, cy + lm_sinf(a0) * r0,
                     cx + lm_cosf(a1) * r1, cy + lm_sinf(a1) * r1, 2.0f, accent);
    }
    for (int i = 0; i < count; i++) {
        float a = -BG_PI * 0.5f + BG_TAU * (float)i / (float)count;
        float rr = rad * lm_clampf(vals[i] / mx, 0.0f, 1.0f);
        lm_fill_circle(cv, cx + lm_cosf(a) * rr, cy + lm_sinf(a) * rr, 2.4f, accent);
    }
}

static void lm_draw_hbar(lm_canvas* cv, lm_node* n, float* vals, int count,
                         lm_rgba accent) {
    lm_rect r = n->content;
    r.x += 2.0f; r.y += 6.0f; r.w -= 4.0f; r.h -= 8.0f;
    if (r.w < 20.0f || r.h < 8.0f || count < 1) return;
    float mx = vals[0];
    for (int i = 1; i < count; i++) if (vals[i] > mx) mx = vals[i];
    if (mx <= 0.0f) mx = 1.0f;
    float rowh = r.h / (float)count;
    float barh = rowh * 0.58f;
    if (barh > 22.0f) barh = 22.0f;
    if (barh < 3.0f) barh = 3.0f;
    float fs = rowh > 22.0f ? 11.0f : 9.0f;
    float rr4 = barh * 0.5f;
    const char* lp = NULL;
    int ll = 0;
    float labw = 0.0f;
    for (int i = 0; i < count; i++) {
        if (lm_chart_token(n, "labels", i, &lp, &ll) && ll > 0) {
            float w = lm_text_advance(lp, ll, fs, 0, 0);
            if (w > labw) labw = w;
        }
    }
    float lab_gap = labw > 0.0f ? labw + 8.0f : 0.0f;
    float track_w = r.w - lab_gap;
    if (track_w < 10.0f) track_w = r.w;
    for (int i = 0; i < count; i++) {
        float cy = r.y + rowh * (float)i + rowh * 0.5f;
        if (lm_chart_token(n, "labels", i, &lp, &ll) && ll > 0) {
            lm_draw_text(cv, r.x, cy + fs * 0.35f, lp, ll, fs,
                         lm_rgba_make(148, 163, 184, 245), 0, 0, 0);
        }
        float bx = r.x + lab_gap;
        lm_rect track;
        track.x = bx; track.y = cy - barh * 0.5f; track.w = track_w; track.h = barh;
        lm_fill_round_rect(cv, track, BG_F4(rr4, rr4, rr4, rr4),
                           lm_rgba_make(148, 163, 184, 28));
        lm_rect fill;
        fill.x = bx; fill.y = cy - barh * 0.5f;
        fill.w = track_w * lm_clampf(vals[i] / mx, 0.0f, 1.0f); fill.h = barh;
        lm_fill_round_rect(cv, fill, BG_F4(rr4, rr4, rr4, rr4),
                           lm_rgba_alpha(accent, 0.9f));
    }
}

static void lm_widget_chart(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    float vals[128];
    int count = lm_chart_values(n, vals, 128);
    if (count <= 0) return;
    const char* type = lm_attr_get(n, "type");
    int bar = type && lm_streq_(type, "bar");
    int area = type && lm_streq_(type, "area");
    int pie = type && lm_streq_(type, "pie");
    int donut = type && lm_streq_(type, "donut");
    lm_rgba accent = lm_accent_color(n);
    const char* accent_attr = lm_attr_get(n, "color");
    if (accent_attr) {
        lm_rgba col;
        if (lm_parse_color(accent_attr, &col)) accent = col;
    }
    if (pie || donut) {
        lm_draw_pie(cv, n, vals, count, donut, accent);
        return;
    }
    if (type && lm_streq_(type, "sparkline")) {
        lm_draw_sparkline(cv, n, vals, count, accent); return;
    }
    if (type && lm_streq_(type, "heatmap")) {
        lm_draw_heatmap(cv, n, vals, count, accent); return;
    }
    if (type && lm_streq_(type, "radar")) {
        lm_draw_radar(cv, n, vals, count, accent); return;
    }
    if (type && lm_streq_(type, "hbar")) {
        lm_draw_hbar(cv, n, vals, count, accent); return;
    }
    lm_rect r = n->content;
    r.y = n->content.y + 6.0f;
    r.h = n->content.h - 24.0f;
    if (r.h < 10.0f) r.h = 10.0f;
    float maxv = 0.0f;
    for (int i = 0; i < count; i++) if (vals[i] > maxv) maxv = vals[i];
    if (maxv <= 0.0f) maxv = 1.0f;
    {
        const char* maxa = lm_attr_get(n, "max");
        int mv = maxa ? lm_atoi_(maxa) : 0;
        if (mv > 0) {
            maxv = (float)mv;
            for (int i = 0; i < count; i++) if (vals[i] > maxv) vals[i] = maxv;
        }
    }
    /* grid */
    for (int g = 0; g < 4; g++) {
        float gy = r.y + r.h * (float)g / 4.0f;
        lm_fill_rect(cv, (lm_rect){r.x, gy, r.w, 1}, lm_rgba_make(15, 23, 42, 14));
    }
    if (bar) {
        float slot = r.w / (float)count;
        for (int i = 0; i < count; i++) {
            float bh = r.h * (vals[i] / maxv);
            float bw = slot * 0.62f;
            if (bw < 2.0f) bw = 2.0f;
            lm_rect br;
            br.x = r.x + slot * (float)i + (slot - bw) * 0.5f;
            br.y = r.y + r.h - bh;
            br.w = bw;
            br.h = bh;
            lm_fill_round_rect(cv, br, BG_F4(3, 3, 3, 0), lm_rgba_alpha(accent, 0.9f));
        }
    } else {
        float step = count > 1 ? r.w / (float)(count - 1) : r.w;
        if (area) {
            for (int i = 0; i < count - 1; i++) {
                float x0 = r.x + step * (float)i;
                float x1 = r.x + step * (float)(i + 1);
                float y0 = r.y + r.h - r.h * (vals[i] / maxv);
                float y1 = r.y + r.h - r.h * (vals[i + 1] / maxv);
                lm_fill_triangle(cv, x0, y0, x1, y1, x0, r.y + r.h,
                                 lm_rgba_alpha(accent, 0.18f));
                lm_fill_triangle(cv, x1, y1, x1, r.y + r.h, x0, r.y + r.h,
                                 lm_rgba_alpha(accent, 0.18f));
            }
        }
        for (int i = 0; i < count - 1; i++) {
            float x0 = r.x + step * (float)i;
            float x1 = r.x + step * (float)(i + 1);
            float y0 = r.y + r.h - r.h * (vals[i] / maxv);
            float y1 = r.y + r.h - r.h * (vals[i + 1] / maxv);
            lm_draw_line(cv, x0, y0, x1, y1, 2.4f, accent);
        }
        for (int i = 0; i < count; i++) {
            float x0 = r.x + step * (float)i;
            float y0 = r.y + r.h - r.h * (vals[i] / maxv);
            lm_fill_circle(cv, x0, y0, 3.2f, lm_rgba_white());
            lm_draw_ring(cv, x0, y0, 3.2f, 2.0f, accent);
        }
    }
}

static void lm_widget_gauge(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    lm_rgba accent = lm_accent_color(n);
    float span = n->vmax - n->vmin;
    float t = span > 0.0f ? (n->vvalue - n->vmin) / span : 0.0f;
    t = lm_clampf(t, 0.0f, 1.0f);
    float r = LM_MIN(n->box.w, n->box.h * 1.9f) * 0.38f;
    float cx = n->box.x + n->box.w * 0.5f;
    float cy = n->box.y + n->box.h * 0.68f;
    lm_draw_arc(cv, cx, cy, r, BG_PI * 0.75f, BG_PI * 2.25f, 10.0f,
                lm_rgba_make(226, 232, 240, 255));
    if (t > 0.001f) {
        lm_draw_arc(cv, cx, cy, r, BG_PI * 0.75f,
                    BG_PI * 0.75f + BG_PI * 1.5f * t, 10.0f, accent);
    }
    char buf[32];
    int val = (int)(t * 100.0f + 0.5f);
    int p = 0;
    if (val >= 100) { buf[p++] = '1'; buf[p++] = '0'; buf[p++] = '0'; }
    else {
        if (val >= 10) buf[p++] = (char)('0' + val / 10);
        buf[p++] = (char)('0' + val % 10);
    }
    buf[p++] = '%';
    buf[p] = 0;
    float fs = 18.0f;
    float tw = lm_text_advance(buf, p, fs, 0, 0);
    lm_draw_text(cv, cx - tw * 0.5f, cy + 6.0f, buf, p, fs, n->st.color, 1, 0, 0);
}

static void lm_widget_rating(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    int maxv = (int)(n->vmax > 0 ? n->vmax : 5);
    int filled = (int)(n->vvalue + 0.0001f);
    if (maxv > 20) maxv = 20;
    float size = n->box.h > 0 ? n->box.h : 20.0f;
    for (int i = 0; i < maxv; i++) {
        lm_rect r;
        r.x = n->box.x + (float)i * (size + 2.0f);
        r.y = n->box.y;
        r.w = size;
        r.h = size;
        lm_draw_icon(cv, r, BG_ICON_STAR,
                     i < filled ? lm_rgba_make(245, 158, 11, 255)
                                : lm_rgba_make(203, 213, 225, 255),
                     i < filled ? 2.8f : 1.6f);
    }
}

static void lm_widget_spinner(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    lm_rgba accent = lm_accent_color(n);
    float r = LM_MIN(n->box.w, n->box.h) * 0.5f - 2.0f;
    float cx = n->box.x + n->box.w * 0.5f;
    float cy = n->box.y + n->box.h * 0.5f;
    lm_draw_ring(cv, cx, cy, r, 2.5f, lm_rgba_make(226, 232, 240, 255));
    float a0 = lm_fmodf(c->time * 4.0f, BG_TAU);
    lm_draw_arc(cv, cx, cy, r, a0, a0 + BG_PI * 0.55f, 2.5f, accent);
}

static void lm_widget_avatar(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    char text[8];
    int used = 0;
    text[0] = 0;
    lm_node_collect_text(n, text, sizeof(text), &used);
    if (!text[0]) {
        lm_draw_icon(cv, (lm_rect){n->box.x + n->box.w * 0.22f,
                                   n->box.y + n->box.h * 0.22f,
                                   n->box.w * 0.56f, n->box.h * 0.56f},
                     BG_ICON_USER, lm_rgba_make(100, 116, 139, 255), 2.0f);
    } else {
        char ch = text[0];
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 32);
        float fs = LM_MIN(n->box.w, n->box.h) * 0.42f;
        float tw = lm_text_advance(&ch, 1, fs, 0, 0);
        lm_draw_text(cv, n->box.x + (n->box.w - tw) * 0.5f,
                     n->box.y + n->box.h * 0.5f + fs * 0.35f, &ch, 1, fs,
                     lm_rgba_make(51, 65, 85, 255), 1, 0, 0);
    }
}

static void lm_widget_scrollbar(lm_ctx* c, lm_node* n) {
    if (!(n->st.overflow == BG_OVERFLOW_AUTO || n->st.overflow == BG_OVERFLOW_SCROLL)) return;
    if (n->scroll_content_h <= n->content.h + 0.5f) return;
    lm_canvas* cv = &c->canvas;
    float track_w = 5.0f;
    float track_x = n->box.x + n->box.w - n->bw[1] - track_w - 2.0f;
    float track_y = n->box.y + n->bw[0] + 2.0f;
    float track_h = n->box.h - n->bw[0] - n->bw[2] - 4.0f;
    if (track_h <= 4.0f) return;
    lm_fill_round_rect(cv, (lm_rect){track_x, track_y, track_w, track_h},
                       BG_F4(3, 3, 3, 3), lm_rgba_make(15, 23, 42, 18));
    float ratio = n->content.h / n->scroll_content_h;
    float thumb_h = track_h * ratio;
    if (thumb_h < 18.0f) thumb_h = 18.0f;
    if (thumb_h > track_h) thumb_h = track_h;
    float max_scroll = n->scroll_content_h - n->content.h;
    float t = max_scroll > 0.0f ? n->scroll_y / max_scroll : 0.0f;
    float thumb_y = track_y + (track_h - thumb_h) * t;
    lm_fill_round_rect(cv, (lm_rect){track_x, thumb_y, track_w, thumb_h},
                       BG_F4(3, 3, 3, 3), lm_rgba_make(100, 116, 139, 120));
}

static void lm_paint_node(lm_ctx* c, lm_node* n);

static void lm_paint_children(lm_ctx* c, lm_node* n) {
    for (lm_node* ch = n->first; ch; ch = ch->next) {
        if (ch->type == BG_NODE_ELEMENT) {
            if (ch->st.display == BG_DISPLAY_NONE) continue;
            if (ch->tag == BG_TAG_OPTION) continue;
            if (ch->tag == BG_TAG_DIALOG) continue;
            if ((ch->st.position == BG_POS_ABSOLUTE || ch->st.position == BG_POS_FIXED) &&
                ch->st.z_index != 0) continue;
            if (n->tag == BG_TAG_DETAILS && !(n->flags & BG_NF_OPEN) &&
                ch->tag != BG_TAG_SUMMARY) continue;
            lm_paint_node(c, ch);
        } else if (ch->type == BG_NODE_TEXT) {
            if (!(ch->st.display == BG_DISPLAY_NONE)) lm_paint_runs(c, ch);
        }
    }
    /* positioned elements painted by z-index */
    int count = 0;
    for (lm_node* ch = n->first; ch; ch = ch->next) {
        if (ch->type != BG_NODE_ELEMENT) continue;
        if (ch->st.display == BG_DISPLAY_NONE || ch->tag == BG_TAG_OPTION) continue;
        if (ch->tag == BG_TAG_DIALOG) continue;
        if ((ch->st.position == BG_POS_ABSOLUTE || ch->st.position == BG_POS_FIXED) &&
            ch->st.z_index != 0) count++;
    }
    if (count == 0) return;
    lm_node* list[256];
    int cc = 0;
    for (lm_node* ch = n->first; ch && cc < 256; ch = ch->next) {
        if (ch->type != BG_NODE_ELEMENT) continue;
        if (ch->st.display == BG_DISPLAY_NONE || ch->tag == BG_TAG_OPTION) continue;
        if (ch->tag == BG_TAG_DIALOG) continue;
        if ((ch->st.position == BG_POS_ABSOLUTE || ch->st.position == BG_POS_FIXED) &&
            ch->st.z_index != 0) list[cc++] = ch;
    }
    for (int i = 1; i < cc; i++) {
        lm_node* key = list[i];
        int j = i - 1;
        while (j >= 0 && list[j]->st.z_index > key->st.z_index) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = key;
    }
    for (int i = 0; i < cc; i++) lm_paint_node(c, list[i]);
}

static void lm_paint_li_marker(lm_ctx* c, lm_node* n) {
    lm_canvas* cv = &c->canvas;
    lm_node* parent = n->parent;
    if (!parent || (parent->tag != BG_TAG_UL && parent->tag != BG_TAG_OL)) return;
    float fs = n->st.font_size;
    float baseline = (n->run_count > 0)
                     ? n->runs[0].y + lm_text_ascent(fs)
                     : n->box.y + lm_text_ascent(fs) + 4.0f;
    if (parent->tag == BG_TAG_UL) {
        lm_fill_circle(cv, n->content.x - 12.0f, baseline - fs * 0.28f,
                       LM_MAX(1.6f, fs * 0.11f), n->st.color);
    } else {
        int idx = 1;
        for (lm_node* p = lm_node_prev_element(n); p; p = lm_node_prev_element(p)) {
            if (p->tag == BG_TAG_LI) idx++;
        }
        char mark[16];
        int k = 0;
        char digits[8];
        int d = 0;
        int v = idx;
        while (v > 0 && d < 7) { digits[d++] = (char)('0' + v % 10); v /= 10; }
        while (d > 0) mark[k++] = digits[--d];
        mark[k++] = '.';
        mark[k] = 0;
        float tw = lm_text_advance(mark, k, fs, 0, 0);
        lm_draw_text(cv, n->content.x - 14.0f - tw, baseline, mark, k,
                     fs, n->st.color, 0, 0, 0);
    }
}

static void lm_paint_node(lm_ctx* c, lm_node* n) {
    if (!n) return;
    if (n->type == BG_NODE_TEXT) {
        lm_paint_runs(c, n);
        return;
    }
    if (n->type != BG_NODE_ELEMENT) return;
    if (n->st.display == BG_DISPLAY_NONE) return;
    if (n->st.visibility == 1) return;
    if (n->tag == BG_TAG_OPTION) return;
    lm_sync_anim(c, n);
    lm_canvas save;
    lm_canvas_save(&c->canvas, &save);
    lm_canvas* cv = &c->canvas;
    /* transform */
    if (n->av_tx != 0.0f || n->av_ty != 0.0f || n->av_scale != 1.0f ||
        n->av_rotate != 0.0f) {
        float cx = n->box.x + n->box.w * 0.5f;
        float cy = n->box.y + n->box.h * 0.5f;
        lm_affine local = lm_affine_translate(cx + n->av_tx, cy + n->av_ty);
        local = lm_affine_mul(local, lm_affine_rotate(n->av_rotate * BG_PI / 180.0f));
        local = lm_affine_mul(local, lm_affine_scale(n->av_scale, n->av_scale));
        local = lm_affine_mul(local, lm_affine_translate(-cx, -cy));
        cv->xf = lm_affine_mul(cv->xf, local);
    }
    if (n->av_opacity < 1.0f) cv->alpha *= lm_clampf(n->av_opacity, 0.0f, 1.0f);

    lm_rect box = n->box;
    if (box.w <= 0.0f || box.h <= 0.0f) {
        lm_canvas_restore(cv, &save);
        return;
    }
    float radii[4];
    for (int i = 0; i < 4; i++) radii[i] = n->av_radius[i];
    /* background shadow */
    if (n->st.shadow.on) {
        lm_draw_shadow(cv, box, radii, n->st.shadow.spread, n->st.shadow.blur,
                       n->st.shadow.x, n->st.shadow.y, n->st.shadow.color);
    }
    /* background */
    if (n->st.gradient.on) {
        lm_fill_round_rect_gradient(cv, box, radii, n->st.gradient.c0,
                                    n->st.gradient.c1, n->st.gradient.angle,
                                    n->st.gradient.radial, n->st.gradient.cx,
                                    n->st.gradient.cy);
    } else if (n->av_bg.a > 0) {
        lm_fill_round_rect(cv, box, radii, n->av_bg);
    }
    /* border */
    if ((n->bw[0] + n->bw[1] + n->bw[2] + n->bw[3]) > 0.0f) {
        lm_draw_border(cv, box, radii, n->bw, n->av_border);
    }
    /* outline */
    if (n->st.outline_w > 0.0f) {
        lm_rect ob = box;
        float ow = n->st.outline_w;
        ob.x -= ow;
        ob.y -= ow;
        ob.w += ow * 2.0f;
        ob.h += ow * 2.0f;
        lm_draw_border(cv, ob, radii, BG_F4(ow, ow, ow, ow), n->st.outline_color);
    }
    /* widget appearance */
    switch (n->tag) {
    case BG_TAG_INPUT:
        if (n->input_type == 4 || n->input_type == 5) lm_widget_checkbox(c, n);
        else if (n->input_type == 6) lm_widget_range(c, n);
        else if (n->input_type == 7) lm_widget_switch(c, n);
        break;
    case BG_TAG_SWITCH: lm_widget_switch(c, n); break;
    case BG_TAG_ICON: {
        int icon = lm_icon_by_name(lm_attr_get(n, "name"));
        if (icon <= BG_ICON_NONE) icon = BG_ICON_STAR;
        lm_rgba col = n->st.color;
        const char* colattr = lm_attr_get(n, "color");
        if (colattr) {
            lm_rgba c2;
            if (lm_parse_color(colattr, &c2)) col = c2;
        }
        float stroke = lm_attr_float(n, "stroke", 2.0f);
        /* optional size='24' overrides the box; icon stays centered */
        float isz = lm_attr_float(n, "size", 0.0f);
        lm_rect ib = n->content;
        if (isz > 0.0f) {
            if (isz > ib.w) isz = ib.w;
            if (isz > ib.h) isz = ib.h;
            ib.x = n->content.x + (n->content.w - isz) * 0.5f;
            ib.y = n->content.y + (n->content.h - isz) * 0.5f;
            ib.w = isz;
            ib.h = isz;
        }
        lm_draw_icon(cv, ib, icon, col, stroke);
        break;
    }
    case BG_TAG_SPINNER: lm_widget_spinner(c, n); break;
    case BG_TAG_SELECT: lm_widget_select(c, n); break;
    case BG_TAG_PROGRESS:
    case BG_TAG_METER: lm_widget_progress(c, n); break;
    case BG_TAG_CHART: lm_widget_chart(c, n); break;
    case BG_TAG_GAUGE: lm_widget_gauge(c, n); break;
    case BG_TAG_RATING: lm_widget_rating(c, n); break;
    case BG_TAG_AVATAR: lm_widget_avatar(c, n); break;
    case BG_TAG_TEXTAREA: lm_widget_textarea(c, n); break;
    case BG_TAG_IMG: lm_widget_image(cv, n); break;
    case BG_TAG_TREE: lm_widget_tree(c, n); break;
    case BG_TAG_TTF: lm_widget_ttf(c, n); break;
    case BG_TAG_GLASS:
        lm_fill_glass(c, n->box, n->st.radius[0],
                      lm_attr_float(n, "tint", 0.10f),
                      lm_attr_int(n, "blur", 12));
        break;
    default: break;
    }
    if (n->tag == BG_TAG_INPUT &&
        !(n->input_type == 4 || n->input_type == 5 || n->input_type == 6 ||
          n->input_type == 7 || n->input_type == 8)) {
        lm_widget_input_text(c, n);
    }
    if (n->tag == BG_TAG_LI) lm_paint_li_marker(c, n);
    /* clip and paint children */
    if (n->st.overflow != BG_OVERFLOW_VISIBLE) {
        lm_rect clip;
        clip.x = box.x + n->bw[3];
        clip.y = box.y + n->bw[0];
        clip.w = box.w - n->bw[1] - n->bw[3];
        clip.h = box.h - n->bw[0] - n->bw[2];
        lm_canvas_set_clip_rect(cv, clip);
    }
    int skip_children = (n->tag == BG_TAG_INPUT || n->tag == BG_TAG_TEXTAREA ||
                         n->tag == BG_TAG_SELECT || n->tag == BG_TAG_PROGRESS ||
                         n->tag == BG_TAG_METER || n->tag == BG_TAG_SWITCH ||
                         n->tag == BG_TAG_ICON || n->tag == BG_TAG_SPINNER ||
                         n->tag == BG_TAG_CHART || n->tag == BG_TAG_GAUGE ||
                         n->tag == BG_TAG_RATING || n->tag == BG_TAG_AVATAR ||
                         n->tag == BG_TAG_SKELETON || n->tag == BG_TAG_BR ||
                         n->tag == BG_TAG_HR || n->tag == BG_TAG_IMG ||
                         n->tag == BG_TAG_TREE || n->tag == BG_TAG_GLASS ||
                         n->tag == BG_TAG_TTF);
    if (!skip_children) {
        lm_paint_children(c, n);
    }
    lm_widget_scrollbar(c, n);
    /* keyboard focus ring */
    if (c->focus == n && c->tab_focus_active) {
        lm_rect fr = box;
        fr.x -= 3;
        fr.y -= 3;
        fr.w += 6;
        fr.h += 6;
        float fr_r[4];
        for (int i = 0; i < 4; i++) fr_r[i] = radii[i] + 3;
        lm_draw_border(cv, fr, fr_r, BG_F4(2, 2, 2, 2),
                       lm_rgba_make(99, 102, 241, 255));
    }
    lm_canvas_restore(cv, &save);
}

static void lm_paint_modals(lm_ctx* c) {
    for (int i = 0; i < c->modal_count; i++) {
        lm_node* d = c->modal_stack[i];
        if (!d) continue;
        lm_canvas* cv = &c->canvas;
        lm_affine save_xf = cv->xf;
        int sx0 = cv->clip_x0, sy0 = cv->clip_y0, sx1 = cv->clip_x1, sy1 = cv->clip_y1;
        float sa = cv->alpha;
        cv->xf = lm_affine_identity();
        cv->clip_x0 = 0; cv->clip_y0 = 0;
        cv->clip_x1 = cv->w; cv->clip_y1 = cv->h;
        cv->alpha = 1.0f;
        lm_fill_rect(cv, (lm_rect){0, 0, (float)c->viewport_w, (float)c->viewport_h},
                     lm_rgba_make(15, 23, 42, 140));
        cv->xf = save_xf;
        cv->clip_x0 = sx0; cv->clip_y0 = sy0;
        cv->clip_x1 = sx1; cv->clip_y1 = sy1;
        cv->alpha = sa;
        lm_paint_node(c, d);
    }
}

static void lm_paint_select_popup(lm_ctx* c) {
    lm_node* sel = c->open_select;
    if (!sel) return;
    lm_canvas* cv = &c->canvas;
    lm_canvas saved;
    lm_canvas_save(cv, &saved);
    int count = lm_option_count(sel);
    if (count <= 0) return;
    int max_show = count > 8 ? 8 : count;
    float item_h = 34.0f;
    lm_rect box;
    box.x = sel->box.x;
    box.y = sel->box.y + sel->box.h + 4.0f;
    box.w = sel->box.w;
    box.h = item_h * (float)max_show + 8.0f;
    if (box.y + box.h > c->viewport_h) {
        box.y = sel->box.y - box.h - 4.0f;
    }
    lm_draw_shadow(cv, box, BG_F4(12, 12, 12, 12), 0, 18, 0, 8,
                   lm_rgba_make(15, 23, 42, 70));
    lm_fill_round_rect(cv, box, BG_F4(12, 12, 12, 12), lm_rgba_white());
    lm_rect clip = box;
    clip.y += 4;
    clip.h -= 8;
    lm_canvas_set_clip_rect(cv, clip);
    float fs = sel->st.font_size;
    for (int i = 0; i < max_show; i++) {
        lm_node* opt = lm_option_at(sel, i);
        if (!opt) break;
        float iy = box.y + 4.0f + item_h * (float)i;
        int hovered = (c->select_hover == i);
        int selected = (opt->flags & BG_NF_CHECKED) != 0;
        if (hovered) {
            lm_fill_round_rect(cv, (lm_rect){box.x + 4, iy + 2, box.w - 8, item_h - 4},
                               BG_F4(8, 8, 8, 8), lm_rgba_make(238, 242, 255, 255));
        }
        char text[256];
        lm_option_text(opt, text, sizeof(text));
        lm_draw_text(cv, box.x + 14.0f, iy + item_h * 0.5f + fs * 0.35f,
                     text, (int)lm_strlen_(text), fs,
                     selected ? lm_rgba_make(79, 70, 229, 255)
                              : lm_rgba_make(30, 41, 59, 255), 0, 0, 0);
        if (selected) {
            lm_draw_icon(cv, (lm_rect){box.x + box.w - 30, iy + item_h * 0.5f - 8, 16, 16},
                         BG_ICON_CHECK, lm_rgba_make(79, 70, 229, 255), 2.4f);
        }
    }
    lm_canvas_restore(cv, &saved);
}

static void lm_paint_toasts(lm_ctx* c) {
    lm_canvas* cv = &c->canvas;
    float fs = 13.0f;
    float y = (float)c->viewport_h - 28.0f;
    for (int i = 0; i < LM_MAX_TOASTS; i++) {
        lm_toast_msg* t = &c->toasts[i];
        if (!t->text || t->life <= 0.0f) continue;
        float alpha = t->life < 0.4f ? t->life / 0.4f : 1.0f;
        float w = lm_text_advance(t->text, (int)lm_strlen_(t->text), fs, 0, 1) + 58.0f;
        lm_rect box;
        box.w = w;
        box.h = 44.0f;
        box.x = (float)c->viewport_w - w - 24.0f;
        box.y = y - box.h;
        lm_draw_shadow(cv, box, BG_F4(12, 12, 12, 12), 0, 16, 0, 8,
                       lm_rgba_make(2, 6, 23, 90));
        lm_fill_round_rect(cv, box, BG_F4(12, 12, 12, 12),
                           lm_rgba_make(15, 23, 42, (int)(235.0f * alpha)));
        lm_draw_icon(cv, (lm_rect){box.x + 12, box.y + 13, 18, 18},
                     BG_ICON_SUCCESS, lm_rgba_make(74, 222, 128, (int)(255 * alpha)), 2.2f);
        lm_draw_text(cv, box.x + 38.0f, box.y + 27.0f, t->text,
                     (int)lm_strlen_(t->text), fs,
                     lm_rgba_make(241, 245, 249, (int)(255 * alpha)), 0, 0, 0);
        y -= box.h + 10.0f;
    }
}

static void lm_paint_tooltip(lm_ctx* c) {
    if (!c->tooltip_node || c->hover_time < 0.5f) return;
    const char* title = lm_attr_get(c->tooltip_node, "title");
    if (!title || !*title) return;
    lm_canvas* cv = &c->canvas;
    float fs = 12.0f;
    float tw = lm_text_advance(title, (int)lm_strlen_(title), fs, 0, 1);
    lm_rect box;
    box.w = tw + 20.0f;
    box.h = 28.0f;
    box.x = c->input.mouse_x + 14.0f;
    box.y = c->input.mouse_y + 18.0f;
    if (box.x + box.w > c->viewport_w - 8) box.x = (float)c->viewport_w - box.w - 8;
    if (box.y + box.h > c->viewport_h - 8) box.y = c->input.mouse_y - box.h - 10;
    lm_fill_round_rect(cv, box, BG_F4(6, 6, 6, 6), lm_rgba_make(15, 23, 42, 240));
    lm_draw_text(cv, box.x + 10.0f, box.y + 19.0f, title,
                 (int)lm_strlen_(title), fs, lm_rgba_white(), 0, 0, 0);
}

static void lm_paint(lm_ctx* c) {
    lm_canvas* cv = &c->canvas;
    lm_rgba clear = lm_rgba_make(255, 255, 255, 255);
    if (c->body && c->body->st.lm_color.a > 0 &&
        c->body->st.gradient.on == 0) {
        clear = c->body->st.lm_color;
        clear.a = 255;
    }
    lm_fill_rect(cv, (lm_rect){0, 0, (float)cv->w, (float)cv->h}, clear);
    if (c->html) lm_paint_node(c, c->html);
    lm_paint_modals(c);
    lm_paint_select_popup(c);
    lm_paint_tooltip(c);
    lm_paint_toasts(c);
}

