/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * TrueType font support (compact freestanding glyph rasterizer).
 *
 *   Parses a raw .ttf from memory: cmap (format 4), head/maxp/hhea, loca,
 *   glyf (simple + composite outlines) and hmtx. Quadratic contours are
 *   flattened and scan-filled with 4x vertical supersampling for anti-aliasing.
 *
 *   Typical use (host example that loads a file with stdio):
 *     static unsigned char* font_bytes;         // keep alive!
 *     font_bytes = read_whole_file("InstrumentSans-Regular.ttf", &n);
 *     lm_load_ttf(ctx, "ui", font_bytes, n);    // register once
 *     lm_draw_ttf(ctx, "ui", 40, 120, "Hello", 5, 32.0f, col); // draw
 *   In markup:  <ttf font='ui' size='30'>Aa Bb Cc</ttf>
 *
 *   Notes: ASCII/Latin-1 codepoints (BMP). No hinting or kerning. Outline
 *   data is caller-owned and must outlive the context.
 * ==========================================================================*/
#ifndef BG_MAXPTS
#define BG_MAXPTS   512
#endif
#ifndef BG_MAXCONT
#define BG_MAXCONT  128
#endif
#ifndef BG_MAXEDGES
#define BG_MAXEDGES 2048
#endif
#ifndef BG_MAXCROSS
#define BG_MAXCROSS 1024
#endif
#ifndef BG_MAXW
#define BG_MAXW     1024
#endif
#define BG_SS       4

/* Coverage buffer for one glyph. Reduce to 128 on 64 KB parts: glyphs up to
 * ~96 px still fit, and the 64 KB static buffer becomes 16 KB. */
#ifndef LM_TTF_COV_SIZE
#define LM_TTF_COV_SIZE 256
#endif

typedef struct { float x, y; unsigned char on; } lm_pt;
typedef struct { float x0, y0, x1, y1; } ttf_edge;
typedef struct { float x; int dir; } lm_cross;

typedef struct {
    lm_pt pts[BG_MAXPTS];
    int   ends[BG_MAXCONT];
    int   npts, ncont, overflow;
} lm_accum;

typedef struct { ttf_edge* e; int n; } lm_edgebuf;

typedef struct lm_ttf {
    const unsigned char* data;
    unsigned size;
    int      ok;
    unsigned num_glyphs;
    unsigned units_per_em;
    unsigned cmap_off, num_tables;
    unsigned loca_off, glyf_off, hmtx_off, hhea_off, head_off, maxp_off;
    int      index_to_loc_format;
    int      num_hmetrics;
    int      long_loc_off;
    int      short_loca;
    unsigned cmap_sub;
} lm_ttf;

static unsigned lm_u16(const unsigned char* p) {
    return ((unsigned)p[0] << 8) | (unsigned)p[1];
}
static int lm_i16(const unsigned char* p) {
    unsigned v = ((unsigned)p[0] << 8) | (unsigned)p[1];
    return (v & 0x8000u) ? (int)v - 0x10000 : (int)v;
}
static unsigned lm_u32(const unsigned char* p) {
    return ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) |
           ((unsigned)p[2] << 8) | (unsigned)p[3];
}
static int ttf_floori(float x) { int i = (int)x; return (x < (float)i) ? i - 1 : i; }
static int ttf_ceili(float x)  { int i = (int)x; return (x > (float)i) ? i + 1 : i; }

static unsigned lm_pick_cmap(const lm_ttf* f) {
    const unsigned char* d = f->data;
    unsigned n, i, best = 0, best_score = 0;
    if (!f->cmap_off || f->cmap_off + 4 > f->size) return 0;
    n = lm_u16(d + f->cmap_off + 2);
    for (i = 0; i < n; i++) {
        const unsigned char* rec = d + f->cmap_off + 4 + i * 8;
        unsigned plat, enc, off, sub, fmt, score;
        if ((unsigned)(rec - d) + 8 > f->size) break;
        plat = lm_u16(rec);
        enc  = lm_u16(rec + 2);
        off  = lm_u32(rec + 4);
        if (off > f->size - f->cmap_off) continue;
        sub  = f->cmap_off + off;
        if (sub + 2 > f->size) continue;
        fmt = lm_u16(d + sub);
        if (fmt != 4) continue;
        score = 0;
        if (plat == 3 && enc == 1)        score = 100;
        else if (plat == 3 && enc == 10)  score = 90;
        else if (plat == 0)               score = 80;
        else if (plat == 3)               score = 50;
        if (score > best_score) { best_score = score; best = sub; }
    }
    return best;
}

