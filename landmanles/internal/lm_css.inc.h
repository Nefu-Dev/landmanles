/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 9 : CSS parser & cascade
 * ==========================================================================*/

enum {
    BG_PROP_UNKNOWN = 0,
    BG_PROP_DISPLAY, BG_PROP_POSITION, BG_PROP_TOP, BG_PROP_RIGHT,
    BG_PROP_BOTTOM, BG_PROP_LEFT, BG_PROP_Z_INDEX,
    BG_PROP_WIDTH, BG_PROP_HEIGHT, BG_PROP_MIN_WIDTH, BG_PROP_MIN_HEIGHT,
    BG_PROP_MAX_WIDTH, BG_PROP_MAX_HEIGHT,
    BG_PROP_MARGIN, BG_PROP_MARGIN_TOP, BG_PROP_MARGIN_RIGHT,
    BG_PROP_MARGIN_BOTTOM, BG_PROP_MARGIN_LEFT,
    BG_PROP_PADDING, BG_PROP_PADDING_TOP, BG_PROP_PADDING_RIGHT,
    BG_PROP_PADDING_BOTTOM, BG_PROP_PADDING_LEFT,
    BG_PROP_BORDER, BG_PROP_BORDER_WIDTH, BG_PROP_BORDER_COLOR,
    BG_PROP_BORDER_TOP_WIDTH, BG_PROP_BORDER_RIGHT_WIDTH,
    BG_PROP_BORDER_BOTTOM_WIDTH, BG_PROP_BORDER_LEFT_WIDTH,
    BG_PROP_BORDER_RADIUS, BG_PROP_BORDER_TOP_LEFT_RADIUS,
    BG_PROP_BORDER_TOP_RIGHT_RADIUS, BG_PROP_BORDER_BOTTOM_RIGHT_RADIUS,
    BG_PROP_BORDER_BOTTOM_LEFT_RADIUS,
    BG_PROP_BOX_SIZING, BG_PROP_OVERFLOW, BG_PROP_VISIBILITY,
    BG_PROP_OPACITY, BG_PROP_POINTER_EVENTS,
    BG_PROP_BACKGROUND, BG_PROP_BACKGROUND_COLOR,
    BG_PROP_BOX_SHADOW, BG_PROP_OUTLINE, BG_PROP_OUTLINE_WIDTH,
    BG_PROP_OUTLINE_COLOR,
    BG_PROP_COLOR, BG_PROP_FONT_SIZE, BG_PROP_FONT_WEIGHT, BG_PROP_FONT_STYLE,
    BG_PROP_LINE_HEIGHT, BG_PROP_LETTER_SPACING, BG_PROP_TEXT_ALIGN,
    BG_PROP_TEXT_DECORATION, BG_PROP_WHITE_SPACE, BG_PROP_TEXT_TRANSFORM,
    BG_PROP_FLEX, BG_PROP_FLEX_DIRECTION, BG_PROP_FLEX_WRAP,
    BG_PROP_JUSTIFY_CONTENT, BG_PROP_ALIGN_ITEMS, BG_PROP_ALIGN_SELF,
    BG_PROP_ALIGN_CONTENT, BG_PROP_FLEX_GROW, BG_PROP_FLEX_SHRINK,
    BG_PROP_FLEX_BASIS, BG_PROP_GAP, BG_PROP_ROW_GAP, BG_PROP_COLUMN_GAP,
    BG_PROP_ORDER, BG_PROP_GRID_TEMPLATE_COLUMNS,
    BG_PROP_TRANSFORM, BG_PROP_TRANSITION,
    BG_PROP_FONT_FAMILY, BG_PROP_CURSOR, BG_PROP_BORDER_STYLE,
    BG_PROP_LIST_STYLE, BG_PROP_TEXT_OVERFLOW, BG_PROP_CARET_COLOR,
    BG_PROP_SCROLLBAR_WIDTH, BG_PROP_ACCENT_COLOR,
    BG_PROP_COUNT
};

typedef struct lm_prop_name { const char* name; int prop; } lm_prop_name;

static const lm_prop_name lm_prop_names[] = {
    {"display", BG_PROP_DISPLAY}, {"position", BG_PROP_POSITION},
    {"top", BG_PROP_TOP}, {"right", BG_PROP_RIGHT}, {"bottom", BG_PROP_BOTTOM},
    {"left", BG_PROP_LEFT}, {"z-index", BG_PROP_Z_INDEX},
    {"width", BG_PROP_WIDTH}, {"height", BG_PROP_HEIGHT},
    {"min-width", BG_PROP_MIN_WIDTH}, {"min-height", BG_PROP_MIN_HEIGHT},
    {"max-width", BG_PROP_MAX_WIDTH}, {"max-height", BG_PROP_MAX_HEIGHT},
    {"margin", BG_PROP_MARGIN}, {"margin-top", BG_PROP_MARGIN_TOP},
    {"margin-right", BG_PROP_MARGIN_RIGHT}, {"margin-bottom", BG_PROP_MARGIN_BOTTOM},
    {"margin-left", BG_PROP_MARGIN_LEFT},
    {"padding", BG_PROP_PADDING}, {"padding-top", BG_PROP_PADDING_TOP},
    {"padding-right", BG_PROP_PADDING_RIGHT}, {"padding-bottom", BG_PROP_PADDING_BOTTOM},
    {"padding-left", BG_PROP_PADDING_LEFT},
    {"border", BG_PROP_BORDER}, {"border-width", BG_PROP_BORDER_WIDTH},
    {"border-color", BG_PROP_BORDER_COLOR},
    {"border-top-width", BG_PROP_BORDER_TOP_WIDTH},
    {"border-right-width", BG_PROP_BORDER_RIGHT_WIDTH},
    {"border-bottom-width", BG_PROP_BORDER_BOTTOM_WIDTH},
    {"border-left-width", BG_PROP_BORDER_LEFT_WIDTH},
    {"border-radius", BG_PROP_BORDER_RADIUS},
    {"border-top-left-radius", BG_PROP_BORDER_TOP_LEFT_RADIUS},
    {"border-top-right-radius", BG_PROP_BORDER_TOP_RIGHT_RADIUS},
    {"border-bottom-right-radius", BG_PROP_BORDER_BOTTOM_RIGHT_RADIUS},
    {"border-bottom-left-radius", BG_PROP_BORDER_BOTTOM_LEFT_RADIUS},
    {"box-sizing", BG_PROP_BOX_SIZING}, {"overflow", BG_PROP_OVERFLOW},
    {"visibility", BG_PROP_VISIBILITY}, {"opacity", BG_PROP_OPACITY},
    {"pointer-events", BG_PROP_POINTER_EVENTS},
    {"background", BG_PROP_BACKGROUND}, {"background-color", BG_PROP_BACKGROUND_COLOR},
    {"box-shadow", BG_PROP_BOX_SHADOW}, {"outline", BG_PROP_OUTLINE},
    {"outline-width", BG_PROP_OUTLINE_WIDTH}, {"outline-color", BG_PROP_OUTLINE_COLOR},
    {"color", BG_PROP_COLOR}, {"font-size", BG_PROP_FONT_SIZE},
    {"font-weight", BG_PROP_FONT_WEIGHT}, {"font-style", BG_PROP_FONT_STYLE},
    {"line-height", BG_PROP_LINE_HEIGHT}, {"letter-spacing", BG_PROP_LETTER_SPACING},
    {"text-align", BG_PROP_TEXT_ALIGN}, {"text-decoration", BG_PROP_TEXT_DECORATION},
    {"white-space", BG_PROP_WHITE_SPACE}, {"text-transform", BG_PROP_TEXT_TRANSFORM},
    {"flex", BG_PROP_FLEX}, {"flex-direction", BG_PROP_FLEX_DIRECTION},
    {"flex-wrap", BG_PROP_FLEX_WRAP}, {"justify-content", BG_PROP_JUSTIFY_CONTENT},
    {"align-items", BG_PROP_ALIGN_ITEMS}, {"align-self", BG_PROP_ALIGN_SELF},
    {"align-content", BG_PROP_ALIGN_CONTENT}, {"flex-grow", BG_PROP_FLEX_GROW},
    {"flex-shrink", BG_PROP_FLEX_SHRINK}, {"flex-basis", BG_PROP_FLEX_BASIS},
    {"gap", BG_PROP_GAP}, {"row-gap", BG_PROP_ROW_GAP},
    {"column-gap", BG_PROP_COLUMN_GAP}, {"order", BG_PROP_ORDER},
    {"grid-template-columns", BG_PROP_GRID_TEMPLATE_COLUMNS},
    {"transform", BG_PROP_TRANSFORM}, {"transition", BG_PROP_TRANSITION},
    {"font-family", BG_PROP_FONT_FAMILY}, {"cursor", BG_PROP_CURSOR},
    {"border-style", BG_PROP_BORDER_STYLE}, {"list-style", BG_PROP_LIST_STYLE},
    {"text-overflow", BG_PROP_TEXT_OVERFLOW}, {"caret-color", BG_PROP_CARET_COLOR},
    {"scrollbar-width", BG_PROP_SCROLLBAR_WIDTH}, {"accent-color", BG_PROP_ACCENT_COLOR}
};

static int lm_prop_by_name(const char* name) {
    for (int i = 0; i < BG_ARRAY_COUNT(lm_prop_names); i++) {
        if (lm_streq_(lm_prop_names[i].name, name)) return lm_prop_names[i].prop;
    }
    return BG_PROP_UNKNOWN;
}

/* ---- Color parsing ---------------------------------------------------- */
typedef struct lm_named_color { const char* name; uint32_t rgba; } lm_named_color;

#define BG_RGB(r, g, b) (((uint32_t)(r) << 24) | ((uint32_t)(g) << 16) | ((uint32_t)(b) << 8) | 255u)
#define BG_RGBA_(r, g, b, a) (((uint32_t)(r) << 24) | ((uint32_t)(g) << 16) | ((uint32_t)(b) << 8) | (uint32_t)(a))

