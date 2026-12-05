#ifndef LANDMANLES_LM_CORE_H
#define LANDMANLES_LM_CORE_H

#include "lm_base.h"

LM_NS_BEGIN

/* ---- Keyboard --------------------------------------------------------- */
typedef enum lm_key {
    BG_KEY_NONE = 0,
    BG_KEY_BACKSPACE,
    BG_KEY_DELETE,
    BG_KEY_ENTER,
    BG_KEY_TAB,
    BG_KEY_ESCAPE,
    BG_KEY_LEFT,
    BG_KEY_RIGHT,
    BG_KEY_UP,
    BG_KEY_DOWN,
    BG_KEY_HOME,
    BG_KEY_END,
    BG_KEY_PAGE_UP,
    BG_KEY_PAGE_DOWN,
    BG_KEY_INSERT,
    BG_KEY_SPACE,
    BG_KEY_F1, BG_KEY_F2, BG_KEY_F3, BG_KEY_F4,
    BG_KEY_F5, BG_KEY_F6, BG_KEY_F7, BG_KEY_F8,
    BG_KEY_F9, BG_KEY_F10, BG_KEY_F11, BG_KEY_F12,
    BG_KEY_A, BG_KEY_C, BG_KEY_V, BG_KEY_X,
    BG_KEY_Z, BG_KEY_Y, BG_KEY_S, BG_KEY_G,
    BG_KEY_PRINT,
    BG_KEY_COUNT
} lm_key;

#define BG_MOD_SHIFT  0x01
#define BG_MOD_CTRL   0x02
#define BG_MOD_ALT    0x04
#define BG_MOD_SUPER  0x08

typedef struct lm_key_event {
    int      key;        /* lm_key */
    uint32_t ch;         /* printable char (UTF-32), 0 = none */
    uint8_t  mods;       /* BG_MOD_* */
} lm_key_event;

typedef struct lm_input {
    float    mouse_x, mouse_y;
    uint8_t  mouse_down;     /* bit 0=left 1=right 2=middle */
    uint8_t  mouse_pressed;  /* pressed this frame */
    uint8_t  mouse_released; /* released this frame */
    float    wheel;          /* wheel delta (positive = down) */
    lm_key_event keys[LM_MAX_INPUT_KEYS];
    int      key_count;
    int      viewport_w, viewport_h;
} lm_input;

void lm_input_begin(lm_input* in, int viewport_w, int viewport_h);
void lm_input_mouse(lm_input* in, float x, float y);
void lm_input_button(lm_input* in, int button, int down);
void lm_input_wheel(lm_input* in, float delta);
void lm_input_key(lm_input* in, int key, uint8_t mods);
void lm_input_char(lm_input* in, uint32_t codepoint, uint8_t mods);


/* ---- Lifecycle -------------------------------------------------------- */
lm_ctx* lm_create(void* memory, size_t size);
void    lm_destroy(lm_ctx* ctx);
int     lm_load(lm_ctx* ctx, const char* html, const char* css);
void    lm_mark_dirty(lm_ctx* ctx);
void    lm_set_viewport(lm_ctx* ctx, int w, int h);

/* ---- Frame loop ------------------------------------------------------- */
void lm_frame(lm_ctx* ctx, const lm_input* in, float dt,
              uint32_t* pixels, int w, int h, int stride_px);

/* ---- DOM query & mutation --------------------------------------------- */
lm_node*    lm_by_id(lm_ctx* ctx, const char* id);
const char* lm_tag_name(lm_node* n);
const char* lm_attr(lm_node* n, const char* name);
int         lm_has_attr(lm_node* n, const char* name);
float       lm_attr_float(lm_node* n, const char* name, float fallback);
int         lm_attr_int(lm_node* n, const char* name, int fallback);
void        lm_set_attr(lm_ctx* ctx, lm_node* n, const char* name, const char* value);
void        lm_del_attr(lm_ctx* ctx, lm_node* n, const char* name);
const char* lm_text(lm_node* n);
void        lm_set_text(lm_ctx* ctx, lm_node* n, const char* utf8);
void        lm_set_html(lm_ctx* ctx, lm_node* n, const char* html);
void        lm_append_html(lm_ctx* ctx, lm_node* n, const char* html);
void        lm_add_class(lm_ctx* ctx, lm_node* n, const char* cls);
void        lm_remove_class(lm_ctx* ctx, lm_node* n, const char* cls);
int         lm_has_class(lm_node* n, const char* cls);
void        lm_toggle_class(lm_ctx* ctx, lm_node* n, const char* cls, int on);
lm_node*    lm_create_node(lm_ctx* ctx, lm_node* parent, const char* tag);
void        lm_remove_node(lm_ctx* ctx, lm_node* n);
void        lm_set_inline_style(lm_ctx* ctx, lm_node* n, const char* css);