static int lm_cmap_lookup(const lm_ttf* f, unsigned cp) {
    const unsigned char* d = f->data;
    unsigned s = f->cmap_sub, segX2, seg, i, start, ro, gid;
    int delta;
    if (!s || cp > 0xFFFFu) return 0;
    if (s + 16 > f->size) return 0;
    segX2 = lm_u16(d + s + 6);
    if (segX2 == 0 || (segX2 & 1u)) return 0;
    seg = segX2 / 2;
    if (s + 16 + 4 * segX2 > f->size) return 0;
    for (i = 0; i < seg; i++) {
        if (lm_u16(d + s + 14 + i * 2) >= cp) break;
    }
    if (i == seg) return 0;
    start = lm_u16(d + s + 16 + segX2 + i * 2);
    if (cp < start) return 0;
    delta = lm_i16(d + s + 16 + 2 * segX2 + i * 2);
    ro    = lm_u16(d + s + 16 + 3 * segX2 + i * 2);
    if (ro == 0) {
        gid = (cp + (unsigned)delta) & 0xFFFFu;
    } else {
        unsigned addr = s + 16 + 3 * segX2 + i * 2 + ro + (cp - start) * 2u;
        if (addr + 2 > f->size) return 0;
        gid = lm_u16(d + addr);
        if (gid) gid = (gid + (unsigned)delta) & 0xFFFFu;
    }
    if (gid >= f->num_glyphs) return 0;
    return (int)gid;
}

static unsigned lm_adv_units(const lm_ttf* f, unsigned gid) {
    unsigned idx;
    if (f->num_hmetrics <= 0) return 0;
    idx = gid;
    if (idx >= (unsigned)f->num_hmetrics) idx = (unsigned)f->num_hmetrics - 1;
    if (f->hmtx_off + idx * 4 + 2 > f->size) return 0;
    return lm_u16(f->data + f->hmtx_off + idx * 4);
}

static float lm_ttf_advance(lm_ttf* f, unsigned cp, float px) {
    int gid;
    if (!f || !f->ok || f->units_per_em == 0) return 0.0f;
    gid = lm_cmap_lookup(f, cp);
    return (float)lm_adv_units(f, (unsigned)gid) * px / (float)f->units_per_em;
}