static const lm_named_color lm_named_colors[] = {
    {"transparent", 0x00000000u}, {"black", BG_RGB(0,0,0)},
    {"white", BG_RGB(255,255,255)}, {"red", BG_RGB(239,68,68)},
    {"green", BG_RGB(34,197,94)}, {"blue", BG_RGB(59,130,246)},
    {"yellow", BG_RGB(250,204,21)}, {"orange", BG_RGB(249,115,22)},
    {"purple", BG_RGB(168,85,247)}, {"pink", BG_RGB(236,72,153)},
    {"gray", BG_RGB(107,114,128)}, {"grey", BG_RGB(107,114,128)},
    {"lightgray", BG_RGB(209,213,219)}, {"lightgrey", BG_RGB(209,213,219)},
    {"darkgray", BG_RGB(75,85,99)}, {"darkgrey", BG_RGB(75,85,99)},
    {"silver", BG_RGB(203,213,225)}, {"maroon", BG_RGB(127,29,29)},
    {"navy", BG_RGB(30,58,138)}, {"teal", BG_RGB(13,148,136)},
    {"olive", BG_RGB(132,204,22)}, {"lime", BG_RGB(163,230,53)},
    {"aqua", BG_RGB(6,182,212)}, {"cyan", BG_RGB(6,182,212)},
    {"magenta", BG_RGB(217,70,239)}, {"fuchsia", BG_RGB(217,70,239)},
    {"indigo", BG_RGB(99,102,241)}, {"violet", BG_RGB(139,92,246)},
    {"brown", BG_RGB(146,64,14)}, {"gold", BG_RGB(234,179,8)},
    {"coral", BG_RGB(251,113,133)}, {"crimson", BG_RGB(225,29,72)},
    {"salmon", BG_RGB(251,146,60)}, {"khaki", BG_RGB(202,138,4)},
    {"beige", BG_RGB(245,245,220)}, {"ivory", BG_RGB(255,255,240)},
    {"slategray", BG_RGB(100,116,139)}, {"slategrey", BG_RGB(100,116,139)},
    {"skyblue", BG_RGB(56,189,248)}, {"steelblue", BG_RGB(2,132,199)},
    {"royalblue", BG_RGB(37,99,235)}, {"tomato", BG_RGB(239,68,68)},
    {"turquoise", BG_RGB(45,212,191)}, {"plum", BG_RGB(192,132,252)},
    {"orchid", BG_RGB(217,70,239)}, {"lavender", BG_RGB(196,181,253)},
    {"rose", BG_RGB(244,63,94)}, {"emerald", BG_RGB(16,185,129)},
    {"amber", BG_RGB(245,158,11)}, {"slate", BG_RGB(71,85,105)},
    {"zinc", BG_RGB(113,113,122)}, {"neutral", BG_RGB(115,115,115)},
    {"stone", BG_RGB(120,113,108)}, {"currentcolor", 0xFFFFFFFFu}
};

static float lm_hue2rgb(float p, float q, float t) {
    if (t < 0.0f) t += 1.0f;
    if (t > 1.0f) t -= 1.0f;
    if (t < 1.0f / 6.0f) return p + (q - p) * 6.0f * t;
    if (t < 0.5f) return q;
    if (t < 2.0f / 3.0f) return p + (q - p) * (2.0f / 3.0f - t) * 6.0f;
    return p;
}
static lm_rgba lm_hsl_to_rgb(float h, float s, float l, float a) {
    h = lm_fmodf(h, 360.0f);
    if (h < 0.0f) h += 360.0f;
    h /= 360.0f;
    s = lm_clampf(s, 0.0f, 1.0f);
    l = lm_clampf(l, 0.0f, 1.0f);
    lm_rgba out;
    if (s <= 0.0f) {
        out.r = out.g = out.b = (uint8_t)lm_iround(l * 255.0f);
        out.a = (uint8_t)lm_iround(a * 255.0f);
        return out;
    }
    float q = l < 0.5f ? l * (1.0f + s) : l + s - l * s;
    float p = 2.0f * l - q;
    out.r = (uint8_t)lm_iround(lm_hue2rgb(p, q, h + 1.0f / 3.0f) * 255.0f);
    out.g = (uint8_t)lm_iround(lm_hue2rgb(p, q, h) * 255.0f);
    out.b = (uint8_t)lm_iround(lm_hue2rgb(p, q, h - 1.0f / 3.0f) * 255.0f);
    out.a = (uint8_t)lm_iround(a * 255.0f);
    return out;
}

static int lm_parse_color(const char* s, lm_rgba* out) {
    while (lm_is_space((unsigned char)*s)) s++;
    if (*s == '#') {
        s++;
        int vals[8];
        int n = 0;
        while (*s && n < 8) {
            int c = (unsigned char)*s;
            int d;
            if (c >= '0' && c <= '9') d = c - '0';
            else if (c >= 'a' && c <= 'f') d = 10 + c - 'a';
            else if (c >= 'A' && c <= 'F') d = 10 + c - 'A';
            else break;
            vals[n++] = d;
            s++;
        }
        if (n == 3) {
            *out = lm_rgba_make(vals[0] * 17, vals[1] * 17, vals[2] * 17, 255);
            return 1;
        }
        if (n == 4) {
            *out = lm_rgba_make(vals[0] * 17, vals[1] * 17, vals[2] * 17, vals[3] * 17);
            return 1;
        }
        if (n == 6) {
            *out = lm_rgba_make(vals[0] * 16 + vals[1], vals[2] * 16 + vals[3],
                                vals[4] * 16 + vals[5], 255);
            return 1;
        }
        if (n == 8) {
            *out = lm_rgba_make(vals[0] * 16 + vals[1], vals[2] * 16 + vals[3],
                                vals[4] * 16 + vals[5], vals[6] * 16 + vals[7]);
            return 1;
        }
        return 0;
    }
    if (lm_startswith_(s, "rgb(") || lm_startswith_(s, "rgba(")) {
        s += 4;
        if (*s == 'a') s++;
        float v[4] = {0, 0, 0, 1};
        int idx = 0;
        int percent = 0;
        while (*s && *s != ')' && idx < 4) {
            while (*s && (lm_is_space((unsigned char)*s) || *s == ',')) s++;
            if (*s == ')') break;
            const char* end = NULL;
            float num = lm_atof_(s, &end);
            int is_pct = 0;
            if (end && *end == '%') { is_pct = 1; end++; }
            if (idx < 3 && is_pct) num = num * 2.55f;
            if (idx == 3) {
                if (is_pct) num /= 100.0f;
            }
            v[idx++] = num;
            s = end ? end : s + 1;
            percent = percent;
        }
        *out = lm_rgba_make((int)v[0], (int)v[1], (int)v[2], (int)(v[3] * 255.0f));
        return 1;
    }
    if (lm_startswith_(s, "hsl(") || lm_startswith_(s, "hsla(")) {
        s += 4;
        if (*s == 'a') s++;
        float v[4] = {0, 0, 0, 1};
        int idx = 0;
        while (*s && *s != ')' && idx < 4) {
            while (*s && (lm_is_space((unsigned char)*s) || *s == ',')) s++;
            if (*s == ')') break;
            const char* end = NULL;
            float num = lm_atof_(s, &end);
            if (end && *end == '%') {
                if (idx == 1 || idx == 2) num /= 100.0f;
                if (idx == 3) num /= 100.0f;
                end++;
            }
            v[idx++] = num;
            s = end ? end : s + 1;
        }
        *out = lm_hsl_to_rgb(v[0], v[1], v[2], v[3]);
        return 1;
    }
    /* named colors */
    char name[32];
    int n = 0;
    while (s[n] && (lm_is_alpha((unsigned char)s[n]) || lm_is_digit((unsigned char)s[n])) &&
           n < 31) {
        name[n] = (char)lm_tolower_((unsigned char)s[n]);
        n++;
    }
    name[n] = 0;
    for (int i = 0; i < BG_ARRAY_COUNT(lm_named_colors); i++) {
        if (lm_streq_(lm_named_colors[i].name, name)) {
            *out = lm_rgba_unpack(lm_named_colors[i].rgba);
            return 1;
        }
    }
    return 0;
}

/* ---- Numbers / lengths ------------------------------------------------ */
static int lm_parse_len(const char* s, lm_len* out) {
    while (lm_is_space((unsigned char)*s)) s++;
    if (lm_strne_(s, "auto", 4)) {
        *out = lm_len_auto();
        return 1;
    }
    int negative = 0;
    if (*s == '-') { negative = 1; s++; }
    else if (*s == '+') s++;
    if (!lm_is_digit((unsigned char)*s) && *s != '.') return 0;
    const char* end = NULL;
    float v = lm_atof_(s, &end);
    if (negative) v = -v;
    s = end ? end : s;
    while (lm_is_space((unsigned char)*s)) s++;
    uint8_t unit = BG_UNIT_PX;
    if (*s == '%') { unit = BG_UNIT_PCT; s++; }
    else if (s[0] == 'p' && s[1] == 'x') { unit = BG_UNIT_PX; s += 2; }
    else if (s[0] == 'e' && s[1] == 'm') { unit = BG_UNIT_EM; s += 2; }
    else if (s[0] == 'r' && s[1] == 'e' && s[2] == 'm') { unit = BG_UNIT_EM; s += 3; }
    else if (s[0] == 'v' && s[1] == 'w') { unit = BG_UNIT_VW; s += 2; }
    else if (s[0] == 'v' && s[1] == 'h') { unit = BG_UNIT_VH; s += 2; }
    else if (s[0] == 'f' && s[1] == 'r') { unit = BG_UNIT_FR; s += 2; }
    else if (s[0] == 'd' && s[1] == 'e' && s[2] == 'g') { unit = BG_UNIT_PX; s += 3; }
    out->v = v;
    out->unit = unit;
    return 1;
}

static float lm_parse_number_simple(const char* s) {
    return lm_atof_(s, NULL);
}

static int lm_parse_number(const char* s, float* out) {
    while (lm_is_space((unsigned char)*s)) s++;
    if (!lm_is_digit((unsigned char)*s) && *s != '-' && *s != '.' && *s != '+') return 0;
    const char* end = NULL;
    float v = lm_atof_(s, &end);
    if (end && (*end == '%')) {
        /* percentage numbers treated as 0..1 (used for opacity/flex) */
        v /= 100.0f;
    }
    *out = v;
    return 1;
}

/* ---- Variable substitution -------------------------------------------- */
static const char* lm_lookup_var(lm_ctx* c, const char* name, int len, char* buf, int cap) {
    for (int i = c->var_count - 1; i >= 0; i--) {
        if ((int)lm_strlen_(c->vars[i].name) == len &&
            lm_strne_(c->vars[i].name, name, (size_t)len)) {
            lm_strlcpy_(buf, c->vars[i].value, (size_t)cap);
            return buf;
        }
    }
    return NULL;
}

static void lm_substitute_vars(lm_ctx* c, const char* in, char* out, int cap, int depth) {
    int o = 0;
    int i = 0;
    if (depth > 6) depth = 6;
    while (in[i] && o < cap - 1) {
        if (in[i] == 'v' && in[i + 1] == 'a' && in[i + 2] == 'r' && in[i + 3] == '(') {
            int j = i + 4;
            char name[64];
            int n = 0;
            while (in[j] && in[j] != ')' && in[j] != ',' && n < 63) name[n++] = in[j++];
            name[n] = 0;
            char* trimmed = lm_trim(name);
            int end = j;
            while (in[end] && in[end] != ')') end++;
            char value[256];
            const char* found = NULL;
            if (depth < 6) {
                found = lm_lookup_var(c, trimmed, (int)lm_strlen_(trimmed), value, sizeof(value));
            }
            if (found) {
                char expanded[256];
                lm_substitute_vars(c, found, expanded, sizeof(expanded), depth + 1);
                int k = 0;
                while (expanded[k] && o < cap - 1) out[o++] = expanded[k++];
            } else if (in[j] == ',') {
                /* fallback value */
                int k = j + 1;
                while (in[k] && in[k] != ')' && o < cap - 1) out[o++] = in[k++];
            }
            i = end + 1;
            continue;
        }
        out[o++] = in[i++];
    }
    out[o] = 0;
}

