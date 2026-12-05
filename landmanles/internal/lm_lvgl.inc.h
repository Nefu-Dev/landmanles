/* Internal implementation fragment. Include only through landmanles.h. */
#if LM_LVGL_COMPAT
/* ======================= LVGL compatibility layer ======================= */
enum {
    LV__KIND_OBJ = 0, LV__KIND_LABEL, LV__KIND_BTN, LV__KIND_BAR,
    LV__KIND_SLIDER, LV__KIND_SWITCH, LV__KIND_CHART,
    LV__KIND_CHECKBOX, LV__KIND_TEXTAREA, LV__KIND_DROPDOWN, LV__KIND_ROLLER,
    LV__KIND_ARC, LV__KIND_SPINNER, LV__KIND_METER, LV__KIND_LED,
    LV__KIND_LINE, LV__KIND_LIST, LV__KIND_IMAGE, LV__KIND_KEYBOARD,
    LV__KIND_TABLE, LV__KIND_BTNMATRIX
};
struct lv_event_t {
    lm_ctx*    ctx;
    lv_obj_t*  target;
    void*      user;
    uint32_t   code;
};
struct lv_obj_t {
    lm_ctx*   ctx;
    lm_node*  node;
    lv_obj_t* parent;
    lv_obj_t* first_child;
    lv_obj_t* next;
    void*     user_data;
    uint32_t  flags;
    uint32_t  states;
    int16_t   x, y, w, h;
    int16_t   minv, maxv;
    int16_t   align, align_dx, align_dy;
    int16_t   radius, pad, border_w, text_px;
    int16_t   pad_t, pad_r, pad_b, pad_l;
    int16_t   shadow_w, letter_space, angle, zoom, tx, ty;
    uint32_t  bg_rgb, txt_rgb, border_rgb, shadow_rgb, grad_rgb;
    uint8_t   used, kind;
    uint8_t   has_x, has_y, has_w, has_h, has_bg, has_txt, has_border;
    uint8_t   has_shadow, has_grad, grad_dir, opa, text_align;
    uint8_t   bg_opa, chart_type, chart_n;
    int16_t   sel;                 /* btnmatrix selection, -1 = none        */
    uint16_t  trows, tcols;        /* table dimensions                      */
    uint16_t  chart_cap;           /* chart point capacity (<= array size)   */
    uint8_t   kb_mode;             /* keyboard layout                        */
    int32_t   chart[LM_LVGL_CHART_POINTS];
    lm_node*  ta_node;
    const void* src;
    struct { uint8_t code; lv_event_cb_t cb; void* user; } ev[LM_LVGL_EVENTS];
    int ev_count;
};

static lv_obj_t lv__objs[LM_LVGL_OBJ_POOL];

static lm_ctx* lv__ctx(void) { return lm_lvgl_target_ctx(); }

static lv_obj_t* lv__find(lm_node* n) {
    if (!n) return NULL;
    for (int i = 0; i < LM_LVGL_OBJ_POOL; i++)
        if (lv__objs[i].used && lv__objs[i].node == n) return &lv__objs[i];
    return NULL;
}

static void lv__put(char** q, const char* s) { while (*s) *(*q)++ = *s++; }
static void lv__num(char** q, int v) { *q = lm__cmd_itoa(*q, v); }
static void lv__color(char** q, uint32_t rgb) {
    static const char hx[] = "0123456789abcdef";
    *(*q)++ = '#';
    for (int sh = 20; sh >= 0; sh -= 4) *(*q)++ = hx[(rgb >> sh) & 15];
}
static void lv__frac(char** q, int hundred) {
    int a = hundred < 0 ? 0 : hundred;
    *(*q)++ = (char)('0' + (a / 10) % 10);
    *(*q)++ = (char)('0' + a % 10);
}
static void lv__rgba(char** q, uint32_t rgb, int a256) {
    int pct = (a256 * 100 + 127) / 255;
    lv__put(q, "rgba(");
    lv__num(q, (int)((rgb >> 16) & 255)); *(*q)++ = ',';
    lv__num(q, (int)((rgb >> 8) & 255)); *(*q)++ = ',';
    lv__num(q, (int)(rgb & 255)); *(*q)++ = ',';
    if (pct >= 100) *(*q)++ = '1';
    else { *(*q)++ = '0'; *(*q)++ = '.'; lv__frac(q, pct); }
    *(*q)++ = ')';
}

static void lv__style(lv_obj_t* o) {
    if (!o || !o->used || !o->ctx || !o->node) return;
    char css[360];
    char* q = css;
    lv__put(&q, "position:absolute;box-sizing:border-box;");
    if (!o->parent) lv__put(&q, "left:0;top:0;width:100%;height:100%;");
    if (o->kind == LV__KIND_LABEL) lv__put(&q, "display:inline-block;white-space:pre;");
    else if (o->kind == LV__KIND_BTN)
        lv__put(&q, "display:inline-block;padding:7px 14px;border-radius:7px;"
                    "background:#2563eb;color:#ffffff;border:0;");
    if (o->kind == LV__KIND_BAR) lv__put(&q, "height:12px;");
    if (o->kind == LV__KIND_CHECKBOX) lv__put(&q, "display:inline-flex;align-items:center;gap:8px;");
    if (o->kind == LV__KIND_TEXTAREA) lv__put(&q, "width:220px;height:80px;");
    if (o->kind == LV__KIND_DROPDOWN || o->kind == LV__KIND_ROLLER) lv__put(&q, "width:160px;");
    if (o->kind == LV__KIND_ARC) lv__put(&q, "width:110px;height:110px;");
    if (o->kind == LV__KIND_SPINNER) lv__put(&q, "width:48px;height:48px;");
    if (o->kind == LV__KIND_METER) lv__put(&q, "width:150px;height:150px;");
    if (o->kind == LV__KIND_LED) lv__put(&q, "width:16px;height:16px;border-radius:50%;background:#22c55e;");
    if (o->kind == LV__KIND_LIST) lv__put(&q, "width:200px;background:#111c30;border-radius:10px;padding:8px;");
    if (o->kind == LV__KIND_IMAGE) lv__put(&q, "width:64px;height:64px;");
    if (o->kind == LV__KIND_KEYBOARD) lv__put(&q, "background:#111c30;border-radius:10px;padding:6px;");
    if (o->kind == LV__KIND_TABLE) lv__put(&q, "width:240px;display:flex;flex-direction:column;gap:2px;");
    if (o->kind == LV__KIND_BTNMATRIX) lv__put(&q, "display:flex;flex-direction:column;gap:3px;");
    /* alignment */
    if (o->align) {
        int hc = 0, vc = 0, hr = 0, vb = 0;
        switch (o->align) {
        case LV_ALIGN_TOP_LEFT:    break;
        case LV_ALIGN_TOP_MID:     hc = 1; break;
        case LV_ALIGN_TOP_RIGHT:   hr = 1; break;
        case LV_ALIGN_LEFT_MID:    vc = 1; break;
        case LV_ALIGN_CENTER:      hc = 1; vc = 1; break;
        case LV_ALIGN_RIGHT_MID:   hr = 1; vc = 1; break;
        case LV_ALIGN_BOTTOM_LEFT: vb = 1; break;
        case LV_ALIGN_BOTTOM_MID:  hc = 1; vb = 1; break;
        case LV_ALIGN_BOTTOM_RIGHT:hr = 1; vb = 1; break;
        default: break;
        }
        if (hc) lv__put(&q, "left:50%;");
        else if (hr) lv__put(&q, "right:0;");
        else lv__put(&q, "left:0;");
        if (vc) lv__put(&q, "top:50%;");
        else if (vb) lv__put(&q, "bottom:0;");
        else lv__put(&q, "top:0;");
        int mx = o->align_dx, my = o->align_dy;
        if (hc && o->has_w) mx -= o->w / 2;
        if (vc && o->has_h) my -= o->h / 2;
        if (mx) { lv__put(&q, "margin-left:"); lv__num(&q, mx); lv__put(&q, "px;"); }
        if (my) { lv__put(&q, "margin-top:"); lv__num(&q, my); lv__put(&q, "px;"); }
    } else {
        if (o->has_x) { lv__put(&q, "left:"); lv__num(&q, o->x); lv__put(&q, "px;"); }
        else lv__put(&q, "left:0;");
        if (o->has_y) { lv__put(&q, "top:"); lv__num(&q, o->y); lv__put(&q, "px;"); }
        else lv__put(&q, "top:0;");
    }
    if (o->has_w) { lv__put(&q, "width:"); lv__num(&q, o->w); lv__put(&q, "px;"); }
    if (o->has_h) { lv__put(&q, "height:"); lv__num(&q, o->h); lv__put(&q, "px;"); }
    if (o->kind == LV__KIND_BAR && !o->has_w) lv__put(&q, "width:120px;");
    if (o->kind == LV__KIND_BAR && !o->has_h) lv__put(&q, "height:12px;");
    if (o->kind == LV__KIND_SLIDER && !o->has_w) lv__put(&q, "width:140px;");
    if (o->kind == LV__KIND_CHART && !o->has_w) lv__put(&q, "width:200px;");
    if (o->kind == LV__KIND_CHART && !o->has_h) lv__put(&q, "height:90px;");
    if (o->kind != LV__KIND_BTN && o->has_bg) {
        if (o->bg_opa == 0) lv__put(&q, "background:transparent;");
        else {
            int a = ((int)o->bg_opa * 100 + 127) / 255;
            lv__put(&q, "background:rgba(");
            lv__num(&q, (int)((o->bg_rgb >> 16) & 255)); *q++ = ',';
            lv__num(&q, (int)((o->bg_rgb >> 8) & 255)); *q++ = ',';
            lv__num(&q, (int)(o->bg_rgb & 255)); *q++ = ',';
            if (a >= 100) *q++ = '1';
            else {
                *q++ = '0'; *q++ = '.';
                *q++ = (char)('0' + (a / 10) % 10);
                *q++ = (char)('0' + a % 10);
            }
            *q++ = ')'; *q++ = ';';
        }
    }
    if (o->has_txt) { lv__put(&q, "color:"); lv__color(&q, o->txt_rgb); *q++ = ';'; }
    if (o->text_px > 0) { lv__put(&q, "font-size:"); lv__num(&q, o->text_px); lv__put(&q, "px;"); }
    if (o->radius >= 0) { lv__put(&q, "border-radius:"); lv__num(&q, o->radius); lv__put(&q, "px;"); }
    if (o->pad >= 0) { lv__put(&q, "padding:"); lv__num(&q, o->pad); lv__put(&q, "px;"); }
    if (o->has_border) {
        lv__put(&q, "border:");
        lv__num(&q, o->border_w > 0 ? o->border_w : 1);
        lv__put(&q, "px solid ");
        lv__color(&q, o->border_rgb);
        *q++ = ';';
    }
    if (o->has_grad) {
        lv__put(&q, "background:linear-gradient(");
        lv__num(&q, o->grad_dir == LV_GRAD_DIR_HOR ? 90 : 180);
        lv__put(&q, "deg,");
        lv__color(&q, o->bg_rgb); lv__put(&q, " 0%,");
        lv__color(&q, o->grad_rgb); lv__put(&q, " 100%);");
    }
    if (o->has_shadow) {
        lv__put(&q, "box-shadow:0 6px ");
        lv__num(&q, o->shadow_w > 0 ? o->shadow_w : 12);
        lv__put(&q, "px "); lv__rgba(&q, o->shadow_rgb, 120); *q++ = ';';
    }
    if (o->opa < 255) {
        int pct = ((int)o->opa * 100 + 127) / 255;
        if (pct > 99) pct = 99;
        lv__put(&q, "opacity:0."); lv__frac(&q, pct); *q++ = ';';
    }
    if (o->pad_t >= 0) { lv__put(&q, "padding-top:"); lv__num(&q, o->pad_t); lv__put(&q, "px;"); }
    if (o->pad_r >= 0) { lv__put(&q, "padding-right:"); lv__num(&q, o->pad_r); lv__put(&q, "px;"); }
    if (o->pad_b >= 0) { lv__put(&q, "padding-bottom:"); lv__num(&q, o->pad_b); lv__put(&q, "px;"); }
    if (o->pad_l >= 0) { lv__put(&q, "padding-left:"); lv__num(&q, o->pad_l); lv__put(&q, "px;"); }
    if (o->letter_space) { lv__put(&q, "letter-spacing:"); lv__num(&q, o->letter_space); lv__put(&q, "px;"); }
    if (o->text_align == LV_TEXT_ALIGN_CENTER) lv__put(&q, "text-align:center;");
    else if (o->text_align == LV_TEXT_ALIGN_RIGHT) lv__put(&q, "text-align:right;");
    if (o->angle || o->zoom != 256 || o->tx || o->ty) {
        lv__put(&q, "transform:");
        if (o->tx || o->ty) {
            lv__put(&q, "translate("); lv__num(&q, o->tx); lv__put(&q, "px,");
            lv__num(&q, o->ty); lv__put(&q, "px)");
        }
        if (o->angle) {
            lv__put(&q, "rotate("); lv__num(&q, o->angle / 10); lv__put(&q, "deg)");
        }
        if (o->zoom != 256 && o->zoom > 0) {
            int ip = o->zoom / 256, fp = ((o->zoom % 256) * 100) / 256;
            lv__put(&q, "scale("); lv__num(&q, ip); *q++ = '.'; lv__frac(&q, fp); *q++ = ')';
        }
        *q++ = ';';
    }
    if (o->flags & LV_OBJ_FLAG_HIDDEN) lv__put(&q, "display:none;");
    *q = 0;
    lm_set_inline_style(o->ctx, o->node, css);
    lm_mark_dirty(o->ctx);
}