static int lm_ttf_parse(lm_ttf* f, const unsigned char* data, unsigned size) {
    unsigned numt, i, sfnt = 0;
    if (!f) return 0;
    f->ok = 0;
    f->cmap_sub = 0;
    if (!data || size < 12) return 0;
    f->data = data;
    f->size = size;
    /* .ttc collection: use the first face; table offsets stay file-absolute */
    if (lm_u32(data) == 0x74746366u) {
        unsigned nfont;
        if (size < 16) return 0;
        nfont = lm_u32(data + 8);
        if (nfont == 0 || nfont > 64 || size < 12 + nfont * 4) return 0;
        sfnt = lm_u32(data + 12);
        if (sfnt > size - 12) return 0;
    }
    numt = lm_u16(data + sfnt + 4);
    f->num_tables = numt;
    if (numt == 0 || numt > 256) return 0;
    if (sfnt + 12 + numt * 16 > size) return 0;

    f->head_off = f->maxp_off = f->hhea_off = f->hmtx_off = 0;
    f->cmap_off = f->loca_off = f->glyf_off = 0;
    {
        unsigned loca_len = 0, hmtx_len = 0;
        for (i = 0; i < numt; i++) {
            const unsigned char* r = data + sfnt + 12 + i * 16;
            unsigned tag = lm_u32(r);
            unsigned off = lm_u32(r + 8);
            unsigned len = lm_u32(r + 12);
            if (off > size || len > size - off) continue;
            if      (tag == 0x68656164u) f->head_off = off;
            else if (tag == 0x6D617870u) f->maxp_off = off;
            else if (tag == 0x68686561u) f->hhea_off = off;
            else if (tag == 0x686D7478u) { f->hmtx_off = off; hmtx_len = len; }
            else if (tag == 0x636D6170u) f->cmap_off = off;
            else if (tag == 0x6C6F6361u) { f->loca_off = off; loca_len = len; }
            else if (tag == 0x676C7966u) f->glyf_off = off;
        }
        if (!f->head_off || !f->maxp_off || !f->hhea_off || !f->hmtx_off ||
            !f->cmap_off || !f->loca_off || !f->glyf_off) return 0;
        if (f->head_off + 54 > size || f->maxp_off + 6 > size ||
            f->hhea_off + 36 > size) return 0;

        f->units_per_em = lm_u16(data + f->head_off + 18);
        f->index_to_loc_format = lm_i16(data + f->head_off + 50);
        f->num_glyphs = lm_u16(data + f->maxp_off + 4);
        f->num_hmetrics = (int)lm_u16(data + f->hhea_off + 34);

        if (f->units_per_em < 16 || f->units_per_em > 16384) return 0;
        if (f->index_to_loc_format != 0 && f->index_to_loc_format != 1) return 0;
        if (f->num_glyphs == 0) return 0;
        if (f->num_hmetrics <= 0 || (unsigned)f->num_hmetrics > f->num_glyphs) return 0;
        if (loca_len < (unsigned)(f->index_to_loc_format == 0 ? 2 : 4) *
                       (f->num_glyphs + 1u)) return 0;
        if (hmtx_len < (unsigned)f->num_hmetrics * 4u) return 0;
    }

    f->cmap_sub = lm_pick_cmap(f);
    if (!f->cmap_sub) return 0;

    f->long_loc_off = (int)f->loca_off;
    f->short_loca = (f->index_to_loc_format == 0) ? 1 : 0;
    f->ok = 1;
    return 1;
}

static int lm_loca_offsets(const lm_ttf* f, unsigned gid, unsigned* o0, unsigned* o1) {
    const unsigned char* d = f->data;
    if (f->index_to_loc_format == 0) {
        unsigned base = f->loca_off + gid * 2;
        if (base + 4 > f->size) return 0;
        *o0 = (unsigned)lm_u16(d + base) * 2u;
        *o1 = (unsigned)lm_u16(d + base + 2) * 2u;
    } else {
        unsigned base = f->loca_off + gid * 4;
        if (base + 8 > f->size) return 0;
        *o0 = lm_u32(d + base);
        *o1 = lm_u32(d + base + 4);
    }
    return 1;
}

static void lm_xf(const float m[6], float x, float y, float* ox, float* oy) {
    *ox = m[0] * x + m[2] * y + m[4];
    *oy = m[1] * x + m[3] * y + m[5];
}

static int lm_simple(const lm_ttf* f, unsigned off, unsigned lim,
                     const float m[6], lm_accum* a) {
    const unsigned char* d = f->data;
    int nc = lm_i16(d + off);
    unsigned p, i, np, base = (unsigned)a->npts, ins;
    int x, y;
    int xs[BG_MAXPTS], ys[BG_MAXPTS];
    unsigned char flags[BG_MAXPTS];

    if (nc == 0) return 1;
    if (nc < 0) return 0;
    if ((unsigned)nc > (unsigned)BG_MAXCONT) { a->overflow = 1; return 0; }
    if (a->ncont + nc > BG_MAXCONT) { a->overflow = 1; return 0; }
    p = off + 10;
    if (p + (unsigned)nc * 2 + 2 > lim) return 0;
    np = (unsigned)lm_u16(d + p + (unsigned)(nc - 1) * 2) + 1u;
    if (np > BG_MAXPTS || base + np > BG_MAXPTS) { a->overflow = 1; return 0; }

    for (i = 0; i < (unsigned)nc; i++)
        a->ends[a->ncont + (int)i] = (int)(base + (unsigned)lm_u16(d + p + i * 2) + 1u);
    p += (unsigned)nc * 2;
    ins = lm_u16(d + p);
    p += 2 + ins;
    if (p > lim) return 0;

    i = 0;
    while (i < np) {
        unsigned char fl;
        if (p >= lim) return 0;
        fl = d[p++];
        flags[i++] = fl;
        if (fl & 8) {
            unsigned char r;
            if (p >= lim) return 0;
            r = d[p++];
            for (; r > 0 && i < np; r--) flags[i++] = fl;
        }
    }
    x = 0;
    for (i = 0; i < np; i++) {
        unsigned fl = flags[i];
        if (fl & 2) {
            if (p >= lim) return 0;
            x += (fl & 16) ? (int)d[p] : -(int)d[p];
            p++;
        } else if (!(fl & 16)) {
            if (p + 2 > lim) return 0;
            x += lm_i16(d + p);
            p += 2;
        }
        xs[i] = x;
    }
    y = 0;
    for (i = 0; i < np; i++) {
        unsigned fl = flags[i];
        if (fl & 4) {
            if (p >= lim) return 0;
            y += (fl & 32) ? (int)d[p] : -(int)d[p];
            p++;
        } else if (!(fl & 32)) {
            if (p + 2 > lim) return 0;
            y += lm_i16(d + p);
            p += 2;
        }
        ys[i] = y;
    }
    for (i = 0; i < np; i++) {
        float ox, oy;
        lm_xf(m, (float)xs[i], (float)ys[i], &ox, &oy);
        a->pts[base + i].x = ox;
        a->pts[base + i].y = oy;
        a->pts[base + i].on = (unsigned char)(flags[i] & 1);
    }
    a->npts = (int)(base + np);
    a->ncont += nc;
    return 1;
}