/* ---- Gradient / shadow / transform / transition parsing --------------- */
static int lm_split_top(const char* s, char sep, char out[][128], int max_parts) {
    int parts = 0;
    int depth = 0;
    int n = 0;
    for (int i = 0; s[i] && parts < max_parts; i++) {
        char ch = s[i];
        if (ch == '(') depth++;
        else if (ch == ')') depth--;
        if (ch == sep && depth <= 0) {
            out[parts][n] = 0;
            parts++;
            n = 0;
            continue;
        }
        if (n < 127) out[parts][n++] = ch;
    }
    out[parts][n] = 0;
    parts++;
    return parts;
}

static int lm_parse_gradient(const char* value, lm_gradient* g) {
    int linear = lm_startswith_(value, "linear-gradient");
    int radial = lm_startswith_(value, "radial-gradient");
    if (!linear && !radial) return 0;
    const char* open = lm_strstr_(value, "(");
    const char* close = NULL;
    if (!open) return 0;
    int depth = 0;
    for (const char* p = open; *p; p++) {
        if (*p == '(') depth++;
        else if (*p == ')') { depth--; if (depth == 0) { close = p; break; } }
    }
    if (!close) return 0;
    char inside[256];
    int n = (int)(close - open - 1);
    if (n > 255) n = 255;
    lm_memcpy_(inside, open + 1, (size_t)n);
    inside[n] = 0;
    char parts[6][128];
    int count = lm_split_top(inside, ',', parts, 6);
    lm_memset_(g, 0, sizeof(*g));
    g->on = 1;
    g->radial = (uint8_t)radial;
    g->angle = 180.0f;
    g->cx = 0.5f;
    g->cy = 0.5f;
    int color_index = 0;
    int first_color = -1;
    for (int i = 0; i < count; i++) {
        char* tok = lm_trim(parts[i]);
        if (!*tok) continue;
        if (i == 0 && linear) {
            if (lm_strstr_(tok, "deg")) {
                g->angle = lm_parse_number_simple(tok);
                continue;
            }
            if (lm_strstr_(tok, "to ")) {
                if (lm_strstr_(tok, "top right")) g->angle = 45;
                else if (lm_strstr_(tok, "bottom right")) g->angle = 135;
                else if (lm_strstr_(tok, "bottom left")) g->angle = 225;
                else if (lm_strstr_(tok, "top left")) g->angle = 315;
                else if (lm_strstr_(tok, "top")) g->angle = 0;
                else if (lm_strstr_(tok, "bottom")) g->angle = 180;
                else if (lm_strstr_(tok, "left")) g->angle = 270;
                else if (lm_strstr_(tok, "right")) g->angle = 90;
                continue;
            }
            if (lm_strstr_(tok, "turn")) {
                g->angle = lm_parse_number_simple(tok) * 360.0f;
                continue;
            }
        }
        if (i == 0 && radial) {
            if (lm_strstr_(tok, "at ")) {
                const char* at = lm_strstr_(tok, "at ");
                at += 3;
                char buf[128];
                lm_strlcpy_(buf, at, sizeof(buf));
                char* sp = (char*)lm_strstr_(buf, " ");
                if (sp) *sp = 0;
                g->cx = lm_parse_number_simple(buf) / 100.0f;
                if (sp) g->cy = lm_parse_number_simple(sp + 1) / 100.0f;
                continue;
            }
        }
        lm_rgba col;
        if (lm_parse_color(tok, &col)) {
            if (first_color < 0) { g->c0 = col; first_color = 0; }
            else if (color_index == 0) { g->c1 = col; color_index = 1; }
        }
    }
    if (first_color < 0) {
        g->on = 0;
        return 0;
    }
    if (color_index == 0) g->c1 = g->c0;
    return 1;
}

static int lm_parse_shadow(const char* value, lm_shadow* out) {
    while (lm_is_space((unsigned char)*value)) value++;
    lm_memset_(out, 0, sizeof(*out));
    if (lm_strne_(value, "none", 4)) return 1;
    float nums[6];
    int count = 0;
    lm_rgba color = lm_rgba_make(15, 23, 42, 60);
    const char* p = value;
    while (*p) {
        while (lm_is_space((unsigned char)*p) || *p == ',') p++;
        if (!*p) break;
        if ((*p >= '0' && *p <= '9') || *p == '-' || *p == '.' ||
            (*p == '+' )) {
            const char* end = NULL;
            float v = lm_atof_(p, &end);
            p = end;
            while (lm_is_space((unsigned char)*p)) p++;
            if (p[0] == 'p' && p[1] == 'x') p += 2;
            else if (p[0] == 'e' && p[1] == 'm') { v *= 14.0f; p += 2; }
            else if (*p == '%') { p++; }
            if (count < 6) nums[count++] = v;
        } else if (lm_parse_color(p, &color)) {
            while (*p && *p != ' ' && *p != ',') p++;
            if (*p == ' ') {
                /* skip remaining rgb() color fragment */
                int depth = 0;
                const char* q = p;
                (void)q;
                while (*p && *p != ',') p++;
            }
        } else {
            p++;
        }
    }
    if (count == 0) return 0;
    out->on = 1;
    out->x = nums[0];
    out->y = count > 1 ? nums[1] : 0.0f;
    out->blur = count > 2 ? nums[2] : 0.0f;
    out->spread = count > 3 ? nums[3] : 0.0f;
    out->color = color;
    return 1;
}

static int lm_parse_transform(const char* value, lm_style* st) {
    const char* p = value;
    while (*p) {
        while (*p && (lm_is_space((unsigned char)*p) || *p == ',')) p++;
        if (!*p) break;
        if (lm_startswith_(p, "translateX(")) {
            st->tx = lm_parse_number_simple(p + 11);
            p = lm_strstr_(p, ")");
            if (!p) break;
            p++;
        } else if (lm_startswith_(p, "translateY(")) {
            st->ty = lm_parse_number_simple(p + 11);
            p = lm_strstr_(p, ")");
            if (!p) break;
            p++;
        } else if (lm_startswith_(p, "translate(")) {
            const char* q = p + 10;
            st->tx = lm_parse_number_simple(q);
            const char* comma = lm_strstr_(q, ",");
            if (comma) st->ty = lm_parse_number_simple(comma + 1);
            p = lm_strstr_(p, ")");
            if (!p) break;
            p++;
        } else if (lm_startswith_(p, "scaleX(")) {
            st->scale_x = lm_parse_number_simple(p + 7);
            p = lm_strstr_(p, ")");
            if (!p) break;
            p++;
        } else if (lm_startswith_(p, "scaleY(")) {
            st->scale_y = lm_parse_number_simple(p + 7);
            p = lm_strstr_(p, ")");
            if (!p) break;
            p++;
        } else if (lm_startswith_(p, "scale(")) {
            const char* q = p + 6;
            float s = lm_parse_number_simple(q);
            st->scale_x = s;
            st->scale_y = s;
            const char* comma = lm_strstr_(q, ",");
            if (comma) st->scale_y = lm_parse_number_simple(comma + 1);
            p = lm_strstr_(p, ")");
            if (!p) break;
            p++;
        } else if (lm_startswith_(p, "rotate(")) {
            st->rotate = lm_parse_number_simple(p + 7);
            p = lm_strstr_(p, ")");
            if (!p) break;
            p++;
        } else if (lm_startswith_(p, "none")) {
            st->tx = st->ty = 0;
            st->scale_x = st->scale_y = 1.0f;
            st->rotate = 0;
            p += 4;
        } else {
            p++;
        }
    }
    return 1;
}

static int lm_parse_transition(const char* value, lm_style* st) {
    float dur = 0.0f;
    uint16_t mask = 0;
    uint8_t ease = BG_EASE_OUT;
    char parts[8][128];
    int count = lm_split_top(value, ',', parts, 8);
    for (int i = 0; i < count; i++) {
        char* tok = lm_trim(parts[i]);
        char* p = tok;
        while (*p) {
            while (*p && lm_is_space((unsigned char)*p)) p++;
            if (!*p) break;
            int start = 0;
            char word[64];
            start = 0;
            while (*p && !lm_is_space((unsigned char)*p)) {
                if (start < 63) word[start++] = *p;
                p++;
            }
            word[start] = 0;
            if (lm_strstr_(word, "ms")) {
                dur = lm_parse_number_simple(word) / 1000.0f;
            } else if (lm_strstr_(word, "s") && lm_strstr_(word, "e") == NULL &&
                       lm_is_digit((unsigned char)word[0])) {
                dur = lm_parse_number_simple(word);
            } else if (lm_streq_(word, "linear")) {
                ease = BG_EASE_LINEAR;
            } else if (lm_streq_(word, "ease-in")) {
                ease = BG_EASE_IN;
            } else if (lm_streq_(word, "ease-out")) {
                ease = BG_EASE_OUT;
            } else if (lm_streq_(word, "ease-in-out") || lm_streq_(word, "ease")) {
                ease = BG_EASE_IN_OUT;
            } else if (lm_streq_(word, "all")) {
                mask |= 0xFFFF;
            } else if (lm_streq_(word, "opacity")) {
                mask |= BG_TRANS_OPACITY;
            } else if (lm_streq_(word, "background") || lm_streq_(word, "background-color")) {
                mask |= BG_TRANS_BG;
            } else if (lm_streq_(word, "color")) {
                mask |= BG_TRANS_FG;
            } else if (lm_strstr_(word, "border")) {
                mask |= BG_TRANS_BORDER;
            } else if (lm_strstr_(word, "radius")) {
                mask |= BG_TRANS_RADIUS;
            } else if (lm_streq_(word, "transform")) {
                mask |= BG_TRANS_TRANSFORM;
            } else if (lm_streq_(word, "box-shadow")) {
                mask |= BG_TRANS_SHADOW;
            }
        }
    }
    st->trans_dur = dur;
    st->trans_ease = ease;
    st->trans_props = mask ? mask : (uint16_t)0xFFFF;
    return 1;
}

/* ---- Declaration application ------------------------------------------ */
static void lm_style_set_sides_1(lm_len out[4], const lm_len* vals, int n) {
    if (n <= 0) return;
    if (n == 1) { out[0] = out[1] = out[2] = out[3] = vals[0]; }
    else if (n == 2) { out[0] = out[2] = vals[0]; out[1] = out[3] = vals[1]; }
    else if (n == 3) { out[0] = vals[0]; out[1] = out[3] = vals[1]; out[2] = vals[2]; }
    else { out[0] = vals[0]; out[1] = vals[1]; out[2] = vals[2]; out[3] = vals[3]; }
}

