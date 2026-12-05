# Landmanles (lm) — User Guide

Landmanles is a single-entry, header-only HTML/CSS-style GUI library for
bare-metal and embedded systems. You describe the interface as markup, give it
a pixel buffer, input events and a time delta; it parses, lays out, paints and
handles widgets.

- One include: `landmanles.h`, with modules under `landmanles/` (C99, no libc,
  no malloc, no OS calls)
- C++ friendly: everything is inside `namespace landmanles`
- Software renderer: rounded boxes, gradients, shadows, transforms, bitmap and
  TrueType text, vector icons, charts, widgets, animation
- Multi-window / multi-task compositor with per-namespace fault isolation
- Bridges for foreign toolkits (LVGL, emWin, u8g2, any framebuffer)

---

## 1. Include and build

```c
#define LM_IMPLEMENTATION
#include "landmanles.h"
```

Keep `landmanles.h` and the `landmanles/` directory together when copying or
publishing the library. Applications still use one include and define
`LM_IMPLEMENTATION` in exactly one translation unit.

Compile as C99:

```sh
gcc -O2 -std=c99 app.c -o app
```

C++ callers get `landmanles::lm_create` etc. Add this if you prefer the
unqualified spelling:

```cpp
#define LM_IMPLEMENTATION
#include "landmanles.h"
using namespace landmanles;
```

The legacy namespace name `nefu` is still available as an alias.

Do **not** define `LM_HOST` or `LM_DEMO_MAIN` for firmware builds: they pull in
`stdio.h` / `stdlib.h` for file I/O, PNG output and the built-in demo.

---

## 2. Minimal bare-metal program

You provide three things: an RGBA8888 framebuffer, `lm_input` events, and a
monotonic `dt` in seconds.

```c
#define LM_IMPLEMENTATION
#include "landmanles.h"

static uint32_t fb[320 * 240];
static lm_ctx*  ui;

static const char* HTML =
    "<html><body style='margin:0;background:#0b1220;color:#e5e7eb'>"
    "<div style='padding:16px'>"
    "  <h2 style='margin:0'>Fan Control</h2>"
    "  <p>Speed <b>1200</b> rpm</p>"
    "  <button onclick='apply'>Apply</button>"
    "</div></body></html>";

static void on_apply(lm_ctx* ctx, lm_node* n, void* user) {
    (void)ctx; (void)n; (void)user;
    /* ... */
}

void app_init(void) {
    ui = lm_create(NULL, 0);          /* static pool, see memory profiles */
    lm_load(ui, HTML, NULL);
    lm_on(ui, "apply", on_apply, NULL);
    lm_set_viewport(ui, 320, 240);
}

void app_tick(float dt, float mx, float my, int down) {
    lm_input in;
    lm_input_begin(&in, 320, 240);
    lm_input_mouse(&in, mx, my);
    lm_input_button(&in, 0, down);
    lm_frame(ui, &in, dt, fb, 320, 240, 320);
    lcd_flush(fb);                    /* your display driver */
}
```

`lm_frame` signature:

```c
void lm_frame(lm_ctx* ctx, const lm_input* in, float dt,
              uint32_t* pixels, int w, int h, int stride_px);
```

Key calls:

| Call | Purpose |
|---|---|
| `lm_create(mem, size)` | Create a context. Pass `NULL, 0` to use the static pool, or your own writable block (one block per context). |
| `lm_destroy(ctx)` | Release the context. |
| `lm_load(ctx, html, css)` | Parse markup and stylesheet (either may be `NULL`). |
| `lm_set_viewport(ctx, w, h)` | Logical viewport size. |
| `lm_frame(...)` | Render one frame and process input. |
| `lm_on(ctx, "action", fn, user)` | Bind an `onclick`/`onchange` action name. |
| `lm_set_var(ctx, name, value)` | Set a CSS variable / value used by actions. |
| `lm_by_id(ctx, id)` | Look up a DOM node. |
| `lm_set_theme_dark(ctx, on)` | Toggle the built-in dark theme variables. |
| `lm_toast(ctx, text)` | Show a transient notice. |
| `lm_set_low_power(ctx, on)` | Low-power frame skipping (enabled by default). |

Input helpers:

```c
lm_input_begin(&in, w, h);
lm_input_mouse(&in, x, y);
lm_input_button(&in, 0, down);      /* 0 = primary */
lm_input_wheel(&in, delta);
lm_input_key(&in, key, mods);
lm_input_char(&in, codepoint, mods);
```

---

## 3. Supported markup and CSS

Structural tags: `html body div section header footer main nav aside article
span p h1..h6 ul ol li table thead tbody tr td th form label fieldset details
summary dialog hr br b i em strong small code kbd pre a`.

Widgets: `button`, `input[text|password|number|search|checkbox|radio|range|switch]`,
`textarea`, `select`, `option`, `progress`, `meter`, `switch`.

Extended tags: `icon`, `spinner`, `chart`, `gauge`, `rating`, `avatar`, `badge`,
`skeleton`, `kbd`, `tag`, `tree`, `ttf`.

CSS: tag/`#id`/`.class`/`*`, combinators, `:hover :active :focus :checked
:disabled :first-child :last-child`, flexbox, grid, absolute/fixed positioning,
gradients, shadows, radius, opacity, transforms, transitions, `overflow:auto`,
CSS variables. Units: `px % em vw vh fr`.

---

## 4. Memory profiles

All pools are compile-time macros. Defaults target desktop simulation and are
much too large for MCUs.

