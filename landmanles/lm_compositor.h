#ifndef LANDMANLES_LM_COMPOSITOR_H
#define LANDMANLES_LM_COMPOSITOR_H

#include "lm_core.h"

LM_NS_BEGIN

/* ---- External GUI surfaces (LVGL / emWin / u8g2 / custom) ---------------
 *
 * Landmanles cannot link another GUI library, but it can *host* one: the foreign
 * toolkit keeps rendering into its own pixel buffer (its usual flush target),
 * and Landmanles composites that buffer into a window and forwards pointer/key
 * events back into the toolkit's coordinate space.
 *
 *   static lv_disp_draw_buf_t draw_buf;          // e.g. LVGL
 *   static lv_color_t buf[320 * 240];            // RGB565
 *   lm_surface s;
 *   lm_surface_init(&s, buf, 320, 240, 320, BG_SURF_RGB565);
 *   lm_surface_set_rect(&s, (lm_rect){40, 120, 640, 480}); // 2x upscale
 *   lm_surface_set_owner(&s, 0);                 // fuse into window #0
 *   lm_surface_on_input(&s, lvgl_pointer_cb, NULL);
 *   lm_wm_add_surface(wm, &s);
 *   ... each frame: lv_timer_handler(); lm_wm_frame(wm, &in, dt);
 *
 * The callback runs every frame the surface is shown and receives coordinates
 * already mapped into the surface's own pixel space (0..w-1, 0..h-1), which is
 * what LVGL's indev driver expects. Supported source formats: RGBA8888,
 * BGRA8888, RGB888 and RGB565. Scaling is nearest-neighbour; opacity is
 * applied per pixel.
 */
#ifndef LM_MAX_SURFACES
#define LM_MAX_SURFACES 4
#endif

typedef enum lm_surf_format {
    BG_SURF_RGBA8888 = 0,   /* uint32 0xRRGGBBAA */
    BG_SURF_BGRA8888 = 1,   /* uint32 0xAARRGGBB */
    BG_SURF_RGB888   = 2,   /* 3 bytes R,G,B per pixel */
    BG_SURF_RGB565   = 3    /* uint16, LVGL's default */
} lm_surf_format;

typedef struct lm_surface lm_surface;
typedef void (*lm_surface_input_fn)(lm_surface* s, float x, float y,
                                    int down, int pressed, int released,
                                    float wheel, void* user);
typedef void (*lm_surface_key_fn)(lm_surface* s, int key, uint8_t mods,
                                  void* user);

struct lm_surface {
    const void* px;         /* foreign framebuffer, owned by the toolkit */
    int         w, h;       /* source size in pixels */
    int         stride_px;  /* row stride in pixels (3-byte units for RGB888) */
    int         format;
    int         vis;
    int         owner;      /* -1 = screen level, else window/task index */
    lm_rect     rect;       /* placement, in owner coordinate space */
    float       opacity;
    int         z;
    lm_surface_input_fn input;
    lm_surface_key_fn   key;
    void*       user;
    int         last_down;
    float       last_x, last_y;
};

void lm_surface_init(lm_surface* s, const void* px, int w, int h,
                     int stride_px, int format);
void lm_surface_set_rect(lm_surface* s, lm_rect r);
void lm_surface_set_owner(lm_surface* s, int owner);
void lm_surface_set_opacity(lm_surface* s, float a);
void lm_surface_set_visible(lm_surface* s, int v);
void lm_surface_set_z(lm_surface* s, int z);
void lm_surface_on_input(lm_surface* s, lm_surface_input_fn fn, void* user);
void lm_surface_on_key(lm_surface* s, lm_surface_key_fn fn, void* user);