static int lm_parse_side_lens(const char* value, lm_len out[4]) {
    lm_len vals[4];
    int n = 0;
    const char* p = value;
    while (*p && n < 4) {
        while (lm_is_space((unsigned char)*p)) p++;
        if (!*p) break;
        lm_len l;
        if (!lm_parse_len(p, &l)) break;
        vals[n++] = l;
        while (*p && !lm_is_space((unsigned char)*p) && *p != ',') p++;
        if (*p == ',') p++;
    }
    if (n == 0) return 0;
    lm_style_set_sides_1(out, vals, n);
    return 1;
}

static int lm_parse_side_floats(const char* value, float out[4]) {
    float vals[4];
    int n = 0;
    const char* p = value;
    while (*p && n < 4) {
        while (lm_is_space((unsigned char)*p)) p++;
        if (!*p) break;
        if (!((*p >= '0' && *p <= '9') || *p == '-' || *p == '.')) break;
        const char* end = NULL;
        float v = lm_atof_(p, &end);
        p = end ? end : p + 1;
        while (lm_is_space((unsigned char)*p)) p++;
        if (p[0] == 'p' && p[1] == 'x') p += 2;
        else if (p[0] == 'e' && p[1] == 'm') { v *= 14.0f; p += 2; }
        if (n < 4) vals[n++] = v;
    }
    if (n == 0) return 0;
    if (n == 1) { out[0] = out[1] = out[2] = out[3] = vals[0]; }
    else if (n == 2) { out[0] = out[2] = vals[0]; out[1] = out[3] = vals[1]; }
    else if (n == 3) { out[0] = vals[0]; out[1] = out[3] = vals[1]; out[2] = vals[2]; }
    else { out[0] = vals[0]; out[1] = vals[1]; out[2] = vals[2]; out[3] = vals[3]; }
    return 1;
}

static uint8_t lm_display_from(const char* v) {
    if (lm_streq_(v, "block")) return BG_DISPLAY_BLOCK;
    if (lm_streq_(v, "inline")) return BG_DISPLAY_INLINE;
    if (lm_streq_(v, "inline-block")) return BG_DISPLAY_INLINE_BLOCK;
    if (lm_streq_(v, "flex")) return BG_DISPLAY_FLEX;
    if (lm_streq_(v, "grid")) return BG_DISPLAY_GRID;
    if (lm_streq_(v, "none")) return BG_DISPLAY_NONE;
    return BG_DISPLAY_BLOCK;
}
static uint8_t lm_align_from(const char* v) {
    if (lm_streq_(v, "flex-start") || lm_streq_(v, "start")) return BG_ALIGN_START;
    if (lm_streq_(v, "flex-end") || lm_streq_(v, "end")) return BG_ALIGN_END;
    if (lm_streq_(v, "center")) return BG_ALIGN_CENTER;
    if (lm_streq_(v, "baseline")) return BG_ALIGN_BASELINE;
    if (lm_streq_(v, "space-between")) return BG_ALIGN_SPACE_BETWEEN;
    if (lm_streq_(v, "space-around")) return BG_ALIGN_SPACE_AROUND;
    if (lm_streq_(v, "space-evenly")) return BG_ALIGN_SPACE_EVENLY;
    return BG_ALIGN_STRETCH;
}

