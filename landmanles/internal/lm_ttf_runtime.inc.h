/* Internal implementation fragment. Include only through landmanles.h. */
#if !defined(LM_NO_TTF)
static unsigned char lm_ttf_cov[LM_TTF_COV_SIZE * LM_TTF_COV_SIZE];
#endif

int lm_load_ttf(lm_ctx* ctx, const char* name, const void* data, size_t size) {
#ifdef LM_NO_TTF
    (void)ctx; (void)name; (void)data; (void)size;
    return 0;
#else
    if (!ctx || !name || !data || size < 12) return 0;
    if (ctx->ttf_count >= 4) return 0;
    int slot = ctx->ttf_count;
    lm_ttf* f = &ctx->ttf_fonts[slot].font;
    if (!lm_ttf_parse(f, (const unsigned char*)data, (unsigned)size)) return 0;
    int k = 0;
    for (; name[k] && k < 23; k++) ctx->ttf_fonts[slot].name[k] = name[k];
    ctx->ttf_fonts[slot].name[k] = 0;
    ctx->ttf_count++;
    ctx->style_dirty = 1;
    return 1;
#endif
}

#define LM_MAX_GLOBAL_TTF 4
static struct { char name[24]; lm_ttf font; } lm__gtf[LM_MAX_GLOBAL_TTF];
static int lm__gtf_count;

int lm_load_ttf_global(const char* name, const void* data, size_t size) {
#ifdef LM_NO_TTF
    (void)name; (void)data; (void)size;
    return 0;
#else
    if (!name || !data || size < 12) return 0;
    LM_LOCK();
    if (lm__gtf_count >= LM_MAX_GLOBAL_TTF) { LM_UNLOCK(); return 0; }
    int slot = lm__gtf_count;
    lm_ttf* f = &lm__gtf[slot].font;
    if (!lm_ttf_parse(f, (const unsigned char*)data, (unsigned)size)) { LM_UNLOCK(); return 0; }
    int k = 0;
    for (; name[k] && k < 23; k++) lm__gtf[slot].name[k] = name[k];
    lm__gtf[slot].name[k] = 0;
    lm__gtf_count++;
    LM_UNLOCK();
    return 1;
#endif
}

int lm_ttf_global_count(void) {
    return lm__gtf_count;
}

static lm_ttf* lm_ttf_find(lm_ctx* ctx, const char* name) {
    if (ctx && name) {
        for (int i = 0; i < ctx->ttf_count; i++)
            if (lm_streq_(ctx->ttf_fonts[i].name, name)) return &ctx->ttf_fonts[i].font;
    }
    /* global fallback: matching name, or the first global font when unnamed */
    for (int i = 0; i < lm__gtf_count; i++) {
        if (!name || !name[0] || lm_streq_(lm__gtf[i].name, name)) return &lm__gtf[i].font;
    }
    return NULL;
}

/* ---- On-demand glyph rasterization + LRU cache ---------------------------
 * A TTF glyph outline is only parsed/rasterized when it is actually needed on
 * screen. The resulting coverage mask is stored in a fixed slot and reused on
 * later frames. The cache keys on (font data, size, codepoint, pixel size) and
 * evicts the least-recently-used slot when full. Missing glyphs are cached too,
 * so repeated cmap lookups cost nothing. Glyphs larger than one slot bypass
 * the cache and are rasterized straight into the scratch buffer.
 * Tune LM_GLYPH_CACHE_SLOTS / LM_GLYPH_SLOT_BYTES for your RAM budget. */
#ifndef LM_GLYPH_CACHE_SLOTS
#define LM_GLYPH_CACHE_SLOTS 192
#endif
#ifndef LM_GLYPH_SLOT_BYTES
#define LM_GLYPH_SLOT_BYTES  4096
#endif

#if !defined(LM_NO_TTF)
typedef struct lm_glyph_ent {
    const unsigned char* fdata;
    unsigned fsize;
    unsigned cp;
    int      px_q;
    int      used;
    int      gw, gh;
    float    adv, bx, by;
    uint32_t stamp;
} lm_glyph_ent;

static lm_glyph_ent lm__gcache[LM_GLYPH_CACHE_SLOTS];
static unsigned char lm__gpool[LM_GLYPH_CACHE_SLOTS][LM_GLYPH_SLOT_BYTES];
static uint32_t lm__gtick;
static uint32_t lm__ghits, lm__gmisses;

int lm_ttf_glyph_cache_hits(void) { return (int)lm__ghits; }
int lm_ttf_glyph_cache_misses(void) { return (int)lm__gmisses; }
#else
int lm_ttf_glyph_cache_hits(void) { return 0; }
int lm_ttf_glyph_cache_misses(void) { return 0; }
#endif /* LM_NO_TTF */