/* ---- Multi-window manager : one window = one isolated namespace ---------
 *
 * Every lm_window owns its OWN lm_ctx, hence its own document arena, style
 * table, widget state and input.  Windows never share a DOM or a pool, so a
 * window that fails is *quarantined* instead of taking the others down.
 *
 *   lm_window_manager* wm = lm_wm_create(fb, 800, 600, 800);
 *   lm_wm_add(wm, "Telemetry", r0, HTML_A, CSS_A, bufA, bw, bh, bw);
 *   lm_wm_add(wm, "Incidents", r1, HTML_B, CSS_B, bufB, bw, bh, bw);
 *   lm_wm_fault(wm, 1);               // simulate a crash inside window #1
 *   lm_wm_frame(wm, &input, dt);      // #0 and #2 keep running normally
 *   int alive = lm_wm_healthy(wm);    // -> 2
 *   lm_wm_destroy(wm);
 *
 * Passing pixels == NULL lets a window render straight into the composite
 * surface (its frame must lie inside it).  A faulted window draws a recovery
 * card with "Restart" / "Close" buttons; clicking them restarts or hides the
 * window, and its ctx is never entered while quarantined.
 *
 * Wallpaper: lm_wm_set_background_image() scales a large image to cover the
 * whole composite surface (nearest sampling), behind every window.
 */
#ifndef LM_MAX_WINDOWS
#define LM_MAX_WINDOWS      4
#ifndef LM_WM_TASKBAR_H
#define LM_WM_TASKBAR_H     36
#endif
#endif
#ifndef LM_MAX_WM
#define LM_MAX_WM           2
#endif
#ifndef LM_WM_MEM_BYTES
#define LM_WM_MEM_BYTES     (3u * 1024u * 1024u)  /* per-window arena */
#endif

typedef struct lm_window {
    lm_ctx*   ctx;          /* private namespace (NULL once quarantined) */
    lm_rect   frame;        /* position on the desktop surface */
    uint32_t* pixels;       /* optional offscreen target (RGBA8888) */
    int       buf_w, buf_h, buf_stride;
    int       visible;
    int       faulted;      /* 1 = crashed/quarantined, draws recovery card */
    const char* title;
    /* reload recipe, kept so a quarantined window can be restarted */
    const char* html;
    const char* css;
    uint8_t*    mem;        /* private arena block for restart */
    /* drag + bounce physics */
    float       vx, vy;     /* current velocity in px/s */
    int         dragging;   /* 1 while the title bar is held */
    float       drag_dx, drag_dy;
    /* desktop shell state */
    int         z;          /* stacking order, higher = on top */
    int         minimized;
    int         maximized;
    lm_rect     saved_frame;
} lm_window;

typedef struct lm_window_manager {
    lm_window wins[LM_MAX_WINDOWS];
    int       count;
    uint32_t* out;          /* composite surface */
    int       out_w, out_h, out_stride;
    uint32_t  lm_color;     /* wallpaper fallback color */
    const uint32_t* lm_img; /* optional wallpaper image */
    int       lm_img_w, lm_img_h;
    lm_surface* surfaces[LM_MAX_SURFACES];
    int       surface_count;
    /* optional window physics + CRT post-processing */
    int       bounce;       /* 1 = inertia + elastic collisions */
    float     bounce_damp;  /* default 0.8 */
    int       crt;          /* scanline/chroma strength 0..255, 0 = off */
    int       glitch;       /* pending glitch flash */
    uint32_t  glitch_seed;
    int       drag_index;   /* window being dragged, -1 = none */
    float     drag_last_x, drag_last_y;
    float     drag_vx, drag_vy;
    /* shell: focus, clock, lock screen, software cursor */
    int       focus;
    float     clock;
    float     last_title_click;
    int       last_title_win;
    int       locked;
    int       cursor;
    int       taskbar;      /* 1 = bottom taskbar with window buttons */
} lm_window_manager;

lm_window_manager* lm_wm_create(uint32_t* out, int w, int h, int stride);
int  lm_wm_add(lm_window_manager* m, const char* title, lm_rect frame,
               const char* html, const char* css,
               uint32_t* pixels, int bw, int bh, int bstride);