static lv_obj_t* lv__alloc(lm_ctx* ctx, lm_node* node, int kind, lv_obj_t* parent) {
    for (int i = 0; i < LM_LVGL_OBJ_POOL; i++) {
        lv_obj_t* o = &lv__objs[i];
        if (o->used) continue;
        lm_memset_(o, 0, sizeof(*o));
        o->used = 1;
        o->ctx = ctx;
        o->node = node;
        o->kind = (uint8_t)kind;
        o->parent = parent;
        o->radius = -1;
        o->pad = -1;
        o->pad_t = o->pad_r = o->pad_b = o->pad_l = -1;
        o->opa = 255;
        o->zoom = 256;
        o->minv = 0;
        o->maxv = 100;
        o->sel = -1;
        o->chart_cap = LM_LVGL_CHART_POINTS;
        if (parent) { o->next = parent->first_child; parent->first_child = o; }
        return o;
    }
    return NULL;
}

static void lv__unlink(lv_obj_t* o) {
    if (!o || !o->parent) return;
    lv_obj_t** pp = &o->parent->first_child;
    while (*pp && *pp != o) pp = &(*pp)->next;
    if (*pp) *pp = o->next;
}

static lv_obj_t* lv__make(lm_ctx* ctx, lv_obj_t* parent, const char* tag, int kind) {
    if (!ctx) return NULL;
    lm_node* pn = parent ? parent->node : ctx->body;
    lm_node* n = lm_create_node(ctx, pn, tag);
    if (!n) return NULL;
    lv_obj_t* o = lv__alloc(ctx, n, kind, parent);
    if (!o) { lm_remove_node(ctx, n); return NULL; }
    lv__style(o);
    return o;
}

static lv_obj_t* lv__screen_for(lm_ctx* ctx) {
    for (int i = 0; i < LM_LVGL_OBJ_POOL; i++)
        if (lv__objs[i].used && !lv__objs[i].parent && lv__objs[i].ctx == ctx)
            return &lv__objs[i];
    return lv__make(ctx, NULL, "div", LV__KIND_OBJ);
}

void lv_init(void) { (void)0; }
void lv_deinit(void) {
    for (int i = 0; i < LM_LVGL_OBJ_POOL; i++) lm_memset_(&lv__objs[i], 0, sizeof(lv__objs[i]));
}
lm_ctx* lm_lvgl_ctx(void) { return lv__ctx(); }

lv_obj_t* lv_scr_act(void) {
    lm_ctx* ctx = lv__ctx();
    return ctx ? lv__screen_for(ctx) : NULL;
}

lv_obj_t* lm_lvgl_obj(lm_ctx* ctx, const char* id) {
    if (!ctx || !id) return NULL;
    lm_node* n = lm_by_id(ctx, id);
    return lv__find(n);
}
lm_node* lv_obj_node(lv_obj_t* obj) { return obj ? obj->node : NULL; }

lv_color_t lv_color_hex(uint32_t hex) {
    lv_color_t c;
    c.r = (uint8_t)((hex >> 16) & 255);
    c.g = (uint8_t)((hex >> 8) & 255);
    c.b = (uint8_t)(hex & 255);
    return c;
}
lv_color_t lv_color_make(uint8_t r, uint8_t g, uint8_t b) {
    lv_color_t c; c.r = r; c.g = g; c.b = b; return c;
}
static uint32_t lv__rgb(lv_color_t c) {
    return ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b;
}

lv_obj_t* lv_obj_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "div", LV__KIND_OBJ);
}
void lv_obj_clean(lv_obj_t* obj) {
    if (!obj) return;
    while (obj->first_child) lv_obj_del(obj->first_child);
}
void lv_obj_del(lv_obj_t* obj) {
    if (!obj || !obj->used) return;
    while (obj->first_child) lv_obj_del(obj->first_child);
    lm_ctx* c = obj->ctx;
    lm_node* n = obj->node;
    if (c && n) lm_remove_node(c, n);
    lv__unlink(obj);
    obj->used = 0;
    obj->node = NULL;
    obj->ctx = NULL;
    obj->parent = NULL;
    obj->first_child = NULL;
    obj->next = NULL;
}

void lv_obj_set_pos(lv_obj_t* o, lv_coord_t x, lv_coord_t y) {
    if (!o) return;
    o->x = x; o->y = y; o->has_x = o->has_y = 1; o->align = 0;
    lv__style(o);
}
void lv_obj_set_x(lv_obj_t* o, lv_coord_t x) {
    if (!o) return;
    o->x = x; o->has_x = 1; o->align = 0; lv__style(o);
}
void lv_obj_set_y(lv_obj_t* o, lv_coord_t y) {
    if (!o) return;
    o->y = y; o->has_y = 1; o->align = 0; lv__style(o);
}
void lv_obj_set_size(lv_obj_t* o, lv_coord_t w, lv_coord_t h) {
    if (!o) return;
    o->w = w; o->h = h; o->has_w = o->has_h = 1; lv__style(o);
}
void lv_obj_set_width(lv_obj_t* o, lv_coord_t w) {
    if (!o) return; o->w = w; o->has_w = 1; lv__style(o);
}
void lv_obj_set_height(lv_obj_t* o, lv_coord_t h) {
    if (!o) return; o->h = h; o->has_h = 1; lv__style(o);
}
void lv_obj_align(lv_obj_t* o, int align, lv_coord_t x_ofs, lv_coord_t y_ofs) {
    if (!o) return;
    o->align = (int16_t)align; o->align_dx = x_ofs; o->align_dy = y_ofs;
    o->has_x = o->has_y = 0; lv__style(o);
}
void lv_obj_center(lv_obj_t* o) { lv_obj_align(o, LV_ALIGN_CENTER, 0, 0); }

void lv_obj_add_flag(lv_obj_t* o, uint32_t flag) {
    if (!o) return; o->flags |= flag; lv__style(o);
}
void lv_obj_clear_flag(lv_obj_t* o, uint32_t flag) {
    if (!o) return; o->flags &= ~flag; lv__style(o);
}
int lv_obj_has_flag(lv_obj_t* o, uint32_t flag) { return o && (o->flags & flag); }

void lv_obj_add_state(lv_obj_t* o, lv_state_t state) {
    if (!o) return;
    o->states |= state;
    if ((state & LV_STATE_CHECKED) && o->kind == LV__KIND_SWITCH)
        lm_set_checked(o->ctx, o->node, 1);
    lv__style(o);
}
void lv_obj_clear_state(lv_obj_t* o, lv_state_t state) {
    if (!o) return;
    o->states &= ~state;
    if ((state & LV_STATE_CHECKED) && o->kind == LV__KIND_SWITCH)
        lm_set_checked(o->ctx, o->node, 0);
    lv__style(o);
}
int lv_obj_has_state(lv_obj_t* o, lv_state_t state) {
    if (!o) return 0;
    if (o->kind == LV__KIND_SWITCH && (state & LV_STATE_CHECKED))
        return lm_is_checked(o->node);
    return (o->states & state) ? 1 : 0;
}
void lv_obj_set_user_data(lv_obj_t* o, void* d) { if (o) o->user_data = d; }
void* lv_obj_get_user_data(lv_obj_t* o) { return o ? o->user_data : NULL; }

int lv_obj_get_child_cnt(lv_obj_t* o) {
    int n = 0;
    for (lv_obj_t* c = o ? o->first_child : NULL; c; c = c->next) n++;
    return n;
}
lv_obj_t* lv_obj_get_child(lv_obj_t* o, int i) {
    lv_obj_t* c = o ? o->first_child : NULL;
    while (c && i-- > 0) c = c->next;
    return c;
}
lv_obj_t* lv_obj_get_parent(lv_obj_t* o) { return o ? o->parent : NULL; }

