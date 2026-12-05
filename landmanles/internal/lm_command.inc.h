/* Internal implementation fragment. Include only through landmanles.h. */
/* ---- mini command runner ----------------------------------------------- */
typedef struct lm__cmd {
    int        used;
    char       name[40];
    lm_cmd_fn  fn;
    void*      user;
} lm__cmd;
static lm__cmd lm__cmds[LM_MAX_COMMANDS];

static int lm__cmd_streq(const char* a, const char* b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == 0 && *b == 0;
}

int lm_cmd_bind(const char* name, lm_cmd_fn fn, void* user) {
    if (!name || !fn || !name[0]) return -1;
    for (int i = 0; i < LM_MAX_COMMANDS; i++) {
        if (lm__cmds[i].used && lm__cmd_streq(lm__cmds[i].name, name)) {
            lm__cmds[i].fn = fn;
            lm__cmds[i].user = user;
            return 0;
        }
    }
    for (int i = 0; i < LM_MAX_COMMANDS; i++) {
        if (!lm__cmds[i].used) {
            int k = 0;
            while (name[k] && k < 39) { lm__cmds[i].name[k] = name[k]; k++; }
            lm__cmds[i].name[k] = 0;
            lm__cmds[i].fn = fn;
            lm__cmds[i].user = user;
            lm__cmds[i].used = 1;
            return 0;
        }
    }
    return -1;
}

int lm_cmd_unbind(const char* name) {
    if (!name) return -1;
    for (int i = 0; i < LM_MAX_COMMANDS; i++) {
        if (lm__cmds[i].used && lm__cmd_streq(lm__cmds[i].name, name)) {
            lm__cmds[i].used = 0;
            lm__cmds[i].fn = NULL;
            lm__cmds[i].user = NULL;
            return 0;
        }
    }
    return -1;
}

/* ---- built-in LVGL-style commands --------------------------------------- */
static lm_ctx* lm__cmd_ctx = NULL;

void lm_lvgl_target(lm_ctx* ctx) { lm__cmd_ctx = ctx; }
lm_ctx* lm_lvgl_target_ctx(void) { return lm__cmd_ctx; }

static char* lm__cmd_trim(char* s) {
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    int n = 0;
    while (s[n]) n++;
    while (n > 0 && (s[n - 1] == ' ' || s[n - 1] == '\t' ||
                     s[n - 1] == '\r' || s[n - 1] == '\n')) s[--n] = 0;
    if (n >= 2 && s[0] == '"' && s[n - 1] == '"') { s[n - 1] = 0; s++; }
    return s;
}

/* split "a, b(c,d), \"e,f\"" into up to max parts, in place */
static int lm__cmd_split(char* s, char* out[], int max) {
    int n = 0, depth = 0, quote = 0;
    char* start = s;
    char* p = s;
    for (;;) {
        char ch = *p;
        if (quote) {
            if (ch == '\\' && p[1]) p++;
            else if (ch == '"') quote = 0;
        } else if (ch == '"') {
            quote = 1;
        } else if (ch == '(') {
            depth++;
        } else if (ch == ')' && depth > 0) {
            depth--;
        } else if ((ch == ',' && depth == 0) || ch == 0) {
            if (n < max) out[n++] = start;
            if (ch == 0) break;
            *p = 0;
            start = p + 1;
        }
        if (ch == 0) break;
        p++;
    }
    for (int i = 0; i < n; i++) out[i] = lm__cmd_trim(out[i]);
    return n;
}

static char* lm__cmd_itoa(char* p, int v) {
    char tmp[12];
    int i = 0;
    if (v < 0) { *p++ = '-'; v = -v; }
    do { tmp[i++] = (char)('0' + (v % 10)); v /= 10; } while (v);
    while (i > 0) *p++ = tmp[--i];
    return p;
}

static int lm__cmd_atoi(const char* s) {
    int sign = 1, v = 0;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '-') { sign = -1; s++; } else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); s++; }
    return sign * v;
}

#if LM_LVGL_COMPAT
static uint32_t lm__cmd_hex(const char* s) {
    uint32_t v = 0;
    if (s && *s == '#') s++;
    while (s && *s) {
        char ch = *s++;
        int d;
        if (ch >= '0' && ch <= '9') d = ch - '0';
        else if (ch >= 'a' && ch <= 'f') d = ch - 'a' + 10;
        else if (ch >= 'A' && ch <= 'F') d = ch - 'A' + 10;
        else break;
        v = (v << 4) | (uint32_t)d;
    }
    return v;
}
static int lm__cmd_align_id(const char* s) {
    if (lm__cmd_streq(s, "center") || lm__cmd_streq(s, "c")) return LV_ALIGN_CENTER;
    if (lm__cmd_streq(s, "tl")) return LV_ALIGN_TOP_LEFT;
    if (lm__cmd_streq(s, "tc")) return LV_ALIGN_TOP_MID;
    if (lm__cmd_streq(s, "tr")) return LV_ALIGN_TOP_RIGHT;
    if (lm__cmd_streq(s, "ml")) return LV_ALIGN_LEFT_MID;
    if (lm__cmd_streq(s, "mr")) return LV_ALIGN_RIGHT_MID;
    if (lm__cmd_streq(s, "bl")) return LV_ALIGN_BOTTOM_LEFT;
    if (lm__cmd_streq(s, "bc")) return LV_ALIGN_BOTTOM_MID;
    if (lm__cmd_streq(s, "br")) return LV_ALIGN_BOTTOM_RIGHT;
    return LV_ALIGN_DEFAULT;
}
#endif