| Profile | BSS | Flash | Notes |
|---|---|---|---|
| Desktop default | ~62.8 MB | ~160 KB | demo / simulation only |
| Cortex-M4F dashboard (256–512 KB RAM) | ~160 KB | ~166 KB | 30+ cards, TTF |
| Cortex-M0 with CJK TTF | 45.3 KB + 11.1 KB stack | 166 KB | simple CJK UI, 64 KB part |
| Cortex-M0 without TTF | 41.7 KB + 13 KB stack | 157 KB | text/basic widgets |

### 4.1 64 KB Cortex-M0 with TrueType

```c
#define LM_MEM_BYTES        16384
#define LM_LAYOUT_BYTES     6144
#define LM_MAX_NODES        128
#define LM_MAX_RULES        64
#define LM_MAX_DECLS        1024    /* UA stylesheet needs >= 1024 */
#define LM_MAX_ATTRS        256
#define LM_MAX_WM           1
#define LM_MAX_WINDOWS      1
#define LM_WM_MEM_BYTES     64      /* window manager unused */
#define LM_MAX_TASKS        1
#define LM_TASK_MEM_BYTES   64
#define LM_TASK_SCRATCH_W   1
#define LM_TASK_SCRATCH_H   1
#define LM_GLYPH_CACHE_SLOTS 1
#define LM_TTF_COV_SIZE     96      /* 9 KB coverage buffer, <=96 px glyphs */
#define BG_MAXEDGES         384     /* glyph stack 52 KB -> 11 KB */
#define BG_MAXCROSS         192
#define BG_MAXW             192
#define BG_MAXPTS           192
#define BG_MAXCONT          32
```

Measured: 45.3 KB BSS, 11.1 KB worst-case stack, 166 KB flash, zero undefined
libc symbols, CJK TrueType rendering verified.

For the smallest build without TrueType add `#define LM_NO_TTF`, which removes
the coverage buffer and glyph cache: 41.7 KB BSS, 157 KB flash.

### 4.2 Dense dashboard (256–512 KB RAM)

```c
#define LM_MEM_BYTES        131072   /* 30 cards fully laid out */
#define LM_LAYOUT_BYTES     32768
#define LM_MAX_NODES        512
#define LM_MAX_RULES        256
#define LM_MAX_DECLS        2048
#define LM_TTF_COV_SIZE     160
#define BG_MAXEDGES         1024
#define BG_MAXCROSS         512
#define BG_MAXW             512
```

Measured on a 480x320 page: 64 KB arena renders a partially clipped 30-row
page; 131 KB arena + 32 KB layout renders it completely.

Memory guidance:

- DOM + text live in `LM_MEM_BYTES`; a simple card screen needs 16–32 KB.
- Layout scratch is `LM_LAYOUT_BYTES`; 6–8 KB for simple pages, 32 KB for dense ones.
- `lm_create(mem, size)` accepts any writable block, so a 2 GB machine can use
  a large arena without touching the static defaults.

---

## 5. TrueType text

```c
static unsigned char font_bytes[] = { /* .ttf or .ttc in flash */ };
lm_load_ttf(ctx, "ui", font_bytes, sizeof(font_bytes));   /* per context */
lm_load_ttf_global("cjk", font_bytes, sizeof(font_bytes));/* all contexts */

lm_draw_ttf(ctx, "cjk", 20, 60, "Hello 中文", -1, 28.0f, col);
```

In markup:

```html
<ttf font="cjk" size="24">中文测试</ttf>
<ttf size="18">uses the first global font</ttf>
```

Notes:

- Glyphs are rasterized on demand and cached by `(font, size, codepoint)` with
  LRU eviction (`LM_GLYPH_CACHE_SLOTS`, default 192).
- UTF-8 input; cmap format 4 (BMP), including CJK, Greek and Cyrillic.
- `.ttc` collections: the first face is used.
- Font bytes are caller-owned and must stay alive while the context is used.
- Coverage buffer and rasterizer scratch are compile-time sized (see 4.1).

---

## 6. Multi-window namespaces

Each window is an independent `lm_ctx` with its own arena, DOM and input. A
fault in one window is quarantined and the others keep running.

```c
static uint32_t screen[800 * 480];

lm_window_manager* wm = lm_wm_create(screen, 800, 480, 800);
lm_wm_set_background_image(wm, wallpaper, 480, 300);

int a = lm_wm_add(wm, "Telemetry", (lm_rect){ 0, 0, 390, 470 }, html_a, css_a, NULL, 0, 0, 0);
int b = lm_wm_add(wm, "Incidents", (lm_rect){410, 0, 390, 470 }, html_b, css_b, NULL, 0, 0, 0);

lm_wm_fault(wm, b);                 /* simulate a crash  */
int alive = lm_wm_healthy(wm);      /* -> 1               */
lm_wm_restart(wm, b);               /* reload stored HTML */
lm_wm_close(wm, b);                 /* stop and release   */

lm_wm_frame(wm, &in, dt);           /* composite          */
lm_wm_destroy(wm);
```

A crashed window shows a recovery panel with **Restart** and **Close** buttons;
clicking them calls `lm_wm_restart` / `lm_wm_close` for that namespace only.

Other calls: `lm_wm_set_visible`, `lm_wm_set_background`, `lm_wm_hit`,
`lm_wm_clear_fault`.

### Window physics and CRT post-processing

```c
lm_wm_set_bounce(wm, 1);                    /* inertia + elastic collisions */
lm_wm_set_velocity(wm, 0, 900.0f, -400.0f); /* initial kick */
lm_wm_set_crt(wm, 160);                     /* scanlines + chroma split 0..255 */
lm_wm_glitch(wm, 0x1234567u);               /* one-frame glitch flash */
```

