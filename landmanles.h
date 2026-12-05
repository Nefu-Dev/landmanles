
/*
================================================================================
  landmanles.h  -  Landmanles (Bare-Metal GUI) : modular HTML/CSS-style GUI library
================================================================================
  Version : 1.0.0
  License : MIT
  Language: C99 (freestanding-friendly, no libc / libm / malloc / OS dependencies)
  Form    : single-entry header-only, one implementation TU (define LM_IMPLEMENTATION)
  Target  : bare metal (MCU / SoC / homebrew OS), embedded Linux, desktop simulation & screenshots
  Namespace: everything is wrapped in `namespace landmanles` for C++ (nefu::lm_create).
             C builds expand the namespace macros to nothing, so lm_create stays
             global with C linkage. In C++ add `using namespace landmanles;` if you
             want the classic unqualified spelling.

--------------------------------------------------------------------------------
  1. What it is
--------------------------------------------------------------------------------
  Landmanles lets you "write embedded GUI like a web page":

      <div class="card">
          <h2>Fan Control</h2>
          <p>Current speed <b>1200</b> RPM</p>
          <input type="range" min="0" max="3000" value="1200"
                 onchange="fan_speed"/>
          <button onclick="apply">Apply</button>
      </div>

  Internally: HTML parser -> DOM tree -> CSS parse/cascade -> layout engine
  (block / inline / flex / grid / absolute / fixed) -> software rasterizer
  (rounded rects, gradients, shadows, anti-aliased text, vector icons, transforms) -> events/widgets/animation.

  No external dependencies, no OS calls. You only provide an RGBA8888 pixel buffer,
  mouse/keyboard events and a monotonically increasing time delta; Landmanles does the rest.

--------------------------------------------------------------------------------
  2. Bare-metal porting contract (4 minimal steps)
--------------------------------------------------------------------------------
  1. Display: flush the RGBA8888 buffer written by lm_frame() to the screen (DMA / SPI / framebuffer).
  2. Input: GPIO/touch/keys -> fill lm_input, call lm_frame().
  3. Time: provide ms- or second-level dt (for animation, cursor blink, tooltip delay).
  4. Memory: give lm_create() a writable memory block (e.g. external SDRAM / large array).

  Example (no OS, main loop):

      static uint32_t fb[320*240];
      static lm_input in;

      void app_init(void) {
          lm_ctx* ui = lm_create(NULL, 0);          // use static memory pool
          lm_load(ui, UI_HTML, UI_CSS);             // embedded strings
          lm_on(ui, "apply", on_apply, NULL);
      }

      void app_tick(float dt, int32_t mx, int32_t my, int down) {
          lm_input_begin(&in, 320, 240);
          lm_input_mouse(&in, mx, my);
          lm_input_button(&in, 0, down);
          lm_frame(ui, &in, dt, fb, 320, 240, 320);
          lcd_flush(fb);
      }

--------------------------------------------------------------------------------
  3. Desktop / simulation (built into the library, for verification only)
--------------------------------------------------------------------------------
      #define LM_IMPLEMENTATION
      #define LM_DEMO_MAIN 1
      #include "landmanles.h"

      gcc -O2 -std=c99 -DLM_DEMO_MAIN -x c landmanles.h -o demo && ./demo
      (outputs demo_*.ppm; convert to PNG with ImageMagick to view)

--------------------------------------------------------------------------------
  4. Supported HTML subset
--------------------------------------------------------------------------------
  Structural tags: html/body/div/section/header/footer/main/nav/aside/article/span/p/
             h1..h6/ul/ol/li/table/thead/tbody/tr/td/th/form/label/fieldset/
             details/summary/dialog/hr/br/b/i/em/strong/small/code/kbd/pre/a
  Widget tags    : button/input[type=text|password|number|search|checkbox|radio|range|
             switch]/textarea/select/option/progress/meter/switch
  Extended tags  : icon/spinner/chart/gauge/rating/avatar/badge/skeleton/kbd/tag
  Semantic attrs : id/class/style/title/disabled/checked/open/value/min/max/step/
             placeholder/onclick/onchange/oninput/data-*
  Inline style   : style="color:#fff; padding:8px 12px"
  Entities       : &amp; &lt; &gt; &quot; &apos; &nbsp; &#123; &#x1F600;

--------------------------------------------------------------------------------
  5. Supported CSS subset
--------------------------------------------------------------------------------
  Selectors  : tag, #id, .class, *, combinators (space > + ~), :hover :active :focus
             :checked :disabled :first-child :last-child, comma groups
  Box model  : width/height/min-/max-, margin, padding, border(-width/-color/
             -radius), box-sizing, box-shadow, outline
  Layout     : display(block/inline/inline-block/flex/grid/none), position,
             top/right/bottom/left, flex-direction/wrap/justify-content/
             align-items/align-self/align-content/flex(-grow/-shrink/-basis)/
             gap/order, grid-template-columns, overflow(auto/scroll/hidden)
  Appearance : background-color, background(linear-/radial-gradient),
             color, opacity, visibility, transform(translate/scale/rotate),
             z-index, border-radius (per corner)
  Text       : font-size, font-weight, line-height, letter-spacing, text-align,
             text-decoration, white-space(normal/nowrap/pre/pre-wrap),
             text-transform
  Other      : transition(duration/easing), CSS variables var(--x), @media ignored,
             :root variables, !important
  Units      : px, %, em, vw, vh, fr, bare numbers (flex/line-height/opacity)

--------------------------------------------------------------------------------
  6. Built-in widget behavior
--------------------------------------------------------------------------------
  button          click / keyboard Enter / Space, auto :active and transitions
  input[text|password|number|search]  editing, cursor, selection, double-click word select, Tab focus
  textarea        multi-line editing, auto wrap
  checkbox/radio  toggle, radio groups, label-for click forwarding, :checked styling
  range           drag thumb, arrow-key fine adjustment
  switch          toggle switch
  select/option   dropdown overlay, click to select, keyboard navigation
  details/summary accordion
  dialog          modal, backdrop, ESC to close
  progress/meter  progress bars
  chart(line/bar/area), gauge, rating, spinner, icon  drawn purely in code
                  (icon size = CSS width/height, or size='24' to center a glyph)
  overflow:auto   wheel / drag scrollbar / scroll inertia (simplified), clipping
  title attribute hover 500ms shows tooltip
  toast           lightweight notice, auto fade-out
  animation       opacity/color/background/border-radius/transform transitions

--------------------------------------------------------------------------------
  7. Known boundaries (deliberate trade-offs)
--------------------------------------------------------------------------------
  * Single-threaded, not thread-safe; multiple contexts may be created but share a static pool by default.
  * Text uses the built-in 8x8 bitmap font, scalable; no complex shaping / bidirectional text.
  * No float, calc(), pseudo-elements, active @media, or image decoding (QOI hook reserved).
  * No margin collapsing in layout; table is simulated via flex; no multi-column.
  * Transforms are 2D affine; text and SDF icons are inverse-transform sampled per pixel; rotation works.
  * All elements default to border-box? No - follows CSS default content-box; overridable via CSS.

--------------------------------------------------------------------------------
  8. File structure tour
--------------------------------------------------------------------------------
     landmanles.h                  Compatibility aggregate; the only include needed by applications
     landmanles/
       lm_base.h                   Configuration, namespace macros and common public types
       lm_core.h                   Input, lifecycle, DOM, widgets, images, fonts and events
       lm_compositor.h             External surfaces, windows, tasks and split-screen compositor
       lm_command.h                Command runner and foreign-toolkit scripting
       lm_lvgl.h                   Optional LVGL-compatible public API
       lm_gl.h                     Mini WebGL2-style public API
       internal/
         lm_implementation.inc.h   Ordered manifest for the single implementation TU
         lm_primitives.inc.h       Memory, math, color, strings and UTF-8
         lm_ttf_parser.inc.h       TrueType parser and outline rasterizer
         lm_raster.inc.h           Built-in font, canvas, software rasterizer and icons
         lm_model.inc.h            Private style/DOM types and node operations
         lm_html.inc.h             HTML parser and widget initialization
         lm_css.inc.h              CSS parser, cascade and style computation
         lm_layout.inc.h           Inline, block, flex, grid and absolute layout
         lm_ttf_runtime.inc.h      Font registry, glyph cache and public text drawing
         lm_paint.inc.h            Painting, images, widgets, charts and overlays
         lm_interaction.inc.h      Hit testing, focus, editing, input and events
         lm_core_api.inc.h         Public context, DOM, frame and info functions
         lm_compositor.inc.h       Shared surface, recovery and post-processing code
         lm_wm.inc.h               Window manager
         lm_task.inc.h             Task lifecycle, layout and compositing
         lm_command.inc.h          Command parsing and built-in commands
         lm_lvgl.inc.h             LVGL compatibility implementation
         lm_gl.inc.h               Mini WebGL2-style renderer
         lm_host.inc.h             Optional host-side PPM/PNG output
         lm_demo.inc.h             Optional built-in demo and self-tests

  Distribute landmanles.h together with the landmanles/ directory. The API still
  uses one include and one implementation translation unit.
================================================================================
*/

#ifndef LANDMANLES_H
#define LANDMANLES_H

#include "landmanles/lm_base.h"
#include "landmanles/lm_core.h"
#include "landmanles/lm_compositor.h"
#include "landmanles/lm_command.h"
#include "landmanles/lm_lvgl.h"
#include "landmanles/lm_gl.h"

#ifdef __cplusplus
namespace nefu = landmanles;   /* compatibility alias for the old name */
#endif

#endif /* LANDMANLES_H */

/* ============================================================================
 *                          IMPLEMENTATION
 * ==========================================================================*/
#ifdef LM_IMPLEMENTATION

#include <stdarg.h>
#ifdef LANDMANLES_HOST
#include <stdio.h>
#include <stdlib.h>
#endif

LM_NS_BEGIN

#include "landmanles/internal/lm_implementation.inc.h"
#ifndef LM_NS_CLOSED
LM_NS_END
#endif
#endif /* LM_IMPLEMENTATION */
