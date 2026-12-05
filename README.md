# Landmanles

A bare-metal, HTML/CSS-style GUI library written in C99. You describe the
interface as markup, hand it a pixel buffer, input events and a time delta;
Landmanles parses, lays out, paints and handles the widgets.

![Landmanles demo](demo_28_system.png)

- **No dependencies**: no libc, no libm, no `malloc`, no OS calls
- **One include**: `#include "landmanles.h"`, one implementation translation unit
- **Software renderer**: rounded boxes, gradients, shadows, transforms,
  anti-aliased bitmap and TrueType text, vector icons, charts
- **Images**: built-in QOI decoder through `lm_qoi_decode` / `lv_img_set_qoi`,
  plus raw RGBA blits; `LM_NO_QOI` removes it
- **Window manager**: drag, resize, maximize, minimize, taskbar and lock screen
- **Widgets**: buttons, inputs, textareas, selects, sliders, switches, dialogs,
  tables, accordions, toasts, scrolling
- **Multi-window / multi-task compositor** with per-namespace fault isolation
- **Bridges** for foreign toolkits (LVGL, emWin, u8g2, any framebuffer)
- **C++ friendly**: everything lives in `namespace landmanles`

## Quick start

```c
#define LM_IMPLEMENTATION
#include "landmanles.h"

static uint32_t fb[320 * 240];

int main(void) {
    lm_ctx* ui = lm_create(NULL, 0);          /* static memory pool */
    lm_load(ui,
            "<html><body style='margin:0;background:#0b1220;color:#e5e7eb'>"
            "<h2>Fan Control</h2>"
            "<button onclick='apply'>Apply</button>"
            "</body></html>", NULL);

    for (;;) {
        lm_input in;
        lm_input_begin(&in, 320, 240);
        lm_input_mouse(&in, 0, 0);
        lm_input_button(&in, 0, 0);
        lm_frame(ui, &in, 1.0f / 60.0f, fb, 320, 240, 320);
        lcd_flush(fb);                        /* your display driver */
    }
}
```

```sh
gcc -O2 -std=c99 app.c -o app
```

Keep `landmanles.h` and the `landmanles/` directory together when copying or
publishing the library. `LM_DEMO_MAIN`, `LM_HOST`, `LM_THREAD_SAFE`, `LM_NO_TTF`,
`LM_NO_QOI` and `LM_LVGL_COMPAT` behave as before, including repeated includes
and declaring first / implementing later.

## Single-file release

Prefer one header? The [Releases](https://github.com/Nefu-Dev/lanmanles/releases)
page publishes the amalgamated `landmanles.h` (no `landmanles/` directory
required), the matching `docs.md`, screenshots and a ready-to-extract zip.

The repository itself keeps the modular layout below: the root `landmanles.h`
is an aggregate that includes `landmanles/*.h`, while the release header is the
same library flattened into one file.

## Roadmap of the code

| Path | Contents |
|---|---|
| `landmanles.h` | Compatibility aggregate; the only include applications need |
| `landmanles/lm_base.h` | Config, namespace macros, common public types |
| `landmanles/lm_core.h` | Input, lifecycle, DOM, widgets, images, fonts, events |
| `landmanles/lm_compositor.h` | Surfaces, windows, tasks and split-screen compositor |
| `landmanles/lm_command.h` | Command runner and foreign-toolkit scripting |
| `landmanles/lm_lvgl.h` | Optional LVGL-compatible public API |
| `landmanles/lm_gl.h` | Mini WebGL2-style public API |
| `landmanles/internal/` | Ordered implementation fragments (single TU) |

## Supported markup

Structural tags: `html body div section header footer main nav aside article
span p h1..h6 ul ol li table thead tbody tr td th form label fieldset details
summary dialog hr br b i em strong small code kbd pre a`.

Widgets: `button`, `input[text|password|number|search|checkbox|radio|range|switch]`,
`textarea`, `select`, `option`, `progress`, `meter`, `switch`.

Extended tags: `icon`, `spinner`, `chart`, `gauge`, `rating`, `avatar`, `badge`,
`skeleton`, `kbd`, `tag`, `tree`, `ttf`.

## Supported CSS

Tag/`#id`/`.class`/`*`, combinators (space `>` `+` `~`), pseudo-classes
`:hover :active :focus :checked :disabled :first-child :last-child`, comma
groups, flexbox, grid, absolute/fixed positioning, gradients, shadows, radius,
opacity, 2D transforms, transitions, `overflow:auto`, CSS variables and
`!important`. Units: `px % em vw vh fr`.

## TrueType text

```c
static unsigned char font[] = { /* .ttf or .ttc bytes */ };
lm_load_ttf(ctx, "ui", font, sizeof(font));          /* per context */
lm_load_ttf_global("cjk", font, sizeof(font));       /* all contexts */

lm_draw_ttf(ctx, "ui", 20, 60, "Hello 中文", -1, 28.0f, color);
```

```html
<ttf font="ui" size="24">Hello</ttf>
```

Glyphs are rasterized on demand and cached by `(font, size, codepoint)` with LRU
eviction. Coverage buffer and rasterizer scratch are compile-time sized; define
`LM_NO_TTF` to remove the whole subsystem on small parts.

## Memory

All pools are compile-time macros. Defaults target desktop simulation; tune them
for MCU targets:

```c
#define LM_MEM_BYTES     131072   /* DOM + text arena */
#define LM_LAYOUT_BYTES  32768    /* per-frame layout scratch */
#define LM_MAX_NODES     512
#define LM_MAX_RULES     256
#define LM_MAX_DECLS     2048
```

`lm_create(mem, size)` also accepts any writable block, so a context can use
external SDRAM or a caller-owned arena instead of the static pool.

## Multi-window and multi-task

Every window or task is an independent `lm_ctx` with its own arena and DOM. A
fault is quarantined: the other namespaces keep rendering, and the crashed one
shows a recovery card with **Restart** and **Close**.

```c
lm_window_manager* wm = lm_wm_create(screen, 800, 480, 800);
int a = lm_wm_add(wm, "Telemetry", (lm_rect){0, 0, 390, 470}, html_a, css_a,
                  NULL, 0, 0, 0);
lm_wm_set_crt(wm, 160);          /* scanlines + chroma split */
lm_wm_frame(wm, &in, dt);
```

`lm_task_screen` does the same for tasks with `SPLIT_H`, `SPLIT_V`, `TILE`,
`OVERLAY` and `FIXED` layouts, each task optionally rendering at its own
internal resolution.

## LVGL compatibility layer

A self-contained subset of the LVGL v8 C API maps `lv_*` objects onto Landmanles
nodes, so existing application code runs without an LVGL source tree, malloc or
display/indev registration. Define `LM_LVGL_COMPAT=0` to remove it.

## Demo

```sh
gcc -O2 -std=c99 -DLM_DEMO_MAIN -x c landmanles.h -o lm_demo
./lm_demo                      # searches common system fonts
./lm_demo /path/to/font.ttf    # or pass an explicit TrueType font
```

The demo writes `demo_*.png` screenshots and ends with the self-test summary.

## Documentation

See [docs.md](docs.md) for the full user guide: API reference, memory profiles,
bare-metal porting notes, window/task compositor details and host tooling.

## License

MIT. See [LICENSE](LICENSE).