/* styles */
void lv_obj_set_style_bg_color(lv_obj_t* o, lv_color_t c, lv_style_selector_t s) {
    (void)s;
    if (!o) return;
    o->has_bg = 1;
    o->bg_rgb = lv__rgb(c);
    if (o->bg_opa == 0) o->bg_opa = 255;
    lv__style(o);
}
void lv_obj_set_style_bg_opa(lv_obj_t* o, uint8_t opa, lv_style_selector_t s) {
    (void)s;
    if (!o) return;
    o->has_bg = 1;
    o->bg_opa = opa;
    lv__style(o);
}
void lv_obj_set_style_text_color(lv_obj_t* o, lv_color_t c, lv_style_selector_t s) {
    (void)s;
    if (!o) return;
    o->has_txt = 1; o->txt_rgb = lv__rgb(c); lv__style(o);
}
void lv_obj_set_style_text_size(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s;
    if (!o) return;
    o->text_px = px; lv__style(o);
}
void lv_obj_set_style_radius(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s;
    if (!o) return; o->radius = px; lv__style(o);
}
void lv_obj_set_style_pad_all(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s;
    if (!o) return; o->pad = px; lv__style(o);
}
void lv_obj_set_style_border_width(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s;
    if (!o) return; o->border_w = px; o->has_border = 1; lv__style(o);
}
void lv_obj_set_style_border_color(lv_obj_t* o, lv_color_t c, lv_style_selector_t s) {
    (void)s;
    if (!o) return; o->border_rgb = lv__rgb(c); o->has_border = 1; lv__style(o);
}

/* events */
static lv_obj_t* lv__node_obj(lm_node* n) { return lv__find(n); }

static void lv__fire(lm_node* n, uint32_t code) {
    lv_obj_t* o = lv__node_obj(n);
    if (!o) return;
    lv_event_t e;
    e.ctx = o->ctx;
    e.target = o;
    e.code = code;
    e.user = NULL;
    for (int i = 0; i < o->ev_count; i++) {
        if (o->ev[i].code == LV_EVENT_ALL || o->ev[i].code == code) {
            e.user = o->ev[i].user;
            o->ev[i].cb(&e);
        }
    }
}
static void lv__bridge_click(lm_ctx* c, lm_node* n, void* u) {
    (void)c; (void)u; lv__fire(n, LV_EVENT_CLICKED);
}
static void lv__bridge_change(lm_ctx* c, lm_node* n, void* u) {
    (void)c; (void)u; lv__fire(n, LV_EVENT_VALUE_CHANGED);
}
static void lv__bridge_key(lm_ctx* c, lm_node* n, void* u);
static int lv__has_action(lm_ctx* c, const char* name) {
    for (int i = 0; i < c->action_count; i++)
        if (lm_streq_(c->actions[i].name, name)) return 1;
    return 0;
}
void lv_obj_add_event_cb(lv_obj_t* o, lv_event_cb_t cb,
                         lv_event_code_t code, void* user) {
    if (!o || !cb || !o->ctx || !o->node) return;
    if (o->ev_count < LM_LVGL_EVENTS) {
        o->ev[o->ev_count].code = (uint8_t)code;
        o->ev[o->ev_count].cb = cb;
        o->ev[o->ev_count].user = user;
        o->ev_count++;
    }
    if (!lv__has_action(o->ctx, "__lvgl_click"))
        lm_on(o->ctx, "__lvgl_click", lv__bridge_click, NULL);
    if (!lv__has_action(o->ctx, "__lvgl_change"))
        lm_on(o->ctx, "__lvgl_change", lv__bridge_change, NULL);
    if (code == LV_EVENT_CLICKED || code == LV_EVENT_ALL)
        lm_set_attr(o->ctx, o->node, "onclick", "__lvgl_click");
    if (code == LV_EVENT_VALUE_CHANGED || code == LV_EVENT_ALL)
        lm_set_attr(o->ctx, o->node, "onchange", "__lvgl_change");
}

lv_obj_t* lv_event_get_target(lv_event_t* e) { return e ? e->target : NULL; }
lv_event_code_t lv_event_get_code(lv_event_t* e) { return e ? e->code : 0; }
void* lv_event_get_user_data(lv_event_t* e) { return e ? e->user : NULL; }

/* widgets */
lv_obj_t* lv_label_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "span", LV__KIND_LABEL);
}
void lv_label_set_text(lv_obj_t* o, const char* text) {
    if (!o) return;
    lm_set_text(o->ctx, o->node, text ? text : "");
}
lv_obj_t* lv_btn_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "button", LV__KIND_BTN);
}
lv_obj_t* lv_bar_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    lv_obj_t* o = lv__make(ctx, parent, "progress", LV__KIND_BAR);
    if (o) {
        lm_set_attr(ctx, o->node, "max", "100");
        lm_set_attr(ctx, o->node, "value", "0");
    }
    return o;
}
void lv_bar_set_value(lv_obj_t* o, int32_t value, int anim) {
    (void)anim;
    if (!o) return;
    lm_set_node_value(o->ctx, o->node, (float)value);
}
void lv_bar_set_range(lv_obj_t* o, int32_t min, int32_t max) {
    if (!o) return;
    char b[16];
    o->minv = (int16_t)min; o->maxv = (int16_t)max;
    lm__cmd_itoa(b, (int)max);
    lm_set_attr(o->ctx, o->node, "max", b);
    lm_set_node_value(o->ctx, o->node, lm_node_value(o->node));
}
lv_obj_t* lv_slider_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    lv_obj_t* o = lv__make(ctx, parent, "input", LV__KIND_SLIDER);
    if (o) {
        lm_set_attr(ctx, o->node, "type", "range");
        lm_set_attr(ctx, o->node, "min", "0");
        lm_set_attr(ctx, o->node, "max", "100");
        lm_set_attr(ctx, o->node, "value", "0");
    }
    return o;
}
void lv_slider_set_value(lv_obj_t* o, int32_t value, int anim) {
    (void)anim;
    if (!o) return;
    lm_set_node_value(o->ctx, o->node, (float)value);
}
void lv_slider_set_range(lv_obj_t* o, int32_t min, int32_t max) {
    if (!o) return;
    char b[16];
    o->minv = (int16_t)min; o->maxv = (int16_t)max;
    lm__cmd_itoa(b, (int)min);
    lm_set_attr(o->ctx, o->node, "min", b);
    lm__cmd_itoa(b, (int)max);
    lm_set_attr(o->ctx, o->node, "max", b);
    lm_set_node_value(o->ctx, o->node, lm_node_value(o->node));
}
int32_t lv_slider_get_value(lv_obj_t* o) {
    return o ? (int32_t)lm_node_value(o->node) : 0;
}
lv_obj_t* lv_switch_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "switch", LV__KIND_SWITCH);
}
lv_obj_t* lv_chart_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    lv_obj_t* o = lv__make(ctx, parent, "chart", LV__KIND_CHART);
    if (o) {
        o->chart_type = LV_CHART_TYPE_LINE;
        lm_set_attr(ctx, o->node, "type", "line");
    }
    return o;
}
static void lv__chart_sync(lv_obj_t* o) {
    if (!o || !o->node) return;
    char b[LM_LVGL_CHART_POINTS * 12 + 8];
    char* q = b;
    for (int i = 0; i < o->chart_n; i++) {
        if (i) *q++ = ',';
        q = lm__cmd_itoa(q, (int)o->chart[i]);
    }
    *q = 0;
    lm_set_attr(o->ctx, o->node, "data", b);
}
void lv_chart_set_type(lv_obj_t* o, int type) {
    if (!o) return;
    o->chart_type = (uint8_t)type;
    lm_set_attr(o->ctx, o->node, "type",
                type == LV_CHART_TYPE_BAR ? "bar" :
                type == LV_CHART_TYPE_AREA ? "area" : "line");
}
void lv_chart_set_range(lv_obj_t* o, int axis, int32_t min, int32_t max) {
    (void)axis;
    if (!o) return;
    o->minv = (int16_t)min; o->maxv = (int16_t)max;
    char b[16];
    lm__cmd_itoa(b, min); lm_set_attr(o->ctx, o->node, "min", b);
    lm__cmd_itoa(b, max); lm_set_attr(o->ctx, o->node, "max", b);
}
void lv_chart_set_next_value(lv_obj_t* o, int series, int32_t value) {
    (void)series;
    if (!o) return;
    int cap = o->chart_cap ? o->chart_cap : LM_LVGL_CHART_POINTS;
    if (o->chart_n >= cap) {
        for (int i = 1; i < cap; i++) o->chart[i - 1] = o->chart[i];
        o->chart[cap - 1] = value;
        o->chart_n = (uint8_t)cap;
    } else {
        o->chart[o->chart_n++] = value;
    }
    lv__chart_sync(o);
}
void lv_chart_set_all_value(lv_obj_t* o, int series, int32_t value) {
    (void)series;
    if (!o) return;
    for (int i = 0; i < LM_LVGL_CHART_POINTS; i++) o->chart[i] = value;
    o->chart_n = LM_LVGL_CHART_POINTS;
    lv__chart_sync(o);
}
void lv_chart_refresh(lv_obj_t* o) { lv__chart_sync(o); }

/* ===================== extended object / event API ===================== */
void* lv_event_get_param(lv_event_t* e) { (void)e; return NULL; }
void  lv_event_stop_bubbling(lv_event_t* e) { (void)e; }
void  lv_event_stop_processing(lv_event_t* e) { (void)e; }
lv_obj_t* lv_event_get_current_target(lv_event_t* e) { return e ? e->target : NULL; }

