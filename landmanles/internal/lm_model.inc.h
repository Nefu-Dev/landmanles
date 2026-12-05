/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 7 : Style types & DOM
 * ==========================================================================*/

typedef enum lm_unit {
    BG_UNIT_PX = 0,
    BG_UNIT_PCT,
    BG_UNIT_AUTO,
    BG_UNIT_EM,
    BG_UNIT_VW,
    BG_UNIT_VH,
    BG_UNIT_FR
} lm_unit;

typedef struct lm_len { float v; uint8_t unit; } lm_len;

static lm_len lm_len_make(float v, int unit) {
    lm_len l;
    l.v = v;
    l.unit = (uint8_t)unit;
    return l;
}
static lm_len lm_len_auto(void) { return lm_len_make(0.0f, BG_UNIT_AUTO); }
static int lm_len_is_auto(lm_len l) { return l.unit == BG_UNIT_AUTO; }

typedef enum lm_display {
    BG_DISPLAY_INLINE = 0,
    BG_DISPLAY_BLOCK,
    BG_DISPLAY_INLINE_BLOCK,
    BG_DISPLAY_FLEX,
    BG_DISPLAY_GRID,
    BG_DISPLAY_NONE
} lm_display;

typedef enum lm_position {
    BG_POS_STATIC = 0,
    BG_POS_RELATIVE,
    BG_POS_ABSOLUTE,
    BG_POS_FIXED
} lm_position;

typedef enum lm_flex_dir {
    BG_FLEX_ROW = 0,
    BG_FLEX_ROW_REVERSE,
    BG_FLEX_COLUMN,
    BG_FLEX_COLUMN_REVERSE
} lm_flex_dir;

typedef enum lm_flex_wrap {
    BG_WRAP_NOWRAP = 0,
    BG_WRAP_WRAP,
    BG_WRAP_WRAP_REVERSE
} lm_flex_wrap;

typedef enum lm_align {
    BG_ALIGN_STRETCH = 0,
    BG_ALIGN_START,
    BG_ALIGN_END,
    BG_ALIGN_CENTER,
    BG_ALIGN_BASELINE,
    BG_ALIGN_SPACE_BETWEEN,
    BG_ALIGN_SPACE_AROUND,
    BG_ALIGN_SPACE_EVENLY
} lm_align;

typedef enum lm_overflow {
    BG_OVERFLOW_VISIBLE = 0,
    BG_OVERFLOW_HIDDEN,
    BG_OVERFLOW_AUTO,
    BG_OVERFLOW_SCROLL
} lm_overflow;

typedef enum lm_text_align {
    BG_TEXT_LEFT = 0,
    BG_TEXT_CENTER,
    BG_TEXT_RIGHT,
    BG_TEXT_JUSTIFY
} lm_text_align;

typedef enum lm_white_space {
    BG_WS_NORMAL = 0,
    BG_WS_NOWRAP,
    BG_WS_PRE,
    BG_WS_PRE_WRAP
} lm_white_space;

typedef enum lm_text_transform {
    BG_TT_NONE = 0,
    BG_TT_UPPER,
    BG_TT_LOWER,
    BG_TT_CAPITALIZE
} lm_text_transform;

typedef enum lm_ease {
    BG_EASE_LINEAR = 0,
    BG_EASE_IN,
    BG_EASE_OUT,
    BG_EASE_IN_OUT
} lm_ease;

typedef struct lm_gradient {
    uint8_t   on;
    uint8_t   radial;
    lm_rgba   c0, c1;
    float     angle;
    float     cx, cy;
} lm_gradient;

typedef struct lm_shadow {
    uint8_t on;
    float   x, y, blur, spread;
    lm_rgba color;
} lm_shadow;

#define BG_TRANS_OPACITY   0x0001
#define BG_TRANS_BG        0x0002
#define BG_TRANS_FG        0x0004
#define BG_TRANS_BORDER    0x0008
#define BG_TRANS_RADIUS    0x0010
#define BG_TRANS_TRANSFORM 0x0020
#define BG_TRANS_SHADOW    0x0040