#if !defined(LM_NO_TTF)
/* Find a cache slot for this glyph; *hit = 1 when the mask is already there. */
static int lm__glyph_slot(const lm_ttf* f, unsigned cp, int px_q, int* hit) {
    int free_slot = -1, lru = 0;
    uint32_t min_stamp = 0xFFFFFFFFu;
    for (int i = 0; i < LM_GLYPH_CACHE_SLOTS; i++) {
        lm_glyph_ent* e = &lm__gcache[i];
        if (!e->used) {
            if (free_slot < 0) free_slot = i;
            continue;
        }
        if (e->fdata == f->data && e->fsize == f->size && e->cp == cp &&
            e->px_q == px_q) {
            e->stamp = ++lm__gtick;
            *hit = 1;
            lm__ghits++;
            return i;
        }
        if (e->stamp < min_stamp) { min_stamp = e->stamp; lru = i; }
    }
    *hit = 0;
    lm__gmisses++;
    int slot = (free_slot >= 0) ? free_slot : lru;
    lm_glyph_ent* e = &lm__gcache[slot];
    lm_memset_(e, 0, sizeof(*e));
    e->fdata = f->data;
    e->fsize = f->size;
    e->cp = cp;
    e->px_q = px_q;
    e->used = 1;
    e->stamp = ++lm__gtick;
    return slot;
}
static void lm__blend_glyph(lm_canvas* cv, const unsigned char* cov, int gw, int gh,
                            float bx, float by, float pen, float baseline, lm_rgba col) {
    if (gw <= 0 || gh <= 0 || !cov) return;
    int gx = (int)(pen + bx + 0.5f);
    int gy = (int)(baseline + by + 0.5f);
    for (int yy = 0; yy < gh; yy++) {
        for (int xx = 0; xx < gw; xx++) {
            unsigned char c = cov[yy * gw + xx];
            if (!c) continue;
            lm_rgba cc = col;
            cc.a = (uint8_t)((unsigned)col.a * c / 255u);
            lm_blend_px(cv, gx + xx, gy + yy, cc, 1.0f);
        }
    }
}

#endif /* LM_NO_TTF */

static void lm_draw_ttf_rgba(lm_ctx* ctx, const char* name, float x, float baseline,
                             const char* s, int len, float px, lm_rgba col) {
#ifdef LM_NO_TTF
    (void)ctx; (void)name; (void)x; (void)baseline; (void)s; (void)len; (void)px; (void)col;
#else
    LM_LOCK();
    lm_ttf* f = lm_ttf_find(ctx, name);
    if (!f || !s) { LM_UNLOCK(); return; }
    if (len < 0) { len = 0; while (s[len]) len++; }
    if (px < 1.0f) px = 1.0f;
    if (px > 200.0f) px = 200.0f;
    lm_canvas* cv = &ctx->canvas;
    int px_q = (int)(px * 4.0f + 0.5f);
    float pen = x;
    int i = 0;
    while (i < len) {
        uint32_t cp;
        int step = lm_utf8_decode(s + i, len - i, &cp);
        if (step <= 0) break;
        i += step;
        if (cp == '\n') { pen = x; baseline += px * 1.2f; continue; }
        if (cp == '\r') continue;
        int hit = 0;
        int slot = lm__glyph_slot(f, (unsigned)cp, px_q, &hit);
        lm_glyph_ent* e = &lm__gcache[slot];
        if (!hit) {
            /* on demand: parse + rasterize only when this glyph is first used */
            int ok = lm_ttf_glyph(f, (unsigned)cp, px, lm__gpool[slot],
                                  LM_GLYPH_SLOT_BYTES,
                                  &e->gw, &e->gh, &e->adv, &e->bx, &e->by);
            if (!ok) {
                /* glyph too large for one slot: bypass the cache this frame */
                e->used = 0;
                int gw = 0, gh = 0;
                float adv = 0.0f, bx = 0.0f, by = 0.0f;
                if (!lm_ttf_glyph(f, (unsigned)cp, px, lm_ttf_cov,
                                  (int)sizeof(lm_ttf_cov), &gw, &gh, &adv, &bx, &by)) {
                    pen += (adv > 0.0f) ? adv : px * 0.5f;
                    continue;
                }
                lm__blend_glyph(cv, lm_ttf_cov, gw, gh, bx, by, pen, baseline, col);
                pen += adv;
                continue;
            }
        }
        lm__blend_glyph(cv, lm__gpool[slot], e->gw, e->gh, e->bx, e->by,
                        pen, baseline, col);
        pen += e->adv;
    }
    LM_UNLOCK();
#endif /* LM_NO_TTF */
}

void lm_draw_ttf(lm_ctx* ctx, const char* name, float x, float baseline,
                 const char* s, int len, float px, uint32_t color) {
    lm_rgba col;
    col.r = (uint8_t)((color >> 24) & 0xFF);
    col.g = (uint8_t)((color >> 16) & 0xFF);
    col.b = (uint8_t)((color >> 8) & 0xFF);
    col.a = (uint8_t)(color & 0xFF);
    if (col.a == 0) col.a = 255;
    lm_draw_ttf_rgba(ctx, name, x, baseline, s, len, px, col);
}