void lv_obj_align_to(lv_obj_t* o, lv_obj_t* base, int align,
                     lv_coord_t x_ofs, lv_coord_t y_ofs) {
    (void)base;
    lv_obj_align(o, align, x_ofs, y_ofs);
}
static void lv__relink(lv_obj_t* o, lv_obj_t* parent, int append) {
    if (!o) return;
    lv__unlink(o);
    o->parent = parent;
    if (!parent) { o->next = NULL; return; }
    if (append) {
        lv_obj_t** pp = &parent->first_child;
        while (*pp) pp = &(*pp)->next;
        *pp = o;
        o->next = NULL;
    } else {
        o->next = parent->first_child;
        parent->first_child = o;
    }
}
void lv_obj_move_foreground(lv_obj_t* o) {
    if (!o || !o->parent) return;
    lv__relink(o, o->parent, 1);
    if (o->node) { lm_node_detach(o->node); lm_node_append(o->parent->node, o->node); }
}
void lv_obj_move_background(lv_obj_t* o) {
    if (!o || !o->parent) return;
    lv__relink(o, o->parent, 0);
    if (o->node && o->parent->node && o->parent->node->first != o->node) {
        lm_node_detach(o->node);
        lm_node* first = o->parent->node->first;
        if (first) lm_node_insert_before(o->parent->node, first, o->node);
        else lm_node_append(o->parent->node, o->node);
    }
}
void lv_obj_move_to_index(lv_obj_t* o, int index) {
    if (!o || !o->parent || index < 0) return;
    lv__unlink(o);
    lv_obj_t** pp = &o->parent->first_child;
    while (*pp && index-- > 0) pp = &(*pp)->next;
    o->next = *pp;
    *pp = o;
}
int lv_obj_get_index(lv_obj_t* o) {
    if (!o || !o->parent) return 0;
    int i = 0;
    for (lv_obj_t* c = o->parent->first_child; c && c != o; c = c->next) i++;
    return i;
}
void lv_obj_set_parent(lv_obj_t* o, lv_obj_t* parent) {
    if (!o || !parent) return;
    lv__relink(o, parent, 1);
    if (o->node) { lm_node_detach(o->node); lm_node_append(parent->node, o->node); }
}
lv_obj_t* lv_obj_get_screen(lv_obj_t* o) {
    if (!o) return NULL;
    while (o->parent) o = o->parent;
    return o;
}
lv_coord_t lv_obj_get_x(lv_obj_t* o) { return o ? (lv_coord_t)o->node->box.x : 0; }
lv_coord_t lv_obj_get_y(lv_obj_t* o) { return o ? (lv_coord_t)o->node->box.y : 0; }
lv_coord_t lv_obj_get_width(lv_obj_t* o) { return o ? (lv_coord_t)o->node->box.w : 0; }
lv_coord_t lv_obj_get_height(lv_obj_t* o) { return o ? (lv_coord_t)o->node->box.h : 0; }
void lv_obj_invalidate(lv_obj_t* o) { if (o && o->ctx) lm_mark_dirty(o->ctx); }
void lv_obj_update_layout(lv_obj_t* o) { if (o && o->ctx) lm_mark_dirty(o->ctx); }
void lv_obj_send_event(lv_obj_t* o, lv_event_code_t code, void* param) {
    (void)param;
    if (o) lv__fire(o->node, code);
}
void lv_event_send(lv_obj_t* o, lv_event_code_t code, void* param) {
    lv_obj_send_event(o, code, param);
}
void lv_obj_remove_event_cb(lv_obj_t* o, lv_event_cb_t cb) {
    if (!o) return;
    for (int i = 0; i < o->ev_count; i++) {
        if (o->ev[i].cb == cb) {
            for (int k = i; k + 1 < o->ev_count; k++) o->ev[k] = o->ev[k + 1];
            o->ev_count--;
            return;
        }
    }
}
void lv_obj_remove_event_cb_with_user_data(lv_obj_t* o, lv_event_cb_t cb, void* user) {
    if (!o) return;
    for (int i = 0; i < o->ev_count; i++) {
        if (o->ev[i].cb == cb && o->ev[i].user == user) {
            for (int k = i; k + 1 < o->ev_count; k++) o->ev[k] = o->ev[k + 1];
            o->ev_count--;
            return;
        }
    }
}
void lv_obj_add_event_cb_ex(lv_obj_t* o, lv_event_cb_t cb,
                            lv_event_code_t code, void* user, void* filter) {
    (void)filter;
    lv_obj_add_event_cb(o, cb, code, user);
}

/* ===================== extended styles ================================= */
void lv_obj_set_style_shadow_width(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (!o) return; o->shadow_w = px; o->has_shadow = 1; lv__style(o);
}
void lv_obj_set_style_shadow_color(lv_obj_t* o, lv_color_t c, lv_style_selector_t s) {
    (void)s; if (!o) return; o->shadow_rgb = lv__rgb(c); o->has_shadow = 1; lv__style(o);
}
void lv_obj_set_style_shadow_opa(lv_obj_t* o, uint8_t opa, lv_style_selector_t s) {
    (void)opa; (void)s; if (o) { o->has_shadow = 1; lv__style(o); }
}
void lv_obj_set_style_opa(lv_obj_t* o, uint8_t opa, lv_style_selector_t s) {
    (void)s; if (!o) return; o->opa = opa; lv__style(o);
}
void lv_obj_set_style_pad_top(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (o) { o->pad_t = px; lv__style(o); }
}
void lv_obj_set_style_pad_right(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (o) { o->pad_r = px; lv__style(o); }
}
void lv_obj_set_style_pad_bottom(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (o) { o->pad_b = px; lv__style(o); }
}
void lv_obj_set_style_pad_left(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (o) { o->pad_l = px; lv__style(o); }
}
void lv_obj_set_style_pad_row(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (o) { o->pad_t = o->pad_b = px; lv__style(o); }
}
void lv_obj_set_style_pad_column(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (o) { o->pad_l = o->pad_r = px; lv__style(o); }
}
void lv_obj_set_style_text_align(lv_obj_t* o, int align, lv_style_selector_t s) {
    (void)s; if (!o) return; o->text_align = (uint8_t)align; lv__style(o);
}
void lv_obj_set_style_text_letter_space(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (!o) return; o->letter_space = px; lv__style(o);
}
void lv_obj_set_style_outline_width(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (!o) return; o->border_w = px; o->has_border = 1; lv__style(o);
}
void lv_obj_set_style_outline_color(lv_obj_t* o, lv_color_t c, lv_style_selector_t s) {
    (void)s; if (!o) return; o->border_rgb = lv__rgb(c); o->has_border = 1; lv__style(o);
}
void lv_obj_set_style_outline_opa(lv_obj_t* o, uint8_t opa, lv_style_selector_t s) {
    (void)opa; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_bg_grad_color(lv_obj_t* o, lv_color_t c, lv_style_selector_t s) {
    (void)s; if (!o) return; o->grad_rgb = lv__rgb(c); o->has_grad = 1; lv__style(o);
}
void lv_obj_set_style_bg_grad_dir(lv_obj_t* o, int dir, lv_style_selector_t s) {
    (void)s; if (!o) return; o->grad_dir = (uint8_t)dir; if (dir) o->has_grad = 1; lv__style(o);
}
void lv_obj_set_style_transform_angle(lv_obj_t* o, lv_coord_t angle, lv_style_selector_t s) {
    (void)s; if (!o) return; o->angle = angle; lv__style(o);
}
void lv_obj_set_style_transform_zoom(lv_obj_t* o, lv_coord_t zoom, lv_style_selector_t s) {
    (void)s; if (!o) return; o->zoom = zoom; lv__style(o);
}
void lv_obj_set_style_translate_x(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (!o) return; o->tx = px; lv__style(o);
}
void lv_obj_set_style_translate_y(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (!o) return; o->ty = px; lv__style(o);
}
void lv_obj_set_style_line_width(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)px; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_line_color(lv_obj_t* o, lv_color_t c, lv_style_selector_t s) {
    (void)c; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_arc_width(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)px; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_arc_color(lv_obj_t* o, lv_color_t c, lv_style_selector_t s) {
    (void)c; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_bg_main_stop(lv_obj_t* o, uint32_t v, lv_style_selector_t s) {
    (void)v; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_bg_grad_stop(lv_obj_t* o, uint32_t v, lv_style_selector_t s) {
    (void)v; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_border_opa(lv_obj_t* o, uint8_t opa, lv_style_selector_t s) {
    (void)opa; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_border_side(lv_obj_t* o, int side, lv_style_selector_t s) {
    (void)side; (void)s; if (o) lv__style(o);
}
void lv_obj_set_style_radius_local(lv_obj_t* o, lv_coord_t px, lv_style_selector_t s) {
    (void)s; if (o) { o->radius = px; lv__style(o); }
}
void lv_obj_add_style(lv_obj_t* o, void* style, lv_style_selector_t s) {
    (void)s;
    lv_style_t* st = (lv_style_t*)style;
    if (!o || !st) return;
    if (st->has_bg) { o->has_bg = 1; o->bg_rgb = st->bg_rgb; if (st->bg_opa) o->bg_opa = st->bg_opa; }
    if (st->has_txt) { o->has_txt = 1; o->txt_rgb = st->txt_rgb; }
    if (st->has_border) { o->has_border = 1; o->border_rgb = st->border_rgb; }
    if (st->has_radius) o->radius = st->radius;
    if (st->has_pad) o->pad = st->pad_all;
    if (st->has_bw) { o->border_w = st->border_w; o->has_border = 1; }
    lv__style(o);
}
void lv_obj_remove_style_all(lv_obj_t* o) {
    if (!o) return;
    o->has_bg = o->has_txt = o->has_border = o->has_shadow = o->has_grad = 0;
    o->radius = o->pad = -1;
    o->pad_t = o->pad_r = o->pad_b = o->pad_l = -1;
    o->opa = 255;
    lv__style(o);
}
void lv_obj_remove_style(lv_obj_t* o, void* style, lv_style_selector_t s) {
    (void)style; (void)s;
    lv_obj_remove_style_all(o);
}

/* ===================== extra widgets =================================== */
static lm_node* lv__child_tag(lm_node* p, const char* tag) {
    for (lm_node* c = p ? p->first : NULL; c; c = c->next)
        if (c->tag_name && lm_streq_(c->tag_name, tag)) return c;
    return NULL;
}

lv_obj_t* lv_checkbox_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    lv_obj_t* o = lv__make(ctx, parent, "div", LV__KIND_CHECKBOX);
    if (!o) return NULL;
    lm_node* in = lm_create_node(ctx, o->node, "input");
    if (in) lm_set_attr(ctx, in, "type", "checkbox");
    lm_node* sp = lm_create_node(ctx, o->node, "span");
    if (sp) lm_set_text(ctx, sp, "Checkbox");
    lv__style(o);
    return o;
}
void lv_checkbox_set_text(lv_obj_t* o, const char* text) {
    if (!o) return;
    lm_node* sp = lv__child_tag(o->node, "span");
    if (sp) lm_set_text(o->ctx, sp, text ? text : "");
}
void lv_checkbox_set_text_static(lv_obj_t* o, const char* text) { lv_checkbox_set_text(o, text); }
const char* lv_checkbox_get_text(lv_obj_t* o) {
    lm_node* sp = o ? lv__child_tag(o->node, "span") : NULL;
    return sp ? lm_text(sp) : "";
}

lv_obj_t* lv_textarea_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "textarea", LV__KIND_TEXTAREA);
}
void lv_textarea_set_text(lv_obj_t* o, const char* text) {
    if (o) lm_set_value(o->ctx, o->node, text ? text : "");
}
const char* lv_textarea_get_text(lv_obj_t* o) { return o ? lm_value(o->node) : ""; }
void lv_textarea_add_char(lv_obj_t* o, uint32_t c) {
    if (!o) return;
    char b[128];
    const char* cur = lm_value(o->node);
    int i = 0;
    while (cur[i] && i < 120) { b[i] = cur[i]; i++; }
    if (c < 128) b[i++] = (char)c;
    b[i] = 0;
    lm_set_value(o->ctx, o->node, b);
}
void lv_textarea_add_text(lv_obj_t* o, const char* text) {
    if (!o || !text) return;
    char b[192];
    const char* cur = lm_value(o->node);
    int i = 0;
    while (cur[i] && i < 120) { b[i] = cur[i]; i++; }
    for (int k = 0; text[k] && i < 191; k++) b[i++] = text[k];
    b[i] = 0;
    lm_set_value(o->ctx, o->node, b);
}
void lv_textarea_set_placeholder_text(lv_obj_t* o, const char* text) {
    if (o) lm_set_attr(o->ctx, o->node, "placeholder", text ? text : "");
}
void lv_textarea_set_password_mode(lv_obj_t* o, int en) {
    if (o) lm_set_attr(o->ctx, o->node, "type", en ? "password" : "text");
}
void lv_textarea_set_one_line(lv_obj_t* o, int en) {
    if (!o) return;
    o->has_h = 1;
    o->h = en ? 34 : 80;
    lm_set_attr(o->ctx, o->node, "rows", en ? "1" : "4");
    lv__style(o);
}
void lv_textarea_set_max_length(lv_obj_t* o, uint32_t len) {
    if (!o) return;
    char b[16];
    lm__cmd_itoa(b, (int)len);
    lm_set_attr(o->ctx, o->node, "maxlength", b);
}
void lv_textarea_set_cursor_pos(lv_obj_t* o, int32_t pos) { (void)o; (void)pos; }
int32_t lv_textarea_get_cursor_pos(lv_obj_t* o) { (void)o; return 0; }

static void lv__dropdown_options(lv_obj_t* o, const char* options) {
    if (!o || !o->node) return;
    lm_node* c = o->node->first;
    while (c) { lm_node* nx = c->next; lm_remove_node(o->ctx, c); c = nx; }
    const char* p = options ? options : "";
    char line[64];
    int ln = 0;
    for (;;) {
        if (*p == '\n' || *p == 0) {
            line[ln] = 0;
            if (ln) {
                lm_node* op = lm_create_node(o->ctx, o->node, "option");
                if (op) {
                    lm_set_text(o->ctx, op, line);
                    lm_set_attr(o->ctx, op, "value", line);
                }
            }
            ln = 0;
            if (!*p) break;
        } else if (ln < 63) {
            line[ln++] = *p;
        }
        p++;
    }
}
lv_obj_t* lv_dropdown_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "select", LV__KIND_DROPDOWN);
}
void lv_dropdown_set_options(lv_obj_t* o, const char* options) {
    lv__dropdown_options(o, options);
}
void lv_dropdown_clear_options(lv_obj_t* o) { lv__dropdown_options(o, ""); }
void lv_dropdown_set_selected(lv_obj_t* o, uint16_t sel) {
    if (!o) return;
    int i = 0;
    for (lm_node* c = o->node->first; c; c = c->next) {
        if (c->tag_name && lm_streq_(c->tag_name, "option")) {
            if (i == (int)sel) { lm_set_value(o->ctx, o->node, lm_text(c)); return; }
            i++;
        }
    }
}
uint16_t lv_dropdown_get_selected(lv_obj_t* o) {
    if (!o) return 0;
    const char* cur = lm_value(o->node);
    int i = 0;
    for (lm_node* c = o->node->first; c; c = c->next) {
        if (c->tag_name && lm_streq_(c->tag_name, "option")) {
            if (lm_streq_(lm_text(c), cur)) return (uint16_t)i;
            i++;
        }
    }
    return 0;
}
const char* lv_dropdown_get_options(lv_obj_t* o) { (void)o; return ""; }
void lv_dropdown_open(lv_obj_t* o) { (void)o; }
void lv_dropdown_close(lv_obj_t* o) { (void)o; }
lv_obj_t* lv_roller_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "select", LV__KIND_ROLLER);
}
void lv_roller_set_options(lv_obj_t* o, const char* options, int mode) {
    (void)mode;
    lv__dropdown_options(o, options);
}
void lv_roller_set_selected(lv_obj_t* o, uint16_t sel, int anim) {
    (void)anim;
    lv_dropdown_set_selected(o, sel);
}
uint16_t lv_roller_get_selected(lv_obj_t* o) { return lv_dropdown_get_selected(o); }