typedef struct lm_style {
    /* box & positioning */
    uint8_t  display;
    uint8_t  position;
    uint8_t  box_sizing;      /* 0 = content-box, 1 = border-box */
    uint8_t  overflow;
    uint8_t  visibility;      /* 0 visible, 1 hidden */
    uint8_t  pointer_events;  /* 0 auto, 1 none */
    int16_t  z_index;
    lm_len   top, right, bottom, left;
    lm_len   width, height, min_w, min_h, max_w, max_h;
    lm_len   margin[4];       /* t r b l */
    lm_len   padding[4];
    float    border_w[4];
    float    radius[4];
    lm_rgba  border_color;
    lm_rgba  lm_color;
    lm_gradient gradient;
    lm_shadow   shadow;
    float    outline_w;
    lm_rgba  outline_color;
    float    opacity;
    float    tx, ty, scale_x, scale_y, rotate;
    /* text */
    lm_rgba  color;
    float    font_size;
    uint8_t  font_size_unit;  /* 0 px, 1 em, 2 % */
    float    line_height;     /* multiplier */
    float    line_height_px;  /* used preferentially when >0 */
    float    letter_spacing;
    uint8_t  letter_spacing_unit; /* 0 px, 1 em */
    uint8_t  bold;
    uint8_t  italic;
    uint8_t  underline;
    uint8_t  strike;
    uint8_t  text_align;
    uint8_t  white_space;
    uint8_t  text_transform;
    /* flex / grid */
    uint8_t  flex_dir;
    uint8_t  flex_wrap;
    uint8_t  justify;
    uint8_t  align_items;
    uint8_t  align_self;
    uint8_t  align_content;
    float    flex_grow;
    float    flex_shrink;
    lm_len   flex_basis;
    lm_len   gap;
    lm_len   gap_cross;
    int16_t  order;
    const char* grid_template;
    /* transitions */
    float    trans_dur;
    uint8_t  trans_ease;
    uint16_t trans_props;
} lm_style;

typedef enum lm_tag {
    BG_TAG_UNKNOWN = 0,
    BG_TAG_HTML, BG_TAG_HEAD, BG_TAG_BODY, BG_TAG_TITLE, BG_TAG_META,
    BG_TAG_LINK, BG_TAG_STYLE, BG_TAG_SCRIPT,
    BG_TAG_DIV, BG_TAG_SPAN, BG_TAG_P, BG_TAG_A, BG_TAG_B, BG_TAG_I,
    BG_TAG_EM, BG_TAG_STRONG, BG_TAG_SMALL, BG_TAG_CODE, BG_TAG_KBD,
    BG_TAG_PRE, BG_TAG_BR, BG_TAG_HR, BG_TAG_IMG,
    BG_TAG_H1, BG_TAG_H2, BG_TAG_H3, BG_TAG_H4, BG_TAG_H5, BG_TAG_H6,
    BG_TAG_HEADER, BG_TAG_FOOTER, BG_TAG_MAIN, BG_TAG_NAV, BG_TAG_ASIDE,
    BG_TAG_SECTION, BG_TAG_ARTICLE, BG_TAG_UL, BG_TAG_OL, BG_TAG_LI,
    BG_TAG_TABLE, BG_TAG_THEAD, BG_TAG_TBODY, BG_TAG_TR, BG_TAG_TD, BG_TAG_TH,
    BG_TAG_FORM, BG_TAG_LABEL, BG_TAG_FIELDSET, BG_TAG_LEGEND,
    BG_TAG_BUTTON, BG_TAG_INPUT, BG_TAG_TEXTAREA, BG_TAG_SELECT, BG_TAG_OPTION,
    BG_TAG_PROGRESS, BG_TAG_METER, BG_TAG_DETAILS, BG_TAG_SUMMARY, BG_TAG_DIALOG,
    BG_TAG_SWITCH, BG_TAG_ICON, BG_TAG_SPINNER, BG_TAG_CHART, BG_TAG_GAUGE,
    BG_TAG_RATING, BG_TAG_AVATAR, BG_TAG_BADGE, BG_TAG_SKELETON, BG_TAG_TAG,
    BG_TAG_TOOLTIP, BG_TAG_SLIDER, BG_TAG_TRACK,
    BG_TAG_GLASS, BG_TAG_TREE, BG_TAG_TREENODE, BG_TAG_TTF,
    BG_TAG_COUNT
} lm_tag;

typedef struct lm_tag_entry { const char* name; int id; } lm_tag_entry;