- Drag a window by its top 30 px (its title bar). On release the smoothed drag
  velocity is kept, so the window keeps sliding.
- With bounce enabled, windows reflect at the screen edges and against each
  other's AABBs with a damping factor (default 0.8); a hit window also receives
  part of the incoming momentum, so neighbours get knocked away.
- CRT: red channel shifts right by 2 px, blue left by 2 px, odd rows are
  darkened and sparse noise is XORed in, all in integer code (in-place, no
  extra buffer, no floating point). Window physics adds only ~112 bytes per
  window plus a few manager floats.
- Press **Ctrl+Shift+G** to trigger a glitch flash on the composited output
  (row shifts + XOR bands). The same effects are available standalone:
  `lm_screen_crt(px, w, h, stride, strength)` and
  `lm_screen_glitch(px, w, h, stride, seed)`.

### Desktop shell primitives

```c
lm_wm_raise(wm, 0);                  /* bring to front, set focus */
lm_wm_set_z(wm, 1, 99);              /* explicit stacking order */
lm_wm_focused(wm);                   /* focused index or -1 */

lm_wm_minimize(wm, 1);               /* hidden, skipped by hit-test/render */
lm_wm_restore(wm, 1);                /* show again (also un-maximizes) */
int mini = lm_wm_is_minimized(wm, 1);
lm_wm_resize(wm, 0, 520, 320);       /* reflow a window in place */
lm_wm_maximize(wm, 0);               /* fill desktop minus 6 px margin */
lm_wm_toggle_maximize(wm, 0);
lm_wm_is_maximized(wm, 0);

lm_wm_set_taskbar(wm, 1);            /* LM chip + one button per window */
lm_wm_taskbar_height(wm);            /* 36 px, or 0 when disabled */
lm_wm_set_cursor(wm, 1);             /* software arrow cursor */
lm_wm_set_lock(wm, 1);               /* lock screen: dim + padlock */
lm_wm_is_locked(wm);
```

- Clicking a window raises it; the compositor paints windows in z-order.
- The taskbar buttons show a green/grey/red state dot (running, minimized,
  crashed). Clicking a button focuses its window, clicking the focused button
  minimizes it, and clicking a minimized one restores it. The **LM** chip
  cycles focus. A `mm:ss` uptime clock sits on the right.
- Double-click the title bar toggles maximize/restore; the previous frame is
  kept in `saved_frame`, so restore is exact.
- **Alt+Tab** cycles focus through visible, non-minimized windows; **Alt+F4**
  closes the focused (or hovered) window.
- Lock renders over the whole desktop, ignores all window input and is stable
  across frames until `lm_wm_set_lock(wm, 0)`.
- The software cursor is drawn after CRT post-processing, so it stays sharp.

---

## 7. Task namespace (`task::add` compositor)

A task screen composites several isolated processes onto one framebuffer:

```c
lm_task_screen* ts = lm_task_create(screen, 800, 480, 800);

lm_task_add(ts, "hmi",   html_a, css_a, BG_TASK_SPLIT_H, (lm_rect){0});
lm_task_add(ts, "graph", html_b, css_b, BG_TASK_SPLIT_H, (lm_rect){0});
lm_task_add(ts, "hud",   html_c, css_c, BG_TASK_OVERLAY, (lm_rect){0, 432, 800, 48});

lm_task_set_resolution(ts, 0, 400, 240);   /* 0, 0 = auto (follow frame) */
lm_task_set_opacity(ts, 2, 0.9f);

lm_task_frame(ts, &in, dt);
lm_task_destroy(ts);
```

Modes: `BG_TASK_SPLIT_H`, `BG_TASK_SPLIT_V`, `BG_TASK_TILE`, `BG_TASK_OVERLAY`,
`BG_TASK_FIXED`.

Each task can set its own render resolution (scaled to its frame), opacity, z
order and visibility. Fault handling mirrors the window manager:

```c
lm_task_fault(ts, 1);      /* quarantine one namespace   */
lm_task_healthy(ts);       /* survivors                  */
lm_task_restart(ts, 1);    /* rebuild from stored HTML   */
lm_task_close(ts, 1);      /* free it                    */
lm_task_kill(ts, 1);       /* hard kill without restart UI */
```

### Task list (`task::get`) and kill-by-name (`task::kill`)

`lm_task_get()` snapshots the live task list — name, task number (index) and how
long each namespace has been running (seconds, accrued while visible and
healthy). `lm_task_kill_name()` shuts a namespace down by its name, so you never
have to track indices:

```c
lm_task_info list[LM_MAX_TASKS];
int n = lm_task_get(ts, list, LM_MAX_TASKS);
for (int i = 0; i < n; i++)
    printf("%d %-8s %.2fs %s\n", list[i].index, list[i].name,
           list[i].uptime, list[i].running ? "run" : "halt");

int idx = lm_task_kill_name(ts, "graph");   /* index closed, or -1 */
```

`lm_task_info` = `{ const char* name; int index; float uptime; int running; }`.
Restarting a namespace resets its uptime to zero.

### Scripted commands (`lm_lvgl_run`)

When you would rather drive the UI from a string (menus, serial console, a
scripted test) instead of C calls, bind handlers and run `;`-separated
statements. Calls look like `name(args)`; arguments are passed as one raw
string with one outer quote pair and surrounding blanks stripped. Nested
parentheses inside an argument are preserved. Unknown names are skipped
silently, so the return value tells you how many statements actually ran:

```c
static void on_label(const char* args, void* user) {
    lm_set_text((lm_ctx*)user, "clock", args);   /* args = 12:30 */
}
lm_cmd_bind("set_clock", on_label, ui);
lm_cmd_unbind("set_clock");

int ran = lm_lvgl_run("set_clock(\"12:30\");refresh();set_page(2);");
```

There is no JIT and no allocation: the registry is a fixed table of
`LM_MAX_COMMANDS` entries (default 16), names are at most 39 characters and
each argument buffer is 192 bytes.

### Built-in LVGL-style commands

Attach a context with `lm_lvgl_target(ui)` and the runner also understands
LVGL-style widget commands directly, no binding required:

| short | LVGL spelling | effect |
|---|---|---|
| `text(id,"..")` | `lv_label_set_text` | set an element's text |
| `value(id,"..")` | `lv_textarea_set_text` | set input/textarea value |
| `attr(id,n,v)` | `lv_obj_set_attr` | set an attribute |
| `style(id,"css")` | `lv_obj_set_style` | replace inline CSS |
| `pos(id,x,y)` | `lv_obj_set_pos` | absolute position |
| `size(id,w,h)` | `lv_obj_set_size` | width/height |
| `hide(id)` / `show(id)` | `lv_obj_add_flag` / `lv_obj_clear_flag` | display none/block |
| `del(id)` | `lv_obj_del` | remove the node |
| `addclass(id,c)` / `rmclass(id,c)` | `lv_obj_add_class` / `lv_obj_remove_class` | toggle a class |

Arguments are split on top-level commas (commas inside quotes or parentheses
are preserved). A statement counts as executed only when the element exists.

```c
lm_lvgl_target(ui);
int n = lm_lvgl_run("text(clock,\"12:30\");pos(badge,20,8);"
                    "hide(old_panel);lv_label_set_text(status,\"ok\");");
/* n == 4 */
```

`pos`, `size`, `show` and `hide` replace the element's inline style; when no
target context is attached, the built-ins are skipped and only bound handlers
run. Custom handlers still take over any name that is not built in.

### LVGL compatibility layer

The library ships a self-contained implementation of the LVGL v8 C API
(the complete common function-name surface), mapped onto Landmanles DOM nodes.
It needs no external LVGL source tree, no malloc and no display/indev
registration - call `lm_frame` as usual.

```c
lm_lvgl_target(ui);        /* lm_ctx that receives the objects */
lv_init();

lv_obj_t* scr = lv_scr_act();
lv_obj_t* card = lv_obj_create(scr);
lv_obj_set_pos(card, 48, 104);
lv_obj_set_size(card, 340, 236);
lv_obj_set_style_bg_color(card, lv_color_hex(0x111c30), 0);
lv_obj_set_style_radius(card, 16, 0);

lv_obj_t* lbl = lv_label_create(card);
lv_label_set_text(lbl, "CPU LOAD");
lv_obj_set_pos(lbl, 24, 18);
lv_obj_set_style_text_color(lbl, lv_color_hex(0x7dd3fc), 0);

lv_obj_t* bar = lv_bar_create(card);
lv_obj_set_pos(bar, 24, 96);
lv_obj_set_size(bar, 292, 12);
lv_bar_set_value(bar, 42, 0);
lv_obj_add_event_cb(btn, on_click, LV_EVENT_CLICKED, NULL);
```

Supported API surface (LVGL v8 spellings). Everything below is exported; the
mappings are functional on top of the DOM/CSS engine, and the registration-style
entries are compatible stubs so unmodified LVGL application code links and boots
without an external LVGL tree.