/* ---- Widget state ----------------------------------------------------- */
const char* lm_value(lm_node* n);
void        lm_set_value(lm_ctx* ctx, lm_node* n, const char* value);
int         lm_is_checked(lm_node* n);
void        lm_set_checked(lm_ctx* ctx, lm_node* n, int checked);
float       lm_node_value(lm_node* n);
void        lm_set_node_value(lm_ctx* ctx, lm_node* n, float value);
void        lm_focus(lm_ctx* ctx, lm_node* n);
void        lm_blur(lm_ctx* ctx);
lm_node*    lm_focused(lm_ctx* ctx);
lm_node*    lm_hovered(lm_ctx* ctx);

/* ---- Overlays / notifications ----------------------------------------- */
void lm_modal(lm_ctx* ctx, lm_node* n, int open);
void lm_close_modals(lm_ctx* ctx);
void lm_toast(lm_ctx* ctx, const char* text);

/* ---- Effects, images, trees, power mode ------------------------------- */
/*
 * lm_fill_glass - draw a frosted-glass (glassmorphism) panel.
 *
 *   Samples whatever is already painted underneath `r`, box-blurs it by `blur`
 *   pixels, then lays a translucent white tint (`tint_alpha`, 0..1) plus a
 *   bright hairline top border and a soft bottom shading to fake refraction.
 *   `r` is in device pixels; `radius` is the corner radius.
 *
 *   Usage (direct call):
 *     lm_fill_glass(ctx, (lm_rect){40, 40, 320, 180}, 16.0f, 0.10f, 12);
 *
 *   Usage (markup widget, painted in normal DOM order):
 *     <glass blur='12' tint='0.10'></glass>
 *   Give the element a size with CSS (width/height) or inline style. To float
 *   it above other content use position:absolute; z-index:1.
 */
void lm_fill_glass(lm_ctx* ctx, lm_rect r, float radius, float tint_alpha, int blur);

/*
 * lm_set_image - show a raster image inside an <img> node.
 *
 *   The pixels are 0xRRGGBBAA (same packing as the framebuffer), row-major,
 *   top-down, and MUST outlive the node (static array or caller-owned). The
 *   image is drawn scaled to the element box with bilinear filtering.
 *   Pass (NULL,0,0) to clear.
 *
 *   Usage:
 *     static uint32_t logo[64*64] = { ... };   // fill however you like
 *     lm_set_image(ctx, lm_by_id(ctx, "logo"), logo, 64, 64);
 *   Markup:  <img id='logo' style='width:64px;height:64px'></img>
 */
void lm_set_image(lm_ctx* ctx, lm_node* n, const uint32_t* rgba, int w, int h);

/*
 * QOI images - optional, self-contained decoder (no libc, no external code).
 *
 *   QOI is a tiny lossless format ("Quite OK Image").  lm_qoi_decode() turns a
 *   QOI blob into the same 0xRRGGBBAA buffer lm_set_image() expects, so images
 *   can be embedded as byte arrays and used without any image library.
 *
 *   static const unsigned char logo_qoi[] = { 'q','o','i','f', ... };
 *   lm_qoi_desc info;
 *   static uint32_t px[64 * 64];
 *   if (lm_qoi_decode(logo_qoi, sizeof logo_qoi, px, 64 * 64, &info))
 *       lm_set_image(ctx, lm_by_id(ctx, "logo"), px, info.width, info.height);
 *
 *   Define LM_NO_QOI to compile the decoder out (saves ~2 KB of code).
 */