static const lm_tag_entry lm_tag_names[] = {
    {"html", BG_TAG_HTML}, {"head", BG_TAG_HEAD}, {"body", BG_TAG_BODY},
    {"title", BG_TAG_TITLE}, {"meta", BG_TAG_META}, {"link", BG_TAG_LINK},
    {"style", BG_TAG_STYLE}, {"script", BG_TAG_SCRIPT},
    {"div", BG_TAG_DIV}, {"span", BG_TAG_SPAN}, {"p", BG_TAG_P},
    {"a", BG_TAG_A}, {"b", BG_TAG_B}, {"i", BG_TAG_I},
    {"em", BG_TAG_EM}, {"strong", BG_TAG_STRONG}, {"small", BG_TAG_SMALL},
    {"code", BG_TAG_CODE}, {"kbd", BG_TAG_KBD}, {"pre", BG_TAG_PRE},
    {"br", BG_TAG_BR}, {"hr", BG_TAG_HR}, {"img", BG_TAG_IMG},
    {"h1", BG_TAG_H1}, {"h2", BG_TAG_H2}, {"h3", BG_TAG_H3},
    {"h4", BG_TAG_H4}, {"h5", BG_TAG_H5}, {"h6", BG_TAG_H6},
    {"header", BG_TAG_HEADER}, {"footer", BG_TAG_FOOTER}, {"main", BG_TAG_MAIN},
    {"nav", BG_TAG_NAV}, {"aside", BG_TAG_ASIDE}, {"section", BG_TAG_SECTION},
    {"article", BG_TAG_ARTICLE}, {"ul", BG_TAG_UL}, {"ol", BG_TAG_OL},
    {"li", BG_TAG_LI}, {"table", BG_TAG_TABLE}, {"thead", BG_TAG_THEAD},
    {"tbody", BG_TAG_TBODY}, {"tr", BG_TAG_TR}, {"td", BG_TAG_TD},
    {"th", BG_TAG_TH}, {"form", BG_TAG_FORM}, {"label", BG_TAG_LABEL},
    {"fieldset", BG_TAG_FIELDSET}, {"legend", BG_TAG_LEGEND},
    {"button", BG_TAG_BUTTON}, {"input", BG_TAG_INPUT},
    {"textarea", BG_TAG_TEXTAREA}, {"select", BG_TAG_SELECT},
    {"option", BG_TAG_OPTION}, {"progress", BG_TAG_PROGRESS},
    {"meter", BG_TAG_METER}, {"details", BG_TAG_DETAILS},
    {"summary", BG_TAG_SUMMARY}, {"dialog", BG_TAG_DIALOG},
    {"switch", BG_TAG_SWITCH}, {"icon", BG_TAG_ICON},
    {"spinner", BG_TAG_SPINNER}, {"chart", BG_TAG_CHART},
    {"gauge", BG_TAG_GAUGE}, {"rating", BG_TAG_RATING},
    {"avatar", BG_TAG_AVATAR}, {"badge", BG_TAG_BADGE},
    {"skeleton", BG_TAG_SKELETON}, {"tag", BG_TAG_TAG},
    {"tooltip", BG_TAG_TOOLTIP}, {"slider", BG_TAG_SLIDER},
    {"track", BG_TAG_TRACK},
    {"glass", BG_TAG_GLASS}, {"tree", BG_TAG_TREE},
    {"treenode", BG_TAG_TREENODE}, {"ttf", BG_TAG_TTF}
};

static int lm_tag_by_name(const char* name) {
    for (int i = 0; i < BG_ARRAY_COUNT(lm_tag_names); i++) {
        if (lm_streq_(lm_tag_names[i].name, name)) return lm_tag_names[i].id;
    }
    return BG_TAG_UNKNOWN;
}
static const char* lm_tag_to_name(int tag) {
    for (int i = 0; i < BG_ARRAY_COUNT(lm_tag_names); i++) {
        if (lm_tag_names[i].id == tag) return lm_tag_names[i].name;
    }
    return "div";
}

typedef enum lm_node_type {
    BG_NODE_DOCUMENT = 0,
    BG_NODE_ELEMENT,
    BG_NODE_TEXT,
    BG_NODE_COMMENT
} lm_node_type;