static int lm_add_glyph(const lm_ttf* f, unsigned gid, const float m[6],
                        lm_accum* a, int depth);

static int lm_composite(const lm_ttf* f, unsigned off, unsigned lim,
                        const float m[6], lm_accum* a, int depth) {
    const unsigned char* d = f->data;
    unsigned p = off + 10;
    while (p + 4 <= lim) {
        unsigned flags = lm_u16(d + p);
        unsigned gi = lm_u16(d + p + 2);
        int dx = 0, dy = 0;
        float a2 = 1.0f, b2 = 0.0f, c2 = 0.0f, d2 = 1.0f, cm[6];
        p += 4;
        if (flags & 1) {
            if (p + 4 > lim) return 0;
            dx = lm_i16(d + p); dy = lm_i16(d + p + 2); p += 4;
        } else {
            if (p + 2 > lim) return 0;
            dx = (int)(signed char)d[p]; dy = (int)(signed char)d[p + 1]; p += 2;
        }
        if (!(flags & 2)) { dx = 0; dy = 0; }
        if (flags & 8) {
            if (p + 2 > lim) return 0;
            a2 = d2 = (float)lm_i16(d + p) / 16384.0f; p += 2;
        } else if (flags & 0x40) {
            if (p + 4 > lim) return 0;
            a2 = (float)lm_i16(d + p) / 16384.0f;
            d2 = (float)lm_i16(d + p + 2) / 16384.0f;
            p += 4;
        } else if (flags & 0x80) {
            if (p + 8 > lim) return 0;
            a2 = (float)lm_i16(d + p) / 16384.0f;
            b2 = (float)lm_i16(d + p + 2) / 16384.0f;
            c2 = (float)lm_i16(d + p + 4) / 16384.0f;
            d2 = (float)lm_i16(d + p + 6) / 16384.0f;
            p += 8;
        }
        cm[0] = m[0] * a2 + m[2] * b2;
        cm[2] = m[0] * c2 + m[2] * d2;
        cm[4] = m[0] * (float)dx + m[2] * (float)dy + m[4];
        cm[1] = m[1] * a2 + m[3] * b2;
        cm[3] = m[1] * c2 + m[3] * d2;
        cm[5] = m[1] * (float)dx + m[3] * (float)dy + m[5];
        if (gi < f->num_glyphs) lm_add_glyph(f, gi, cm, a, depth + 1);
        if (!(flags & 0x20)) break;
    }
    return 1;
}