static int lm__cmd_is_builtin(const char* n) {
    static const char* names[] = {
        "text", "value", "attr", "style", "pos", "size", "show", "hide", "del",
        "addclass", "rmclass",
#if LM_LVGL_COMPAT
        "obj", "label", "btn", "bar", "slider", "switch", "chart",
        "align", "move", "resize", "bg", "fg", "opacity", "radius", "pad",
        "border", "textsize", "barval", "sliderval", "chartadd", "chartclear",
        "charttype", "checked", "click",
#endif
        "lv_label_set_text", "lv_textarea_set_text", "lv_obj_set_attr",
        "lv_obj_set_style", "lv_obj_set_pos", "lv_obj_set_size",
        "lv_obj_add_flag", "lv_obj_clear_flag", "lv_obj_del",
        "lv_obj_add_class", "lv_obj_remove_class"
    };
    for (int i = 0; i < (int)(sizeof names / sizeof names[0]); i++)
        if (lm__cmd_streq(n, names[i])) return 1;
    return 0;
}

/* returns 1 when the statement was applied */
static int lm__cmd_builtin(const char* name, char* args) {
    lm_ctx* ctx = lm__cmd_ctx;
    if (!ctx) return 0;
    char* a[8];
    int n = lm__cmd_split(args, a, 8);
    lm_node* node = (n >= 1 && a[0][0]) ? lm_by_id(ctx, a[0]) : NULL;

    if (lm__cmd_streq(name, "text") || lm__cmd_streq(name, "lv_label_set_text")) {
        if (node && n >= 2) { lm_set_text(ctx, node, a[1]); return 1; }
        return 0;
    }
    if (lm__cmd_streq(name, "value") || lm__cmd_streq(name, "lv_textarea_set_text")) {
        if (node && n >= 2) { lm_set_value(ctx, node, a[1]); return 1; }
        return 0;
    }
    if (lm__cmd_streq(name, "attr") || lm__cmd_streq(name, "lv_obj_set_attr")) {
        if (node && n >= 3) { lm_set_attr(ctx, node, a[1], a[2]); return 1; }
        return 0;
    }
    if (lm__cmd_streq(name, "style") || lm__cmd_streq(name, "lv_obj_set_style")) {
        if (node && n >= 2) { lm_set_inline_style(ctx, node, a[1]); return 1; }
        return 0;
    }
    if (lm__cmd_streq(name, "pos") || lm__cmd_streq(name, "lv_obj_set_pos")) {
        if (node && n >= 3) {
            char css[80];
            char* q = css;
            const char* s1 = "position:absolute;left:";
            while (*s1) *q++ = *s1++;
            q = lm__cmd_itoa(q, lm__cmd_atoi(a[1]));
            const char* s2 = "px;top:";
            while (*s2) *q++ = *s2++;
            q = lm__cmd_itoa(q, lm__cmd_atoi(a[2]));
            *q++ = 'p'; *q++ = 'x'; *q = 0;
            lm_set_inline_style(ctx, node, css);
            return 1;
        }
        return 0;
    }
    if (lm__cmd_streq(name, "size") || lm__cmd_streq(name, "lv_obj_set_size")) {
        if (node && n >= 3) {
            char css[80];
            char* q = css;
            const char* s1 = "width:";
            while (*s1) *q++ = *s1++;
            q = lm__cmd_itoa(q, lm__cmd_atoi(a[1]));
            const char* s2 = "px;height:";
            while (*s2) *q++ = *s2++;
            q = lm__cmd_itoa(q, lm__cmd_atoi(a[2]));
            *q++ = 'p'; *q++ = 'x'; *q = 0;
            lm_set_inline_style(ctx, node, css);
            return 1;
        }
        return 0;
    }
    if (lm__cmd_streq(name, "hide") || lm__cmd_streq(name, "lv_obj_add_flag")) {
        if (!node) return 0;
#if LM_LVGL_COMPAT
        {
            lv_obj_t* lo = lm_lvgl_obj(ctx, a[0]);
            if (lo) { lv_obj_add_flag(lo, LV_OBJ_FLAG_HIDDEN); return 1; }
        }
#endif
        lm_set_inline_style(ctx, node, "display:none");
        return 1;
    }
    if (lm__cmd_streq(name, "show") || lm__cmd_streq(name, "lv_obj_clear_flag")) {
        if (!node) return 0;
#if LM_LVGL_COMPAT
        {
            lv_obj_t* lo = lm_lvgl_obj(ctx, a[0]);
            if (lo) { lv_obj_clear_flag(lo, LV_OBJ_FLAG_HIDDEN); return 1; }
        }
#endif
        lm_set_inline_style(ctx, node, "display:block");
        return 1;
    }
    if (lm__cmd_streq(name, "del") || lm__cmd_streq(name, "lv_obj_del")) {
        if (node) { lm_remove_node(ctx, node); return 1; }
        return 0;
    }
    if (lm__cmd_streq(name, "addclass") || lm__cmd_streq(name, "lv_obj_add_class")) {
        if (node && n >= 2) { lm_add_class(ctx, node, a[1]); return 1; }
        return 0;
    }
    if (lm__cmd_streq(name, "rmclass") || lm__cmd_streq(name, "lv_obj_remove_class")) {
        if (node && n >= 2) { lm_remove_class(ctx, node, a[1]); return 1; }
        return 0;
    }
#if LM_LVGL_COMPAT
    /* LVGL object creation: obj(id[,parent]) label(id,text[,parent]) ... */
    if (lm__cmd_streq(name, "obj") || lm__cmd_streq(name, "btn") ||
        lm__cmd_streq(name, "label") || lm__cmd_streq(name, "bar") ||
        lm__cmd_streq(name, "slider") || lm__cmd_streq(name, "switch") ||
        lm__cmd_streq(name, "chart")) {
        if (n < 1 || !a[0][0]) return 0;
        int is_label = lm__cmd_streq(name, "label");
        int is_btn = lm__cmd_streq(name, "btn");
        const char* par_id = (is_label || is_btn) ? (n >= 3 ? a[2] : NULL)
                                                  : (n >= 2 ? a[1] : NULL);
        lv_obj_t* par = (par_id && par_id[0]) ? lm_lvgl_obj(ctx, par_id) : NULL;
        lv_obj_t* lo = NULL;
        if (lm__cmd_streq(name, "obj")) lo = lv_obj_create(par);
        else if (is_btn) lo = lv_btn_create(par);
        else if (is_label) lo = lv_label_create(par);
        else if (lm__cmd_streq(name, "bar")) lo = lv_bar_create(par);
        else if (lm__cmd_streq(name, "slider")) lo = lv_slider_create(par);
        else if (lm__cmd_streq(name, "switch")) lo = lv_switch_create(par);
        else lo = lv_chart_create(par);
        if (!lo) return 0;
        lm_set_attr(ctx, lv_obj_node(lo), "id", a[0]);
        if (is_label) lv_label_set_text(lo, n >= 2 ? a[1] : "");
        else if (is_btn) {
            lv_obj_t* lb = lv_label_create(lo);
            if (lb) lv_label_set_text(lb, n >= 2 ? a[1] : "");
        }
        return 1;
    }
    {
        lv_obj_t* lo = lm_lvgl_obj(ctx, a[0]);
        if (lm__cmd_streq(name, "bg")) {
            if (lo && n >= 2) {
                lv_obj_set_style_bg_color(lo, lv_color_hex(lm__cmd_hex(a[1])), 0);
                return 1;
            }
            return 0;
        }
        if (lm__cmd_streq(name, "fg")) {
            if (lo && n >= 2) {
                lv_obj_set_style_text_color(lo, lv_color_hex(lm__cmd_hex(a[1])), 0);
                return 1;
            }
            return 0;
        }
        if (lm__cmd_streq(name, "opacity")) {
            if (lo && n >= 2) {
                lv_obj_set_style_bg_opa(lo, (uint8_t)lm__cmd_atoi(a[1]), 0);
                return 1;
            }
            return 0;
        }
        if (lm__cmd_streq(name, "radius")) {
            if (lo && n >= 2) { lv_obj_set_style_radius(lo, (lv_coord_t)lm__cmd_atoi(a[1]), 0); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "pad")) {
            if (lo && n >= 2) { lv_obj_set_style_pad_all(lo, (lv_coord_t)lm__cmd_atoi(a[1]), 0); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "textsize")) {
            if (lo && n >= 2) { lv_obj_set_style_text_size(lo, (lv_coord_t)lm__cmd_atoi(a[1]), 0); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "border")) {
            if (lo && n >= 3) {
                lv_obj_set_style_border_width(lo, (lv_coord_t)lm__cmd_atoi(a[1]), 0);
                lv_obj_set_style_border_color(lo, lv_color_hex(lm__cmd_hex(a[2])), 0);
                return 1;
            }
            return 0;
        }
        if (lm__cmd_streq(name, "move")) {
            if (lo && n >= 3) { lv_obj_set_pos(lo, lm__cmd_atoi(a[1]), lm__cmd_atoi(a[2])); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "resize")) {
            if (lo && n >= 3) { lv_obj_set_size(lo, lm__cmd_atoi(a[1]), lm__cmd_atoi(a[2])); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "align")) {
            if (lo && n >= 2) {
                int ax = n >= 3 ? lm__cmd_atoi(a[2]) : 0;
                int ay = n >= 4 ? lm__cmd_atoi(a[3]) : 0;
                lv_obj_align(lo, lm__cmd_align_id(a[1]), ax, ay);
                return 1;
            }
            return 0;
        }
        if (lm__cmd_streq(name, "barval")) {
            if (lo && n >= 2) { lv_bar_set_value(lo, lm__cmd_atoi(a[1]), 0); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "sliderval")) {
            if (lo && n >= 2) { lv_slider_set_value(lo, lm__cmd_atoi(a[1]), 0); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "chartadd")) {
            if (lo && n >= 2) { lv_chart_set_next_value(lo, 0, lm__cmd_atoi(a[1])); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "chartclear")) {
            if (lo) { lv_chart_set_all_value(lo, 0, 0); return 1; }
            return 0;
        }
        if (lm__cmd_streq(name, "charttype")) {
            if (lo && n >= 2) {
                int t = lm__cmd_streq(a[1], "bar") ? LV_CHART_TYPE_BAR :
                        lm__cmd_streq(a[1], "area") ? LV_CHART_TYPE_AREA : LV_CHART_TYPE_LINE;
                lv_chart_set_type(lo, t);
                return 1;
            }
            return 0;
        }
        if (lm__cmd_streq(name, "checked")) {
            if (lo && n >= 2) {
                if (lm__cmd_atoi(a[1])) lv_obj_add_state(lo, LV_STATE_CHECKED);
                else lv_obj_clear_state(lo, LV_STATE_CHECKED);
                return 1;
            }
            return 0;
        }
        if (lm__cmd_streq(name, "click")) {
            if (node) { lm_emit(ctx, node, "__lvgl_click"); return 1; }
            return 0;
        }
    }
#endif /* LM_LVGL_COMPAT */
    return 0;
}