/* Node flags */
#define BG_NF_DIRTY_STYLE  0x00000001u
#define BG_NF_DIRTY_LAYOUT 0x00000002u
#define BG_NF_HOVER        0x00000004u
#define BG_NF_ACTIVE       0x00000008u
#define BG_NF_FOCUS        0x00000010u
#define BG_NF_CHECKED      0x00000020u
#define BG_NF_DISABLED     0x00000040u
#define BG_NF_OPEN         0x00000080u
#define BG_NF_FIRST        0x00000100u
#define BG_NF_LAST         0x00000200u
#define BG_NF_EDITING      0x00000400u
#define BG_NF_DRAGGING     0x00000800u
#define BG_NF_OVERLAY      0x00001000u
#define BG_NF_TAB_FOCUS    0x00002000u
#define BG_NF_ANIM_INIT    0x00004000u
#define BG_NF_ANIM_ACTIVE  0x00008000u

typedef struct lm_attribute {
    const char* name;
    const char* value;
} lm_attribute;

typedef struct lm_text_run {
    float x, y;       /* line-box top-left (document coords) */
    float w;
    float line_h;
    int   start, len;
    uint8_t flags;    /* 1 underline, 2 strike */
} lm_text_run;

typedef struct lm_node {
    struct lm_node* parent;
    struct lm_node* first;
    struct lm_node* last;
    struct lm_node* prev;
    struct lm_node* next;

    uint16_t type;
    uint16_t tag;
    const char* tag_name;
    const char* id;
    const char* classes;       /* raw class attribute */
    const char* inline_css;    /* style attribute */
    const char* text;          /* text-node content / widget value source */
    uint64_t class_mask;       /* class bitmap: low 64 bits */
    uint64_t class_mask2;      /* class bitmap: high 64 bits */

    lm_attribute* attrs;
    int attr_count;
    int attr_cap;

    lm_style st;

    /* box model (after layout) */
    lm_rect box;
    lm_rect content;
    float   m[4], p[4], bw[4];
    float   scroll_x, scroll_y;
    float   scroll_content_w, scroll_content_h;
    float   intrinsic_w;

    /* text runs (generated during layout) */
    lm_text_run* runs;
    int run_count;
    int run_cap;

    /* widget state */
    char* value;
    int   caret;
    int   sel_anchor;
    float vmin, vmax, vstep, vvalue;
    uint8_t input_type;

    /* animation */
    float av_opacity;
    lm_rgba av_bg, av_fg, av_border;
    float av_radius[4];
    float av_tx, av_ty, av_scale, av_rotate;
    float tween_from[8];
    float tween_to[8];
    float tween_t;
    float tween_dur;
    uint8_t tween_mask;

    uint32_t flags;
    uint16_t depth;
    uint8_t  transparent_bg;

    /* bound raster image for <img> (see lm_set_image) */
    const uint32_t* img_px;
    int      img_w, img_h;
} lm_node;

/* ---- CSS structures --------------------------------------------------- */
typedef struct lm_decl {
    uint8_t     prop;
    uint8_t     important;
    const char* value;
} lm_decl;

#define BG_PSEUDO_HOVER       0x01
#define BG_PSEUDO_ACTIVE      0x02
#define BG_PSEUDO_FOCUS       0x04
#define BG_PSEUDO_CHECKED     0x08
#define BG_PSEUDO_DISABLED    0x10
#define BG_PSEUDO_FIRST       0x20
#define BG_PSEUDO_LAST        0x40
#define BG_PSEUDO_ROOT        0x80

typedef struct lm_compound {
    uint16_t tag;              /* 0 = any */
    const char* id;            /* NULL = any */
    uint64_t class_mask;       /* class bitmap: low 64 bits (0 and !has_class means any) */
    uint64_t class_mask2;      /* class bitmap: high 64 bits */
    uint8_t  pseudo;           /* must be true */
    uint8_t  pseudo_not;       /* must be false */
    uint8_t  has_class;        /* whether a class selector appears */
    uint8_t  has_pseudo;
} lm_compound;

enum {
    BG_COMB_NONE = 0,
    BG_COMB_DESC,
    BG_COMB_CHILD,
    BG_COMB_ADJ,
    BG_COMB_SIB
};

typedef struct lm_selector {
    lm_compound parts[8];
    uint8_t     comb[7];       /* comb[i] connects parts[i] and parts[i+1] */
    int         count;
    int         spec;
} lm_selector;