static int lm_add_glyph(const lm_ttf* f, unsigned gid, const float m[6],
                        lm_accum* a, int depth) {
    unsigned o0, o1, off, lim;
    int nc;
    if (depth > 4 || a->overflow) return 0;
    if (gid >= f->num_glyphs) return 0;
    if (!lm_loca_offsets(f, gid, &o0, &o1)) return 0;
    if (o1 <= o0) return 1;
    if (f->glyf_off + o0 > f->size) return 0;
    off = f->glyf_off + o0;
    lim = f->glyf_off + o1;
    if (lim > f->size) lim = f->size;
    if (off + 10 > lim) return 0;
    nc = lm_i16(f->data + off);
    if (nc >= 0) return lm_simple(f, off, lim, m, a);
    return lm_composite(f, off, lim, m, a, depth);
}

static void lm_push_line(lm_edgebuf* b, float x0, float y0, float x1, float y1) {
    if (y0 == y1) return;
    if (b->n >= BG_MAXEDGES) return;
    b->e[b->n].x0 = x0; b->e[b->n].y0 = y0;
    b->e[b->n].x1 = x1; b->e[b->n].y1 = y1;
    b->n++;
}

static void lm_push_quad(lm_edgebuf* b, float x0, float y0, float x1, float y1,
                         float x2, float y2, int nsub) {
    float px = x0, py = y0;
    int k;
    for (k = 1; k <= nsub; k++) {
        float t = (float)k / (float)nsub, mt = 1.0f - t;
        float qx = mt * mt * x0 + 2.0f * mt * t * x1 + t * t * x2;
        float qy = mt * mt * y0 + 2.0f * mt * t * y1 + t * t * y2;
        lm_push_line(b, px, py, qx, qy);
        px = qx; py = qy;
    }
}

static void lm_flatten(const lm_accum* a, lm_edgebuf* eb, int nsub) {
    int c;
    for (c = 0; c < a->ncont; c++) {
        int st = (c == 0) ? 0 : a->ends[c - 1];
        int en = a->ends[c];
        int n = en - st, j, first_on = -1, idx, remain;
        float scx, scy, cx, cy;
        if (n < 2) continue;
        for (j = st; j < en; j++) if (a->pts[j].on) { first_on = j; break; }
        if (first_on >= 0) {
            scx = a->pts[first_on].x; scy = a->pts[first_on].y;
            idx = first_on + 1; remain = n;
        } else {
            int last = en - 1;
            scx = 0.5f * (a->pts[last].x + a->pts[st].x);
            scy = 0.5f * (a->pts[last].y + a->pts[st].y);
            idx = st; remain = n;
        }
        cx = scx; cy = scy;
        while (remain > 0) {
            int nxt;
            if (idx == en) idx = st;
            nxt = (idx + 1 == en) ? st : idx + 1;
            if (a->pts[idx].on) {
                lm_push_line(eb, cx, cy, a->pts[idx].x, a->pts[idx].y);
                cx = a->pts[idx].x; cy = a->pts[idx].y;
                idx++; remain--;
            } else if (a->pts[nxt].on) {
                lm_push_quad(eb, cx, cy, a->pts[idx].x, a->pts[idx].y,
                             a->pts[nxt].x, a->pts[nxt].y, nsub);
                cx = a->pts[nxt].x; cy = a->pts[nxt].y;
                idx = nxt + 1; remain -= 2;
            } else {
                float mx = 0.5f * (a->pts[idx].x + a->pts[nxt].x);
                float my = 0.5f * (a->pts[idx].y + a->pts[nxt].y);
                lm_push_quad(eb, cx, cy, a->pts[idx].x, a->pts[idx].y, mx, my, nsub);
                cx = mx; cy = my;
                idx = nxt; remain--;
            }
        }
        lm_push_line(eb, cx, cy, scx, scy);
    }
}