static void lm_style_apply(lm_ctx* c, lm_style* st, int prop, const char* raw, int depth) {
    char value[512];
    if (depth > 4) return;
    lm_substitute_vars(c, raw, value, sizeof(value), 0);
    const char* v = lm_trim(value);
    if (!*v) return;
    switch (prop) {
    case BG_PROP_DISPLAY: st->display = lm_display_from(v); break;
    case BG_PROP_POSITION:
        if (lm_streq_(v, "relative")) st->position = BG_POS_RELATIVE;
        else if (lm_streq_(v, "absolute")) st->position = BG_POS_ABSOLUTE;
        else if (lm_streq_(v, "fixed")) st->position = BG_POS_FIXED;
        else st->position = BG_POS_STATIC;
        break;
    case BG_PROP_TOP: lm_parse_len(v, &st->top); break;
    case BG_PROP_RIGHT: lm_parse_len(v, &st->right); break;
    case BG_PROP_BOTTOM: lm_parse_len(v, &st->bottom); break;
    case BG_PROP_LEFT: lm_parse_len(v, &st->left); break;
    case BG_PROP_Z_INDEX: st->z_index = (int16_t)lm_atoi_(v); break;
    case BG_PROP_WIDTH: lm_parse_len(v, &st->width); break;
    case BG_PROP_HEIGHT: lm_parse_len(v, &st->height); break;
    case BG_PROP_MIN_WIDTH: lm_parse_len(v, &st->min_w); break;
    case BG_PROP_MIN_HEIGHT: lm_parse_len(v, &st->min_h); break;
    case BG_PROP_MAX_WIDTH: lm_parse_len(v, &st->max_w); break;
    case BG_PROP_MAX_HEIGHT: lm_parse_len(v, &st->max_h); break;
    case BG_PROP_MARGIN: lm_parse_side_lens(v, st->margin); break;
    case BG_PROP_MARGIN_TOP: lm_parse_len(v, &st->margin[0]); break;
    case BG_PROP_MARGIN_RIGHT: lm_parse_len(v, &st->margin[1]); break;
    case BG_PROP_MARGIN_BOTTOM: lm_parse_len(v, &st->margin[2]); break;
    case BG_PROP_MARGIN_LEFT: lm_parse_len(v, &st->margin[3]); break;
    case BG_PROP_PADDING: lm_parse_side_lens(v, st->padding); break;
    case BG_PROP_PADDING_TOP: lm_parse_len(v, &st->padding[0]); break;
    case BG_PROP_PADDING_RIGHT: lm_parse_len(v, &st->padding[1]); break;
    case BG_PROP_PADDING_BOTTOM: lm_parse_len(v, &st->padding[2]); break;
    case BG_PROP_PADDING_LEFT: lm_parse_len(v, &st->padding[3]); break;
    case BG_PROP_BORDER:
    case BG_PROP_OUTLINE: {
        float w = 0.0f;
        lm_rgba col = st->border_color;
        int has_color = 0;
        const char* p = v;
        while (*p) {
            while (lm_is_space((unsigned char)*p)) p++;
            if (!*p) break;
            if ((*p >= '0' && *p <= '9') || *p == '.') {
                float f = lm_parse_number_simple(p);
                w = f;
                while (*p && !lm_is_space((unsigned char)*p)) p++;
            } else {
                lm_rgba c2;
                if (lm_parse_color(p, &c2)) {
                    col = c2;
                    has_color = 1;
                    while (*p && !lm_is_space((unsigned char)*p)) p++;
                } else {
                    p++;
                }
            }
        }
        if (prop == BG_PROP_OUTLINE) {
            st->outline_w = w;
            st->outline_color = has_color ? col : st->outline_color;
        } else {
            st->border_w[0] = st->border_w[1] = st->border_w[2] = st->border_w[3] = w;
            st->border_color = has_color ? col : st->border_color;
        }
        break;
    }
    case BG_PROP_BORDER_WIDTH: {
        float w[4];
        if (lm_parse_side_floats(v, w)) {
            st->border_w[0] = w[0]; st->border_w[1] = w[1];
            st->border_w[2] = w[2]; st->border_w[3] = w[3];
        }
        break;
    }
    case BG_PROP_BORDER_TOP_WIDTH: st->border_w[0] = lm_parse_number_simple(v); break;
    case BG_PROP_BORDER_RIGHT_WIDTH: st->border_w[1] = lm_parse_number_simple(v); break;
    case BG_PROP_BORDER_BOTTOM_WIDTH: st->border_w[2] = lm_parse_number_simple(v); break;
    case BG_PROP_BORDER_LEFT_WIDTH: st->border_w[3] = lm_parse_number_simple(v); break;
    case BG_PROP_BORDER_COLOR: {
        lm_rgba col;
        if (lm_parse_color(v, &col)) st->border_color = col;
        break;
    }
    case BG_PROP_BORDER_RADIUS: {
        lm_len radii[4];
        if (lm_parse_side_lens(v, radii)) {
            for (int i = 0; i < 4; i++) {
                st->radius[i] = radii[i].unit == BG_UNIT_PCT ? radii[i].v : radii[i].v;
            }
        }
        break;
    }
    case BG_PROP_BORDER_TOP_LEFT_RADIUS: st->radius[0] = lm_parse_number_simple(v); break;
    case BG_PROP_BORDER_TOP_RIGHT_RADIUS: st->radius[1] = lm_parse_number_simple(v); break;
    case BG_PROP_BORDER_BOTTOM_RIGHT_RADIUS: st->radius[2] = lm_parse_number_simple(v); break;
    case BG_PROP_BORDER_BOTTOM_LEFT_RADIUS: st->radius[3] = lm_parse_number_simple(v); break;
    case BG_PROP_BOX_SIZING:
        st->box_sizing = lm_streq_(v, "border-box") ? 1 : 0;
        break;
    case BG_PROP_OVERFLOW:
        if (lm_streq_(v, "hidden")) st->overflow = BG_OVERFLOW_HIDDEN;
        else if (lm_streq_(v, "auto")) st->overflow = BG_OVERFLOW_AUTO;
        else if (lm_streq_(v, "scroll")) st->overflow = BG_OVERFLOW_SCROLL;
        else st->overflow = BG_OVERFLOW_VISIBLE;
        break;
    case BG_PROP_VISIBILITY:
        st->visibility = lm_streq_(v, "hidden") ? 1 : 0;
        break;
    case BG_PROP_OPACITY: {
        float f;
        if (lm_parse_number(v, &f)) st->opacity = lm_clampf(f, 0.0f, 1.0f);
        break;
    }
    case BG_PROP_POINTER_EVENTS:
        st->pointer_events = lm_streq_(v, "none") ? 1 : 0;
        break;
    case BG_PROP_BACKGROUND:
        if (lm_strstr_(v, "gradient(")) {
            lm_parse_gradient(v, &st->gradient);
        } else {
            lm_rgba col;
            if (lm_parse_color(v, &col)) st->lm_color = col;
        }
        break;
    case BG_PROP_BACKGROUND_COLOR: {
        lm_rgba col;
        if (lm_parse_color(v, &col)) st->lm_color = col;
        break;
    }
    case BG_PROP_BOX_SHADOW: lm_parse_shadow(v, &st->shadow); break;
    case BG_PROP_OUTLINE_WIDTH: st->outline_w = lm_parse_number_simple(v); break;
    case BG_PROP_OUTLINE_COLOR: {
        lm_rgba col;
        if (lm_parse_color(v, &col)) st->outline_color = col;
        break;
    }
    case BG_PROP_COLOR: {
        lm_rgba col;
        if (lm_parse_color(v, &col)) st->color = col;
        break;
    }
    case BG_PROP_FONT_SIZE: {
        lm_len l;
        if (lm_parse_len(v, &l)) {
            st->font_size = l.v;
            if (l.unit == BG_UNIT_PCT) st->font_size_unit = 2;
            else if (l.unit == BG_UNIT_EM) st->font_size_unit = 1;
            else if (l.unit == BG_UNIT_VW) { st->font_size_unit = 3; }
            else if (l.unit == BG_UNIT_VH) { st->font_size_unit = 4; }
            else st->font_size_unit = 0;
        }
        break;
    }
    case BG_PROP_FONT_WEIGHT:
        st->bold = (lm_streq_(v, "bold") || lm_streq_(v, "bolder") ||
                    lm_atoi_(v) >= 600) ? 1 : 0;
        break;
    case BG_PROP_FONT_STYLE: st->italic = lm_streq_(v, "italic") ? 1 : 0; break;
    case BG_PROP_LINE_HEIGHT:
        if (lm_streq_(v, "normal")) {
            st->line_height = 1.4f;
            st->line_height_px = 0.0f;
        } else {
            const char* end = NULL;
            float f = lm_atof_(v, &end);
            if (end && (*end == 'p' && end[1] == 'x')) {
                st->line_height_px = f;
            } else if (end && *end == '%') {
                st->line_height = f / 100.0f;
                st->line_height_px = 0.0f;
            } else if (end && (*end == 'e' && end[1] == 'm')) {
                st->line_height = f;
                st->line_height_px = 0.0f;
            } else {
                st->line_height = f;
                st->line_height_px = 0.0f;
            }
        }
        break;
    case BG_PROP_LETTER_SPACING: {
        lm_len l;
        if (lm_parse_len(v, &l)) {
            st->letter_spacing = l.v;
            st->letter_spacing_unit = (l.unit == BG_UNIT_EM) ? 1 : 0;
        }
        break;
    }
    case BG_PROP_TEXT_ALIGN:
        if (lm_streq_(v, "center")) st->text_align = BG_TEXT_CENTER;
        else if (lm_streq_(v, "right") || lm_streq_(v, "end")) st->text_align = BG_TEXT_RIGHT;
        else if (lm_streq_(v, "justify")) st->text_align = BG_TEXT_JUSTIFY;
        else st->text_align = BG_TEXT_LEFT;
        break;
    case BG_PROP_TEXT_DECORATION:
        st->underline = lm_strstr_(v, "underline") != NULL;
        st->strike = lm_strstr_(v, "line-through") != NULL;
        break;
    case BG_PROP_WHITE_SPACE:
        if (lm_streq_(v, "nowrap")) st->white_space = BG_WS_NOWRAP;
        else if (lm_streq_(v, "pre")) st->white_space = BG_WS_PRE;
        else if (lm_streq_(v, "pre-wrap")) st->white_space = BG_WS_PRE_WRAP;
        else st->white_space = BG_WS_NORMAL;
        break;
    case BG_PROP_TEXT_TRANSFORM:
        if (lm_streq_(v, "uppercase")) st->text_transform = BG_TT_UPPER;
        else if (lm_streq_(v, "lowercase")) st->text_transform = BG_TT_LOWER;
        else if (lm_streq_(v, "capitalize")) st->text_transform = BG_TT_CAPITALIZE;
        else st->text_transform = BG_TT_NONE;
        break;
    case BG_PROP_FLEX: {
        float nums[3];
        int n = 0;
        int auto_basis = 0;
        const char* p = v;
        while (*p && n < 3) {
            while (lm_is_space((unsigned char)*p)) p++;
            if (!*p) break;
            if (lm_strne_(p, "auto", 4)) { auto_basis = 1; p += 4; nums[n++] = 0.0f; continue; }
            if (lm_strne_(p, "none", 4)) {
                st->flex_grow = 0; st->flex_shrink = 0; st->flex_basis = lm_len_auto();
                p += 4;
                n = 3;
                break;
            }
            lm_len l;
            if (lm_parse_len(p, &l)) {
                nums[n++] = l.v;
                if (l.unit != BG_UNIT_PX) auto_basis = 1;
                while (*p && !lm_is_space((unsigned char)*p)) p++;
            } else { p++; }
        }
        if (n >= 1) st->flex_grow = nums[0];
        if (n >= 2) st->flex_shrink = nums[1];
        if (n >= 3 || auto_basis) {
            st->flex_basis = auto_basis ? lm_len_auto() : lm_len_make(nums[2], BG_UNIT_PX);
        }
        break;
    }
    case BG_PROP_FLEX_DIRECTION:
        if (lm_streq_(v, "column")) st->flex_dir = BG_FLEX_COLUMN;
        else if (lm_streq_(v, "row-reverse")) st->flex_dir = BG_FLEX_ROW_REVERSE;
        else if (lm_streq_(v, "column-reverse")) st->flex_dir = BG_FLEX_COLUMN_REVERSE;
        else st->flex_dir = BG_FLEX_ROW;
        break;
    case BG_PROP_FLEX_WRAP:
        if (lm_streq_(v, "wrap")) st->flex_wrap = BG_WRAP_WRAP;
        else if (lm_streq_(v, "wrap-reverse")) st->flex_wrap = BG_WRAP_WRAP_REVERSE;
        else st->flex_wrap = BG_WRAP_NOWRAP;
        break;
    case BG_PROP_JUSTIFY_CONTENT: st->justify = lm_align_from(v); break;
    case BG_PROP_ALIGN_ITEMS: st->align_items = lm_align_from(v); break;
    case BG_PROP_ALIGN_SELF: st->align_self = lm_align_from(v); break;
    case BG_PROP_ALIGN_CONTENT: st->align_content = lm_align_from(v); break;
    case BG_PROP_FLEX_GROW: {
        float f = 1.0f;
        lm_parse_number(v, &f);
        st->flex_grow = f;
        break;
    }
    case BG_PROP_FLEX_SHRINK: {
        float f = 1.0f;
        lm_parse_number(v, &f);
        st->flex_shrink = f;
        break;
    }
    case BG_PROP_FLEX_BASIS: {
        lm_len l;
        if (lm_parse_len(v, &l)) st->flex_basis = l;
        break;
    }
    case BG_PROP_GAP: {
        lm_len a, b;
        const char* p = v;
        if (lm_parse_len(p, &a)) {
            while (*p && !lm_is_space((unsigned char)*p)) p++;
            if (lm_parse_len(p, &b)) { st->gap = a; st->gap_cross = b; }
            else { st->gap = st->gap_cross = a; }
        }
        break;
    }
    case BG_PROP_ROW_GAP: lm_parse_len(v, &st->gap); break;
    case BG_PROP_COLUMN_GAP: lm_parse_len(v, &st->gap_cross); break;
    case BG_PROP_ORDER: st->order = (int16_t)lm_atoi_(v); break;
    case BG_PROP_GRID_TEMPLATE_COLUMNS:
        st->grid_template = lm_arena_strdup(&c->mem, v);
        break;
    case BG_PROP_TRANSFORM: lm_parse_transform(v, st); break;
    case BG_PROP_TRANSITION: lm_parse_transition(v, st); break;
    case BG_PROP_CARET_COLOR: {
        lm_rgba col;
        if (lm_parse_color(v, &col)) st->color = col;
        break;
    }
    case BG_PROP_ACCENT_COLOR: {
        lm_rgba col;
        if (lm_parse_color(v, &col)) st->outline_color = col;
        break;
    }
    case BG_PROP_FONT_FAMILY:
    case BG_PROP_CURSOR:
    case BG_PROP_BORDER_STYLE:
    case BG_PROP_LIST_STYLE:
    case BG_PROP_TEXT_OVERFLOW:
    case BG_PROP_SCROLLBAR_WIDTH:
    default:
        break;
    }
}

/* ---- Selectors -------------------------------------------------------- */
static int lm_parse_compound(lm_ctx* c, const char* s, int len, lm_compound* out) {
    lm_memset_(out, 0, sizeof(*out));
    int i = 0;
    if (i < len && s[i] == '*') {
        out->tag = 0;
        i++;
    } else if (i < len && lm_is_alpha((unsigned char)s[i])) {
        char name[64];
        int n = 0;
        while (i < len && (lm_is_alnum((unsigned char)s[i]) || s[i] == '-') && n < 63) {
            name[n++] = (char)lm_tolower_((unsigned char)s[i]);
            i++;
        }
        name[n] = 0;
        int tag = lm_tag_by_name(name);
        if (tag == BG_TAG_UNKNOWN) return 0;
        out->tag = (uint16_t)tag;
    }
    while (i < len) {
        if (s[i] == '#') {
            i++;
            int start = i;
            char name[96];
            int n = 0;
            while (i < len && (lm_is_alnum((unsigned char)s[i]) || s[i] == '-' ||
                               s[i] == '_') && n < 95) {
                name[n++] = s[i++];
            }
            name[n] = 0;
            if (i == start) return 0;
            out->id = lm_arena_strdup(&c->mem, name);
        } else if (s[i] == '.') {
            i++;
            char name[96];
            int n = 0;
            while (i < len && (lm_is_alnum((unsigned char)s[i]) || s[i] == '-' ||
                               s[i] == '_') && n < 95) {
                name[n++] = s[i++];
            }
            name[n] = 0;
            if (n == 0) return 0;
            int id = lm_class_id(c, name);
            if (id >= 0) {
                if (id < 64) out->class_mask |= ((uint64_t)1 << id);
                else out->class_mask2 |= ((uint64_t)1 << (id - 64));
            }
            out->has_class = 1;
        } else if (s[i] == ':') {
            i++;
            if (i < len && s[i] == ':') i++;
            char name[64];
            int n = 0;
            while (i < len && lm_is_alpha((unsigned char)s[i]) && n < 63) {
                name[n++] = (char)lm_tolower_((unsigned char)s[i]);
                i++;
            }
            name[n] = 0;
            uint8_t bit = 0;
            if (lm_streq_(name, "hover")) bit = BG_PSEUDO_HOVER;
            else if (lm_streq_(name, "active")) bit = BG_PSEUDO_ACTIVE;
            else if (lm_streq_(name, "focus")) bit = BG_PSEUDO_FOCUS;
            else if (lm_streq_(name, "checked")) bit = BG_PSEUDO_CHECKED;
            else if (lm_streq_(name, "disabled")) bit = BG_PSEUDO_DISABLED;
            else if (lm_streq_(name, "first-child")) bit = BG_PSEUDO_FIRST;
            else if (lm_streq_(name, "last-child")) bit = BG_PSEUDO_LAST;
            else if (lm_streq_(name, "root")) bit = BG_PSEUDO_ROOT;
            if (bit) {
                out->pseudo |= bit;
                out->has_pseudo = 1;
            } else {
                /* unsupported pseudo-class: entire selector degrades to no-match */
                return 0;
            }
        } else {
            break;
        }
    }
    return i > 0 || out->tag == 0 || out->class_mask || out->class_mask2 || out->id;
}