typedef struct lm_rule {
    lm_selector sel;
    lm_decl*    decls;
    int         decl_count;
    int         decl_cap;
    int         spec_total;
    int         source;        /* 0 = UA, 1 = user, 2 = inline */
    int         order;
} lm_rule;

typedef struct lm_var {
    const char* name;
    const char* value;
} lm_var;

typedef struct lm_action {
    const char*   name;
    lm_action_fn  fn;
    void*         user;
} lm_action;

typedef struct lm_toast_msg {
    const char* text;
    float       life;
    float       age;
    char        buf[192];   /* copied storage, avoids dangling caller stack buffer */
} lm_toast_msg;

/* Text reserved */
typedef struct lm_edit_state {
    lm_node* node;
    float    blink;
} lm_edit_state;

struct lm_ctx {
    lm_arena   mem;
    lm_arena   lay;

    lm_node*   doc;
    lm_node*   html;
    lm_node*   body;
    int        node_count;

    const char* class_names[LM_MAX_CLASSES];
    int         class_count;

    lm_rule*    rules;
    int         rule_count;
    int         rule_cap;

    lm_var      vars[LM_MAX_VARS];
    int         var_count;

    lm_action   actions[LM_MAX_ACTIONS];
    int         action_count;

    lm_toast_msg toasts[LM_MAX_TOASTS];

    lm_node*    hover;
    lm_node*    active_node;
    lm_node*    focus;
    lm_node*    capture;
    lm_node*    drag_node;
    int         drag_kind;      /* 1 = slider, 2 = scrollbar */
    float       drag_start_x, drag_start_y, drag_start_scroll;
    lm_node*    open_select;
    lm_node*    modal_stack[LM_MAX_STACK];
    int         modal_count;

    lm_input    input;
    lm_input    prev_input;

    lm_canvas   canvas;
    int         viewport_w, viewport_h;

    float       time;
    float       dt;
    float       start_time;

    int         layout_dirty;
    int         style_dirty;
    int         in_layout;
    int         in_paint;
    int         initialized;
    int         mouse_inside;

    float       hover_time;
    lm_node*    tooltip_node;

    float       last_click_time;
    lm_node*    last_click_node;

    int         theme_dark;
    int         low_power;      /* 1 = low-power renderer (default) */
    int         ttf_count;      /* registered TrueType fonts */
    struct { char name[24]; lm_ttf font; } ttf_fonts[4];
    int         scrollbar_w;
    int         select_hover;
    int         tab_focus_active;
    lm_node*    press_target;
    float       press_x, press_y;
    int         select_pressed;
    char        clipboard[512];
    int         clipboard_len;
    lm_node*    hover_element;

    const char* user_css;
    int         user_css_len;
};

/* ---- Class interning & lookup ------------------------------------------ */
static int lm_class_id(lm_ctx* c, const char* name) {
    for (int i = 0; i < c->class_count; i++) {
        if (lm_streq_(c->class_names[i], name)) return i;
    }
    if (c->class_count >= LM_MAX_CLASSES) return -1;
    char* copy = lm_arena_strdup(&c->mem, name);
    if (!copy) return -1;
    c->class_names[c->class_count] = copy;
    return c->class_count++;
}

static void lm_class_mask_from_string(lm_ctx* c, const char* s,
                                      uint64_t* lo, uint64_t* hi) {
    *lo = 0;
    *hi = 0;
    if (!s) return;
    int i = 0;
    int len = (int)lm_strlen_(s);
    while (i < len) {
        while (i < len && lm_is_space((unsigned char)s[i])) i++;
        int start = i;
        while (i < len && !lm_is_space((unsigned char)s[i])) i++;
        if (i > start) {
            char tmp[64];
            int n = i - start;
            if (n > 63) n = 63;
            lm_memcpy_(tmp, s + start, (size_t)n);
            tmp[n] = 0;
            int id = lm_class_id(c, tmp);
            if (id >= 0) {
                if (id < 64) *lo |= ((uint64_t)1 << id);
                else *hi |= ((uint64_t)1 << (id - 64));
            }
        }
    }
}