static int lm_ttf_glyph(lm_ttf* f, unsigned cp, float px,
                        unsigned char* cov, int covcap,
                        int* gw, int* gh, float* adv, float* bx, float* by) {
    lm_accum a;
    ttf_edge edges[BG_MAXEDGES];
    lm_edgebuf eb;
    lm_cross cross[BG_MAXCROSS];
    float acc[BG_MAXW];
    float id[6] = { 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f };
    float sx, minx, maxx, miny, maxy;
    int gid, bx0, bx1, by0, by1, w, h, r, k, i, e, nsub;

    if (gw) *gw = 0;
    if (gh) *gh = 0;
    if (adv) *adv = 0.0f;
    if (bx) *bx = 0.0f;
    if (by) *by = 0.0f;
    if (!f || !f->ok || f->units_per_em == 0 || px <= 0.0f) return 0;

    gid = lm_cmap_lookup(f, cp);
    if (adv) *adv = (float)lm_adv_units(f, (unsigned)gid) * px / (float)f->units_per_em;
    if (gid <= 0) return 1;

    a.npts = a.ncont = a.overflow = 0;
    lm_add_glyph(f, (unsigned)gid, id, &a, 0);
    if (a.overflow || a.npts <= 0 || a.ncont <= 0) return 1;

    sx = px / (float)f->units_per_em;
    minx = maxx = miny = maxy = 0.0f;
    for (i = 0; i < a.npts; i++) {
        float X = a.pts[i].x * sx;
        float Y = -a.pts[i].y * sx;
        if (i == 0) { minx = maxx = X; miny = maxy = Y; }
        if (X < minx) minx = X;
        if (X > maxx) maxx = X;
        if (Y < miny) miny = Y;
        if (Y > maxy) maxy = Y;
    }
    bx0 = ttf_floori(minx);
    bx1 = ttf_ceili(maxx);
    by0 = ttf_floori(miny);
    by1 = ttf_ceili(maxy);
    w = bx1 - bx0;
    h = by1 - by0;
    if (w <= 0 || h <= 0) return 1;
    if (w > BG_MAXW || h > BG_MAXW * 4) return 0;
    if ((long)w * (long)h > (long)covcap || !cov) return 0;

    for (i = 0; i < a.npts; i++) {
        a.pts[i].x = a.pts[i].x * sx - (float)bx0;
        a.pts[i].y = -a.pts[i].y * sx - (float)by0;
    }

    nsub = 6 + (int)(px * 0.08f);
    if (nsub > 10) nsub = 10;
    if (nsub < 6) nsub = 6;

    eb.e = edges;
    eb.n = 0;
    lm_flatten(&a, &eb, nsub);
    if (eb.n == 0) return 1;

    for (r = 0; r < h; r++) {
        for (i = 0; i < w; i++) acc[i] = 0.0f;
        for (k = 0; k < BG_SS; k++) {
            float sy = (float)r + ((float)k + 0.5f) * (1.0f / (float)BG_SS);
            int nc2 = 0;
            for (e = 0; e < eb.n; e++) {
                float y0 = edges[e].y0, y1 = edges[e].y1;
                if ((y0 <= sy && sy < y1) || (y1 <= sy && sy < y0)) {
                    float t = (sy - y0) / (y1 - y0);
                    float xx = edges[e].x0 + t * (edges[e].x1 - edges[e].x0);
                    if (nc2 < BG_MAXCROSS) {
                        cross[nc2].x = xx;
                        cross[nc2].dir = (y1 > y0) ? 1 : -1;
                        nc2++;
                    }
                }
            }
            for (i = 1; i < nc2; i++) {
                lm_cross tmp = cross[i];
                int j = i - 1;
                while (j >= 0 && cross[j].x > tmp.x) {
                    cross[j + 1] = cross[j];
                    j--;
                }
                cross[j + 1] = tmp;
            }
            {
                int wind = 0;
                float spanstart = 0.0f;
                for (i = 0; i < nc2; i++) {
                    if (wind == 0) spanstart = cross[i].x;
                    wind += cross[i].dir;
                    if (wind == 0) {
                        float xa = spanstart, xb = cross[i].x;
                        int ia, ib, pi;
                        if (xa > xb) { float tmp = xa; xa = xb; xb = tmp; }
                        if (xa < 0.0f) xa = 0.0f;
                        if (xb > (float)w) xb = (float)w;
                        if (xa >= xb) continue;
                        ia = (int)xa;
                        ib = (int)xb;
                        if (ib >= w) ib = w - 1;
                        for (pi = ia; pi <= ib; pi++) {
                            float l = xa > (float)pi ? xa : (float)pi;
                            float rr = xb < (float)(pi + 1) ? xb : (float)(pi + 1);
                            if (rr > l) acc[pi] += rr - l;
                        }
                    }
                }
            }
        }
        for (i = 0; i < w; i++) {
            float v = acc[i] * (255.0f / (float)BG_SS) + 0.5f;
            int iv = (int)v;
            if (iv < 0) iv = 0;
            if (iv > 255) iv = 255;
            cov[r * w + i] = (unsigned char)iv;
        }
    }

    if (gw) *gw = w;
    if (gh) *gh = h;
    if (bx) *bx = (float)bx0;
    if (by) *by = (float)by0;
    return 1;
}