lv_obj_t* lv_arc_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "gauge", LV__KIND_ARC);
}
void lv_arc_set_value(lv_obj_t* o, int16_t value) {
    if (o) lm_set_node_value(o->ctx, o->node, (float)value);
}
int16_t lv_arc_get_value(lv_obj_t* o) { return o ? (int16_t)lm_node_value(o->node) : 0; }
void lv_arc_set_range(lv_obj_t* o, int16_t min, int16_t max) {
    if (!o) return;
    char b[16];
    lm__cmd_itoa(b, min); lm_set_attr(o->ctx, o->node, "min", b);
    lm__cmd_itoa(b, max); lm_set_attr(o->ctx, o->node, "max", b);
}
void lv_arc_set_bg_angles(lv_obj_t* o, uint16_t a, uint16_t b) { (void)o; (void)a; (void)b; }
void lv_arc_set_angles(lv_obj_t* o, uint16_t a, uint16_t b) { (void)o; (void)a; (void)b; }
void lv_arc_set_rotation(lv_obj_t* o, uint16_t r) { (void)o; (void)r; }
lv_obj_t* lv_spinner_create(lv_obj_t* parent, uint32_t time, uint32_t arc_len) {
    (void)time; (void)arc_len;
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "spinner", LV__KIND_SPINNER);
}
static int lv__dummy;
lv_obj_t* lv_meter_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    lv_obj_t* o = lv__make(ctx, parent, "gauge", LV__KIND_METER);
    if (o) { o->minv = 0; o->maxv = 100; }
    return o;
}
void lv_meter_set_scale_range(lv_obj_t* o, void* scale, int32_t min,
                              int32_t max, uint32_t ar, uint32_t rot) {
    (void)scale; (void)ar; (void)rot;
    if (!o) return;
    o->minv = (int16_t)min; o->maxv = (int16_t)max;
    char b[16];
    lm__cmd_itoa(b, min); lm_set_attr(o->ctx, o->node, "min", b);
    lm__cmd_itoa(b, max); lm_set_attr(o->ctx, o->node, "max", b);
}
void* lv_meter_add_scale(lv_obj_t* o) { (void)o; return &lv__dummy; }
void lv_meter_set_scale_ticks(lv_obj_t* o, void* s, uint32_t c, uint32_t w,
                              uint32_t l, lv_color_t col) {
    (void)o; (void)s; (void)c; (void)w; (void)l; (void)col;
}
void lv_meter_set_scale_major_ticks(lv_obj_t* o, void* s, uint32_t n, uint32_t w,
                                    uint32_t l, lv_color_t col, int32_t gap) {
    (void)o; (void)s; (void)n; (void)w; (void)l; (void)col; (void)gap;
}
void* lv_meter_add_needle_line(lv_obj_t* o, void* s, uint32_t w, lv_color_t c, int32_t r) {
    (void)o; (void)s; (void)w; (void)c; (void)r; return &lv__dummy;
}
void lv_meter_set_indicator_value(lv_obj_t* o, void* ind, int32_t value) {
    (void)ind;
    if (o) lm_set_node_value(o->ctx, o->node, (float)value);
}

lv_obj_t* lv_led_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "div", LV__KIND_LED);
}
void lv_led_set_color(lv_obj_t* o, lv_color_t c) {
    if (!o) return;
    o->has_bg = 1; o->bg_rgb = lv__rgb(c);
    if (!o->bg_opa) o->bg_opa = 255;
    lv__style(o);
}
void lv_led_set_brightness(lv_obj_t* o, uint8_t bright) {
    if (!o) return;
    o->has_bg = 1; o->bg_opa = bright; lv__style(o);
}
void lv_led_on(lv_obj_t* o) { if (o) { o->has_bg = 1; o->bg_opa = 255; lv__style(o); } }
void lv_led_off(lv_obj_t* o) { if (o) { o->has_bg = 1; o->bg_opa = 70; lv__style(o); } }
void lv_led_toggle(lv_obj_t* o) {
    if (!o) return;
    o->bg_opa = (o->bg_opa > 140) ? 70 : 255;
    o->has_bg = 1;
    lv__style(o);
}