typedef struct lm_qoi_desc {
    uint32_t width;
    uint32_t height;
    uint8_t  channels;     /* 3 = RGB, 4 = RGBA */
    uint8_t  colorspace;   /* 0 = sRGB with linear alpha, 1 = all linear */
} lm_qoi_desc;
int lm_qoi_info(const void* data, size_t len, lm_qoi_desc* out);
int lm_qoi_decode(const void* data, size_t len, uint32_t* out, size_t out_cap,
                  lm_qoi_desc* info);

/*
 * Low-power mode - ON by default.
 *
 *   When enabled the renderer prefers cheaper paths: the glass blur samples
 *   every other pixel and CSS transitions snap instead of animating. Disable
 *   it when you want maximum fidelity on a fast device.
 *
 *     lm_set_low_power(ctx, 0);    // high fidelity
 *     int on = lm_low_power(ctx);  // query, defaults to 1
 */
void lm_set_low_power(lm_ctx* ctx, int on);
int  lm_low_power(lm_ctx* ctx);

/*
 * TrueType fonts - load a .ttf once from a memory buffer, then draw text.
 *
 *   lm_load_ttf(ctx, "ui", bytes, len)  registers up to 4 fonts per context.
 *   lm_load_ttf_global("ui", bytes, len) registers a GLOBAL font: every
 *     context (including windows/tasks created later) can draw with it, and
 *     `font=''` / NULL selects the first global font as the default.
 *     bytes MUST outlive the context (static or caller-owned). Returns 1 on
 *     success, 0 on unsupported/corrupt data.
 *
 *   Storage may be a plain .ttf or a .ttc TrueType collection (first face is
 *   used). Outlines must be glyf-based; CFF/OTF-only fonts are rejected.
 *
 *   lm_draw_ttf(ctx, "ui", x, baseline_y, "Hello", 5, 32.0f, 0xFFFFFFFFu)
 *     draws anti-aliased text starting at `x` on `baseline_y`. `len` < 0 means
 *     NUL-terminated. `color` is packed 0xRRGGBBAA. The string is decoded as
 *     UTF-8, so CJK / Cyrillic / Greek BMP codepoints work when the font has
 *     them (cmap format 4).
 *
 *   Markup:  <ttf font='ui' size='30'>Aa Bb Cc</ttf>
 *            <ttf size='22'>no font attribute = first global font</ttf>
 */
int  lm_load_ttf(lm_ctx* ctx, const char* name, const void* data, size_t size);
int  lm_load_ttf_global(const char* name, const void* data, size_t size);
int  lm_ttf_global_count(void);
/* On-demand glyph cache statistics (rasterized once, reused via LRU). */
int  lm_ttf_glyph_cache_hits(void);
int  lm_ttf_glyph_cache_misses(void);
void lm_draw_ttf(lm_ctx* ctx, const char* name, float x, float baseline,
                 const char* s, int len, float px, uint32_t color);

/* ---- Events & variables ----------------------------------------------- */
void lm_on(lm_ctx* ctx, const char* action, lm_action_fn fn, void* user);
void lm_emit(lm_ctx* ctx, lm_node* n, const char* action);
void lm_set_var(lm_ctx* ctx, const char* name, const char* value);
void lm_set_theme_dark(lm_ctx* ctx, int dark);

/* ---- Read-only info --------------------------------------------------- */
lm_rect lm_rect_of(lm_node* n);
int     lm_node_visible(lm_node* n);
float   lm_time(lm_ctx* ctx);
void    lm_dump(lm_ctx* ctx);   /* debug: print box tree (requires printf) */

/* Optional simulation/host tools (implemented only when LANDMANLES_HOST is defined) */
#ifdef LANDMANLES_HOST
int lm_host_write_ppm(const char* path, const uint32_t* pixels, int w, int h);
int lm_host_write_png(const char* path, const uint32_t* pixels, int w, int h);
#endif

LM_NS_END

#endif /* LANDMANLES_LM_CORE_H */