int lm_lvgl_run(const char* script) {
    if (!script) return -1;
    int done = 0;
    const char* p = script;
    while (*p) {
        while (*p == ';' || *p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
        if (!*p) break;
        char name[40];
        int nn = 0;
        while (*p && *p != '(' && *p != ';' && *p != ' ' && *p != '\t' && nn < 39)
            name[nn++] = *p++;
        name[nn] = 0;
        while (*p == ' ' || *p == '\t') p++;
        char args[192];
        int an = 0;
        if (*p == '(') {
            p++;
            int depth = 1, quote = 0;
            while (*p && depth > 0) {
                char ch = *p;
                if (quote) {
                    if (ch == '\\' && p[1]) { p++; ch = *p; }
                    else if (ch == '"') quote = 0;
                } else if (ch == '"') {
                    quote = 1;
                } else if (ch == '(') {
                    depth++;
                } else if (ch == ')') {
                    depth--;
                    if (depth == 0) { p++; break; }
                }
                if (an < 191) args[an++] = ch;
                p++;
            }
        }
        args[an] = 0;
        /* strip one pair of outer quotes and surrounding blanks */
        int a0 = 0;
        while (args[a0] == ' ') a0++;
        int a1 = an - 1;
        while (a1 >= a0 && (args[a1] == ' ' || args[a1] == '\r' || args[a1] == '\n')) a1--;
        if (a1 >= a0 + 1 && args[a0] == '"' && args[a1] == '"') { a0++; a1--; }
        while (*p && *p != ';') p++;
        if (*p == ';') p++;
        if (!name[0]) continue;
        char buf[192];
        int bn = 0;
        for (int k = a0; k <= a1 && bn < 191; k++) buf[bn++] = args[k];
        buf[bn] = 0;
        /* built-in LVGL-style widgets commands take precedence when a target
         * context is attached; otherwise fall through to bound handlers. */
        if (lm__cmd_ctx && lm__cmd_is_builtin(name)) {
            if (lm__cmd_builtin(name, buf)) done++;
            continue;
        }
        for (int i = 0; i < LM_MAX_COMMANDS; i++) {
            if (lm__cmds[i].used && lm__cmd_streq(lm__cmds[i].name, name)) {
                lm__cmds[i].fn(buf, lm__cmds[i].user);
                done++;
                break;
            }
        }
    }
    return done;
}