lv_obj_t* lv_line_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    lv_obj_t* o = lv__make(ctx, parent, "chart", LV__KIND_LINE);
    if (o) lm_set_attr(ctx, o->node, "type", "line");
    return o;
}
void lv_line_set_points(lv_obj_t* o, const lv_point_t points[], uint16_t cnt) {
    if (!o || !points) return;
    o->chart_n = 0;
    for (int i = 0; i < (int)cnt && i < LM_LVGL_CHART_POINTS; i++) {
        o->chart[o->chart_n++] = points[i].y;
    }
    lv__chart_sync(o);
}
void lv_line_set_y_invert(lv_obj_t* o, int en) { (void)o; (void)en; }
lv_obj_t* lv_list_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "div", LV__KIND_LIST);
}
lv_obj_t* lv_list_add_text(lv_obj_t* list, const char* text) {
    if (!list) return NULL;
    lm_node* n = lm_create_node(list->ctx, list->node, "span");
    if (!n) return NULL;
    lm_set_text(list->ctx, n, text ? text : "");
    lm_set_inline_style(list->ctx, n, "display:block;padding:4px 6px;color:#94a3b8;font-size:11px;");
    lv_obj_t* o = lv__alloc(list->ctx, n, LV__KIND_LABEL, list);
    return o;
}
lv_obj_t* lv_list_add_btn(lv_obj_t* list, const char* icon, const char* text) {
    (void)icon;
    if (!list) return NULL;
    lv_obj_t* b = lv_btn_create(list);
    if (!b) return NULL;
    lv_obj_set_size(b, 180, 32);
    if (text) {
        lv_obj_t* l = lv_label_create(b);
        if (l) { lv_label_set_text(l, text); lv_obj_set_pos(l, 10, 8); }
    }
    return b;
}
lv_obj_t* lv_img_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "img", LV__KIND_IMAGE);
}
void lv_img_set_src(lv_obj_t* o, const void* src) {
    if (!o) return;
    o->src = src;
    const lv_img_dsc_t* d = (const lv_img_dsc_t*)src;
    if (d && d->data && d->w > 0 && d->h > 0 && d->w <= 8192 && d->h <= 8192)
        lm_set_image(o->ctx, o->node, d->data, (int)d->w, (int)d->h);
}
void lv_img_set_zoom(lv_obj_t* o, uint16_t zoom) {
    if (o) { o->zoom = (int16_t)zoom; lv__style(o); }
}
#ifndef LM_LVGL_QOI_PIXELS
#define LM_LVGL_QOI_PIXELS 16384
#endif
int lv_img_set_qoi(lv_obj_t* o, const void* data, size_t len) {
#ifndef LM_NO_QOI
    static uint32_t lv__qoi_px[LM_LVGL_QOI_PIXELS];
    lm_qoi_desc qi;
    if (!o || !lm_qoi_decode(data, len, lv__qoi_px, LM_LVGL_QOI_PIXELS, &qi))
        return 0;
    lm_set_image(o->ctx, o->node, lv__qoi_px, (int)qi.width, (int)qi.height);
    return 1;
#else
    (void)o; (void)data; (void)len;
    return 0;
#endif
}
void lv_img_set_angle(lv_obj_t* o, int16_t angle) {
    if (o) { o->angle = angle; lv__style(o); }
}

/* keyboard: a compact QWERTY grid that types into the attached textarea */
static void lv__kb_register(lm_ctx* c) {
    if (!lv__has_action(c, "__lvgl_key"))
        lm_on(c, "__lvgl_key", lv__bridge_key, NULL);
}
static void lv__kb_key(lm_ctx* ctx, lm_node* row, const char* label, const char* key) {
    lm_node* b = lm_create_node(ctx, row, "button");
    if (!b) return;
    lm_set_text(ctx, b, label);
    lm_set_attr(ctx, b, "data-key", key);
    lm_set_attr(ctx, b, "onclick", "__lvgl_key");
    lm_set_inline_style(ctx, b, "display:inline-block;padding:3px 6px;margin:2px;"
                              "background:#1e293b;color:#e2e8f0;border:0;"
                              "border-radius:5px;font-size:10px;");
}
static void lv__kb_build(lv_obj_t* kb) {
    lm_ctx* ctx = kb->ctx;
    lm_node* c = kb->node->first;
    while (c) { lm_node* nx = c->next; lm_remove_node(ctx, c); c = nx; }
    static const char* rows_text[4] = {
        "1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm"
    };
    static const char* rows_num[4] = { "123", "456", "789", "0.-" };
    const char** rows = (kb->kb_mode == LV_KEYBOARD_MODE_NUMBER)
                        ? rows_num : rows_text;
    int nrows = 4;
    for (int r = 0; r < nrows; r++) {
        lm_node* row = lm_create_node(ctx, kb->node, "div");
        if (!row) continue;
        lm_set_inline_style(ctx, row, "display:block;white-space:nowrap;");
        for (int i = 0; rows[r][i]; i++) {
            char lbl[2]; lbl[0] = rows[r][i]; lbl[1] = 0;
            lv__kb_key(ctx, row, lbl, lbl);
        }
        if (r == 3 && kb->kb_mode != LV_KEYBOARD_MODE_NUMBER) {
            lv__kb_key(ctx, row, "SPACE", " ");
            lv__kb_key(ctx, row, "DEL", "\b");
        } else if (r == 3) {
            lv__kb_key(ctx, row, "DEL", "\b");
        }
    }
}
lv_obj_t* lv_keyboard_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    lv_obj_t* kb = lv__make(ctx, parent, "div", LV__KIND_KEYBOARD);
    if (!kb) return NULL;
    kb->kb_mode = LV_KEYBOARD_MODE_TEXT_LOWER;
    lv__kb_register(ctx);
    lv__kb_build(kb);
    return kb;
}
void lv_keyboard_set_textarea(lv_obj_t* kb, lv_obj_t* ta) {
    if (kb) kb->ta_node = ta ? ta->node : NULL;
}
lv_obj_t* lv_keyboard_get_textarea(lv_obj_t* kb) {
    return kb ? lv__find(kb->ta_node) : NULL;
}
void lv_keyboard_set_mode(lv_obj_t* kb, int mode) {
    if (!kb || kb->kb_mode == (uint8_t)mode) return;
    kb->kb_mode = (uint8_t)mode;
    lv__kb_build(kb);
}
static lm_node* lv__tbl_row_at(lv_obj_t* o, int r) {
    lm_node* n = o->node->first;
    for (int i = 0; i < r && n; i++) n = n->next;
    return n;
}
static void lv__tbl_cell_style(lm_ctx* c, lm_node* cell, int width) {
    char css[112];
    char* q = css;
    lv__put(&q, "flex:1;padding:4px 6px;background:#0f172a;color:#e2e8f0;"
                "font-size:11px;min-width:20px;");
    if (width > 0) { lv__put(&q, "width:"); q = lm__cmd_itoa(q, width); lv__put(&q, "px;flex:none;"); }
    *q = 0;
    lm_set_inline_style(c, cell, css);
}
static void lv__tbl_sync(lv_obj_t* o) {
    if (!o || !o->node) return;
    int rows = 0;
    for (lm_node* r = o->node->first; r; r = r->next) rows++;
    int idx = 0;
    for (lm_node* r = o->node->first; r; ) {
        lm_node* nx = r->next;
        if (idx >= (int)o->trows) lm_remove_node(o->ctx, r);
        idx++; r = nx;
    }
    if (rows > (int)o->trows) rows = o->trows;
    while (rows < (int)o->trows) {
        lm_node* nr = lm_create_node(o->ctx, o->node, "div");
        if (!nr) break;
        lm_set_inline_style(o->ctx, nr, "display:flex;gap:2px;");
        rows++;
    }
    for (lm_node* r = o->node->first; r; r = r->next) {
        int cols = 0;
        for (lm_node* cl = r->first; cl; cl = cl->next) cols++;
        int j = 0;
        for (lm_node* cl = r->first; cl; ) {
            lm_node* nx = cl->next;
            if (j >= (int)o->tcols) lm_remove_node(o->ctx, cl);
            j++; cl = nx;
        }
        if (cols > (int)o->tcols) cols = o->tcols;
        while (cols < (int)o->tcols) {
            lm_node* nc = lm_create_node(o->ctx, r, "span");
            if (!nc) break;
            lv__tbl_cell_style(o->ctx, nc, 0);
            cols++;
        }
    }
}
static lm_node* lv__tbl_cell(lv_obj_t* o, int r, int c) {
    lm_node* row = lv__tbl_row_at(o, r);
    if (!row) return NULL;
    lm_node* cl = row->first;
    for (int i = 0; i < c && cl; i++) cl = cl->next;
    return cl;
}
lv_obj_t* lv_table_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    lv_obj_t* o = lv__make(ctx, parent, "div", LV__KIND_TABLE);
    if (o) { o->trows = 1; o->tcols = 1; lv__tbl_sync(o); }
    return o;
}
void lv_table_set_cell_value(lv_obj_t* o, uint16_t row, uint16_t col, const char* txt) {
    if (!o) return;
    if (row >= o->trows) o->trows = (uint16_t)(row + 1);
    if (col >= o->tcols) o->tcols = (uint16_t)(col + 1);
    lv__tbl_sync(o);
    lm_node* cell = lv__tbl_cell(o, row, col);
    if (cell) lm_set_text(o->ctx, cell, txt ? txt : "");
}
const char* lv_table_get_cell_value(lv_obj_t* o, uint16_t row, uint16_t col) {
    lm_node* cell = o ? lv__tbl_cell(o, row, col) : NULL;
    return cell ? lm_text(cell) : "";
}
void lv_table_set_row_cnt(lv_obj_t* o, uint16_t cnt) {
    if (!o) return; o->trows = cnt ? cnt : 1; lv__tbl_sync(o);
}
void lv_table_set_col_cnt(lv_obj_t* o, uint16_t cnt) {
    if (!o) return; o->tcols = cnt ? cnt : 1; lv__tbl_sync(o);
}
void lv_table_set_col_width(lv_obj_t* o, uint16_t col, lv_coord_t w) {
    if (!o) return;
    for (lm_node* r = o->node->first; r; r = r->next) {
        lm_node* cl = r->first;
        for (int i = 0; i < (int)col && cl; i++) cl = cl->next;
        if (cl) lv__tbl_cell_style(o->ctx, cl, (int)w);
    }
}