/* ---- Basic node operations -------------------------------------------- */
static lm_node* lm_node_new(lm_ctx* c, int type) {
    if (c->node_count >= LM_MAX_NODES) return NULL;
    lm_node* n = (lm_node*)lm_arena_alloc(&c->mem, sizeof(lm_node));
    if (!n) return NULL;
    lm_memset_(n, 0, sizeof(*n));
    n->type = (uint16_t)type;
    n->tag = BG_TAG_UNKNOWN;
    n->av_opacity = 1.0f;
    n->av_scale = 1.0f;
    n->av_bg = lm_rgba_transparent();
    n->av_fg = lm_rgba_make(30, 41, 59, 255);
    n->av_border = lm_rgba_transparent();
    c->node_count++;
    return n;
}

static void lm_node_append(lm_node* parent, lm_node* child) {
    if (!parent || !child) return;
    child->parent = parent;
    child->prev = parent->last;
    child->next = NULL;
    if (parent->last) parent->last->next = child;
    else parent->first = child;
    parent->last = child;
    child->depth = parent->depth + 1;
}

static void lm_node_insert_before(lm_node* parent, lm_node* ref, lm_node* child) {
    if (!parent || !child) return;
    if (!ref) {
        lm_node_append(parent, child);
        return;
    }
    child->parent = parent;
    child->next = ref;
    child->prev = ref->prev;
    if (ref->prev) ref->prev->next = child;
    else parent->first = child;
    ref->prev = child;
    child->depth = parent->depth + 1;
}

static void lm_node_detach(lm_node* n) {
    if (!n || !n->parent) return;
    if (n->prev) n->prev->next = n->next;
    else n->parent->first = n->next;
    if (n->next) n->next->prev = n->prev;
    else n->parent->last = n->prev;
    n->parent = NULL;
    n->prev = NULL;
    n->next = NULL;
}

static int lm_node_is_element(const lm_node* n) {
    return n && n->type == BG_NODE_ELEMENT;
}
static lm_node* lm_node_child_element(lm_node* n) {
    if (!n) return NULL;
    lm_node* p = n->first;
    while (p && p->type != BG_NODE_ELEMENT) p = p->next;
    return p;
}
static lm_node* lm_node_next_element(lm_node* n) {
    if (!n) return NULL;
    lm_node* p = n->next;
    while (p && p->type != BG_NODE_ELEMENT) p = p->next;
    return p;
}
static lm_node* lm_node_prev_element(lm_node* n) {
    if (!n) return NULL;
    lm_node* p = n->prev;
    while (p && p->type != BG_NODE_ELEMENT) p = p->prev;
    return p;
}
static lm_node* lm_node_next_any(lm_node* n) {
    return n ? n->next : NULL;
}

/* Pre-order traversal: return the next visible node (for iterating all nodes) */
static lm_node* lm_node_next_in_tree(lm_node* n) {
    if (!n) return NULL;
    if (n->first) return n->first;
    while (n) {
        if (n->next) return n->next;
        n = n->parent;
    }
    return NULL;
}

static void lm_node_set_attrs_defaults(lm_ctx* c, lm_node* n);
static void lm_node_set_text_raw(lm_ctx* c, lm_node* n, const char* text);
static void lm_node_add_text(lm_ctx* c, lm_node* n, const char* text);
float lm_attr_float(lm_node* n, const char* name, float fallback);
int lm_attr_int(lm_node* n, const char* name, int fallback);

/* ---- Attributes ------------------------------------------------------- */
static lm_attribute* lm_attr_find(lm_node* n, const char* name) {
    if (!n || !name) return NULL;
    for (int i = 0; i < n->attr_count; i++) {
        if (n->attrs[i].name && lm_streq_(n->attrs[i].name, name)) return &n->attrs[i];
    }
    return NULL;
}
static const char* lm_attr_get(lm_node* n, const char* name) {
    lm_attribute* a = lm_attr_find(n, name);
    return a ? a->value : NULL;
}
static int lm_attr_exists(lm_node* n, const char* name) {
    return lm_attr_find(n, name) != NULL;
}
static void lm_attr_set(lm_ctx* c, lm_node* n, const char* name, const char* value) {
    if (!n || !name) return;
    lm_attribute* a = lm_attr_find(n, name);
    if (a) {
        a->value = value ? lm_arena_strdup(&c->mem, value) : NULL;
        return;
    }
    if (n->attr_count >= n->attr_cap) {
        int newcap = n->attr_cap ? n->attr_cap * 2 : 4;
        lm_attribute* arr = (lm_attribute*)lm_arena_alloc(&c->mem, sizeof(lm_attribute) * (size_t)newcap);
        if (!arr) return;
        if (n->attrs) lm_memcpy_(arr, n->attrs, sizeof(lm_attribute) * (size_t)n->attr_count);
        n->attrs = arr;
        n->attr_cap = newcap;
    }
    n->attrs[n->attr_count].name = lm_arena_strdup(&c->mem, name);
    n->attrs[n->attr_count].value = value ? lm_arena_strdup(&c->mem, value) : NULL;
    n->attr_count++;
}
static void lm_attr_remove(lm_ctx* c, lm_node* n, const char* name) {
    (void)c;
    if (!n) return;
    for (int i = 0; i < n->attr_count; i++) {
        if (n->attrs[i].name && lm_streq_(n->attrs[i].name, name)) {
            for (int j = i; j < n->attr_count - 1; j++) n->attrs[j] = n->attrs[j + 1];
            n->attr_count--;
            return;
        }
    }
}