| area | functions |
|---|---|
| lifecycle / screen | `lv_init`, `lv_deinit`, `lv_scr_act`, `lv_obj_create`, `lv_obj_del`, `lv_obj_clean`, `lv_obj_get_screen`, `lv_obj_get_active_screen` |
| geometry | `lv_obj_set_pos`, `lv_obj_set_x/y`, `lv_obj_set_size`, `lv_obj_set_width/height`, `lv_obj_get_x/y/width/height`, `lv_obj_align`, `lv_obj_align_to`, `lv_obj_center` |
| tree / order | `lv_obj_get_parent`, `lv_obj_set_parent`, `lv_obj_get_child`, `lv_obj_get_child_cnt`, `lv_obj_get_index`, `lv_obj_move_to_index`, `lv_obj_move_foreground`, `lv_obj_move_background` |
| flags / state | `lv_obj_add_flag`, `lv_obj_clear_flag`, `lv_obj_has_flag`, `lv_obj_add_state`, `lv_obj_clear_state`, `lv_obj_has_state` |
| user data / refresh | `lv_obj_set_user_data`, `lv_obj_get_user_data`, `lv_obj_invalidate`, `lv_obj_update_layout` |
| events | `lv_obj_add_event_cb`, `lv_obj_add_event_cb_ex`, `lv_obj_remove_event_cb`, `lv_obj_remove_event_cb_with_user_data`, `lv_obj_send_event`, `lv_event_send`, `lv_event_get_target`, `lv_event_get_current_target`, `lv_event_get_code`, `lv_event_get_param`, `lv_event_get_user_data`, `lv_event_stop_bubbling`, `lv_event_stop_processing` |
| base styles | `lv_obj_set_style_bg_color`, `bg_opa`, `text_color`, `text_size`, `radius`, `pad_all`, `border_width`, `border_color` |
| extended styles | `shadow_width/color/opa`, `opa`, `pad_top/right/bottom/left/row/column`, `text_align`, `text_letter_space`, `outline_width/color/opa`, `bg_grad_color`, `bg_grad_dir`, `bg_main_stop`, `bg_grad_stop`, `transform_angle`, `transform_zoom`, `translate_x/y`, `line_width/color`, `arc_width/color`, `border_opa`, `border_side`, `radius_local`, `lv_obj_add_style`, `lv_obj_remove_style`, `lv_obj_remove_style_all` |
| label / button | `lv_label_create`, `lv_label_set_text`, `lv_btn_create` |
| bar / slider / switch | `lv_bar_create`, `lv_bar_set_value`, `lv_bar_set_range`, `lv_slider_create`, `lv_slider_set_value`, `lv_slider_set_range`, `lv_slider_get_value`, `lv_switch_create` |
| chart | `lv_chart_create`, `lv_chart_set_type`, `lv_chart_set_range`, `lv_chart_set_next_value`, `lv_chart_set_all_value`, `lv_chart_refresh`, `lv_chart_add_series`, `lv_chart_remove_series`, `lv_chart_set_point_count`, `lv_chart_set_div_line_count`, `lv_chart_set_update_mode`, `lv_chart_set_series_color` |
| checkbox / textarea | `lv_checkbox_create`, `lv_checkbox_set_text`, `lv_checkbox_set_text_static`, `lv_checkbox_get_text`, `lv_textarea_create`, `lv_textarea_set_text`, `lv_textarea_get_text`, `lv_textarea_add_char`, `lv_textarea_add_text`, `lv_textarea_set_placeholder_text`, `lv_textarea_set_password_mode`, `lv_textarea_set_one_line`, `lv_textarea_set_max_length`, `lv_textarea_set_cursor_pos`, `lv_textarea_get_cursor_pos` |
| dropdown / roller | `lv_dropdown_create`, `lv_dropdown_set_options`, `lv_dropdown_clear_options`, `lv_dropdown_set_selected`, `lv_dropdown_get_selected`, `lv_dropdown_get_options`, `lv_dropdown_open`, `lv_dropdown_close`, `lv_roller_create`, `lv_roller_set_options`, `lv_roller_set_selected`, `lv_roller_get_selected` |
| arc / spinner / meter | `lv_arc_create`, `lv_arc_set_value`, `lv_arc_get_value`, `lv_arc_set_range`, `lv_arc_set_bg_angles`, `lv_arc_set_angles`, `lv_arc_set_rotation`, `lv_spinner_create`, `lv_meter_create`, `lv_meter_add_scale`, `lv_meter_set_scale_range`, `lv_meter_set_scale_ticks`, `lv_meter_set_scale_major_ticks`, `lv_meter_add_needle_line`, `lv_meter_set_indicator_value` |
| led / line / list | `lv_led_create`, `lv_led_set_color`, `lv_led_set_brightness`, `lv_led_on`, `lv_led_off`, `lv_led_toggle`, `lv_line_create`, `lv_line_set_points`, `lv_line_set_y_invert`, `lv_list_create`, `lv_list_add_text`, `lv_list_add_btn` |
| image / keyboard / table / btnmatrix | `lv_img_create`, `lv_img_set_src`, `lv_img_set_zoom`, `lv_img_set_angle`, `lv_keyboard_create`, `lv_keyboard_set_textarea`, `lv_keyboard_get_textarea`, `lv_keyboard_set_mode`, `lv_table_create`, `lv_table_set_cell_value`, `lv_table_get_cell_value`, `lv_table_set_row_cnt`, `lv_table_set_col_cnt`, `lv_table_set_col_width`, `lv_btnmatrix_create`, `lv_btnmatrix_set_map`, `lv_btnmatrix_get_selected_btn`, `lv_btnmatrix_get_btn_text` |
| timer / anim | `lv_tick_inc`, `lv_tick_get`, `lv_tick_elaps`, `lv_timer_create`, `lv_timer_del`, `lv_timer_set_period`, `lv_timer_ready`, `lv_timer_pause`, `lv_timer_resume`, `lv_timer_get_user_data`, `lv_timer_handler`, `lv_task_handler`, `lv_anim_init`, `lv_anim_set_var`, `lv_anim_set_exec_cb`, `lv_anim_set_values`, `lv_anim_set_time`, `lv_anim_set_delay`, `lv_anim_set_playback_time`, `lv_anim_set_repeat_count`, `lv_anim_set_path_cb`, `lv_anim_set_ready_cb`, `lv_anim_start`, `lv_anim_del`, `lv_anim_del_all`, `lv_anim_count_running`, `lv_anim_path_linear/ease_in/ease_out/ease_in_out/overshoot/bounce/step` |
| display / indev / group | `lv_disp_draw_buf_init`, `lv_disp_drv_init`, `lv_disp_drv_register`, `lv_disp_flush_ready`, `lv_disp_get_default`, `lv_disp_set_default`, `lv_disp_get_hor_res`, `lv_disp_get_ver_res`, `lv_refr_now`, `lv_indev_drv_init`, `lv_indev_drv_register`, `lv_indev_get_type`, `lv_indev_get_point`, `lv_indev_set_group`, `lv_indev_wait_release`, `lv_group_create`, `lv_group_del`, `lv_group_add_obj`, `lv_group_remove_obj`, `lv_group_focus_obj`, `lv_group_get_focused` |
| style / theme / font | `lv_style_init`, `lv_style_reset`, `lv_style_set_bg_color`, `lv_style_set_bg_opa`, `lv_style_set_text_color`, `lv_style_set_radius`, `lv_style_set_pad_all`, `lv_style_set_border_width`, `lv_style_set_border_color`, `lv_theme_default_init`, `lv_disp_set_theme`, `lv_font_default`, `lv_font_get_line_height` |
| memory / log / version | `lv_mem_alloc`, `lv_mem_free`, `lv_mem_realloc`, `lv_mem_init`, `lv_mem_deinit`, `lv_log_register_print_cb`, `lv_version_major/minor/patch` |
| types / macros | `lv_obj_t`, `lv_color_t`, `lv_area_t`, `lv_point_t`, `lv_coord_t`, `lv_event_t`, `lv_timer_t`, `lv_anim_t`, `lv_disp_*`, `lv_indev_*`, `lv_group_t`, `lv_font_t`, `lv_style_t`, `lv_theme_t`, `lv_pct`, `LV_SIZE_CONTENT`, `LV_RADIUS_CIRCLE`, `LV_OPA_*`, `LV_STATE_*`, `LV_OBJ_FLAG_*`, `LV_EVENT_*`, `LV_ALIGN_*`, `LV_GRAD_DIR_*`, `LV_CHART_TYPE_*` |