static void lv__btnm_apply(lv_obj_t* m) {
    int idx = 0;
    for (lm_node* r = m->node->first; r; r = r->next) {
        for (lm_node* b = r->first; b; b = b->next, idx++) {
            if (idx == m->sel)
                lm_set_inline_style(m->ctx, b, "display:inline-block;padding:4px 10px;"
                    "background:#2563eb;color:#ffffff;border:0;border-radius:5px;font-size:11px;");
            else
                lm_set_inline_style(m->ctx, b, "display:inline-block;padding:4px 10px;"
                    "background:#1e293b;color:#e2e8f0;border:0;border-radius:5px;font-size:11px;");
        }
    }
}
static void lv__btnm_pick(lm_ctx* c, lm_node* n, void* u) {
    (void)c; (void)u;
    lv_obj_t* m = NULL;
    for (lm_node* p = n; p; p = p->parent) {
        lv_obj_t* w = lv__find(p);
        if (w && w->kind == LV__KIND_BTNMATRIX) { m = w; break; }
    }
    if (!m) return;
    const char* s = lm_attr_get(n, "data-btn");
    m->sel = (int16_t)(s ? lm_atoi_(s) : 0);
    lv__btnm_apply(m);
    lv__fire(m->node, LV_EVENT_VALUE_CHANGED);
}
static void lv__btnm_register(lm_ctx* c) {
    if (!lv__has_action(c, "__lvgl_btnm"))
        lm_on(c, "__lvgl_btnm", lv__btnm_pick, NULL);
}
lv_obj_t* lv_btnmatrix_create(lv_obj_t* parent) {
    lm_ctx* ctx = parent ? parent->ctx : lv__ctx();
    return lv__make(ctx, parent, "div", LV__KIND_BTNMATRIX);
}
void lv_btnmatrix_set_map(lv_obj_t* o, const char* const map[]) {
    if (!o || !map) return;
    lm_node* c = o->node->first;
    while (c) { lm_node* nx = c->next; lm_remove_node(o->ctx, c); c = nx; }
    lv__btnm_register(o->ctx);
    lm_node* row = lm_create_node(o->ctx, o->node, "div");
    if (!row) return;
    lm_set_inline_style(o->ctx, row, "display:flex;gap:3px;");
    int idx = 0;
    for (int i = 0; map[i] && i < 64; i++) {
        if (!map[i][0] || lm_streq_(map[i], "\n")) {
            row = lm_create_node(o->ctx, o->node, "div");
            if (!row) break;
            lm_set_inline_style(o->ctx, row, "display:flex;gap:3px;");
            continue;
        }
        lm_node* b = lm_create_node(o->ctx, row, "button");
        if (!b) continue;
        lm_set_text(o->ctx, b, map[i]);
        char idxs[8]; lm__cmd_itoa(idxs, idx);
        lm_set_attr(o->ctx, b, "data-btn", idxs);
        lm_set_attr(o->ctx, b, "onclick", "__lvgl_btnm");
        lm_set_inline_style(o->ctx, b, "display:inline-block;padding:4px 10px;"
            "background:#1e293b;color:#e2e8f0;border:0;border-radius:5px;font-size:11px;");
        idx++;
    }
    o->sel = -1;
    lv__btnm_apply(o);
}
uint16_t lv_btnmatrix_get_selected_btn(lv_obj_t* o) {
    return (o && o->sel >= 0) ? (uint16_t)o->sel : 0xFFFF;
}
const char* lv_btnmatrix_get_btn_text(lv_obj_t* o, uint16_t btn) {
    if (!o) return "";
    int idx = 0;
    for (lm_node* r = o->node->first; r; r = r->next)
        for (lm_node* b = r->first; b; b = b->next, idx++)
            if (idx == (int)btn) return lm_text(b);
    return "";
}

/* ===================== chart series / config =========================== */
lv_chart_series_t* lv_chart_add_series(lv_obj_t* o, lv_color_t c, int axis) {
    (void)c; (void)axis;
    if (o && o->chart_n == 0) o->chart_n = 0;
    return (lv_chart_series_t*)&lv__dummy;
}
void lv_chart_remove_series(lv_obj_t* o, lv_chart_series_t* s) { (void)o; (void)s; }
void lv_chart_set_point_count(lv_obj_t* o, uint16_t cnt) {
    if (!o) return;
    if (cnt < 1) cnt = 1;
    if (cnt > LM_LVGL_CHART_POINTS) cnt = LM_LVGL_CHART_POINTS;
    o->chart_cap = cnt;
    if (o->chart_n > cnt) o->chart_n = (uint8_t)cnt;
    lv__chart_sync(o);
}
void lv_chart_set_div_line_count(lv_obj_t* o, uint8_t h, uint8_t v) { (void)o; (void)h; (void)v; }
void lv_chart_set_update_mode(lv_obj_t* o, int m) { (void)o; (void)m; }
void lv_chart_set_series_color(lv_obj_t* o, lv_chart_series_t* s, lv_color_t c) {
    (void)o; (void)s; (void)c;
}

/* ===================== tick, timers, animations ======================== */
uint32_t lv__tick_ms;
static void lv__anim_tick(void);
void lv_tick_inc(uint32_t ms) { lv__tick_ms += ms; }
uint32_t lv_tick_get(void) { return lv__tick_ms; }
uint32_t lv_tick_elaps(uint32_t prev) { return lv__tick_ms - prev; }

#define LM_LVGL_TIMERS 16
struct lv_timer_t {
    lv_timer_cb_t cb;
    void* user;
    uint32_t period, last;
    uint8_t used, paused;
};
static lv_timer_t lv__timers[LM_LVGL_TIMERS];
lv_timer_t* lv_timer_create(lv_timer_cb_t cb, uint32_t period, void* user_data) {
    for (int i = 0; i < LM_LVGL_TIMERS; i++) {
        if (!lv__timers[i].used) {
            lv__timers[i].cb = cb;
            lv__timers[i].user = user_data;
            lv__timers[i].period = period ? period : 1;
            lv__timers[i].last = lv__tick_ms;
            lv__timers[i].used = 1;
            lv__timers[i].paused = 0;
            return &lv__timers[i];
        }
    }
    return NULL;
}
void lv_timer_del(lv_timer_t* t) { if (t) { t->used = 0; t->cb = NULL; } }
void lv_timer_set_period(lv_timer_t* t, uint32_t p) { if (t) t->period = p ? p : 1; }
void lv_timer_ready(lv_timer_t* t) { if (t) t->last = lv__tick_ms - t->period; }
void lv_timer_pause(lv_timer_t* t) { if (t) t->paused = 1; }
void lv_timer_resume(lv_timer_t* t) { if (t) t->paused = 0; }
void* lv_timer_get_user_data(lv_timer_t* t) { return t ? t->user : NULL; }
uint32_t lv_timer_handler(void) {
    lv__anim_tick();
    for (int i = 0; i < LM_LVGL_TIMERS; i++) {
        lv_timer_t* t = &lv__timers[i];
        if (!t->used || t->paused || !t->cb) continue;
        if (lv__tick_ms - t->last >= t->period) {
            t->last = lv__tick_ms;
            t->cb(t);
        }
    }
    return 0;
}
void lv_task_handler(void) { lv_timer_handler(); }

struct lv_anim_s {
    void* var;
    lv_anim_exec_xcb_t exec;
    lv_anim_ready_cb_t ready;
    lv_anim_path_cb_t path;
    int32_t start_v, end_v;
    uint32_t time, delay, playback, repeat;
    uint32_t start_ms, act_time;
    uint8_t used, playing;
};
#ifndef LM_LVGL_ANIMS
#define LM_LVGL_ANIMS 8
#endif
static lv_anim_t lv__anims[LM_LVGL_ANIMS];
void lv_anim_init(lv_anim_t* a) { if (a) lm_memset_(a, 0, sizeof(*a)); }
void lv_anim_set_var(lv_anim_t* a, void* var) { if (a) a->var = var; }
void lv_anim_set_exec_cb(lv_anim_t* a, lv_anim_exec_xcb_t cb) { if (a) a->exec = cb; }
void lv_anim_set_values(lv_anim_t* a, int32_t s, int32_t e) { if (a) { a->start_v = s; a->end_v = e; } }
void lv_anim_set_time(lv_anim_t* a, uint32_t t) { if (a) a->time = t; }
void lv_anim_set_delay(lv_anim_t* a, uint32_t d) { if (a) a->delay = d; }
void lv_anim_set_playback_time(lv_anim_t* a, uint32_t t) { if (a) a->playback = t; }
void lv_anim_set_repeat_count(lv_anim_t* a, uint32_t c) { if (a) a->repeat = c; }
void lv_anim_set_path_cb(lv_anim_t* a, lv_anim_path_cb_t cb) { if (a) a->path = cb; }
void lv_anim_set_ready_cb(lv_anim_t* a, lv_anim_ready_cb_t cb) { if (a) a->ready = cb; }
static int32_t lv__lerp(const lv_anim_t* a, int64_t num, int64_t den) {
    if (den <= 0) return a->end_v;
    int64_t d = (int64_t)a->end_v - (int64_t)a->start_v;
    return (int32_t)((int64_t)a->start_v + (d * num) / den);
}
void* lv_anim_start(lv_anim_t* a) {
    if (!a || !a->exec) return NULL;
    lv_anim_t* slot = NULL;
    for (int i = 0; i < LM_LVGL_ANIMS; i++)
        if (!lv__anims[i].used) { slot = &lv__anims[i]; break; }
    if (!slot) return NULL;
    *slot = *a;
    slot->used = 1;
    slot->start_ms = lv__tick_ms;
    slot->act_time = 0;
    slot->playing = 1;
    slot->exec(slot->var, slot->start_v);
    if (slot->time == 0) {
        slot->exec(slot->var, slot->end_v);
        slot->used = 0; slot->playing = 0;
        if (slot->ready) slot->ready(slot);
    }
    return slot;
}
void lv_anim_del(void* var, lv_anim_exec_xcb_t cb) {
    for (int i = 0; i < LM_LVGL_ANIMS; i++) {
        lv_anim_t* a = &lv__anims[i];
        if (!a->used) continue;
        if (var && a->var != var) continue;
        if (cb && a->exec != cb) continue;
        a->used = 0; a->playing = 0;
    }
}
void lv_anim_del_all(void) { lm_memset_(lv__anims, 0, sizeof(lv__anims)); }
uint16_t lv_anim_count_running(void) {
    uint16_t n = 0;
    for (int i = 0; i < LM_LVGL_ANIMS; i++) if (lv__anims[i].used && lv__anims[i].playing) n++;
    return n;
}
static void lv__anim_tick(void) {
    for (int i = 0; i < LM_LVGL_ANIMS; i++) {
        lv_anim_t* a = &lv__anims[i];
        if (!a->used || !a->playing) continue;
        uint32_t el = lv__tick_ms - a->start_ms;
        if (el < a->delay) continue;
        a->act_time = el - a->delay;
        int32_t v = a->path ? a->path(a) : lv_anim_path_linear(a);
        if (a->exec) a->exec(a->var, v);
        if (a->act_time >= a->time) {
            if (a->repeat) {
                if (a->repeat != 0xFFFFu) a->repeat--;
                a->start_ms = lv__tick_ms;
                a->act_time = 0;
                if (a->exec) a->exec(a->var, a->start_v);
            } else {
                a->playing = 0; a->used = 0;
                if (a->ready) a->ready(a);
            }
        }
    }
}
int32_t lv_anim_path_linear(const lv_anim_t* a) {
    if (!a) return 0;
    if (!a->time || a->act_time >= a->time) return a->end_v;
    return lv__lerp(a, (int64_t)a->act_time, (int64_t)a->time);
}
int32_t lv_anim_path_ease_in(const lv_anim_t* a) {
    if (!a) return 0;
    if (!a->time || a->act_time >= a->time) return a->end_v;
    int64_t t = (int64_t)a->act_time, d = (int64_t)a->time;
    return lv__lerp(a, t * t, d * d);
}
int32_t lv_anim_path_ease_out(const lv_anim_t* a) {
    if (!a) return 0;
    if (!a->time || a->act_time >= a->time) return a->end_v;
    int64_t t = (int64_t)a->time - (int64_t)a->act_time, d = (int64_t)a->time;
    return lv__lerp(a, d * d - t * t, d * d);
}
int32_t lv_anim_path_ease_in_out(const lv_anim_t* a) {
    if (!a) return 0;
    if (!a->time || a->act_time >= a->time) return a->end_v;
    int64_t t = (int64_t)a->act_time, d = (int64_t)a->time;
    int64_t num = (t < d / 2) ? (2 * t * t) : (d * d - 2 * (d - t) * (d - t));
    return lv__lerp(a, num, d * d);
}
int32_t lv_anim_path_overshoot(const lv_anim_t* a) {
    if (!a) return 0;
    if (!a->time || a->act_time >= a->time) return a->end_v;
    /* 1.7x quadratic overshoot, clamped numerically */
    int64_t t = (int64_t)a->act_time, d = (int64_t)a->time;
    int64_t tt = (t * 100) / d;
    int64_t s = (tt < 50) ? (tt * tt * 17 / 100) : (10000 - (100 - tt) * (100 - tt) * 17 / 100);
    return lv__lerp(a, s, 10000);
}
int32_t lv_anim_path_bounce(const lv_anim_t* a) {
    if (!a) return 0;
    if (!a->time || a->act_time >= a->time) return a->end_v;
    int64_t t = (int64_t)a->act_time, d = (int64_t)a->time;
    /* damped triangle bounce */
    int64_t phase = (t * 3) / d;              /* 0..2 sub-bounces */
    int64_t local = (t * 3) % d;
    int64_t amp = (phase == 0) ? 100 : (phase == 1 ? 60 : 30);
    int64_t num = (local < d / 2) ? (local * 2) : ((d - local) * 2);
    return lv__lerp(a, num * amp, d * 100);
}
int32_t lv_anim_path_step(const lv_anim_t* a) {
    if (!a) return 0;
    return (a->time && a->act_time >= a->time) ? a->end_v : a->start_v;
}