static int lm_parse_selector(lm_ctx* c, const char* s, int len, lm_selector* out) {
    lm_memset_(out, 0, sizeof(*out));
    int i = 0;
    int spec = 0;
    while (i < len && (lm_is_space((unsigned char)s[i]))) i++;
    while (i < len && out->count < 8) {
        int start = i;
        int depth = 0;
        while (i < len) {
            char ch = s[i];
            if (ch == '(') depth++;
            else if (ch == ')') depth--;
            if (depth <= 0 && (lm_is_space((unsigned char)ch) || ch == '>' ||
                               ch == '+' || ch == '~')) break;
            i++;
        }
        if (i == start) break;
        lm_compound comp;
        if (!lm_parse_compound(c, s + start, i - start, &comp)) return 0;
        out->parts[out->count] = comp;
        spec += comp.id ? 100 : 0;
        if (comp.has_class) spec += 10;
        if (comp.has_pseudo) spec += 10;
        spec += (comp.tag != 0) ? 1 : 0;
        out->count++;
        int comb = BG_COMB_NONE;
        while (i < len && lm_is_space((unsigned char)s[i])) i++;
        if (i < len && (s[i] == '>' || s[i] == '+' || s[i] == '~')) {
            if (s[i] == '>') comb = BG_COMB_CHILD;
            else if (s[i] == '+') comb = BG_COMB_ADJ;
            else comb = BG_COMB_SIB;
            i++;
            while (i < len && lm_is_space((unsigned char)s[i])) i++;
        } else if (i < len) {
            comb = BG_COMB_DESC;
        }
        if (out->count > 1) out->comb[out->count - 2] = (uint8_t)comb;
    }
    out->spec = spec;
    return out->count > 0;
}

static int lm_compound_match(lm_node* n, const lm_compound* comp) {
    if (!n || n->type != BG_NODE_ELEMENT) return 0;
    if (comp->tag && n->tag != comp->tag) {
        if (!(n->tag_name && lm_streq_(n->tag_name, lm_tag_to_name(comp->tag)))) return 0;
    }
    if (comp->id) {
        if (!n->id || !lm_streq_(n->id, comp->id)) return 0;
    }
    if (comp->has_class) {
        if (comp->class_mask == 0 && comp->class_mask2 == 0) return 0; /* class limit exceeded, cannot match */
        if ((n->class_mask & comp->class_mask) != comp->class_mask) return 0;
        if ((n->class_mask2 & comp->class_mask2) != comp->class_mask2) return 0;
    }
    if (comp->pseudo & BG_PSEUDO_HOVER) if (!(n->flags & BG_NF_HOVER)) return 0;
    if (comp->pseudo & BG_PSEUDO_ACTIVE) if (!(n->flags & BG_NF_ACTIVE)) return 0;
    if (comp->pseudo & BG_PSEUDO_FOCUS) if (!(n->flags & BG_NF_FOCUS)) return 0;
    if (comp->pseudo & BG_PSEUDO_CHECKED) if (!(n->flags & BG_NF_CHECKED)) return 0;
    if (comp->pseudo & BG_PSEUDO_DISABLED) if (!(n->flags & BG_NF_DISABLED)) return 0;
    if (comp->pseudo & BG_PSEUDO_FIRST) if (!(n->flags & BG_NF_FIRST)) return 0;
    if (comp->pseudo & BG_PSEUDO_LAST) if (!(n->flags & BG_NF_LAST)) return 0;
    if (comp->pseudo & BG_PSEUDO_ROOT) {
        if (!(n->parent && n->parent->type == BG_NODE_DOCUMENT)) return 0;
    }
    return 1;
}

static int lm_selector_match_at(lm_node* n, const lm_selector* sel, int idx) {
    if (!lm_compound_match(n, &sel->parts[idx])) return 0;
    if (idx == 0) return 1;
    int comb = sel->comb[idx - 1];
    if (comb == BG_COMB_CHILD) {
        return n->parent && lm_selector_match_at(n->parent, sel, idx - 1);
    }
    if (comb == BG_COMB_DESC) {
        for (lm_node* p = n->parent; p; p = p->parent) {
            if (lm_selector_match_at(p, sel, idx - 1)) return 1;
        }
        return 0;
    }
    if (comb == BG_COMB_ADJ) {
        lm_node* p = lm_node_prev_element(n);
        return p && lm_selector_match_at(p, sel, idx - 1);
    }
    if (comb == BG_COMB_SIB) {
        for (lm_node* p = lm_node_prev_element(n); p; p = lm_node_prev_element(p)) {
            if (lm_selector_match_at(p, sel, idx - 1)) return 1;
        }
        return 0;
    }
    return 0;
}

static int lm_selector_matches(lm_node* n, const lm_selector* sel) {
    if (sel->count <= 0) return 0;
    return lm_selector_match_at(n, sel, sel->count - 1);
}

/* ---- Rule construction ------------------------------------------------ */
static lm_rule* lm_rule_new(lm_ctx* c, int source) {
    if (c->rule_count >= LM_MAX_RULES) return NULL;
    if (c->rule_count >= c->rule_cap) {
        int newcap = c->rule_cap ? c->rule_cap * 2 : 32;
        lm_rule* arr = (lm_rule*)lm_arena_alloc(&c->mem, sizeof(lm_rule) * (size_t)newcap);
        if (!arr) return NULL;
        if (c->rules) lm_memcpy_(arr, c->rules, sizeof(lm_rule) * (size_t)c->rule_count);
        c->rules = arr;
        c->rule_cap = newcap;
    }
    lm_rule* r = &c->rules[c->rule_count++];
    lm_memset_(r, 0, sizeof(*r));
    r->source = source;
    r->order = c->rule_count;
    return r;
}

static void lm_rule_add_decl(lm_ctx* c, lm_rule* r, int prop, const char* value, int important) {
    if (!r) return;
    if (r->decl_count >= r->decl_cap) {
        int newcap = r->decl_cap ? r->decl_cap * 2 : 8;
        lm_decl* arr = (lm_decl*)lm_arena_alloc(&c->mem, sizeof(lm_decl) * (size_t)newcap);
        if (!arr) return;
        if (r->decls) lm_memcpy_(arr, r->decls, sizeof(lm_decl) * (size_t)r->decl_count);
        r->decls = arr;
        r->decl_cap = newcap;
    }
    lm_decl* d = &r->decls[r->decl_count++];
    d->prop = (uint8_t)prop;
    d->important = (uint8_t)important;
    d->value = lm_arena_strdup(&c->mem, value);
    (void)c;
}

static int lm_parse_declarations(lm_ctx* c, lm_rule* r, const char* s, int len) {
    int i = 0;
    while (i < len) {
        while (i < len && (lm_is_space((unsigned char)s[i]) || s[i] == ';')) i++;
        if (i >= len) break;
        int start = i;
        int depth = 0;
        while (i < len) {
            char ch = s[i];
            if (ch == '(') depth++;
            else if (ch == ')') depth--;
            else if (depth <= 0 && (ch == ';' || ch == '}')) break;
            i++;
        }
        int seg_len = i - start;
        if (seg_len > 0) {
            char seg[512];
            int n = seg_len > 511 ? 511 : seg_len;
            lm_memcpy_(seg, s + start, (size_t)n);
            seg[n] = 0;
            char* colon = NULL;
            for (int k = 0; seg[k]; k++) {
                if (seg[k] == ':') { colon = seg + k; break; }
            }
            if (colon) {
                *colon = 0;
                char* name = lm_trim(seg);
                char* value = lm_trim(colon + 1);
                int important = 0;
                int vlen = (int)lm_strlen_(value);
                if (vlen >= 10) {
                    char* bang = (char*)lm_strstr_(value, "!important");
                    if (bang) {
                        important = 1;
                        *bang = 0;
                        value = lm_trim(value);
                    }
                }
                if (name[0] == '-' && name[1] == '-') {
                    /* CSS variable */
                    if (c->var_count < LM_MAX_VARS) {
                        int found = -1;
                        for (int k = 0; k < c->var_count; k++) {
                            if (lm_streq_(c->vars[k].name, name)) { found = k; break; }
                        }
                        if (found < 0) {
                            found = c->var_count++;
                            c->vars[found].name = lm_arena_strdup(&c->mem, name);
                        }
                        c->vars[found].value = lm_arena_strdup(&c->mem, value);
                    }
                    continue;
                }
                int prop = lm_prop_by_name(name);
                if (prop != BG_PROP_UNKNOWN) {
                    lm_rule_add_decl(c, r, prop, value, important);
                }
            }
        }
        if (i < len && s[i] == ';') i++;
        else if (i < len && s[i] == '}') break;
    }
    return 1;
}

static void lm_css_parse(lm_ctx* c, const char* css, int len, int source) {
    int i = 0;
    while (i < len) {
        while (i < len && lm_is_space((unsigned char)css[i])) i++;
        if (i >= len) break;
        if (css[i] == '/' && i + 1 < len && css[i + 1] == '*') {
            int end = lm_strstr_(css + i, "*/") ? 0 : 0;
            int j = i + 2;
            while (j + 1 < len && !(css[j] == '*' && css[j + 1] == '/')) j++;
            i = (j + 1 < len) ? j + 2 : len;
            (void)end;
            continue;
        }
        if (css[i] == '@') {
            /* skip the entire at-rule block */
            int j = i;
            int depth = 0;
            int seen = 0;
            while (j < len) {
                if (css[j] == '{') { depth++; seen = 1; }
                else if (css[j] == '}') {
                    depth--;
                    if (seen && depth == 0) { j++; break; }
                } else if (css[j] == ';' && !seen) { j++; break; }
                j++;
            }
            i = j;
            continue;
        }
        int sel_start = i;
        while (i < len && css[i] != '{' && css[i] != '}' &&
               !(css[i] == '/' && i + 1 < len && css[i + 1] == '*')) i++;
        if (i >= len) break;
        if (css[i] == '}') { i++; continue; }
        if (css[i] == '/') { continue; }
        int sel_len = i - sel_start;
        i++; /* '{' */
        int body_start = i;
        int depth = 1;
        while (i < len && depth > 0) {
            if (css[i] == '{') depth++;
            else if (css[i] == '}') depth--;
            if (depth == 0) break;
            i++;
        }
        int body_len = i - body_start;
        if (i < len) i++;

        /* comma grouping */
        int g = 0;
        int part_start = 0;
        for (int k = 0; k <= sel_len; k++) {
            if (k == sel_len || css[sel_start + k] == ',') {
                int part_len = k - part_start;
                char selbuf[256];
                int n = part_len > 255 ? 255 : part_len;
                lm_memcpy_(selbuf, css + sel_start + part_start, (size_t)n);
                selbuf[n] = 0;
                char* selstr = lm_trim(selbuf);
                if (*selstr) {
                    lm_selector sel;
                    if (lm_parse_selector(c, selstr, (int)lm_strlen_(selstr), &sel)) {
                        lm_rule* r = lm_rule_new(c, source);
                        if (r) {
                            r->sel = sel;
                            r->spec_total = source * 100000 + sel.spec;
                            lm_parse_declarations(c, r, css + body_start, body_len);
                            if (r->decl_count == 0 && c->rule_count > 0) {
                                c->rule_count--;
                            }
                        }
                    }
                }
                part_start = k + 1;
                g++;
            }
        }
        (void)g;
    }
}