Notes:

- `lv_coord_t` is CSS pixels; `bg_opa`/`opa` are 0..255.
- Chart: the first series drives the rendered sparkline/bar/area; extra series
  and the config setters are accepted (the DOM chart has one visual series).
- `lv_table` builds a real row/column grid (`set_row_cnt`, `set_col_cnt`,
  `set_cell_value`, `set_col_width` all take effect). `lv_btnmatrix` builds real
  button rows, tracks the selected button and styles it on click; `lv_meter`
  renders through the gauge widget and `lv_meter_set_indicator_value` moves the
  needle.
- `lv_img_set_src` accepts an `lv_img_dsc_t { uint32_t w, h; const uint32_t*
  data; }` pointing at RGBA8888 pixels (0xRRGGBBAA) and binds it to the node with
  `lm_set_image`. No external codec is required.
- QOI images decode natively: `lm_qoi_info()` validates the header,
  `lm_qoi_decode()` turns a blob into an `0xRRGGBBAA` buffer (all five chunk
  types: RGB, RGBA, INDEX, DIFF, LUMA and RUN), and `lv_img_set_qoi(obj, data,
  len)` binds it directly. Compile with `LM_NO_QOI` to remove the decoder.
  `lv_img_set_qoi` uses one shared pixel buffer (`LM_LVGL_QOI_PIXELS`, default
  16384 pixels) - decode large images into your own buffer and call
  `lm_set_image()` instead.
  ```c
  lm_qoi_desc qi;
  static uint32_t px[64 * 64];
  if (lm_qoi_decode(logo_qoi, sizeof logo_qoi, px, 64 * 64, &qi))
      lm_set_image(ctx, lm_by_id(ctx, "logo"), px, (int)qi.width, (int)qi.height);
  ```
- `lv_style_t` stores properties and `lv_obj_add_style` applies them; the
  `lv_style_set_*` setters are no longer no-ops. `lv_group_*` tracks a real focus
  chain and `lv_obj_get_focused_obj` reports it.
- Timer callbacks run from `lv_timer_handler()` / `lv_task_handler()`, and
  `lv_tick_inc` advances the clock. Animations are real: `lv_anim_start` registers
  an animation and `lv_timer_handler()` interpolates it over time using the
  selected path (linear, ease in/out, overshoot, bounce, step) until the ready
  callback fires.
- Display / indev / font / theme / memory / version calls remain
  registration-compatible stubs: they return valid handles, or sizes derived
  from the attached `lm_ctx`, so LVGL application code initialises cleanly, but
  the real flush/read/theme work is done by `lm_frame`.
- `lv_keyboard` types into the textarea attached with `lv_keyboard_set_textarea`;
  its keys are real buttons driven by the widget engine.
- `lv_keyboard_set_mode(obj, LV_KEYBOARD_MODE_NUMBER)` rebuilds the key grid for
  numeric entry; the text mode keeps SPACE and DEL.
- `lv_textarea_set_one_line()` shrinks the field to a single 34 px row;
  `lv_textarea_set_placeholder_text`, `password_mode` and `max_length` map to the
  real input attributes.
- `lv_chart_set_point_count()` caps and windows the series (older points shift
  out), and `lv_chart_set_range()` sets the scaling bounds used by the chart
  renderer. `lv_chart_set_div_line_count()` and `lv_chart_set_update_mode()` are
  accepted for source compatibility.
- Object storage is a fixed static pool - override `LM_LVGL_OBJ_POOL` (default
  64) or set `LM_LVGL_COMPAT 0` to compile the layer out. With the layer
  disabled the rest of the library is unaffected: the same demo builds and runs
  with `-DLM_LVGL_COMPAT=0`, and nothing in the core links against LVGL.

The script runner drives the same objects by id:

```c
lm_lvgl_run("obj(card);resize(card,340,236);bg(card,#111c30);radius(card,16);"
            "label(cpu,CPU LOAD,card);move(cpu,24,18);fg(cpu,#7dd3fc);"
            "bar(b1,card);resize(b1,292,12);barval(b1,42);");
```

Creation commands: `obj`, `label`, `btn`, `bar`, `slider`, `switch`, `chart`.
Editing commands: `move`, `resize`, `align`, `bg`, `fg`, `opacity`, `radius`,
`pad`, `border`, `textsize`, `barval`, `sliderval`, `chartadd`, `chartclear`,
`charttype`, `checked`, `click`, plus `hide`/`show`/`del`.

### Translucent overlay windows (task manager)

Opacity is now blended even when a task renders at its native size, so a panel
can float above the other namespaces while their content still shows through:

```c
lm_task_add(ts, "taskmgr", tm_html, tm_css, BG_TASK_OVERLAY,
            (lm_rect){ 326, 96, 620, 600 });
lm_task_set_opacity(ts, 3, 0.92f);   /* 92% panel + 8% of the windows below */
```