static void lm_node_set_id(lm_ctx* c, lm_node* n, const char* id) {
    n->id = id ? lm_arena_strdup(&c->mem, id) : NULL;
    (void)c;
}
static void lm_node_set_class(lm_ctx* c, lm_node* n, const char* cls) {
    n->classes = cls ? lm_arena_strdup(&c->mem, cls) : NULL;
    lm_class_mask_from_string(c, cls, &n->class_mask, &n->class_mask2);
}

static void lm_mark_layout_dirty(lm_ctx* c) {
    c->layout_dirty = 1;
    c->style_dirty = 1;
}

/* Mark node dirty and propagate upward */
static void lm_node_touch(lm_ctx* c, lm_node* n) {
    while (n) {
        n->flags |= BG_NF_DIRTY_STYLE | BG_NF_DIRTY_LAYOUT;
        n = n->parent;
    }
    lm_mark_layout_dirty(c);
}

static int lm_node_is_inline_level(const lm_node* n) {
    if (!n) return 0;
    if (n->type == BG_NODE_TEXT) return 1;
    if (n->type != BG_NODE_ELEMENT) return 0;
    return n->st.display == BG_DISPLAY_INLINE ||
           n->st.display == BG_DISPLAY_INLINE_BLOCK;
}

static int lm_node_is_void_tag(int tag) {
    return tag == BG_TAG_BR || tag == BG_TAG_HR || tag == BG_TAG_IMG ||
           tag == BG_TAG_META || tag == BG_TAG_LINK || tag == BG_TAG_INPUT;
}

static lm_node* lm_node_find_id(lm_node* root, const char* id) {
    if (!root || !id) return NULL;
    if (root->type == BG_NODE_ELEMENT && root->id && lm_streq_(root->id, id)) return root;
    for (lm_node* ch = root->first; ch; ch = ch->next) {
        lm_node* r = lm_node_find_id(ch, id);
        if (r) return r;
    }
    return NULL;
}

static void lm_node_clear_children(lm_ctx* c, lm_node* n) {
    (void)c;
    n->first = NULL;
    n->last = NULL;
}

/* ---- Node text -------------------------------------------------------- */
static void lm_node_set_text_raw(lm_ctx* c, lm_node* n, const char* text) {
    lm_node_clear_children(c, n);
    if (!text) { n->text = NULL; return; }
    n->text = lm_arena_strdup(&c->mem, text);
    lm_node_touch(c, n);
}

static void lm_node_add_text(lm_ctx* c, lm_node* n, const char* text) {
    if (!text || !*text) return;
    lm_node* t = lm_node_new(c, BG_NODE_TEXT);
    if (!t) return;
    t->text = lm_arena_strdup(&c->mem, text);
    lm_node_append(n, t);
}

static const char* lm_node_collect_text(lm_node* n, char* out, int cap, int* used) {
    if (!n || !out || !used || *used >= cap - 1) return out;
    if (n->type == BG_NODE_TEXT && n->text) {
        int len = (int)lm_strlen_(n->text);
        for (int i = 0; i < len && *used < cap - 1; i++) out[(*used)++] = n->text[i];
        out[*used] = 0;
    }
    for (lm_node* ch = n->first; ch; ch = ch->next) {
        lm_node_collect_text(ch, out, cap, used);
    }
    return out;
}