static void lm_sort_rules(lm_ctx* c) {
    for (int i = 1; i < c->rule_count; i++) {
        lm_rule key = c->rules[i];
        int j = i - 1;
        while (j >= 0 && (c->rules[j].spec_total > key.spec_total ||
               (c->rules[j].spec_total == key.spec_total &&
                c->rules[j].order > key.order))) {
            c->rules[j + 1] = c->rules[j];
            j--;
        }
        c->rules[j + 1] = key;
    }
}

/* ============================================================================
 * Section 10 : Style computation & UA defaults
 * ==========================================================================*/

static const char* lm_ua_css =
    "html { display: block; }\n"
    "body { display: block; margin: 0; padding: 0; background-color: #ffffff;"
    "       color: #1e293b; font-size: 14px; line-height: 1.45; }\n"
    "head, title, meta, link, style, script { display: none; }\n"
    "div, p, section, header, footer, main, nav, aside, article, ul, ol, li,"
    "table, thead, tbody, tr, form, fieldset, legend, details, summary, dialog,"
    "pre, blockquote, figure, figcaption, address, h1, h2, h3, h4, h5, h6,"
    "chart, hr { display: block; }\n"
    "span, a, b, i, em, strong, small, code, kbd, label, img, badge, tag,"
    "tooltip, track { display: inline; }\n"
    "h1 { font-size: 32px; font-weight: bold; margin: 0 0 12px 0; line-height: 1.2; }\n"
    "h2 { font-size: 24px; font-weight: bold; margin: 0 0 10px 0; line-height: 1.25; }\n"
    "h3 { font-size: 19px; font-weight: bold; margin: 0 0 8px 0; line-height: 1.3; }\n"
    "h4 { font-size: 16px; font-weight: bold; margin: 0 0 8px 0; }\n"
    "h5 { font-size: 14px; font-weight: bold; margin: 0 0 6px 0; }\n"
    "h6 { font-size: 12px; font-weight: bold; margin: 0 0 6px 0; }\n"
    "p { margin: 0 0 12px 0; }\n"
    "a { color: #4f46e5; text-decoration: underline; }\n"
    "b, strong { font-weight: bold; }\n"
    "i, em { font-style: italic; }\n"
    "small { font-size: 12px; }\n"
    "code, kbd { font-size: 13px; }\n"
    "pre { white-space: pre; padding: 12px; background-color: #f1f5f9;"
    "      border-radius: 8px; margin: 0 0 12px 0; }\n"
    "hr { height: 1px; border-width: 0; background-color: #e2e8f0; margin: 16px 0; }\n"
    "ul, ol { padding-left: 22px; margin: 0 0 12px 0; }\n"
    "li { display: block; }\n"
    "table { margin: 0 0 12px 0; }\n"
    "tr { display: flex; }\n"
    "td, th { display: block; flex: 1 1 0; padding: 9px 12px; }\n"
    "th { font-weight: bold; color: #475569; }\n"
    "button { display: inline-block; padding: 9px 16px; font-size: 14px;"
    "         font-weight: bold; color: #0f172a; background-color: #ffffff;"
    "         border-width: 1px; border-color: #cbd5e1; border-radius: 8px;"
    "         margin: 0; }\n"
    "button:hover { background-color: #f8fafc; }\n"
    "label { color: inherit; }\n"
    "progress { display: inline-block; width: 220px; height: 10px;"
    "           background-color: #e2e8f0; border-radius: 999px; }\n"
    "meter { display: inline-block; width: 220px; height: 10px;"
    "        background-color: #e2e8f0; border-radius: 999px; }\n"
    "img { display: inline-block; }\n"
    "blockquote { margin: 0 0 12px 0; padding-left: 12px;"
    "             border-left-width: 3px; border-color: #cbd5e1; color: #475569; }\n"
    "chart { width: 100%; height: 200px; }\n"
    "dialog { width: 440px; padding: 22px; background-color: #ffffff;"
    "         border-radius: 16px; box-shadow: 0 24px 60px rgba(15,23,42,0.35);"
    "         z-index: 200; }\n"
    "details { display: block; }\n"
    "summary { display: block; }\n"
    "option { display: none; }\n";

static void lm_style_init(lm_style* st) {
    lm_memset_(st, 0, sizeof(*st));
    st->display = BG_DISPLAY_INLINE;
    st->position = BG_POS_STATIC;
    st->box_sizing = 0;
    st->overflow = BG_OVERFLOW_VISIBLE;
    st->visibility = 0;
    st->pointer_events = 0;
    st->z_index = 0;
    st->top = st->right = st->bottom = st->left = lm_len_auto();
    st->width = st->height = st->min_w = st->min_h = lm_len_auto();
    st->max_w = st->max_h = lm_len_auto();
    for (int i = 0; i < 4; i++) {
        st->margin[i] = lm_len_make(0, BG_UNIT_PX);
        st->padding[i] = lm_len_make(0, BG_UNIT_PX);
        st->border_w[i] = 0.0f;
        st->radius[i] = 0.0f;
    }
    st->border_color = lm_rgba_make(0, 0, 0, 0);
    st->lm_color = lm_rgba_make(0, 0, 0, 0);
    st->outline_w = 0.0f;
    st->outline_color = lm_rgba_make(0, 0, 0, 0);
    st->opacity = 1.0f;
    st->tx = st->ty = 0.0f;
    st->scale_x = st->scale_y = 1.0f;
    st->rotate = 0.0f;
    st->color = lm_rgba_make(30, 41, 59, 255);
    st->font_size = 14.0f;
    st->font_size_unit = 0;
    st->line_height = 1.45f;
    st->line_height_px = 0.0f;
    st->letter_spacing = 0.0f;
    st->letter_spacing_unit = 0;
    st->bold = 0;
    st->italic = 0;
    st->underline = 0;
    st->strike = 0;
    st->text_align = BG_TEXT_LEFT;
    st->white_space = BG_WS_NORMAL;
    st->text_transform = BG_TT_NONE;
    st->flex_dir = BG_FLEX_ROW;
    st->flex_wrap = BG_WRAP_NOWRAP;
    st->justify = BG_ALIGN_START;
    st->align_items = BG_ALIGN_STRETCH;
    st->align_self = BG_ALIGN_STRETCH;
    st->align_content = BG_ALIGN_START;
    st->flex_grow = 0.0f;
    st->flex_shrink = 1.0f;
    st->flex_basis = lm_len_auto();
    st->gap = lm_len_make(0, BG_UNIT_PX);
    st->gap_cross = lm_len_make(0, BG_UNIT_PX);
    st->order = 0;
    st->grid_template = NULL;
    st->trans_dur = 0.0f;
    st->trans_ease = BG_EASE_OUT;
    st->trans_props = 0;
}

static void lm_style_inherit(lm_style* st, const lm_style* parent) {
    if (!parent) return;
    st->color = parent->color;
    st->font_size = parent->font_size;
    st->font_size_unit = 0;
    st->line_height = parent->line_height;
    st->line_height_px = parent->line_height_px;
    st->letter_spacing = parent->letter_spacing;
    st->letter_spacing_unit = parent->letter_spacing_unit;
    st->bold = parent->bold;
    st->italic = parent->italic;
    st->text_align = parent->text_align;
    st->white_space = parent->white_space;
    st->text_transform = parent->text_transform;
    st->visibility = parent->visibility;
}

static float lm_style_line_height(const lm_style* st) {
    if (st->line_height_px > 0.0f) return st->line_height_px;
    return st->font_size * st->line_height;
}

static float lm_style_letter_spacing(const lm_style* st) {
    if (st->letter_spacing_unit == 1) return st->font_size * st->letter_spacing;
    return st->letter_spacing;
}