The manager in the built-in demo combines the three features: `lm_task_get()`
fills its rows, `lm_lvgl_run()` drives it, and task opacity makes it glassy.

```c
lm_cmd_bind("tm_open",    tm_open,    NULL);
lm_cmd_bind("tm_refresh", tm_refresh, NULL);
lm_cmd_bind("tm_kill",    tm_kill,    NULL);

lm_lvgl_run("tm_open();tm_refresh();");
lm_lvgl_run("tm_kill(\"graph\");tm_refresh();");   /* row flips to CLOSED */
```

`lm_task_hit()` still returns the topmost (highest-`z`) task, so pointer events
go to the manager while the namespace below keeps running untouched.


---

## 8. Foreign GUI bridge (LVGL, emWin, u8g2)

The other toolkit keeps rendering into its own buffer; Landmanles composites it
inside a window or task and forwards pointer/key events in the toolkit's own
coordinate space.

```c
static lm_surface s;
lm_surface_init(&s, lv_buf, 320, 240, 320, BG_SURF_RGB565);
lm_surface_set_rect(&s, (lm_rect){40, 80, 640, 480});   /* 2x upscale */
lm_surface_set_owner(&s, 0);                            /* window #0  */
lm_surface_on_input(&s, lvgl_pointer_cb, NULL);
lm_wm_add_surface(wm, &s);

/* per frame */
lv_timer_handler();
lm_wm_frame(wm, &in, dt);
```

Formats: `BG_SURF_RGB565` (LVGL default), `BG_SURF_RGBA8888`,
`BG_SURF_BGRA8888`, `BG_SURF_RGB888`. Scaling is nearest-neighbour; opacity is
applied per pixel. Pass `-1` as owner for a screen-level overlay.

---

## 8.5 LandmanlesOS: the complete reference system

The built-in demo (`-DLM_DEMO_MAIN`) ends with a full desktop system that
exercises the whole library in one screen and writes `demo_28_system.png`:

- four independent app windows, each its own namespace/arena:
  **System Monitor** (gauges, area and sparkline charts), **Control Center**
  (slider, switches, checkbox, select, progress, table, rating),
  **Notes & Shell** (textarea, keypad, list, details/summary, tags, kbd) and
  **Media Lab** (TrueType title, radar/heatmap/hbar charts, spinner, avatar,
  skeleton, badge);
- a procedural wallpaper, vector icons, CRT scanlines/chroma, elastic window
  physics, hit-testing and a bottom taskbar with focus/minimize/restore;
- QOI decoding is covered by the self-test (RUN/DIFF/LUMA/INDEX/RGB paths) and
  by `lv_img_set_qoi`;
- crash isolation: `lm_wm_fault()` quarantines one app, the other three keep
  painting, `lm_wm_restart()` brings it back in place.

```c
lm_window_manager* wm = lm_wm_create(fb, 1200, 800, 1200);
lm_wm_set_background_image(wm, wallpaper, 480, 300);
lm_wm_set_bounce(wm, 1);
lm_wm_set_crt(wm, 24);
lm_wm_set_taskbar(wm, 1);
int a = lm_wm_add(wm, "Monitor", frame_a, MON_HTML, CSS, NULL, 0, 0, 0);
int b = lm_wm_add(wm, "Control", frame_b, CTL_HTML, CSS, NULL, 0, 0, 0);
/* ... two more apps ... */
lm_wm_frame(wm, &in, dt);

lm_wm_fault(wm, b);        /* only b is quarantined */
lm_wm_restart(wm, b);      /* b reloads its own document */
```

The system needs nothing outside `landmanles.h` and `landmanles/`; it builds
and runs unchanged with `-DLM_LVGL_COMPAT=0`.

---

## 9. RTOS and multiple contexts

Different contexts are fully independent: separate arena, DOM, styles, input.

To render in parallel from several RTOS tasks:

1. Give each context its **own** memory block: `lm_create(my_arena, size)`.
   Never share the static pool (`lm_create(NULL, 0)`) between threads.
2. Drive each context from exactly one thread at a time.
3. Enable locking for the shared glyph cache and font registry:

```c
#define LM_THREAD_SAFE
#define LM_LOCK()   mutex_lock(&g_ui_mutex)
#define LM_UNLOCK() mutex_unlock(&g_ui_mutex)
#define LM_IMPLEMENTATION
#include "landmanles.h"
```

Without `LM_THREAD_SAFE` the library is lock-free and single-threaded.

Verified: four threads, one 1 MB arena each, shared CJK font, 30 frames each;
ThreadSanitizer reports no races.

---

## 10. Mini WebGL2 (3D rendering)

A small, fixed-pipeline subset of the WebGL2 call shape. No shaders, no
allocations: you own the color and depth buffers, vertices go into a static
float arena inside the context.