/* ===================== display / input / group / font ================== */
/* Concrete definitions for the otherwise-opaque handles so they can be used
 * as static storage.  They carry no state: the real display is the lm_ctx. */
struct lv_disp_t  { int dummy; };
struct lv_indev_t { int dummy; };
struct lv_group_t {
    lv_obj_t* focus;
    lv_obj_t* objs[16];
    int n;
};
struct lv_theme_t { int dummy; };
static lv_disp_t lv__disp_obj;
static lv_disp_drv_t lv__disp_drv;
static lv_indev_t lv__indev_obj;
static lv_group_t lv__group_obj;
static lv_font_t lv__font_obj;
static lv_theme_t lv__theme_obj;
void lv_disp_draw_buf_init(lv_disp_draw_buf_t* buf, void* b1, void* b2, uint32_t size) {
    if (!buf) return;
    buf->buf1 = b1; buf->buf2 = b2; buf->size = size;
}
void lv_disp_drv_init(lv_disp_drv_t* drv) { if (drv) lm_memset_(drv, 0, sizeof(*drv)); }
lv_disp_t* lv_disp_drv_register(lv_disp_drv_t* drv) {
    if (drv) lv__disp_drv = *drv;
    return &lv__disp_obj;
}
void lv_disp_flush_ready(lv_disp_drv_t* drv) { (void)drv; }
lv_disp_t* lv_disp_get_default(void) { return &lv__disp_obj; }
void lv_disp_set_default(lv_disp_t* d) { (void)d; }
lv_coord_t lv_disp_get_hor_res(lv_disp_t* d) {
    (void)d;
    lm_ctx* c = lv__ctx();
    return (lv_coord_t)(lv__disp_drv.hor_res ? lv__disp_drv.hor_res : (c ? c->viewport_w : 0));
}
lv_coord_t lv_disp_get_ver_res(lv_disp_t* d) {
    (void)d;
    lm_ctx* c = lv__ctx();
    return (lv_coord_t)(lv__disp_drv.ver_res ? lv__disp_drv.ver_res : (c ? c->viewport_h : 0));
}
void lv_refr_now(lv_disp_t* d) { (void)d; if (lv__ctx()) lm_mark_dirty(lv__ctx()); }
void lv_indev_drv_init(lv_indev_drv_t* drv) { if (drv) lm_memset_(drv, 0, sizeof(*drv)); }
lv_indev_t* lv_indev_drv_register(lv_indev_drv_t* drv) { (void)drv; return &lv__indev_obj; }
uint8_t lv_indev_get_type(lv_indev_t* i) { (void)i; return 0; }
void lv_indev_get_point(lv_indev_t* i, lv_point_t* p) {
    (void)i; if (p) { p->x = 0; p->y = 0; }
}
void lv_indev_set_group(lv_indev_t* i, lv_group_t* g) { (void)i; (void)g; }
void lv_indev_wait_release(lv_indev_t* i) { (void)i; }
lv_group_t* lv_group_create(void) {
    lm_memset_(&lv__group_obj, 0, sizeof(lv__group_obj));
    return &lv__group_obj;
}
void lv_group_del(lv_group_t* g) { if (g) lm_memset_(g, 0, sizeof(*g)); }
void lv_group_focus_obj(lv_obj_t* o);
void lv_group_add_obj(lv_group_t* g, lv_obj_t* o) {
    if (!g || !o) return;
    for (int i = 0; i < g->n; i++) if (g->objs[i] == o) return;
    if (g->n < (int)(sizeof(g->objs) / sizeof(g->objs[0]))) g->objs[g->n++] = o;
    if (!g->focus) lv_group_focus_obj(o);
}
void lv_group_remove_obj(lv_obj_t* o) {
    lv_group_t* g = &lv__group_obj;
    for (int i = 0; i < g->n; i++) {
        if (g->objs[i] != o) continue;
        for (int j = i; j + 1 < g->n; j++) g->objs[j] = g->objs[j + 1];
        g->n--;
        if (g->focus == o) {
            lv_obj_clear_state(o, LV_STATE_FOCUSED);
            g->focus = g->n ? g->objs[0] : NULL;
            if (g->focus) lv_obj_add_state(g->focus, LV_STATE_FOCUSED);
        }
        return;
    }
}
void lv_group_focus_obj(lv_obj_t* o) {
    lv_group_t* g = &lv__group_obj;
    if (g->focus && g->focus != o) lv_obj_clear_state(g->focus, LV_STATE_FOCUSED);
    g->focus = o;
    if (o) lv_obj_add_state(o, LV_STATE_FOCUSED);
}
lv_obj_t* lv_group_get_focused(lv_group_t* g) { return g ? g->focus : NULL; }
void lv_style_init(lv_style_t* s) { if (s) lm_memset_(s, 0, sizeof(*s)); }
void lv_style_reset(lv_style_t* s) { if (s) lm_memset_(s, 0, sizeof(*s)); }
void lv_style_set_bg_color(lv_style_t* s, lv_color_t c) { if (s) { s->bg_rgb = lv__rgb(c); s->has_bg = 1; } }
void lv_style_set_bg_opa(lv_style_t* s, uint8_t o) { if (s) { s->bg_opa = o; s->has_bg = 1; } }
void lv_style_set_text_color(lv_style_t* s, lv_color_t c) { if (s) { s->txt_rgb = lv__rgb(c); s->has_txt = 1; } }
void lv_style_set_radius(lv_style_t* s, lv_coord_t p) { if (s) { s->radius = p; s->has_radius = 1; } }
void lv_style_set_pad_all(lv_style_t* s, lv_coord_t p) { if (s) { s->pad_all = p; s->has_pad = 1; } }
void lv_style_set_border_width(lv_style_t* s, lv_coord_t p) { if (s) { s->border_w = p; s->has_bw = 1; } }
void lv_style_set_border_color(lv_style_t* s, lv_color_t c) { if (s) { s->border_rgb = lv__rgb(c); s->has_border = 1; } }
lv_theme_t* lv_theme_default_init(lv_disp_t* d, lv_color_t p, lv_color_t s, int dark,
                                  const lv_font_t* f) {
    (void)d; (void)p; (void)s; (void)dark; (void)f;
    return &lv__theme_obj;
}
void lv_disp_set_theme(lv_disp_t* d, lv_theme_t* t) { (void)d; (void)t; }
const lv_font_t* lv_font_default(void) { return &lv__font_obj; }
lv_coord_t lv_font_get_line_height(const lv_font_t* f) { (void)f; return 14; }

static uint8_t lv__heap[4096];
static size_t lv__heap_used;
void* lv_mem_alloc(size_t size) {
    size = (size + 7u) & ~(size_t)7u;
    if (lv__heap_used + size > sizeof(lv__heap)) return NULL;
    void* p = &lv__heap[lv__heap_used];
    lv__heap_used += size;
    return p;
}
void lv_mem_free(void* p) { (void)p; }
void* lv_mem_realloc(void* p, size_t size) { (void)p; return lv_mem_alloc(size); }
void lv_mem_init(void) { lv__heap_used = 0; }
void lv_mem_deinit(void) { lv__heap_used = 0; }
void lv_log_register_print_cb(void* cb) { (void)cb; }
uint8_t lv_version_major(void) { return 8; }
uint8_t lv_version_minor(void) { return 3; }
uint8_t lv_version_patch(void) { return 0; }
lv_obj_t* lv_obj_get_focused_obj(void) {
    if (lv__group_obj.focus) return lv__group_obj.focus;
    lm_ctx* c = lv__ctx();
    return c ? lv__find(c->focus) : NULL;
}
lv_obj_t* lv_obj_get_active_screen(void) { return lv_scr_act(); }

/* keyboard click bridge: key text -> attached textarea */
static void lv__bridge_key(lm_ctx* c, lm_node* n, void* u) {
    (void)u;
    lv_obj_t* kb = NULL;
    for (lm_node* p = n ? n->parent : NULL; p; p = p->parent) {
        lv_obj_t* w = lv__find(p);
        if (w && w->kind == LV__KIND_KEYBOARD) { kb = w; break; }
    }
    if (!kb || !kb->ta_node) return;
    const char* key = lm_attr_get(n, "data-key");
    if (!key) key = lm_text(n);
    if (!key) return;
    char b[192];
    const char* cur = lm_value(kb->ta_node);
    int i = 0;
    while (cur[i] && i < 180) { b[i] = cur[i]; i++; }
    if (key[0] == '\b') {
        if (i > 0) i--;
        b[i] = 0;
    } else if (key[0] == ' ' && key[1] == 0) {
        b[i++] = ' '; b[i] = 0;
    } else {
        for (int k = 0; key[k] && i < 191; k++) b[i++] = key[k];
        b[i] = 0;
    }
    lm_set_value(c, kb->ta_node, b);
}

#endif /* LM_LVGL_COMPAT */