/* Built-in default widget styles (overridable via CSS) */
static void lm_apply_widget_defaults(lm_ctx* c, lm_node* n) {
    (void)c;
    lm_style* s = &n->st;
    switch (n->tag) {
    case BG_TAG_BODY:
        s->display = BG_DISPLAY_BLOCK;
        break;
    case BG_TAG_INPUT:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->font_size = 14.0f;
        s->color = lm_rgba_make(15, 23, 42, 255);
        s->lm_color = lm_rgba_make(255, 255, 255, 255);
        s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 1.0f;
        s->border_color = lm_rgba_make(203, 213, 225, 255);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 8.0f;
        if (n->input_type == 4) {
            s->width = lm_len_make(18, BG_UNIT_PX);
            s->height = lm_len_make(18, BG_UNIT_PX);
            s->padding[0] = s->padding[1] = s->padding[2] = s->padding[3] = lm_len_make(0, BG_UNIT_PX);
            s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 4.0f;
            s->margin[1] = lm_len_make(8, BG_UNIT_PX);
            s->flex_shrink = 0.0f;
        } else if (n->input_type == 5) {
            s->width = lm_len_make(18, BG_UNIT_PX);
            s->height = lm_len_make(18, BG_UNIT_PX);
            s->padding[0] = s->padding[1] = s->padding[2] = s->padding[3] = lm_len_make(0, BG_UNIT_PX);
            s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 9.0f;
            s->margin[1] = lm_len_make(8, BG_UNIT_PX);
        } else if (n->input_type == 6) {
            s->width = lm_len_make(200, BG_UNIT_PX);
            s->height = lm_len_make(24, BG_UNIT_PX);
            s->padding[0] = s->padding[1] = s->padding[2] = s->padding[3] = lm_len_make(0, BG_UNIT_PX);
            s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 0.0f;
            s->lm_color = lm_rgba_make(0, 0, 0, 0);
        } else if (n->input_type == 7) {
            s->width = lm_len_make(44, BG_UNIT_PX);
            s->height = lm_len_make(24, BG_UNIT_PX);
            s->padding[0] = s->padding[1] = s->padding[2] = s->padding[3] = lm_len_make(0, BG_UNIT_PX);
            s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 0.0f;
            s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 12.0f;
        } else {
            s->width = lm_len_make(220, BG_UNIT_PX);
            s->height = lm_len_make(40, BG_UNIT_PX);
            s->padding[0] = s->padding[2] = lm_len_make(0, BG_UNIT_PX);
            s->padding[1] = s->padding[3] = lm_len_make(12, BG_UNIT_PX);
        }
        break;
    case BG_TAG_TEXTAREA:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->width = lm_len_make(100, BG_UNIT_PCT);
        s->height = lm_len_make(90, BG_UNIT_PX);
        s->padding[0] = s->padding[2] = lm_len_make(10, BG_UNIT_PX);
        s->padding[1] = s->padding[3] = lm_len_make(12, BG_UNIT_PX);
        s->lm_color = lm_rgba_make(255, 255, 255, 255);
        s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 1.0f;
        s->border_color = lm_rgba_make(203, 213, 225, 255);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 8.0f;
        break;
    case BG_TAG_SELECT:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->width = lm_len_make(200, BG_UNIT_PX);
        s->height = lm_len_make(40, BG_UNIT_PX);
        s->padding[1] = s->padding[3] = lm_len_make(12, BG_UNIT_PX);
        s->lm_color = lm_rgba_make(255, 255, 255, 255);
        s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 1.0f;
        s->border_color = lm_rgba_make(203, 213, 225, 255);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 8.0f;
        break;
    case BG_TAG_PROGRESS:
    case BG_TAG_METER:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->width = lm_len_make(220, BG_UNIT_PX);
        s->height = lm_len_make(10, BG_UNIT_PX);
        s->lm_color = lm_rgba_make(226, 232, 240, 255);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 999.0f;
        s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 0.0f;
        break;
    case BG_TAG_SWITCH:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->width = lm_len_make(44, BG_UNIT_PX);
        s->height = lm_len_make(24, BG_UNIT_PX);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 999.0f;
        s->lm_color = lm_rgba_make(226, 232, 240, 255);
        s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 0.0f;
        break;
    case BG_TAG_ICON:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->width = lm_len_make(20, BG_UNIT_PX);
        s->height = lm_len_make(20, BG_UNIT_PX);
        break;
    case BG_TAG_SPINNER:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->width = lm_len_make(24, BG_UNIT_PX);
        s->height = lm_len_make(24, BG_UNIT_PX);
        break;
    case BG_TAG_CHART:
        s->display = BG_DISPLAY_BLOCK;
        s->width = lm_len_make(100, BG_UNIT_PCT);
        s->height = lm_len_make(200, BG_UNIT_PX);
        break;
    case BG_TAG_GAUGE:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->width = lm_len_make(160, BG_UNIT_PX);
        s->height = lm_len_make(104, BG_UNIT_PX);
        break;
    case BG_TAG_RATING:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->height = lm_len_make(24, BG_UNIT_PX);
        s->width = lm_len_make(n->vmax > 0 ? n->vmax * 22.0f : 110.0f, BG_UNIT_PX);
        break;
    case BG_TAG_AVATAR:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->width = lm_len_make(36, BG_UNIT_PX);
        s->height = lm_len_make(36, BG_UNIT_PX);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 999.0f;
        s->lm_color = lm_rgba_make(226, 232, 240, 255);
        break;
    case BG_TAG_BADGE:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->padding[0] = s->padding[2] = lm_len_make(3, BG_UNIT_PX);
        s->padding[1] = s->padding[3] = lm_len_make(9, BG_UNIT_PX);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 999.0f;
        s->lm_color = lm_rgba_make(238, 242, 255, 255);
        s->color = lm_rgba_make(79, 70, 229, 255);
        s->font_size = 11.0f;
        break;
    case BG_TAG_TAG:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->padding[0] = s->padding[2] = lm_len_make(2, BG_UNIT_PX);
        s->padding[1] = s->padding[3] = lm_len_make(8, BG_UNIT_PX);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 6.0f;
        s->lm_color = lm_rgba_make(241, 245, 249, 255);
        s->color = lm_rgba_make(71, 85, 105, 255);
        s->font_size = 11.0f;
        break;
    case BG_TAG_KBD:
        s->display = BG_DISPLAY_INLINE_BLOCK;
        s->padding[0] = s->padding[2] = lm_len_make(1, BG_UNIT_PX);
        s->padding[1] = s->padding[3] = lm_len_make(6, BG_UNIT_PX);
        s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 1.0f;
        s->border_color = lm_rgba_make(203, 213, 225, 255);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 4.0f;
        s->lm_color = lm_rgba_make(248, 250, 252, 255);
        s->font_size = 12.0f;
        break;
    case BG_TAG_SKELETON:
        s->display = BG_DISPLAY_BLOCK;
        s->width = lm_len_make(100, BG_UNIT_PCT);
        s->height = lm_len_make(14, BG_UNIT_PX);
        s->lm_color = lm_rgba_make(226, 232, 240, 255);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 6.0f;
        break;
    case BG_TAG_HR:
        s->display = BG_DISPLAY_BLOCK;
        s->height = lm_len_make(1, BG_UNIT_PX);
        s->lm_color = lm_rgba_make(226, 232, 240, 255);
        s->border_w[0] = s->border_w[1] = s->border_w[2] = s->border_w[3] = 0.0f;
        s->margin[0] = s->margin[2] = lm_len_make(16, BG_UNIT_PX);
        break;
    case BG_TAG_DIALOG:
        s->display = BG_DISPLAY_BLOCK;
        s->position = BG_POS_FIXED;
        s->z_index = 200;
        s->lm_color = lm_rgba_make(255, 255, 255, 255);
        s->radius[0] = s->radius[1] = s->radius[2] = s->radius[3] = 16.0f;
        s->width = lm_len_make(440, BG_UNIT_PX);
        s->padding[0] = s->padding[2] = lm_len_make(22, BG_UNIT_PX);
        s->padding[1] = s->padding[3] = lm_len_make(24, BG_UNIT_PX);
        break;
    default:
        break;
    }
}

/* Parse inline style="..." */
static void lm_apply_inline_style(lm_ctx* c, lm_style* st, const char* css) {
    if (!css) return;
    int i = 0;
    int len = (int)lm_strlen_(css);
    while (i < len) {
        while (i < len && (lm_is_space((unsigned char)css[i]) || css[i] == ';')) i++;
        int start = i;
        int depth = 0;
        while (i < len) {
            char ch = css[i];
            if (ch == '(') depth++;
            else if (ch == ')') depth--;
            else if (depth <= 0 && ch == ';') break;
            i++;
        }
        int n = i - start;
        if (n > 0) {
            char seg[512];
            int m = n > 511 ? 511 : n;
            lm_memcpy_(seg, css + start, (size_t)m);
            seg[m] = 0;
            char* colon = NULL;
            for (int k = 0; seg[k]; k++) {
                if (seg[k] == ':') { colon = seg + k; break; }
            }
            if (colon) {
                *colon = 0;
                char* name = lm_trim(seg);
                char* value = lm_trim(colon + 1);
                char* bang = (char*)lm_strstr_(value, "!important");
                if (bang) *bang = 0;
                int prop = lm_prop_by_name(name);
                if (prop != BG_PROP_UNKNOWN) {
                    lm_style_apply(c, st, prop, lm_trim(value), 0);
                }
            }
        }
        if (i < len) i++;
    }
}

static void lm_compute_node_style(lm_ctx* c, lm_node* n) {
    lm_style_init(&n->st);
    n->st.display = BG_DISPLAY_BLOCK;
    n->st.font_size = 14.0f;
    if (n->parent && n->parent->type == BG_NODE_ELEMENT) {
        lm_style_inherit(&n->st, &n->parent->st);
    }
    if (n->type == BG_NODE_ELEMENT) {
        n->st.display = BG_DISPLAY_INLINE;
        lm_apply_widget_defaults(c, n);
        /* matching rules */
        lm_decl* important[64];
        int important_count = 0;
        for (int i = 0; i < c->rule_count; i++) {
            lm_rule* r = &c->rules[i];
            if (!lm_selector_matches(n, &r->sel)) continue;
            for (int j = 0; j < r->decl_count; j++) {
                lm_decl* d = &r->decls[j];
                if (d->important) {
                    if (important_count < 64) important[important_count++] = d;
                } else {
                    lm_style_apply(c, &n->st, d->prop, d->value, 0);
                }
            }
        }
        lm_apply_inline_style(c, &n->st, n->inline_css);
        for (int i = 0; i < important_count; i++) {
            lm_style_apply(c, &n->st, important[i]->prop, important[i]->value, 0);
        }
        /* font-size unit parsing */
        if (n->st.font_size_unit != 0) {
            float parent_size = (n->parent && n->parent->type == BG_NODE_ELEMENT)
                                ? n->parent->st.font_size : 14.0f;
            if (n->st.font_size_unit == 1) n->st.font_size *= parent_size;
            else if (n->st.font_size_unit == 2) n->st.font_size = parent_size * n->st.font_size / 100.0f;
            else if (n->st.font_size_unit == 3) n->st.font_size = (float)c->viewport_w * n->st.font_size / 100.0f;
            else if (n->st.font_size_unit == 4) n->st.font_size = (float)c->viewport_h * n->st.font_size / 100.0f;
            n->st.font_size_unit = 0;
        }
        if (n->st.font_size < 6.0f) n->st.font_size = 6.0f;
        /* state */
        if (lm_attr_exists(n, "disabled")) n->flags |= BG_NF_DISABLED;
        else n->flags &= ~BG_NF_DISABLED;
        n->flags &= ~(BG_NF_FIRST | BG_NF_LAST);
        if (!lm_node_prev_element(n)) n->flags |= BG_NF_FIRST;
        if (!lm_node_next_element(n)) n->flags |= BG_NF_LAST;
    } else if (n->type == BG_NODE_TEXT) {
        n->st.display = BG_DISPLAY_INLINE;
    } else {
        n->st.display = BG_DISPLAY_BLOCK;
    }
    for (lm_node* ch = n->first; ch; ch = ch->next) {
        lm_compute_node_style(c, ch);
    }
}

static void lm_compute_styles(lm_ctx* c) {
    if (!c->doc) return;
    lm_compute_node_style(c, c->doc);
    c->style_dirty = 0;
}

static void lm_collect_style_tags(lm_ctx* c) {
    if (!c->doc) return;
    lm_node* n = c->doc;
    while (n) {
        if (n->type == BG_NODE_ELEMENT && n->tag == BG_TAG_STYLE && n->text) {
            lm_css_parse(c, n->text, (int)lm_strlen_(n->text), 1);
        }
        n = lm_node_next_in_tree(n);
    }
}

static void lm_rebuild_styles(lm_ctx* c) {
    c->rule_count = 0;
    lm_css_parse(c, lm_ua_css, (int)lm_strlen_(lm_ua_css), 0);
    lm_collect_style_tags(c);
    if (c->user_css && c->user_css_len > 0) {
        lm_css_parse(c, c->user_css, c->user_css_len, 1);
    }
    lm_sort_rules(c);
    lm_compute_styles(c);
}