```c
static uint32_t color[480 * 360];
static uint16_t depth[480 * 360];          /* optional, NULL disables depth */

lmgl_ctx* gl = lmgl_create(color, depth, 480, 360, 480);

unsigned vbo = lmgl_create_buffer(gl);
lmgl_bind_buffer(gl, LMGL_ARRAY_BUFFER, vbo);
lmgl_buffer_data(gl, LMGL_ARRAY_BUFFER, verts, sizeof(verts), LMGL_STATIC_DRAW);

/* attribute 0 = position (3 floats), 1 = color (3), 2 = uv (2) */
lmgl_vertex_attrib(gl, 0, 3, 6 * sizeof(float), 0);
lmgl_vertex_attrib(gl, 1, 3, 6 * sizeof(float), 3 * sizeof(float));

float proj[16], view[16], mvp[16];
lmgl_mat4_perspective(proj, 0.9f, 480.0f / 360.0f, 0.1f, 20.0f);
float eye[3] = {2.6f, 2.2f, 3.4f}, at[3] = {0, 0.1f, 0}, up[3] = {0, 1, 0};
lmgl_mat4_look_at(view, eye, at, up);
lmgl_mat4_multiply(mvp, proj, view);
lmgl_uniform_matrix4fv(gl, mvp);

lmgl_enable(gl, LMGL_DEPTH_TEST);
lmgl_enable(gl, LMGL_BLEND);
lmgl_clear_color(gl, 0.03f, 0.05f, 0.09f, 1.0f);
lmgl_clear(gl, LMGL_COLOR_BUFFER_BIT | LMGL_DEPTH_BUFFER_BIT);
lmgl_draw_arrays(gl, LMGL_TRIANGLES, 0, 36);
```

Calls: `lmgl_viewport`, `lmgl_enable` / `lmgl_disable` (`LMGL_DEPTH_TEST`,
`LMGL_CULL_FACE`, `LMGL_BLEND`, `LMGL_TEXTURE_2D`), `lmgl_tex_image_2d`
(single RGBA8888 texture), `lmgl_read_pixels`, `lmgl_destroy`.

Modes: `LMGL_TRIANGLES`, `LMGL_TRIANGLE_STRIP`, `LMGL_LINES`, `LMGL_POINTS`.

Matrix helpers: `lmgl_mat4_identity`, `lmgl_mat4_multiply`,
`lmgl_mat4_perspective`, `lmgl_mat4_look_at` (column-major, WebGL convention).

Wireframe overlay and first-person camera:

```c
lmgl_polygon_mode(gl, LMGL_FRONT_AND_BACK, LMGL_LINE);
lmgl_depth_func(gl, LMGL_LEQUAL);      /* draw edges over the solid pass */
lmgl_draw_arrays(gl, LMGL_TRIANGLES, 0, 36);

float eye[3] = {2.2f, 1.15f, 3.0f};
lmgl_fps_move(eye, -0.62f, 0.4f, 0.1f);        /* forward, strafe */
lmgl_mat4_fps(view, eye, -0.62f, -0.27f);      /* yaw, pitch */
```

`lmgl_fps_move` walks on the XZ plane; `lmgl_mat4_fps` builds the view matrix
from eye position, yaw and pitch. Switch back with
`lmgl_polygon_mode(gl, LMGL_FRONT_AND_BACK, LMGL_FILL)`.

Fusing the 3D view into a window or task uses the surface API:

```c
static lm_surface view3d;
lm_surface_init(&view3d, color, 480, 360, 480, BG_SURF_RGBA8888);
lm_surface_set_rect(&view3d, (lm_rect){48, 100, 480, 360});
lm_surface_set_owner(&view3d, 0);          /* window #0 */
lm_wm_add_surface(wm, &view3d);
```

Limits: no GLSL, no index buffers, no mipmaps, no framebuffer objects, one
texture unit, uint16 depth, triangles crossing the near plane are dropped, and
vertex data must fit in `LMGL_VBO_FLOATS` (default 16384 floats). Contexts are
limited to `LMGL_MAX_CONTEXTS` (default 4) and buffers to `LMGL_MAX_BUFFERS`
(8) per context; all four are compile-time overridable.

Bare-metal budget: the renderer itself adds 4.6 KB BSS with
`LMGL_MAX_CONTEXTS=1` and `LMGL_VBO_FLOATS=2048`, plus the caller's color and
depth buffers. A 320x240 view therefore needs 300 KB (RGBA) + 150 KB (uint16
depth) - Cortex-M7/SDRAM class. On a 64 KB M0 the buffers alone exceed RAM, so
3D is out of reach there even though the code is libc-free; window physics and
CRT cost no extra buffers and do run on such parts.

## 11. Host tools and the built-in demo

Host-side helpers (require `LM_HOST`):

```c
int lm_host_write_ppm(const char* path, const uint32_t* px, int w, int h);
int lm_host_write_png(const char* path, const uint32_t* px, int w, int h);
```

Run the demo (writes `demo_*.png` into the current directory):

```sh
gcc -O2 -std=c99 -DLM_DEMO_MAIN -x c landmanles.h -o lm_demo
./lm_demo                      # searches a few common system fonts
./lm_demo /path/to/font.ttf    # or pass an explicit TrueType font
LM_DEMO_FONT=/path/to/font.ttf ./lm_demo
```

The font can also be fixed at build time with `-DLM_DEMO_FONT='"/path/to/font.ttf"'`.
The demo font buffer is 1 MB; larger files are skipped.

The demo ends with `self-test finished: 0 failure(s)` when everything passes.

---

## 12. Limits

- Single-threaded by default; see section 9 for the opt-in lock hooks.
- Text: built-in 8x8 bitmap font, scalable, plus TrueType via `lm_load_ttf`.
  No shaping, kerning, bidi or vertical text.
- No float layout features such as `calc()` and no active `@media`.
- Images are raw RGBA via `lm_set_image` or markup, plus the built-in QOI
  decoder (`lm_qoi_decode` / `lv_img_set_qoi`). No other codecs are bundled.
- Tables are simulated with flex; no multi-column layout, no margin collapsing.
- Transforms are 2D affine.
- Large glyphs are rejected when they exceed `LM_TTF_COV_SIZE`, and complex
  pages need a correspondingly larger arena (section 4).