static float lm_absf(float x) { return x < 0.0f ? -x : x; }
static float lm_fmodf(float x, float m) {
    if (m <= 0.0f) return 0.0f;
    float d = x / m;
    int i = (int)d;
    if ((float)i > d) i -= 1;
    return x - (float)i * m;
}
static float lm_wrap_pi(float x) {
    x = lm_fmodf(x + BG_PI, BG_TAU);
    if (x < 0.0f) x += BG_TAU;
    return x - BG_PI;
}
static float lm_sqrtf_(float x) {
    if (x <= 0.0f) return 0.0f;
    union { float f; uint32_t i; } u;
    u.f = x;
    u.i = (u.i >> 1) + 0x1fbd1df5u;
    float y = u.f;
    y = 0.5f * (y + x / y);
    y = 0.5f * (y + x / y);
    y = 0.5f * (y + x / y);
    return y;
}
static float lm_sinf(float x) {
    x = lm_wrap_pi(x);
    float x2 = x * x;
    return x * (1.0f - x2 / 6.0f + x2 * x2 / 120.0f
                - x2 * x2 * x2 / 5040.0f + x2 * x2 * x2 * x2 / 362880.0f
                - x2 * x2 * x2 * x2 * x2 / 39916800.0f);
}
static float lm_cosf(float x) {
    return lm_sinf(x + BG_PI * 0.5f);
}
static float lm_lerpf(float a, float b, float t) { return a + (b - a) * t; }
static float lm_clampf(float v, float lo, float hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}
static int lm_iround(float x) {
    return x >= 0.0f ? (int)(x + 0.5f) : (int)(x - 0.5f);
}

/* ---- Color ------------------------------------------------------------ */
static lm_rgba lm_rgba_make(int r, int g, int b, int a) {
    lm_rgba c;
    c.r = (uint8_t)LM_CLAMP(r, 0, 255);
    c.g = (uint8_t)LM_CLAMP(g, 0, 255);
    c.b = (uint8_t)LM_CLAMP(b, 0, 255);
    c.a = (uint8_t)LM_CLAMP(a, 0, 255);
    return c;
}
static lm_rgba lm_rgba_white(void) { return lm_rgba_make(255, 255, 255, 255); }
static lm_rgba lm_rgba_black(void) { return lm_rgba_make(0, 0, 0, 255); }
static lm_rgba lm_rgba_transparent(void) { return lm_rgba_make(0, 0, 0, 0); }

static lm_rgba lm_rgba_lerp(lm_rgba a, lm_rgba b, float t) {
    lm_rgba o;
    o.r = (uint8_t)lm_iround(lm_lerpf((float)a.r, (float)b.r, t));
    o.g = (uint8_t)lm_iround(lm_lerpf((float)a.g, (float)b.g, t));
    o.b = (uint8_t)lm_iround(lm_lerpf((float)a.b, (float)b.b, t));
    o.a = (uint8_t)lm_iround(lm_lerpf((float)a.a, (float)b.a, t));
    return o;
}
static lm_rgba lm_rgba_alpha(lm_rgba c, float a) {
    c.a = (uint8_t)lm_iround(lm_clampf((float)c.a * a, 0.0f, 255.0f));
    return c;
}
static uint32_t lm_rgba_pack(lm_rgba c) {
    return ((uint32_t)c.r << 24) | ((uint32_t)c.g << 16) |
           ((uint32_t)c.b << 8) | (uint32_t)c.a;
}
static lm_rgba lm_rgba_unpack(uint32_t v) {
    lm_rgba c;
    c.r = (uint8_t)((v >> 24) & 0xFF);
    c.g = (uint8_t)((v >> 16) & 0xFF);
    c.b = (uint8_t)((v >> 8) & 0xFF);
    c.a = (uint8_t)(v & 0xFF);
    return c;
}
static int lm_color_eq(lm_rgba a, lm_rgba b) {
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}
static int lm_color_visible(lm_rgba c) { return c.a > 0; }