void lm_wm_set_visible(lm_window_manager* m, int i, int v);
void lm_wm_set_background(lm_window_manager* m, uint32_t rgba);
void lm_wm_set_background_image(lm_window_manager* m, const uint32_t* px, int w, int h);
int  lm_wm_restart(lm_window_manager* m, int i);
void lm_wm_close(lm_window_manager* m, int i);
void lm_wm_fault(lm_window_manager* m, int i);
void lm_wm_clear_fault(lm_window_manager* m, int i);
int  lm_wm_healthy(const lm_window_manager* m);
int  lm_wm_hit(const lm_window_manager* m, float x, float y);
void lm_wm_set_bounce(lm_window_manager* m, int on);
void lm_wm_raise(lm_window_manager* m, int i);
void lm_wm_set_z(lm_window_manager* m, int i, int z);
int  lm_wm_focused(const lm_window_manager* m);
void lm_wm_minimize(lm_window_manager* m, int i);
void lm_wm_restore(lm_window_manager* m, int i);
int  lm_wm_is_minimized(const lm_window_manager* m, int i);
void lm_wm_resize(lm_window_manager* m, int i, int w, int h);
void lm_wm_set_taskbar(lm_window_manager* m, int on);
int  lm_wm_taskbar_height(const lm_window_manager* m);
void lm_wm_maximize(lm_window_manager* m, int i);
void lm_wm_toggle_maximize(lm_window_manager* m, int i);
int  lm_wm_is_maximized(const lm_window_manager* m, int i);
void lm_wm_set_cursor(lm_window_manager* m, int on);
void lm_wm_set_lock(lm_window_manager* m, int locked);
int  lm_wm_is_locked(const lm_window_manager* m);
void lm_wm_set_crt(lm_window_manager* m, int strength);
void lm_wm_set_velocity(lm_window_manager* m, int i, float vx, float vy);
void lm_wm_glitch(lm_window_manager* m, uint32_t seed);
void lm_screen_crt(uint32_t* px, int w, int h, int stride, int strength);
void lm_screen_glitch(uint32_t* px, int w, int h, int stride, uint32_t seed);
void lm_wm_frame(lm_window_manager* m, const lm_input* in, float dt);
void lm_wm_destroy(lm_window_manager* m);

/* ---- Task namespace : task::add / split-screen / overlay / resolution ----
 *
 * A lm_task_screen is a small compositor that runs several *processes* (tasks)
 * on one framebuffer.  Every task is again a fully isolated lm_ctx namespace,
 * so a task can be restarted or quarantined without touching its neighbours.
 *
 * Layout modes (chosen per task):
 *   BG_TASK_SPLIT_H  side-by-side columns   (shared equally with peer SPLIT_H)
 *   BG_TASK_SPLIT_V  stacked rows           (shared equally with peer SPLIT_V)
 *   BG_TASK_TILE     automatic grid         (columns derived from aspect)
 *   BG_TASK_OVERLAY  drawn on top of all others; full screen or its own frame
 *   BG_TASK_FIXED    use the exact frame passed to lm_task_add()
 *
 * Resolution: each task may render at its own internal resolution, which is
 * then scaled to its on-screen frame.  Pass 0,0 to lm_task_set_resolution()
 * (or never call it) for AUTO mode: the task renders 1:1 with its frame, i.e.
 * it auto-detects the current layout size.  This is handy to cut fill-rate on
 * small MCU panels (render 160x120, scale up) or to supersample.
 *
 * Typical use (the C spelling of `task::add`):
 *
 *   static uint32_t fb[800*480];
 *   lm_task_screen* s = lm_task_create(fb, 800, 480, 800);
 *   lm_task_add(s, "hmi",     HTML_A, CSS_A, BG_TASK_SPLIT_H, (lm_rect){0});
 *   lm_task_add(s, "graphs",  HTML_B, CSS_B, BG_TASK_SPLIT_H, (lm_rect){0});
 *   lm_task_add(s, "hud",     HTML_C, CSS_C, BG_TASK_OVERLAY, (lm_rect){0,0,800,48});
 *   lm_task_set_resolution(s, 0, 400, 240);   // half-res panel, auto-scaled
 *   lm_task_frame(s, &input, dt);             // composite all tasks
 *   lm_task_destroy(s);
 */
