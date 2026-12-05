#ifndef LANDMANLES_LM_BASE_H
#define LANDMANLES_LM_BASE_H

#include <stdint.h>
#include <stddef.h>

/* Everything lives in namespace landmanles. In C++ builds the API is reachable as
 * nefu::lm_* (write `using namespace landmanles;` if you prefer unqualified calls);
 * in C builds the namespace macros expand to nothing, so the classic global
 * lm_* names stay exactly as before, with C linkage. */
#ifdef __cplusplus
#define LM_NS_BEGIN namespace landmanles { extern "C" {
#define LM_NS_END   } }
#else
#define LM_NS_BEGIN
#define LM_NS_END
#endif

LM_NS_BEGIN

/* Optional RTOS / multi-thread support.
 * Each lm_ctx owns its arena and widgets, so different threads may drive
 * different contexts in parallel - provided each context gets its OWN memory
 * block (lm_create(mem, size), never the shared NULL static pool) and is only
 * touched by one thread at a time.  The only shared mutable state left is the
 * global glyph cache and the global font registry; define LM_THREAD_SAFE and
 * supply LM_LOCK()/LM_UNLOCK() (e.g. a pthread or RTOS mutex) to serialise
 * those.  Without LM_THREAD_SAFE the library stays lock-free and single-thread. */
#ifdef LM_THREAD_SAFE
#ifndef LM_LOCK
#error "LM_THREAD_SAFE needs LM_LOCK()/LM_UNLOCK() macros"
#endif
#else
#define LM_LOCK()   ((void)0)
#define LM_UNLOCK() ((void)0)
#endif

/* Memory profiles (measured with gcc -O2 -ffreestanding, no libc):
 *   desktop simulation : 62.8 MB BSS with default pools (demo only)
 *   Cortex-M7 / SDRAM   : tune LM_MEM_BYTES / LM_LAYOUT_BYTES, keep TTF
 *   64 KB-RAM Cortex-M0 : define LM_NO_TTF (drops the 64 KB coverage buffer
 *                         and the glyph cache) and a small profile, e.g.
 *                           LM_MEM_BYTES=24576  LM_LAYOUT_BYTES=8192
 *                           LM_MAX_RULES=64     LM_MAX_DECLS=1024
 *                           LM_MAX_ATTRS=256    LM_MAX_WM=1
 *                           LM_MAX_TASKS=1      LM_GLYPH_CACHE_SLOTS=1
 *                         window/task pools then compile down to ~64 bytes.
 *                         Measured: 41.7 KB BSS + 157 KB flash, 0 libc symbols.
 * TTF is optional: without LM_NO_TTF a glyph needs ~52 KB of stack for the
 * outline rasterizer; with it the same page runs inside a 64 KB-RAM part. */
/* Tuning the rasterizer for small parts (all overridable):
 *   LM_TTF_COV_SIZE=96       coverage buffer 16 KB -> 9 KB
 *   BG_MAXEDGES=384 BG_MAXCROSS=192 BG_MAXW=192 BG_MAXPTS=192 BG_MAXCONT=32
 *                            glyph stack 52 KB -> 11 KB
 * Measured with LM_MEM_BYTES=16384, LM_LAYOUT_BYTES=6144, one cache slot:
 *   45.3 KB BSS + 11.1 KB stack (CJK TrueType renders), 166 KB flash.
 * A denser page (30 cards/rows) needs LM_MEM_BYTES~64 KB and LM_LAYOUT_BYTES
 * ~32 KB for the full layout (131 KB arena for the complete 480x320 page). */

/* C++ cannot take the address of a temporary array, so route the C idiom
 * (float[4]){a,b,c,d} through a small rotating buffer in C++ builds. */
#ifdef __cplusplus
static inline const float* lm__f4(float a, float b, float c, float d) {
    static float buf[8][4];
    static int k = 0;
    int i = k++ & 7;
    buf[i][0] = a; buf[i][1] = b; buf[i][2] = c; buf[i][3] = d;
    return buf[i];
}
#define BG_F4(a, b, c, d) lm__f4((a), (b), (c), (d))
#else
#define BG_F4(a, b, c, d) ((float[4]){(a), (b), (c), (d)})
#endif

/* ============================================================================
 * Section 1 : Config & public API
 * ==========================================================================*/

/* The built-in demo is host-side functionality, ready to use: just define LM_DEMO_MAIN. */
#if defined(LM_DEMO_MAIN)
#if !defined(LANDMANLES_HOST)
#define LANDMANLES_HOST 1
#endif
#if !defined(LM_IMPLEMENTATION)
#define LM_IMPLEMENTATION 1
#endif
#endif
#if defined(LM_HOST) && !defined(LANDMANLES_HOST)
#define LANDMANLES_HOST 1
#endif

#define LM_VERSION_MAJOR 1
#define LM_VERSION_MINOR 0
#define LM_VERSION_PATCH 0

/* ---- Compile-time config (adjust for RAM on bare metal) ---------------- */
#ifndef LM_MAX_NODES
#define LM_MAX_NODES          4096      /* DOM node limit */
#endif
#ifndef LM_MEM_BYTES
#define LM_MEM_BYTES          (12u * 1024u * 1024u)  /* document memory pool */
#endif
#ifndef LM_LAYOUT_BYTES
#define LM_LAYOUT_BYTES       (4u * 1024u * 1024u)   /* per-frame layout pool */
#endif
#ifndef LM_MAX_RULES
#define LM_MAX_RULES          768       /* CSS rule limit */
#endif
#ifndef LM_MAX_DECLS
#define LM_MAX_DECLS          8192      /* total CSS declaration limit */
#endif
#ifndef LM_MAX_ATTRS
#define LM_MAX_ATTRS          2048      /* total attribute limit */
#endif
#ifndef LM_MAX_INPUT_KEYS
#define LM_MAX_INPUT_KEYS     32
#endif
#ifndef LM_MAX_ACTIONS
#define LM_MAX_ACTIONS        64
#endif
#ifndef LM_MAX_VARS
#define LM_MAX_VARS           64
#endif
#ifndef LM_MAX_CLASSES
#define LM_MAX_CLASSES        128       /* selector class-name limit (dual 64-bit bitmap match) */
#endif
#ifndef LM_MAX_TOASTS
#define LM_MAX_TOASTS         4
#endif
#ifndef LM_MAX_STACK
#define LM_MAX_STACK          64        /* paint/layout recursion depth guard */
#endif
#ifndef LM_TEXT_MAX
#define LM_TEXT_MAX           8192      /* max bytes per editable text */
#endif

typedef struct lm_ctx  lm_ctx;
typedef struct lm_node lm_node;

typedef struct lm_rect { float x, y, w, h; } lm_rect;

typedef void (*lm_action_fn)(lm_ctx* ctx, lm_node* node, void* user);

LM_NS_END

#endif /* LANDMANLES_LM_BASE_H */