#ifndef LM_MAX_TASKS
#define LM_MAX_TASKS        4
#endif
#ifndef LM_MAX_TASK_SCREENS
#define LM_MAX_TASK_SCREENS 2
#endif
#ifndef LM_TASK_MEM_BYTES
#define LM_TASK_MEM_BYTES   (2u * 1024u * 1024u)  /* per-task arena */
#endif
#ifndef LM_TASK_SCRATCH_W
#define LM_TASK_SCRATCH_W   1024
#endif
#ifndef LM_TASK_SCRATCH_H
#define LM_TASK_SCRATCH_H   800
#endif

typedef enum lm_task_mode {
    BG_TASK_SPLIT_H = 0,
    BG_TASK_SPLIT_V = 1,
    BG_TASK_TILE    = 2,
    BG_TASK_OVERLAY = 3,
    BG_TASK_FIXED   = 4
} lm_task_mode;

typedef struct lm_task {
    lm_ctx*     ctx;        /* private namespace (NULL when killed) */
    const char* name;
    lm_task_mode mode;
    lm_rect     frame;      /* on-screen rectangle (computed or fixed) */
    int         res_w, res_h;  /* internal render resolution; 0,0 = auto */
    int         visible;
    int         faulted;    /* quarantined: recovery card is shown */
    float       opacity;    /* composite alpha, 0..1 (default 1) */
    int         z;          /* higher draws later */
    /* reload recipe, kept so a faulted task can be restarted */
    const char* html;
    const char* css;
    uint8_t*    mem;
    float       uptime;     /* seconds this namespace has been running */
} lm_task;

typedef struct lm_task_screen {
    lm_task   tasks[LM_MAX_TASKS];
    int       count;
    uint32_t* out;
    int       out_w, out_h, out_stride;
    uint32_t  lm_color;     /* desktop clear color, packed 0xRRGGBBAA */
    const uint32_t* lm_img; /* optional wallpaper image */
    int       lm_img_w, lm_img_h;
    lm_surface* surfaces[LM_MAX_SURFACES];
    int       surface_count;
} lm_task_screen;

lm_task_screen* lm_task_create(uint32_t* out, int w, int h, int stride);
int  lm_task_add(lm_task_screen* s, const char* name,
                 const char* html, const char* css,
                 lm_task_mode mode, lm_rect frame);
void lm_task_set_mode(lm_task_screen* s, int i, lm_task_mode mode);
void lm_task_set_frame(lm_task_screen* s, int i, lm_rect frame);
void lm_task_set_resolution(lm_task_screen* s, int i, int w, int h);
void lm_task_set_opacity(lm_task_screen* s, int i, float a);
void lm_task_set_visible(lm_task_screen* s, int i, int v);
void lm_task_set_z(lm_task_screen* s, int i, int z);
void lm_task_set_background(lm_task_screen* s, uint32_t rgba);
void lm_task_set_background_image(lm_task_screen* s, const uint32_t* px, int w, int h);
void lm_task_fault(lm_task_screen* s, int i);
void lm_task_kill(lm_task_screen* s, int i);
int  lm_task_restart(lm_task_screen* s, int i);
void lm_task_close(lm_task_screen* s, int i);
int  lm_task_healthy(const lm_task_screen* s);
int  lm_task_hit(const lm_task_screen* s, float x, float y);
lm_rect lm_task_rect(const lm_task_screen* s, int i);
void lm_task_frame(lm_task_screen* s, const lm_input* in, float dt);
void lm_task_destroy(lm_task_screen* s);
int  lm_wm_add_surface(lm_window_manager* m, lm_surface* s);
int  lm_task_add_surface(lm_task_screen* s, lm_surface* surf);

/* task-list snapshot: name, index and running time (seconds) */
typedef struct lm_task_info {
    const char* name;
    int         index;
    float       uptime;
    int         running;    /* ctx alive, visible and not faulted */
} lm_task_info;
int  lm_task_get(const lm_task_screen* s, lm_task_info* out, int max);
int  lm_task_kill_name(lm_task_screen* s, const char* name);


LM_NS_END

#endif /* LANDMANLES_LM_COMPOSITOR_H */
