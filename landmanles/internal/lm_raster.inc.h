/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 4 : Built-in 8x8 bitmap font (ASCII 32..126)
 * ==========================================================================*/

/* Each glyph is 8 rows of 8 bits, MSB = leftmost pixel. */
static const uint8_t lm_font8[95][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /* ' ' */
    {0x18,0x18,0x18,0x18,0x18,0x00,0x18,0x00}, /* '!' */
    {0x66,0x66,0x66,0x00,0x00,0x00,0x00,0x00}, /* '"' */
    {0x66,0x66,0xFF,0x66,0xFF,0x66,0x66,0x00}, /* '#' */
    {0x18,0x3E,0x60,0x3C,0x06,0x7C,0x18,0x00}, /* '$' */
    {0x62,0x66,0x0C,0x18,0x30,0x66,0x46,0x00}, /* '%' */
    {0x38,0x6C,0x68,0x76,0x6E,0x6C,0x3B,0x00}, /* '&' */
    {0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00}, /* '\'' */
    {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00}, /* '(' */
    {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00}, /* ')' */
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00}, /* '*' */
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00}, /* '+' */
    {0x00,0x00,0x00,0x00,0x18,0x18,0x08,0x10}, /* ',' */
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00}, /* '-' */
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00}, /* '.' */
    {0x02,0x06,0x0C,0x18,0x30,0x60,0x40,0x00}, /* '/' */
    {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00}, /* '0' */
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, /* '1' */
    {0x3C,0x66,0x06,0x0C,0x30,0x60,0x7E,0x00}, /* '2' */
    {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00}, /* '3' */
    {0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00}, /* '4' */
    {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00}, /* '5' */
    {0x3C,0x66,0x60,0x7C,0x66,0x66,0x3C,0x00}, /* '6' */
    {0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00}, /* '7' */
    {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00}, /* '8' */
    {0x3C,0x66,0x66,0x3E,0x06,0x66,0x3C,0x00}, /* '9' */
    {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00}, /* ':' */
    {0x00,0x18,0x18,0x00,0x18,0x18,0x08,0x10}, /* ';' */
    {0x06,0x0C,0x18,0x30,0x18,0x0C,0x06,0x00}, /* '<' */
    {0x00,0x00,0x7E,0x00,0x7E,0x00,0x00,0x00}, /* '=' */
    {0x60,0x30,0x18,0x0C,0x18,0x30,0x60,0x00}, /* '>' */
    {0x3C,0x66,0x06,0x0C,0x18,0x00,0x18,0x00}, /* '?' */
    {0x3C,0x66,0x6E,0x6A,0x6E,0x60,0x3C,0x00}, /* '@' */
    {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00}, /* 'A' */
    {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00}, /* 'B' */
    {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00}, /* 'C' */
    {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00}, /* 'D' */
    {0x7E,0x60,0x60,0x78,0x60,0x60,0x7E,0x00}, /* 'E' */
    {0x7E,0x60,0x60,0x78,0x60,0x60,0x60,0x00}, /* 'F' */
    {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00}, /* 'G' */
    {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00}, /* 'H' */
    {0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, /* 'I' */
    {0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x38,0x00}, /* 'J' */
    {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00}, /* 'K' */
    {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00}, /* 'L' */
    {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00}, /* 'M' */
    {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00}, /* 'N' */
    {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, /* 'O' */
    {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00}, /* 'P' */
    {0x3C,0x66,0x66,0x66,0x6E,0x3C,0x0E,0x00}, /* 'Q' */
    {0x7C,0x66,0x66,0x7C,0x78,0x6C,0x66,0x00}, /* 'R' */
    {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00}, /* 'S' */
    {0x7E,0x5A,0x18,0x18,0x18,0x18,0x18,0x00}, /* 'T' */
    {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, /* 'U' */
    {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00}, /* 'V' */
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, /* 'W' */
    {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00}, /* 'X' */
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00}, /* 'Y' */
    {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00}, /* 'Z' */
    {0x3C,0x30,0x30,0x30,0x30,0x30,0x3C,0x00}, /* '[' */
    {0x40,0x60,0x30,0x18,0x0C,0x06,0x02,0x00}, /* '\\' */
    {0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00}, /* ']' */
    {0x18,0x3C,0x66,0x00,0x00,0x00,0x00,0x00}, /* '^' */
    {0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00}, /* '_' */
    {0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00}, /* '`' */
    {0x00,0x00,0x3C,0x06,0x3E,0x66,0x3E,0x00}, /* 'a' */
    {0x60,0x60,0x7C,0x66,0x66,0x66,0x7C,0x00}, /* 'b' */
    {0x00,0x00,0x3C,0x66,0x60,0x66,0x3C,0x00}, /* 'c' */
    {0x06,0x06,0x3E,0x66,0x66,0x66,0x3E,0x00}, /* 'd' */
    {0x00,0x00,0x3C,0x66,0x7E,0x60,0x3C,0x00}, /* 'e' */
    {0x1C,0x36,0x30,0x7C,0x30,0x30,0x30,0x00}, /* 'f' */
    {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x3C}, /* 'g' */
    {0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x00}, /* 'h' */
    {0x18,0x00,0x38,0x18,0x18,0x18,0x3C,0x00}, /* 'i' */
    {0x0C,0x00,0x1C,0x0C,0x0C,0x0C,0x6C,0x38}, /* 'j' */
    {0x60,0x60,0x66,0x6C,0x78,0x6C,0x66,0x00}, /* 'k' */
    {0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, /* 'l' */
    {0x00,0x00,0x66,0x7F,0x7F,0x6B,0x63,0x00}, /* 'm' */
    {0x00,0x00,0x7C,0x66,0x66,0x66,0x66,0x00}, /* 'n' */
    {0x00,0x00,0x3C,0x66,0x66,0x66,0x3C,0x00}, /* 'o' */
    {0x00,0x00,0x7C,0x66,0x66,0x7C,0x60,0x60}, /* 'p' */
    {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x06}, /* 'q' */
    {0x00,0x00,0x6C,0x76,0x60,0x60,0x60,0x00}, /* 'r' */
    {0x00,0x00,0x3C,0x60,0x3C,0x06,0x7C,0x00}, /* 's' */
    {0x30,0x30,0x7C,0x30,0x30,0x36,0x1C,0x00}, /* 't' */
    {0x00,0x00,0x66,0x66,0x66,0x66,0x3E,0x00}, /* 'u' */
    {0x00,0x00,0x66,0x66,0x66,0x3C,0x18,0x00}, /* 'v' */
    {0x00,0x00,0x63,0x6B,0x7F,0x7F,0x36,0x00}, /* 'w' */
    {0x00,0x00,0x66,0x3C,0x18,0x3C,0x66,0x00}, /* 'x' */
    {0x00,0x00,0x66,0x66,0x66,0x3E,0x06,0x3C}, /* 'y' */
    {0x00,0x00,0x7E,0x0C,0x18,0x30,0x7E,0x00}, /* 'z' */
    {0x1C,0x30,0x30,0x60,0x30,0x30,0x1C,0x00}, /* '{' */
    {0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00}, /* '|' */
    {0x38,0x0C,0x0C,0x06,0x0C,0x0C,0x38,0x00}, /* '}' */
    {0x00,0x00,0x76,0xDC,0x00,0x00,0x00,0x00}  /* '~' */
};

/* Advance per character (in 1/8 em units). Nominal width is 8; narrow chars are smaller. */
static int lm_glyph_advance_units(uint32_t cp) {
    if (cp == ' ' || cp == '\t') return 4;
    switch (cp) {
        case 'i': case 'l': case 'j': case 'I': case '!': case '|':
        case '.': case ',': case ':': case ';': case '\'': case '`':
        case '(': case ')': case '[': case ']': case '{': case '}':
        case '/': case '\\':
            return 5;
        default:
            break;
    }
    return 8;
}

static const uint8_t* lm_glyph_bits(uint32_t cp) {
    static const uint8_t fallback[8] = {0x3C,0x66,0x06,0x0C,0x18,0x00,0x18,0x00};
    if (cp < 32 || cp > 126) return fallback;
    return lm_font8[cp - 32];
}

/* Font metrics (in pixels) */
static float lm_text_advance(const char* s, int len, float font_size,
                             float letter_spacing, int use_utf8) {
    float total = 0.0f;
    int i = 0;
    int count = 0;
    float em = font_size / 8.0f;
    if (!s || len <= 0) return 0.0f;
    while (i < len) {
        uint32_t cp;
        int adv;
        if (use_utf8) {
            adv = lm_utf8_decode(s + i, len - i, &cp);
            i += adv;
        } else {
            cp = (unsigned char)s[i];
            i += 1;
        }
        total += (float)lm_glyph_advance_units(cp) * em;
        count++;
    }
    if (count > 1) total += letter_spacing * (float)(count - 1);
    return total;
}

static float lm_text_ascent(float font_size) { return font_size * 0.75f; }
static float lm_text_descent(float font_size) { return font_size * 0.25f; }

/* ============================================================================
 * Section 5 : Canvas & software rasterizer
 *
 * All drawing functions work in "document coordinates". The canvas holds a 2D affine transform and clip rect;
 * during rasterization each device pixel is inverse-transformed and coverage is computed in document coords.
 * This keeps rounded rects / gradients / text / vector icons correctly anti-aliased after rotation and scaling.
 * ==========================================================================*/

typedef struct lm_affine {
    float a, b, c, d, e, f;
} lm_affine;

typedef struct lm_canvas {
    uint32_t* px;
    int       w, h, stride;
    lm_affine xf;
    int       clip_x0, clip_y0, clip_x1, clip_y1;
    float     alpha;
} lm_canvas;

static lm_affine lm_affine_identity(void) {
    lm_affine m;
    m.a = 1; m.b = 0; m.c = 0; m.d = 1; m.e = 0; m.f = 0;
    return m;
}
static lm_affine lm_affine_translate(float x, float y) {
    lm_affine m = lm_affine_identity();
    m.e = x;
    m.f = y;
    return m;
}
static lm_affine lm_affine_scale(float sx, float sy) {
    lm_affine m = lm_affine_identity();
    m.a = sx;
    m.d = sy;
    return m;
}
static lm_affine lm_affine_rotate(float rad) {
    lm_affine m = lm_affine_identity();
    float cs = lm_cosf(rad), sn = lm_sinf(rad);
    m.a = cs; m.b = sn;
    m.c = -sn; m.d = cs;
    return m;
}
/* apply n first, then m */
static lm_affine lm_affine_mul(lm_affine m, lm_affine n) {
    lm_affine r;
    r.a = m.a * n.a + m.c * n.b;
    r.b = m.b * n.a + m.d * n.b;
    r.c = m.a * n.c + m.c * n.d;
    r.d = m.b * n.c + m.d * n.d;
    r.e = m.a * n.e + m.c * n.f + m.e;
    r.f = m.b * n.e + m.d * n.f + m.f;
    return r;
}
static lm_vec2 lm_affine_apply(lm_affine m, float x, float y) {
    lm_vec2 p;
    p.x = m.a * x + m.c * y + m.e;
    p.y = m.b * x + m.d * y + m.f;
    return p;
}
static lm_vec2 lm_affine_inverse_apply(lm_affine m, float x, float y) {
    float det = m.a * m.d - m.b * m.c;
    lm_vec2 p;
    if (lm_absf(det) < 1e-12f) {
        p.x = x; p.y = y;
        return p;
    }
    float inv = 1.0f / det;
    float dx = x - m.e;
    float dy = y - m.f;
    p.x = (m.d * dx - m.c * dy) * inv;
    p.y = (-m.b * dx + m.a * dy) * inv;
    return p;
}

static void lm_canvas_init(lm_canvas* c, uint32_t* pixels, int w, int h, int stride) {
    lm_memset_(c, 0, sizeof(*c));
    c->px = pixels;
    c->w = w;
    c->h = h;
    c->stride = stride > 0 ? stride : w;
    c->xf = lm_affine_identity();
    c->clip_x0 = 0;
    c->clip_y0 = 0;
    c->clip_x1 = w;
    c->clip_y1 = h;
    c->alpha = 1.0f;
}
static void lm_canvas_save(lm_canvas* c, lm_canvas* out) { *out = *c; }
static void lm_canvas_restore(lm_canvas* c, const lm_canvas* saved) { *c = *saved; }

static void lm_canvas_set_clip_rect(lm_canvas* c, lm_rect r) {
    /* transform a doc-space rect to device space, take the axis-aligned bounding box */
    lm_vec2 p0 = lm_affine_apply(c->xf, r.x, r.y);
    lm_vec2 p1 = lm_affine_apply(c->xf, r.x + r.w, r.y);
    lm_vec2 p2 = lm_affine_apply(c->xf, r.x, r.y + r.h);
    lm_vec2 p3 = lm_affine_apply(c->xf, r.x + r.w, r.y + r.h);
    float minx = p0.x, maxx = p0.x, miny = p0.y, maxy = p0.y;
    if (p1.x < minx) minx = p1.x; if (p1.x > maxx) maxx = p1.x;
    if (p2.x < minx) minx = p2.x; if (p2.x > maxx) maxx = p2.x;
    if (p3.x < minx) minx = p3.x; if (p3.x > maxx) maxx = p3.x;
    if (p1.y < miny) miny = p1.y; if (p1.y > maxy) maxy = p1.y;
    if (p2.y < miny) miny = p2.y; if (p2.y > maxy) maxy = p2.y;
    if (p3.y < miny) miny = p3.y; if (p3.y > maxy) maxy = p3.y;
    int x0 = (int)lm_floorf(minx);
    int y0 = (int)lm_floorf(miny);
    int x1 = (int)lm_ceilf(maxx);
    int y1 = (int)lm_ceilf(maxy);
    if (x0 > c->clip_x0) c->clip_x0 = x0;
    if (y0 > c->clip_y0) c->clip_y0 = y0;
    if (x1 < c->clip_x1) c->clip_x1 = x1;
    if (y1 < c->clip_y1) c->clip_y1 = y1;
    if (c->clip_x1 < c->clip_x0) c->clip_x1 = c->clip_x0;
    if (c->clip_y1 < c->clip_y0) c->clip_y1 = c->clip_y0;
}

/* Device-pixel blending: straight alpha, src-over */
static void lm_blend_px(lm_canvas* c, int x, int y, lm_rgba col, float cov) {
    if (cov <= 0.0f) return;
    if (x < c->clip_x0 || y < c->clip_y0 || x >= c->clip_x1 || y >= c->clip_y1) return;
    if (x < 0 || y < 0 || x >= c->w || y >= c->h) return;
    float sa = ((float)col.a / 255.0f) * cov * c->alpha;
    if (sa <= 0.0f) return;
    if (sa > 1.0f) sa = 1.0f;
    uint32_t* p = &c->px[(size_t)y * (size_t)c->stride + (size_t)x];
    uint32_t v = *p;
    float da = (float)(v & 0xFF) / 255.0f;
    float oa = sa + da * (1.0f - sa);
    if (oa <= 0.0001f) {
        *p = 0;
        return;
    }
    float dr = (float)((v >> 24) & 0xFF);
    float dg = (float)((v >> 16) & 0xFF);
    float db = (float)((v >> 8) & 0xFF);
    float mix = da * (1.0f - sa);
    float inv = 1.0f / oa;
    float r = ((float)col.r * sa + dr * mix) * inv;
    float g = ((float)col.g * sa + dg * mix) * inv;
    float b = ((float)col.b * sa + db * mix) * inv;
    float a = oa * 255.0f;
    *p = ((uint32_t)(r + 0.5f) << 24) | ((uint32_t)(g + 0.5f) << 16) |
         ((uint32_t)(b + 0.5f) << 8) | (uint32_t)(a + 0.5f);
}

static int lm_device_bbox(lm_canvas* c, lm_rect r, int* x0, int* y0, int* x1, int* y1) {
    lm_vec2 p0 = lm_affine_apply(c->xf, r.x, r.y);
    lm_vec2 p1 = lm_affine_apply(c->xf, r.x + r.w, r.y);
    lm_vec2 p2 = lm_affine_apply(c->xf, r.x, r.y + r.h);
    lm_vec2 p3 = lm_affine_apply(c->xf, r.x + r.w, r.y + r.h);
    float minx = p0.x, maxx = p0.x, miny = p0.y, maxy = p0.y;
    if (p1.x < minx) minx = p1.x; if (p1.x > maxx) maxx = p1.x;
    if (p2.x < minx) minx = p2.x; if (p2.x > maxx) maxx = p2.x;
    if (p3.x < minx) minx = p3.x; if (p3.x > maxx) maxx = p3.x;
    if (p1.y < miny) miny = p1.y; if (p1.y > maxy) maxy = p1.y;
    if (p2.y < miny) miny = p2.y; if (p2.y > maxy) maxy = p2.y;
    if (p3.y < miny) miny = p3.y; if (p3.y > maxy) maxy = p3.y;
    int ix0 = (int)lm_floorf(minx) - 1;
    int iy0 = (int)lm_floorf(miny) - 1;
    int ix1 = (int)lm_ceilf(maxx) + 1;
    int iy1 = (int)lm_ceilf(maxy) + 1;
    if (ix0 < c->clip_x0) ix0 = c->clip_x0;
    if (iy0 < c->clip_y0) iy0 = c->clip_y0;
    if (ix1 > c->clip_x1) ix1 = c->clip_x1;
    if (iy1 > c->clip_y1) iy1 = c->clip_y1;
    if (ix0 < 0) ix0 = 0;
    if (iy0 < 0) iy0 = 0;
    if (ix1 > c->w) ix1 = c->w;
    if (iy1 > c->h) iy1 = c->h;
    *x0 = ix0; *y0 = iy0; *x1 = ix1; *y1 = iy1;
    return ix1 > ix0 && iy1 > iy0;
}

/* Rounded-rect signed distance field (negative inside) */
static float lm_rr_sdf(float cx, float cy, float hw, float hh,
                       const float radii[4], float px, float py) {
    float dx = px - cx;
    float dy = py - cy;
    int right = dx >= 0.0f;
    int bottom = dy >= 0.0f;
    float r;
    if (!right && !bottom) r = radii[0];
    else if (right && !bottom) r = radii[1];
    else if (right && bottom) r = radii[2];
    else r = radii[3];
    float maxr = LM_MIN(hw, hh);
    if (r < 0.0f) r = 0.0f;
    if (r > maxr) r = maxr;
    float ax = lm_absf(dx);
    float ay = lm_absf(dy);
    float qx = ax - (hw - r);
    float qy = ay - (hh - r);
    float mx = qx > 0.0f ? qx : 0.0f;
    float my = qy > 0.0f ? qy : 0.0f;
    float outer = lm_sqrtf_(mx * mx + my * my);
    float inner = LM_MAX(qx, qy);
    if (inner > 0.0f) return outer - r;
    return outer + inner - r;
}

static float lm_rr_coverage(float cx, float cy, float hw, float hh,
                            const float radii[4], float px, float py) {
    float d = lm_rr_sdf(cx, cy, hw, hh, radii, px, py);
    float cov = 0.5f - d;
    return lm_clampf(cov, 0.0f, 1.0f);
}

/* Degenerate-radius helper: all equal */
static void lm_uniform_radii(float r, float out[4]) {
    out[0] = out[1] = out[2] = out[3] = r;
}

static void lm_fill_round_rect(lm_canvas* c, lm_rect r, const float radii[4], lm_rgba col) {
    if (r.w <= 0.0f || r.h <= 0.0f || col.a == 0) return;
    int x0, y0, x1, y1;
    if (!lm_device_bbox(c, r, &x0, &y0, &x1, &y1)) return;
    float cx = r.x + r.w * 0.5f;
    float cy = r.y + r.h * 0.5f;
    float hw = r.w * 0.5f;
    float hh = r.h * 0.5f;
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float cov = lm_rr_coverage(cx, cy, hw, hh, radii, p.x, p.y);
            if (cov > 0.0f) lm_blend_px(c, x, y, col, cov);
        }
    }
}

static void lm_fill_rect(lm_canvas* c, lm_rect r, lm_rgba col) {
    float radii[4] = {0, 0, 0, 0};
    lm_fill_round_rect(c, r, radii, col);
}

/* Linear / radial gradient fill */
static void lm_fill_round_rect_gradient(lm_canvas* c, lm_rect r, const float radii[4],
                                        lm_rgba c0, lm_rgba c1, float angle_deg,
                                        int radial, float center_x, float center_y) {
    if (r.w <= 0.0f || r.h <= 0.0f) return;
    int x0, y0, x1, y1;
    if (!lm_device_bbox(c, r, &x0, &y0, &x1, &y1)) return;
    float cx = r.x + r.w * 0.5f;
    float cy = r.y + r.h * 0.5f;
    float hw = r.w * 0.5f;
    float hh = r.h * 0.5f;
    float rad = angle_deg * BG_PI / 180.0f;
    float dx = lm_sinf(rad);
    float dy = -lm_cosf(rad);
    float proj = lm_absf(dx) * r.w + lm_absf(dy) * r.h;
    if (proj < 0.0001f) proj = 1.0f;
    float gx = r.x + r.w * center_x;
    float gy = r.y + r.h * center_y;
    float maxr = 0.5f * lm_sqrtf_(r.w * r.w + r.h * r.h);
    if (maxr < 0.0001f) maxr = 1.0f;
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float cov = lm_rr_coverage(cx, cy, hw, hh, radii, p.x, p.y);
            if (cov <= 0.0f) continue;
            float t;
            if (radial) {
                float ddx = p.x - gx, ddy = p.y - gy;
                t = lm_sqrtf_(ddx * ddx + ddy * ddy) / maxr;
            } else {
                t = ((p.x - cx) * dx + (p.y - cy) * dy) / proj + 0.5f;
            }
            t = lm_clampf(t, 0.0f, 1.0f);
            lm_rgba col = lm_rgba_lerp(c0, c1, t);
            lm_blend_px(c, x, y, col, cov);
        }
    }
}

/* Shadow: SDF + linear blur, cheap soft shadow */
static void lm_draw_shadow(lm_canvas* c, lm_rect r, const float radii[4],
                           float spread, float blur, float ox, float oy, lm_rgba col) {
    if (col.a == 0) return;
    lm_rect sr;
    sr.x = r.x - spread + ox;
    sr.y = r.y - spread + oy;
    sr.w = r.w + spread * 2.0f;
    sr.h = r.h + spread * 2.0f;
    if (sr.w <= 0.0f || sr.h <= 0.0f) return;
    int x0, y0, x1, y1;
    lm_rect bb = sr;
    bb.x -= blur;
    bb.y -= blur;
    bb.w += blur * 2.0f;
    bb.h += blur * 2.0f;
    if (!lm_device_bbox(c, bb, &x0, &y0, &x1, &y1)) return;
    float cx = sr.x + sr.w * 0.5f;
    float cy = sr.y + sr.h * 0.5f;
    float hw = sr.w * 0.5f;
    float hh = sr.h * 0.5f;
    float rad[4];
    for (int i = 0; i < 4; i++) rad[i] = radii[i] + spread;
    if (blur < 0.5f) blur = 0.5f;
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float d = lm_rr_sdf(cx, cy, hw, hh, rad, p.x, p.y);
            float t = (d + blur) / (2.0f * blur);
            t = lm_clampf(t, 0.0f, 1.0f);
            float a = 1.0f - t;
            a = a * a * (3.0f - 2.0f * a);
            if (a > 0.0f) lm_blend_px(c, x, y, col, a);
        }
    }
}

/* Border ring: outer coverage minus inner coverage */
static void lm_draw_border(lm_canvas* c, lm_rect r, const float radii[4],
                           const float widths[4], lm_rgba col) {
    if (col.a == 0) return;
    if (widths[0] <= 0 && widths[1] <= 0 && widths[2] <= 0 && widths[3] <= 0) return;
    if (r.w <= 0.0f || r.h <= 0.0f) return;
    int x0, y0, x1, y1;
    if (!lm_device_bbox(c, r, &x0, &y0, &x1, &y1)) return;
    float cx = r.x + r.w * 0.5f;
    float cy = r.y + r.h * 0.5f;
    float hw = r.w * 0.5f;
    float hh = r.h * 0.5f;
    float inx = r.x + widths[3];
    float iny = r.y + widths[0];
    float inw = r.w - widths[1] - widths[3];
    float inh = r.h - widths[0] - widths[2];
    if (inw < 0) { inw = 0; }
    if (inh < 0) { inh = 0; }
    float icx = inx + inw * 0.5f;
    float icy = iny + inh * 0.5f;
    float ihw = inw * 0.5f;
    float ihh = inh * 0.5f;
    float irad[4];
    float mw = LM_MAX(LM_MAX(widths[0], widths[1]),
                         LM_MAX(widths[2], widths[3]));
    for (int i = 0; i < 4; i++) {
        irad[i] = radii[i] - mw;
        if (irad[i] < 0.0f) irad[i] = 0.0f;
    }
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float outer = lm_rr_coverage(cx, cy, hw, hh, radii, p.x, p.y);
            if (outer <= 0.0f) continue;
            float inner = 0.0f;
            if (inw > 0.0f && inh > 0.0f) {
                inner = lm_rr_coverage(icx, icy, ihw, ihh, irad, p.x, p.y);
            }
            float cov = outer - inner;
            if (cov > 0.0f) lm_blend_px(c, x, y, col, cov);
        }
    }
}

static void lm_fill_circle(lm_canvas* c, float cx, float cy, float radius, lm_rgba col) {
    lm_rect r;
    r.x = cx - radius;
    r.y = cy - radius;
    r.w = radius * 2.0f;
    r.h = radius * 2.0f;
    float rad[4];
    lm_uniform_radii(radius, rad);
    lm_fill_round_rect(c, r, rad, col);
}

/* Line segment (round caps, SDF distance) */
static void lm_draw_line(lm_canvas* c, float x0, float y0, float x1, float y1,
                         float width, lm_rgba col) {
    if (col.a == 0 || width <= 0.0f) return;
    float hw = width * 0.5f;
    lm_rect r;
    r.x = LM_MIN(x0, x1) - hw - 1.0f;
    r.y = LM_MIN(y0, y1) - hw - 1.0f;
    r.w = lm_absf(x1 - x0) + width + 2.0f;
    r.h = lm_absf(y1 - y0) + width + 2.0f;
    int bx0, by0, bx1, by1;
    if (!lm_device_bbox(c, r, &bx0, &by0, &bx1, &by1)) return;
    float vx = x1 - x0, vy = y1 - y0;
    float vlen2 = vx * vx + vy * vy;
    if (vlen2 < 1e-8f) vlen2 = 1e-8f;
    for (int y = by0; y < by1; y++) {
        for (int x = bx0; x < bx1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float wx = p.x - x0, wy = p.y - y0;
            float t = (wx * vx + wy * vy) / vlen2;
            t = lm_clampf(t, 0.0f, 1.0f);
            float qx = wx - vx * t;
            float qy = wy - vy * t;
            float d = lm_sqrtf_(qx * qx + qy * qy);
            float cov = lm_clampf(hw - d + 0.5f, 0.0f, 1.0f);
            if (cov > 0.0f) lm_blend_px(c, x, y, col, cov);
        }
    }
}

/* Ring stroke */
static void lm_draw_ring(lm_canvas* c, float cx, float cy, float radius, float width,
                         lm_rgba col) {
    if (col.a == 0 || width <= 0.0f) return;
    float hw = width * 0.5f;
    lm_rect r;
    r.x = cx - radius - hw - 1.0f;
    r.y = cy - radius - hw - 1.0f;
    r.w = (radius + hw + 1.0f) * 2.0f;
    r.h = r.w;
    int bx0, by0, bx1, by1;
    if (!lm_device_bbox(c, r, &bx0, &by0, &bx1, &by1)) return;
    for (int y = by0; y < by1; y++) {
        for (int x = bx0; x < bx1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float dx = p.x - cx, dy = p.y - cy;
            float d = lm_sqrtf_(dx * dx + dy * dy) - radius;
            float aa = lm_absf(d) - hw;
            float cov = lm_clampf(0.5f - aa, 0.0f, 1.0f);
            if (cov > 0.0f) lm_blend_px(c, x, y, col, cov);
        }
    }
}

static float lm_atan2_approx(float y, float x);

/* Arc stroke, angles in radians, 0 points to +x, clockwise (screen coords y points down) */
static void lm_draw_arc(lm_canvas* c, float cx, float cy, float radius,
                        float a0, float a1, float width, lm_rgba col) {
    if (col.a == 0 || width <= 0.0f) return;
    float hw = width * 0.5f;
    lm_rect r;
    r.x = cx - radius - hw - 1.0f;
    r.y = cy - radius - hw - 1.0f;
    r.w = (radius + hw + 1.0f) * 2.0f;
    r.h = r.w;
    int bx0, by0, bx1, by1;
    if (!lm_device_bbox(c, r, &bx0, &by0, &bx1, &by1)) return;
    while (a1 < a0) a1 += BG_TAU;
    float span = a1 - a0;
    if (span > BG_TAU) span = BG_TAU;
    for (int y = by0; y < by1; y++) {
        for (int x = bx0; x < bx1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float dx = p.x - cx, dy = p.y - cy;
            float dist = lm_sqrtf_(dx * dx + dy * dy);
            float ang = lm_atan2_approx(dy, dx);
            float rel = lm_fmodf(ang - a0, BG_TAU);
            if (rel < 0.0f) rel += BG_TAU;
            float d;
            if (rel <= span) {
                d = lm_absf(dist - radius);
            } else {
                float e0x = cx + lm_cosf(a0) * radius;
                float e0y = cy + lm_sinf(a0) * radius;
                float e1x = cx + lm_cosf(a0 + span) * radius;
                float e1y = cy + lm_sinf(a0 + span) * radius;
                float d0 = lm_sqrtf_((p.x - e0x) * (p.x - e0x) + (p.y - e0y) * (p.y - e0y));
                float d1 = lm_sqrtf_((p.x - e1x) * (p.x - e1x) + (p.y - e1y) * (p.y - e1y));
                d = LM_MIN(d0, d1);
            }
            float cov = lm_clampf(hw - d + 0.5f, 0.0f, 1.0f);
            if (cov > 0.0f) lm_blend_px(c, x, y, col, cov);
        }
    }
}

/* Triangle fill (SDF) */
static void lm_fill_triangle(lm_canvas* c, float ax, float ay, float bx, float by,
                             float cx_, float cy_, lm_rgba col) {
    if (col.a == 0) return;
    lm_rect r;
    r.x = LM_MIN(ax, LM_MIN(bx, cx_)) - 1.0f;
    r.y = LM_MIN(ay, LM_MIN(by, cy_)) - 1.0f;
    r.w = LM_MAX(ax, LM_MAX(bx, cx_)) - r.x + 1.0f;
    r.h = LM_MAX(ay, LM_MAX(by, cy_)) - r.y + 1.0f;
    int bx0, by0, bx1, by1;
    if (!lm_device_bbox(c, r, &bx0, &by0, &bx1, &by1)) return;
    for (int y = by0; y < by1; y++) {
        for (int x = bx0; x < bx1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float e0 = (bx - ax) * (p.y - ay) - (by - ay) * (p.x - ax);
            float e1 = (cx_ - bx) * (p.y - by) - (cy_ - by) * (p.x - bx);
            float e2 = (ax - cx_) * (p.y - cy_) - (ay - cy_) * (p.x - cx_);
            int inside = (e0 >= 0 && e1 >= 0 && e2 >= 0) ||
                         (e0 <= 0 && e1 <= 0 && e2 <= 0);
            if (inside) lm_blend_px(c, x, y, col, 1.0f);
        }
    }
}

/* Filled sector / annulus sector (pie & donut charts).
 * Angles in radians, 0 points to +x, clockwise (screen coords y down).
 * r_inner == 0 draws a solid pie slice; r_inner > 0 draws a donut segment.
 * Coverage is anti-aliased on both the radial and angular edges. */
static void lm_fill_sector_ring(lm_canvas* c, float cx, float cy,
                                float r_inner, float r_outer,
                                float a0, float a1, lm_rgba col) {
    if (col.a == 0 || r_outer <= 0.0f) return;
    if (r_inner < 0.0f) r_inner = 0.0f;
    if (r_inner >= r_outer) return;
    while (a1 < a0) a1 += BG_TAU;
    float span = a1 - a0;
    if (span > BG_TAU) span = BG_TAU;
    lm_rect r;
    r.x = cx - r_outer - 1.0f;
    r.y = cy - r_outer - 1.0f;
    r.w = (r_outer + 1.0f) * 2.0f;
    r.h = r.w;
    int bx0, by0, bx1, by1;
    if (!lm_device_bbox(c, r, &bx0, &by0, &bx1, &by1)) return;
    float rref = r_outer > 8.0f ? r_outer : 8.0f;
    float da = 0.5f / rref; /* ~0.5 px angular AA at the outer radius */
    for (int y = by0; y < by1; y++) {
        for (int x = bx0; x < bx1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float dx = p.x - cx, dy = p.y - cy;
            float dist = lm_sqrtf_(dx * dx + dy * dy);
            /* radial coverage: inside [r_inner, r_outer] with 0.5px AA */
            float cov_r = lm_clampf(r_outer - dist + 0.5f, 0.0f, 1.0f);
            if (r_inner > 0.0f) {
                float cov_ri = lm_clampf(dist - r_inner + 0.5f, 0.0f, 1.0f);
                cov_r = LM_MIN(cov_r, cov_ri);
            }
            if (cov_r <= 0.0f) continue;
            /* angular coverage: inside [a0, a0+span] with da AA */
            float cov_a;
            if (span >= BG_TAU - 1e-4f) {
                cov_a = 1.0f;
            } else {
                float ang = lm_atan2_approx(dy, dx);
                float rel = lm_fmodf(ang - a0, BG_TAU);
                if (rel < 0.0f) rel += BG_TAU;
                float left = lm_clampf((rel + da) / (2.0f * da), 0.0f, 1.0f);
                float right = lm_clampf((span - rel + da) / (2.0f * da), 0.0f, 1.0f);
                cov_a = left * right;
            }
            float cov = cov_r * cov_a;
            if (cov > 0.0f) lm_blend_px(c, x, y, col, cov);
        }
    }
}

/* ---- Text drawing ----------------------------------------------------- */

/* Compute coverage (0/1) of a single glyph at (pen_x, top) for a doc-space point */
static float lm_glyph_sample(const uint8_t* bits, float top, float left,
                             float size, int bold, int italic, float lx, float ly) {
    float scale = size / 8.0f;
    if (scale <= 0.0f) return 0.0f;
    float sy = (ly - top) / scale;
    if (sy < 0.0f || sy >= 8.0f) return 0.0f;
    int row = (int)sy;
    float sx = (lx - left) / scale;
    if (italic) {
        sx -= (7.0f - sy) * 0.22f;
    }
    if (sx < 0.0f || sx >= 8.0f) return 0.0f;
    int col = (int)sx;
    uint8_t mask = (uint8_t)(0x80u >> col);
    if (bits[row] & mask) return 1.0f;
    if (bold) {
        int c2 = col - 1;
        if (c2 >= 0 && (bits[row] & (uint8_t)(0x80u >> c2))) return 1.0f;
    }
    return 0.0f;
}

static void lm_draw_glyph(lm_canvas* c, float pen_x, float top, float size,
                          uint32_t cp, lm_rgba col, int bold, int italic) {
    const uint8_t* bits = lm_glyph_bits(cp);
    lm_rect r;
    r.x = pen_x - 1.0f;
    r.y = top - 1.0f;
    r.w = size + 2.0f;
    r.h = size + 2.0f;
    int x0, y0, x1, y1;
    if (!lm_device_bbox(c, r, &x0, &y0, &x1, &y1)) return;
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            lm_vec2 p = lm_affine_inverse_apply(c->xf, (float)x + 0.5f, (float)y + 0.5f);
            float cov = lm_glyph_sample(bits, top, pen_x, size, bold, italic, p.x, p.y);
            if (cov > 0.0f) lm_blend_px(c, x, y, col, cov);
        }
    }
}

/* Draw UTF-8/Latin1 text baseline-aligned; returns ending x */
static float lm_draw_text(lm_canvas* c, float x, float baseline, const char* s, int len,
                          float font_size, lm_rgba col, int bold, int italic,
                          float letter_spacing) {
    if (!s || len <= 0 || col.a == 0) return x;
    float top = baseline - lm_text_ascent(font_size);
    float em = font_size / 8.0f;
    float pen = x;
    int i = 0;
    while (i < len) {
        uint32_t cp;
        int adv = lm_utf8_decode(s + i, len - i, &cp);
        i += adv;
        lm_draw_glyph(c, pen, top, font_size, cp, col, bold, italic);
        pen += (float)lm_glyph_advance_units(cp) * em;
        if (i < len) pen += letter_spacing;
    }
    return pen;
}

/* Underline / strikethrough (doc-space rects, follow transforms) */
static void lm_draw_text_deco(lm_canvas* c, float x, float baseline, float width,
                              float font_size, int underline, int strike,
                              lm_rgba col) {
    float th = font_size / 14.0f;
    if (th < 1.0f) th = 1.0f;
    if (underline) {
        lm_rect r;
        r.x = x;
        r.y = baseline + font_size * 0.10f;
        r.w = width;
        r.h = th;
        lm_fill_rect(c, r, col);
    }
    if (strike) {
        lm_rect r;
        r.x = x;
        r.y = baseline - font_size * 0.25f;
        r.w = width;
        r.h = th;
        lm_fill_rect(c, r, col);
    }
}

/* ============================================================================
 * Section 6 : Vector icons (24x24 local coords, SDF drawn)
 * ==========================================================================*/

enum {
    BG_ICON_NONE = 0,
    BG_ICON_PLUS, BG_ICON_MINUS, BG_ICON_CHECK, BG_ICON_CLOSE,
    BG_ICON_CHEVRON_DOWN, BG_ICON_CHEVRON_UP, BG_ICON_CHEVRON_LEFT, BG_ICON_CHEVRON_RIGHT,
    BG_ICON_SEARCH, BG_ICON_MENU, BG_ICON_SETTINGS, BG_ICON_USER,
    BG_ICON_HOME, BG_ICON_STAR, BG_ICON_HEART, BG_ICON_INFO,
    BG_ICON_WARNING, BG_ICON_ERROR, BG_ICON_SUCCESS, BG_ICON_PLAY,
    BG_ICON_PAUSE, BG_ICON_STOP, BG_ICON_REFRESH, BG_ICON_TRASH,
    BG_ICON_EDIT, BG_ICON_DOWNLOAD, BG_ICON_UPLOAD, BG_ICON_CALENDAR,
    BG_ICON_CLOCK, BG_ICON_BELL, BG_ICON_MAIL, BG_ICON_LOCK,
    BG_ICON_EYE, BG_ICON_FILTER, BG_ICON_GRID, BG_ICON_LIST,
    BG_ICON_EXTERNAL, BG_ICON_MORE_H, BG_ICON_MORE_V, BG_ICON_ARROW_RIGHT,
    BG_ICON_ARROW_LEFT, BG_ICON_TRENDING_UP, BG_ICON_CART, BG_ICON_TAG,
    BG_ICON_FOLDER, BG_ICON_FILE, BG_ICON_IMAGE, BG_ICON_CAMERA,
    BG_ICON_SUN, BG_ICON_MOON, BG_ICON_WIFI, BG_ICON_BATTERY,
    BG_ICON_SHIELD, BG_ICON_ZAP, BG_ICON_ACTIVITY, BG_ICON_PIE,
    BG_ICON_BAR_CHART, BG_ICON_LINE_CHART, BG_ICON_GLOBE, BG_ICON_CODE,
    BG_ICON_TERMINAL, BG_ICON_DATABASE, BG_ICON_SERVER, BG_ICON_CPU,
    BG_ICON_GIT_BRANCH, BG_ICON_PALETTE, BG_ICON_BOOKMARK, BG_ICON_MAP_PIN,
    BG_ICON_SEND, BG_ICON_LINK, BG_ICON_CLOUD, BG_ICON_LAYERS,
    BG_ICON_SLIDERS, BG_ICON_TOGGLE, BG_ICON_ZOOM_IN, BG_ICON_ZOOM_OUT,
    BG_ICON_SATELLITE, BG_ICON_ORBIT, BG_ICON_TRENDING_DOWN, BG_ICON_THERMOMETER,
    BG_ICON_USERS, BG_ICON_MESSAGE, BG_ICON_FLAME, BG_ICON_DROPLET,
    BG_ICON_COMPASS, BG_ICON_ROCKET,
    BG_ICON_COUNT
};

typedef struct lm_icon_name { const char* name; int id; } lm_icon_name;

static const lm_icon_name lm_icon_names[] = {
    {"none", BG_ICON_NONE}, {"plus", BG_ICON_PLUS}, {"minus", BG_ICON_MINUS},
    {"check", BG_ICON_CHECK}, {"close", BG_ICON_CLOSE}, {"x", BG_ICON_CLOSE},
    {"chevron-down", BG_ICON_CHEVRON_DOWN}, {"chevron-up", BG_ICON_CHEVRON_UP},
    {"chevron-left", BG_ICON_CHEVRON_LEFT}, {"chevron-right", BG_ICON_CHEVRON_RIGHT},
    {"search", BG_ICON_SEARCH}, {"menu", BG_ICON_MENU}, {"settings", BG_ICON_SETTINGS},
    {"user", BG_ICON_USER}, {"home", BG_ICON_HOME}, {"star", BG_ICON_STAR},
    {"heart", BG_ICON_HEART}, {"info", BG_ICON_INFO}, {"warning", BG_ICON_WARNING},
    {"error", BG_ICON_ERROR}, {"success", BG_ICON_SUCCESS}, {"play", BG_ICON_PLAY},
    {"pause", BG_ICON_PAUSE}, {"stop", BG_ICON_STOP}, {"refresh", BG_ICON_REFRESH},
    {"trash", BG_ICON_TRASH}, {"edit", BG_ICON_EDIT}, {"download", BG_ICON_DOWNLOAD},
    {"upload", BG_ICON_UPLOAD}, {"calendar", BG_ICON_CALENDAR}, {"clock", BG_ICON_CLOCK},
    {"bell", BG_ICON_BELL}, {"mail", BG_ICON_MAIL}, {"lock", BG_ICON_LOCK},
    {"eye", BG_ICON_EYE}, {"filter", BG_ICON_FILTER}, {"grid", BG_ICON_GRID},
    {"list", BG_ICON_LIST}, {"external", BG_ICON_EXTERNAL}, {"more-h", BG_ICON_MORE_H},
    {"more-v", BG_ICON_MORE_V}, {"arrow-right", BG_ICON_ARROW_RIGHT},
    {"arrow-left", BG_ICON_ARROW_LEFT}, {"trending-up", BG_ICON_TRENDING_UP},
    {"cart", BG_ICON_CART}, {"tag", BG_ICON_TAG}, {"folder", BG_ICON_FOLDER},
    {"file", BG_ICON_FILE}, {"image", BG_ICON_IMAGE}, {"camera", BG_ICON_CAMERA},
    {"sun", BG_ICON_SUN}, {"moon", BG_ICON_MOON}, {"wifi", BG_ICON_WIFI},
    {"battery", BG_ICON_BATTERY}, {"shield", BG_ICON_SHIELD}, {"zap", BG_ICON_ZAP},
    {"activity", BG_ICON_ACTIVITY}, {"pie", BG_ICON_PIE}, {"bar-chart", BG_ICON_BAR_CHART},
    {"line-chart", BG_ICON_LINE_CHART}, {"globe", BG_ICON_GLOBE}, {"code", BG_ICON_CODE},
    {"terminal", BG_ICON_TERMINAL}, {"database", BG_ICON_DATABASE},
    {"server", BG_ICON_SERVER}, {"cpu", BG_ICON_CPU}, {"git-branch", BG_ICON_GIT_BRANCH},
    {"palette", BG_ICON_PALETTE}, {"bookmark", BG_ICON_BOOKMARK},
    {"map-pin", BG_ICON_MAP_PIN}, {"send", BG_ICON_SEND}, {"link", BG_ICON_LINK},
    {"cloud", BG_ICON_CLOUD}, {"layers", BG_ICON_LAYERS}, {"sliders", BG_ICON_SLIDERS},
    {"toggle", BG_ICON_TOGGLE}, {"zoom-in", BG_ICON_ZOOM_IN}, {"zoom-out", BG_ICON_ZOOM_OUT},
    {"satellite", BG_ICON_SATELLITE}, {"orbit", BG_ICON_ORBIT},
    {"trending-down", BG_ICON_TRENDING_DOWN}, {"thermometer", BG_ICON_THERMOMETER},
    {"users", BG_ICON_USERS}, {"message", BG_ICON_MESSAGE},
    {"flame", BG_ICON_FLAME}, {"droplet", BG_ICON_DROPLET},
    {"compass", BG_ICON_COMPASS}, {"rocket", BG_ICON_ROCKET}
};

static int lm_icon_by_name(const char* name) {
    if (!name) return BG_ICON_NONE;
    for (int i = 0; i < BG_ARRAY_COUNT(lm_icon_names); i++) {
        if (lm_streq_(lm_icon_names[i].name, name)) return lm_icon_names[i].id;
    }
    return BG_ICON_NONE;
}

/* Icon drawing helpers: all in 24x24 unit space */
static void lm_ic_line(lm_canvas* c, float x0, float y0, float x1, float y1, float w,
                       lm_rgba col) {
    lm_draw_line(c, x0, y0, x1, y1, w, col);
}
static void lm_ic_circle(lm_canvas* c, float cx, float cy, float r, float w, lm_rgba col) {
    lm_draw_ring(c, cx, cy, r, w, col);
}
static void lm_ic_arc(lm_canvas* c, float cx, float cy, float r, float a0, float a1,
                      float w, lm_rgba col) {
    lm_draw_arc(c, cx, cy, r, a0, a1, w, col);
}

/* Draw an icon inside box; stroke is line width in 24-unit space */
static void lm_draw_icon(lm_canvas* c, lm_rect box, int icon, lm_rgba col, float stroke) {
    if (icon <= BG_ICON_NONE || col.a == 0 || box.w <= 0.0f || box.h <= 0.0f) return;
    lm_canvas save;
    lm_canvas_save(c, &save);
    float sx = box.w / 24.0f;
    float sy = box.h / 24.0f;
    lm_canvas_set_clip_rect(c, box);
    lm_affine local = lm_affine_translate(box.x, box.y);
    local = lm_affine_mul(local, lm_affine_scale(sx, sy));
    c->xf = lm_affine_mul(c->xf, local);
    float w = stroke;
    float hw = w * 0.5f;
    lm_rgba t = col;
    switch (icon) {
    case BG_ICON_PLUS:
        lm_ic_line(c, 12, 5, 12, 19, w, t);
        lm_ic_line(c, 5, 12, 19, 12, w, t);
        break;
    case BG_ICON_MINUS:
        lm_ic_line(c, 5, 12, 19, 12, w, t);
        break;
    case BG_ICON_CHECK:
        lm_ic_line(c, 4, 12.5f, 9.5f, 18, w, t);
        lm_ic_line(c, 9.5f, 18, 20, 6.5f, w, t);
        break;
    case BG_ICON_CLOSE:
        lm_ic_line(c, 6, 6, 18, 18, w, t);
        lm_ic_line(c, 18, 6, 6, 18, w, t);
        break;
    case BG_ICON_CHEVRON_DOWN:
        lm_ic_line(c, 6, 9, 12, 15, w, t);
        lm_ic_line(c, 12, 15, 18, 9, w, t);
        break;
    case BG_ICON_CHEVRON_UP:
        lm_ic_line(c, 6, 15, 12, 9, w, t);
        lm_ic_line(c, 12, 9, 18, 15, w, t);
        break;
    case BG_ICON_CHEVRON_LEFT:
        lm_ic_line(c, 15, 6, 9, 12, w, t);
        lm_ic_line(c, 9, 12, 15, 18, w, t);
        break;
    case BG_ICON_CHEVRON_RIGHT:
        lm_ic_line(c, 9, 6, 15, 12, w, t);
        lm_ic_line(c, 15, 12, 9, 18, w, t);
        break;
    case BG_ICON_SEARCH:
        lm_ic_circle(c, 10.5f, 10.5f, 6.0f, w, t);
        lm_ic_line(c, 15, 15, 20, 20, w, t);
        break;
    case BG_ICON_MENU:
        lm_ic_line(c, 4, 7, 20, 7, w, t);
        lm_ic_line(c, 4, 12, 20, 12, w, t);
        lm_ic_line(c, 4, 17, 20, 17, w, t);
        break;
    case BG_ICON_SETTINGS:
        lm_ic_circle(c, 12, 12, 3.2f, w, t);
        for (int i = 0; i < 8; i++) {
            float a = (float)i * BG_PI * 0.25f;
            float x0 = 12 + lm_cosf(a) * 6.5f;
            float y0 = 12 + lm_sinf(a) * 6.5f;
            float x1 = 12 + lm_cosf(a) * 9.0f;
            float y1 = 12 + lm_sinf(a) * 9.0f;
            lm_ic_line(c, x0, y0, x1, y1, w, t);
        }
        break;
    case BG_ICON_USER:
        lm_ic_circle(c, 12, 8, 3.6f, w, t);
        lm_ic_arc(c, 12, 20.5f, 7.0f, BG_PI * 1.15f, BG_PI * 1.85f, w, t);
        break;
    case BG_ICON_HOME:
        lm_ic_line(c, 4, 11, 12, 4, w, t);
        lm_ic_line(c, 12, 4, 20, 11, w, t);
        lm_ic_line(c, 6.5f, 10, 6.5f, 20, w, t);
        lm_ic_line(c, 17.5f, 10, 17.5f, 20, w, t);
        lm_ic_line(c, 6.5f, 20, 17.5f, 20, w, t);
        lm_ic_line(c, 10.5f, 20, 10.5f, 14.5f, w, t);
        lm_ic_line(c, 10.5f, 14.5f, 13.5f, 14.5f, w, t);
        lm_ic_line(c, 13.5f, 14.5f, 13.5f, 20, w, t);
        break;
    case BG_ICON_STAR: {
        float pts[10][2];
        for (int i = 0; i < 10; i++) {
            float a = -BG_PI * 0.5f + (float)i * BG_PI / 5.0f;
            float rr = (i & 1) ? 4.6f : 9.4f;
            pts[i][0] = 12 + lm_cosf(a) * rr;
            pts[i][1] = 12 + lm_sinf(a) * rr;
        }
        for (int i = 0; i < 10; i++) {
            int j = (i + 1) % 10;
            lm_ic_line(c, pts[i][0], pts[i][1], pts[j][0], pts[j][1], w, t);
        }
        break;
    }
    case BG_ICON_HEART:
        lm_ic_arc(c, 8.2f, 8.5f, 3.6f, BG_PI, BG_PI * 2.0f, w, t);
        lm_ic_arc(c, 15.8f, 8.5f, 3.6f, BG_PI, BG_PI * 2.0f, w, t);
        lm_ic_line(c, 4.6f, 9.2f, 12, 20, w, t);
        lm_ic_line(c, 19.4f, 9.2f, 12, 20, w, t);
        break;
    case BG_ICON_INFO:
        lm_ic_circle(c, 12, 12, 8.5f, w, t);
        lm_ic_line(c, 12, 10.5f, 12, 17, w, t);
        lm_ic_line(c, 12, 7, 12, 7.2f, w * 1.2f, t);
        break;
    case BG_ICON_WARNING:
        lm_ic_line(c, 12, 3.5f, 21, 20, w, t);
        lm_ic_line(c, 21, 20, 3, 20, w, t);
        lm_ic_line(c, 3, 20, 12, 3.5f, w, t);
        lm_ic_line(c, 12, 9, 12, 14, w, t);
        lm_ic_line(c, 12, 16.6f, 12, 17, w * 1.2f, t);
        break;
    case BG_ICON_ERROR:
        lm_ic_circle(c, 12, 12, 8.5f, w, t);
        lm_ic_line(c, 8.5f, 8.5f, 15.5f, 15.5f, w, t);
        lm_ic_line(c, 15.5f, 8.5f, 8.5f, 15.5f, w, t);
        break;
    case BG_ICON_SUCCESS:
        lm_ic_circle(c, 12, 12, 8.5f, w, t);
        lm_ic_line(c, 7.5f, 12, 10.8f, 15.5f, w, t);
        lm_ic_line(c, 10.8f, 15.5f, 16.5f, 8.5f, w, t);
        break;
    case BG_ICON_PLAY:
        lm_fill_triangle(c, 8, 5, 8, 19, 19, 12, t);
        break;
    case BG_ICON_PAUSE:
        lm_fill_rect(c, (lm_rect){7, 5, 3.6f, 14}, t);
        lm_fill_rect(c, (lm_rect){13.4f, 5, 3.6f, 14}, t);
        break;
    case BG_ICON_STOP:
        lm_fill_rect(c, (lm_rect){6, 6, 12, 12}, t);
        break;
    case BG_ICON_REFRESH:
        lm_ic_arc(c, 12, 12, 7.5f, -BG_PI * 0.35f, BG_PI * 1.35f, w, t);
        lm_ic_line(c, 16.5f, 3.5f, 19.5f, 6.5f, w, t);
        lm_ic_line(c, 19.5f, 6.5f, 16.0f, 7.2f, w, t);
        break;
    case BG_ICON_TRASH:
        lm_ic_line(c, 4, 7, 20, 7, w, t);
        lm_ic_line(c, 9, 7, 9, 4, w, t);
        lm_ic_line(c, 9, 4, 15, 4, w, t);
        lm_ic_line(c, 15, 4, 15, 7, w, t);
        lm_ic_line(c, 6, 7, 7.2f, 20, w, t);
        lm_ic_line(c, 18, 7, 16.8f, 20, w, t);
        lm_ic_line(c, 7.2f, 20, 16.8f, 20, w, t);
        lm_ic_line(c, 10.5f, 10, 10.8f, 17, w, t);
        lm_ic_line(c, 13.5f, 10, 13.2f, 17, w, t);
        break;
    case BG_ICON_EDIT:
        lm_ic_line(c, 4, 20, 5, 15.5f, w, t);
        lm_ic_line(c, 5, 15.5f, 15.5f, 5, w, t);
        lm_ic_line(c, 15.5f, 5, 19, 8.5f, w, t);
        lm_ic_line(c, 19, 8.5f, 8.5f, 19, w, t);
        lm_ic_line(c, 8.5f, 19, 4, 20, w, t);
        break;
    case BG_ICON_DOWNLOAD:
        lm_ic_line(c, 12, 3, 12, 15, w, t);
        lm_ic_line(c, 6, 10, 12, 16, w, t);
        lm_ic_line(c, 18, 10, 12, 16, w, t);
        lm_ic_line(c, 4, 19, 20, 19, w, t);
        break;
    case BG_ICON_UPLOAD:
        lm_ic_line(c, 12, 16, 12, 4, w, t);
        lm_ic_line(c, 6, 10, 12, 4, w, t);
        lm_ic_line(c, 18, 10, 12, 4, w, t);
        lm_ic_line(c, 4, 20, 20, 20, w, t);
        break;
    case BG_ICON_CALENDAR:
        lm_ic_line(c, 4, 6, 20, 6, w, t);
        lm_ic_line(c, 6, 3.5f, 6, 8, w, t);
        lm_ic_line(c, 18, 3.5f, 18, 8, w, t);
        lm_ic_line(c, 4, 6, 4, 20.5f, w, t);
        lm_ic_line(c, 20, 6, 20, 20.5f, w, t);
        lm_ic_line(c, 4, 20.5f, 20, 20.5f, w, t);
        lm_ic_line(c, 4, 11, 20, 11, w, t);
        break;
    case BG_ICON_CLOCK:
        lm_ic_circle(c, 12, 12, 8.5f, w, t);
        lm_ic_line(c, 12, 7, 12, 12.5f, w, t);
        lm_ic_line(c, 12, 12.5f, 16, 14.5f, w, t);
        break;
    case BG_ICON_BELL:
        lm_ic_arc(c, 12, 11, 6, BG_PI, BG_PI * 2.0f, w, t);
        lm_ic_line(c, 6, 11, 6, 17, w, t);
        lm_ic_line(c, 18, 11, 18, 17, w, t);
        lm_ic_line(c, 4.5f, 17, 19.5f, 17, w, t);
        lm_ic_line(c, 10, 20, 14, 20, w, t);
        lm_ic_line(c, 12, 3.5f, 12, 5, w, t);
        break;
    case BG_ICON_MAIL:
        lm_ic_line(c, 3.5f, 5.5f, 20.5f, 5.5f, w, t);
        lm_ic_line(c, 3.5f, 5.5f, 3.5f, 18.5f, w, t);
        lm_ic_line(c, 20.5f, 5.5f, 20.5f, 18.5f, w, t);
        lm_ic_line(c, 3.5f, 18.5f, 20.5f, 18.5f, w, t);
        lm_ic_line(c, 3.5f, 6.5f, 12, 13.5f, w, t);
        lm_ic_line(c, 20.5f, 6.5f, 12, 13.5f, w, t);
        break;
    case BG_ICON_LOCK:
        lm_ic_line(c, 6, 10, 6, 20, w, t);
        lm_ic_line(c, 18, 10, 18, 20, w, t);
        lm_ic_line(c, 6, 20, 18, 20, w, t);
        lm_ic_line(c, 6, 10, 18, 10, w, t);
        lm_ic_arc(c, 12, 8, 4.2f, BG_PI, BG_PI * 2.0f, w, t);
        lm_ic_line(c, 7.8f, 8, 7.8f, 10, w, t);
        lm_ic_line(c, 16.2f, 8, 16.2f, 10, w, t);
        lm_fill_circle(c, 12, 14.5f, 1.1f, t);
        break;
    case BG_ICON_EYE:
        lm_ic_arc(c, 12, 17, 10, BG_PI * 1.15f, BG_PI * 1.85f, w, t);
        lm_ic_arc(c, 12, 7, 10, BG_PI * 0.15f, BG_PI * 0.85f, w, t);
        lm_ic_circle(c, 12, 12, 3, w, t);
        break;
    case BG_ICON_FILTER:
        lm_ic_line(c, 3.5f, 5.5f, 20.5f, 5.5f, w, t);
        lm_ic_line(c, 6.5f, 12, 17.5f, 12, w, t);
        lm_ic_line(c, 9.5f, 18.5f, 14.5f, 18.5f, w, t);
        break;
    case BG_ICON_GRID:
        for (int i = 0; i < 4; i++) {
            float x = (i & 1) ? 13.5f : 4.5f;
            float y = (i & 2) ? 13.5f : 4.5f;
            lm_draw_border(c, (lm_rect){x, y, 6, 6}, BG_F4(1.5f,1.5f,1.5f,1.5f),
                           BG_F4(w,w,w,w), t);
        }
        break;
    case BG_ICON_LIST:
        lm_ic_line(c, 4, 6.5f, 20, 6.5f, w, t);
        lm_ic_line(c, 4, 12, 20, 12, w, t);
        lm_ic_line(c, 4, 17.5f, 20, 17.5f, w, t);
        break;
    case BG_ICON_EXTERNAL:
        lm_ic_line(c, 13, 4, 20, 4, w, t);
        lm_ic_line(c, 20, 4, 20, 11, w, t);
        lm_ic_line(c, 20, 4, 11, 13, w, t);
        lm_ic_line(c, 17, 13.5f, 17, 20, w, t);
        lm_ic_line(c, 17, 20, 4, 20, w, t);
        lm_ic_line(c, 4, 20, 4, 7, w, t);
        lm_ic_line(c, 4, 7, 10.5f, 7, w, t);
        break;
    case BG_ICON_MORE_H:
        lm_fill_circle(c, 6, 12, 1.5f, t);
        lm_fill_circle(c, 12, 12, 1.5f, t);
        lm_fill_circle(c, 18, 12, 1.5f, t);
        break;
    case BG_ICON_MORE_V:
        lm_fill_circle(c, 12, 6, 1.5f, t);
        lm_fill_circle(c, 12, 12, 1.5f, t);
        lm_fill_circle(c, 12, 18, 1.5f, t);
        break;
    case BG_ICON_ARROW_RIGHT:
        lm_ic_line(c, 4, 12, 20, 12, w, t);
        lm_ic_line(c, 14, 6, 20, 12, w, t);
        lm_ic_line(c, 20, 12, 14, 18, w, t);
        break;
    case BG_ICON_ARROW_LEFT:
        lm_ic_line(c, 20, 12, 4, 12, w, t);
        lm_ic_line(c, 10, 6, 4, 12, w, t);
        lm_ic_line(c, 4, 12, 10, 18, w, t);
        break;
    case BG_ICON_TRENDING_UP:
        lm_ic_line(c, 3.5f, 17, 9, 11.5f, w, t);
        lm_ic_line(c, 9, 11.5f, 13.5f, 15, w, t);
        lm_ic_line(c, 13.5f, 15, 20.5f, 6.5f, w, t);
        lm_ic_line(c, 15.5f, 6.5f, 20.5f, 6.5f, w, t);
        lm_ic_line(c, 20.5f, 6.5f, 20.5f, 11.5f, w, t);
        break;
    case BG_ICON_CART:
        lm_ic_line(c, 2.5f, 4.5f, 5.5f, 4.5f, w, t);
        lm_ic_line(c, 5.5f, 4.5f, 8, 15, w, t);
        lm_ic_line(c, 8, 15, 18.5f, 15, w, t);
        lm_ic_line(c, 7, 7, 20, 7, w, t);
        lm_ic_line(c, 20, 7, 18.5f, 15, w, t);
        lm_fill_circle(c, 9.5f, 19.5f, 1.4f, t);
        lm_fill_circle(c, 17, 19.5f, 1.4f, t);
        break;
    case BG_ICON_TAG:
        lm_ic_line(c, 4, 12, 4, 4, w, t);
        lm_ic_line(c, 4, 4, 12, 4, w, t);
        lm_ic_line(c, 4, 4, 20, 20, w, t);
        lm_ic_line(c, 4, 12, 12.5f, 20.5f, w, t);
        lm_ic_line(c, 12.5f, 20.5f, 20, 13, w, t);
        lm_ic_line(c, 20, 13, 20, 20.5f, w, t);
        lm_ic_line(c, 20, 20.5f, 12.5f, 20.5f, w, t);
        lm_fill_circle(c, 8, 8, 1.2f, t);
        break;
    case BG_ICON_FOLDER:
        lm_ic_line(c, 3.5f, 6.5f, 10, 6.5f, w, t);
        lm_ic_line(c, 10, 6.5f, 11.5f, 9, w, t);
        lm_ic_line(c, 11.5f, 9, 20.5f, 9, w, t);
        lm_ic_line(c, 3.5f, 6.5f, 3.5f, 18.5f, w, t);
        lm_ic_line(c, 3.5f, 18.5f, 20.5f, 18.5f, w, t);
        lm_ic_line(c, 20.5f, 18.5f, 20.5f, 9, w, t);
        break;
    case BG_ICON_FILE:
        lm_ic_line(c, 5, 3.5f, 5, 20.5f, w, t);
        lm_ic_line(c, 5, 3.5f, 14.5f, 3.5f, w, t);
        lm_ic_line(c, 14.5f, 3.5f, 19, 8, w, t);
        lm_ic_line(c, 19, 8, 19, 20.5f, w, t);
        lm_ic_line(c, 5, 20.5f, 19, 20.5f, w, t);
        lm_ic_line(c, 14.5f, 3.5f, 14.5f, 8, w, t);
        lm_ic_line(c, 14.5f, 8, 19, 8, w, t);
        break;
    case BG_ICON_IMAGE:
        lm_ic_line(c, 3.5f, 4.5f, 20.5f, 4.5f, w, t);
        lm_ic_line(c, 3.5f, 4.5f, 3.5f, 19.5f, w, t);
        lm_ic_line(c, 20.5f, 4.5f, 20.5f, 19.5f, w, t);
        lm_ic_line(c, 3.5f, 19.5f, 20.5f, 19.5f, w, t);
        lm_ic_circle(c, 8.5f, 9, 1.6f, w, t);
        lm_ic_line(c, 4.5f, 18, 10.5f, 12, w, t);
        lm_ic_line(c, 10.5f, 12, 14.5f, 16, w, t);
        lm_ic_line(c, 14.5f, 16, 17.5f, 13.5f, w, t);
        lm_ic_line(c, 17.5f, 13.5f, 20, 16, w, t);
        break;
    case BG_ICON_CAMERA:
        lm_ic_line(c, 3, 7.5f, 21, 7.5f, w, t);
        lm_ic_line(c, 3, 7.5f, 3, 19.5f, w, t);
        lm_ic_line(c, 21, 7.5f, 21, 19.5f, w, t);
        lm_ic_line(c, 3, 19.5f, 21, 19.5f, w, t);
        lm_ic_line(c, 8.5f, 7.5f, 9.5f, 5, w, t);
        lm_ic_line(c, 9.5f, 5, 14.5f, 5, w, t);
        lm_ic_line(c, 14.5f, 5, 15.5f, 7.5f, w, t);
        lm_ic_circle(c, 12, 13.5f, 3.8f, w, t);
        break;
    case BG_ICON_SUN:
        lm_ic_circle(c, 12, 12, 4.2f, w, t);
        for (int i = 0; i < 8; i++) {
            float a = (float)i * BG_PI * 0.25f;
            lm_ic_line(c, 12 + lm_cosf(a) * 6.5f, 12 + lm_sinf(a) * 6.5f,
                       12 + lm_cosf(a) * 9.5f, 12 + lm_sinf(a) * 9.5f, w, t);
        }
        break;
    case BG_ICON_MOON:
        lm_ic_arc(c, 12, 12, 8.5f, BG_PI * 0.25f, BG_PI * 1.75f, w, t);
        lm_ic_arc(c, 16.5f, 9.5f, 8.0f, BG_PI * 0.55f, BG_PI * 1.35f, w, t);
        break;
    case BG_ICON_WIFI:
        lm_ic_arc(c, 12, 17, 9.5f, BG_PI * 1.25f, BG_PI * 1.75f, w, t);
        lm_ic_arc(c, 12, 17, 5.8f, BG_PI * 1.25f, BG_PI * 1.75f, w, t);
        lm_fill_circle(c, 12, 19, 1.3f, t);
        break;
    case BG_ICON_BATTERY:
        lm_ic_line(c, 3, 7, 18, 7, w, t);
        lm_ic_line(c, 3, 7, 3, 17, w, t);
        lm_ic_line(c, 18, 7, 18, 17, w, t);
        lm_ic_line(c, 3, 17, 18, 17, w, t);
        lm_fill_rect(c, (lm_rect){5, 9, 9, 6}, t);
        lm_ic_line(c, 20, 10, 20, 14, w * 1.6f, t);
        break;
    case BG_ICON_SHIELD:
        lm_ic_line(c, 12, 3, 20, 6, w, t);
        lm_ic_line(c, 12, 3, 4, 6, w, t);
        lm_ic_line(c, 4, 6, 4, 12, w, t);
        lm_ic_line(c, 20, 6, 20, 12, w, t);
        lm_ic_line(c, 4, 12, 12, 21, w, t);
        lm_ic_line(c, 20, 12, 12, 21, w, t);
        lm_ic_line(c, 8.5f, 11.5f, 11.5f, 14.5f, w, t);
        lm_ic_line(c, 11.5f, 14.5f, 16, 8.5f, w, t);
        break;
    case BG_ICON_ZAP:
        lm_ic_line(c, 13, 3, 6, 13.5f, w, t);
        lm_ic_line(c, 6, 13.5f, 11.5f, 13.5f, w, t);
        lm_ic_line(c, 11.5f, 13.5f, 10, 21, w, t);
        lm_ic_line(c, 10, 21, 18, 10, w, t);
        lm_ic_line(c, 18, 10, 12.5f, 10, w, t);
        lm_ic_line(c, 12.5f, 10, 13, 3, w, t);
        break;
    case BG_ICON_ACTIVITY:
        lm_ic_line(c, 3, 12, 8, 12, w, t);
        lm_ic_line(c, 8, 12, 10.5f, 5, w, t);
        lm_ic_line(c, 10.5f, 5, 14, 19, w, t);
        lm_ic_line(c, 14, 19, 16.5f, 12, w, t);
        lm_ic_line(c, 16.5f, 12, 21, 12, w, t);
        break;
    case BG_ICON_PIE:
        lm_ic_circle(c, 12, 12, 8.5f, w, t);
        lm_ic_line(c, 12, 12, 12, 3.5f, w, t);
        lm_ic_line(c, 12, 12, 19.5f, 16, w, t);
        break;
    case BG_ICON_BAR_CHART:
        lm_ic_line(c, 3, 20.5f, 21, 20.5f, w, t);
        lm_fill_rect(c, (lm_rect){5.5f, 12, 3, 7}, t);
        lm_fill_rect(c, (lm_rect){10.5f, 7, 3, 12}, t);
        lm_fill_rect(c, (lm_rect){15.5f, 9.5f, 3, 9.5f}, t);
        break;
    case BG_ICON_LINE_CHART:
        lm_ic_line(c, 3, 20.5f, 21, 20.5f, w, t);
        lm_ic_line(c, 3, 20.5f, 3, 3.5f, w, t);
        lm_ic_line(c, 5, 16, 9.5f, 10, w, t);
        lm_ic_line(c, 9.5f, 10, 14, 13.5f, w, t);
        lm_ic_line(c, 14, 13.5f, 20.5f, 5.5f, w, t);
        break;
    case BG_ICON_GLOBE:
        lm_ic_circle(c, 12, 12, 8.5f, w, t);
        lm_ic_line(c, 3.5f, 12, 20.5f, 12, w, t);
        lm_ic_arc(c, 12, 12, 8.5f, -BG_PI * 0.5f, BG_PI * 0.5f, w, t);
        lm_ic_arc(c, 12, 12, 8.5f, BG_PI * 0.5f, BG_PI * 1.5f, w, t);
        break;
    case BG_ICON_CODE:
        lm_ic_line(c, 8, 7, 3, 12, w, t);
        lm_ic_line(c, 3, 12, 8, 17, w, t);
        lm_ic_line(c, 16, 7, 21, 12, w, t);
        lm_ic_line(c, 21, 12, 16, 17, w, t);
        lm_ic_line(c, 13.5f, 4.5f, 10.5f, 19.5f, w, t);
        break;
    case BG_ICON_TERMINAL:
        lm_ic_line(c, 3, 4, 21, 4, w, t);
        lm_ic_line(c, 3, 4, 3, 20, w, t);
        lm_ic_line(c, 21, 4, 21, 20, w, t);
        lm_ic_line(c, 3, 20, 21, 20, w, t);
        lm_ic_line(c, 6.5f, 8.5f, 10, 12, w, t);
        lm_ic_line(c, 10, 12, 6.5f, 15.5f, w, t);
        lm_ic_line(c, 12, 15.5f, 17, 15.5f, w, t);
        break;
    case BG_ICON_DATABASE:
        lm_ic_arc(c, 12, 6.5f, 8, 0, BG_PI, w, t);
        lm_ic_line(c, 4, 6.5f, 4, 17.5f, w, t);
        lm_ic_line(c, 20, 6.5f, 20, 17.5f, w, t);
        lm_ic_arc(c, 12, 12, 8, 0, BG_PI, w, t);
        lm_ic_arc(c, 12, 17.5f, 8, 0, BG_PI, w, t);
        break;
    case BG_ICON_SERVER:
        lm_ic_line(c, 3, 4.5f, 3, 10, w, t);
        lm_ic_line(c, 3, 4.5f, 21, 4.5f, w, t);
        lm_ic_line(c, 21, 4.5f, 21, 10, w, t);
        lm_ic_line(c, 3, 10, 21, 10, w, t);
        lm_ic_line(c, 3, 14, 3, 19.5f, w, t);
        lm_ic_line(c, 3, 14, 21, 14, w, t);
        lm_ic_line(c, 21, 14, 21, 19.5f, w, t);
        lm_ic_line(c, 3, 19.5f, 21, 19.5f, w, t);
        lm_fill_circle(c, 6.5f, 7.2f, 1.0f, t);
        lm_fill_circle(c, 6.5f, 16.8f, 1.0f, t);
        break;
    case BG_ICON_CPU:
        lm_ic_line(c, 6, 6, 18, 6, w, t);
        lm_ic_line(c, 6, 6, 6, 18, w, t);
        lm_ic_line(c, 18, 6, 18, 18, w, t);
        lm_ic_line(c, 6, 18, 18, 18, w, t);
        lm_ic_line(c, 9.5f, 9.5f, 14.5f, 9.5f, w, t);
        lm_ic_line(c, 9.5f, 9.5f, 9.5f, 14.5f, w, t);
        lm_ic_line(c, 14.5f, 9.5f, 14.5f, 14.5f, w, t);
        lm_ic_line(c, 9.5f, 14.5f, 14.5f, 14.5f, w, t);
        for (int i = 0; i < 3; i++) {
            float p = 8.5f + (float)i * 3.5f;
            lm_ic_line(c, p, 2.5f, p, 6, w, t);
            lm_ic_line(c, p, 18, p, 21.5f, w, t);
            lm_ic_line(c, 2.5f, p, 6, p, w, t);
            lm_ic_line(c, 18, p, 21.5f, p, w, t);
        }
        break;
    case BG_ICON_GIT_BRANCH:
        lm_fill_circle(c, 7, 5.5f, 2.2f, t);
        lm_fill_circle(c, 7, 18.5f, 2.2f, t);
        lm_fill_circle(c, 17, 9, 2.2f, t);
        lm_ic_line(c, 7, 7.7f, 7, 16.3f, w, t);
        lm_ic_arc(c, 7, 9, 5.5f, 0, BG_PI * 0.5f, w, t);
        lm_ic_line(c, 12.5f, 9, 14.8f, 9, w, t);
        break;
    case BG_ICON_PALETTE:
        lm_ic_circle(c, 12, 12, 8.5f, w, t);
        lm_fill_circle(c, 8, 9, 1.5f, t);
        lm_fill_circle(c, 12, 7.5f, 1.5f, t);
        lm_fill_circle(c, 16, 9, 1.5f, t);
        lm_fill_circle(c, 16, 13.5f, 1.5f, t);
        lm_fill_circle(c, 8.5f, 15, 1.5f, t);
        break;
    case BG_ICON_BOOKMARK:
        lm_ic_line(c, 6, 3.5f, 18, 3.5f, w, t);
        lm_ic_line(c, 6, 3.5f, 6, 20.5f, w, t);
        lm_ic_line(c, 18, 3.5f, 18, 20.5f, w, t);
        lm_ic_line(c, 6, 20.5f, 12, 15.5f, w, t);
        lm_ic_line(c, 12, 15.5f, 18, 20.5f, w, t);
        break;
    case BG_ICON_MAP_PIN:
        lm_ic_circle(c, 12, 9, 4.2f, w, t);
        lm_ic_line(c, 8.2f, 11.8f, 12, 21, w, t);
        lm_ic_line(c, 15.8f, 11.8f, 12, 21, w, t);
        lm_fill_circle(c, 12, 9, 1.2f, t);
        break;
    case BG_ICON_SEND:
        lm_ic_line(c, 3.5f, 12, 20.5f, 4, w, t);
        lm_ic_line(c, 20.5f, 4, 15, 20.5f, w, t);
        lm_ic_line(c, 15, 20.5f, 10.5f, 12.5f, w, t);
        lm_ic_line(c, 10.5f, 12.5f, 3.5f, 12, w, t);
        break;
    case BG_ICON_LINK:
        lm_ic_line(c, 9, 15, 15, 9, w, t);
        lm_ic_arc(c, 7.5f, 12, 5, BG_PI * 0.75f, BG_PI * 1.75f, w, t);
        lm_ic_arc(c, 16.5f, 12, 5, -BG_PI * 0.25f, BG_PI * 0.75f, w, t);
        break;
    case BG_ICON_CLOUD:
        lm_ic_arc(c, 9, 14, 4.5f, BG_PI, BG_PI * 2.0f, w, t);
        lm_ic_arc(c, 15, 12.5f, 5.5f, BG_PI, BG_PI * 2.0f, w, t);
        lm_ic_line(c, 4.5f, 14, 19.5f, 14, w, t);
        lm_ic_arc(c, 17, 16, 3.0f, 0, BG_PI, w, t);
        lm_ic_arc(c, 7, 17, 2.5f, BG_PI * 0.0f, BG_PI, w, t);
        break;
    case BG_ICON_LAYERS:
        lm_ic_line(c, 12, 3, 21, 8, w, t);
        lm_ic_line(c, 21, 8, 12, 13, w, t);
        lm_ic_line(c, 12, 13, 3, 8, w, t);
        lm_ic_line(c, 3, 8, 12, 3, w, t);
        lm_ic_line(c, 3, 12, 12, 17, w, t);
        lm_ic_line(c, 12, 17, 21, 12, w, t);
        lm_ic_line(c, 3, 16, 12, 21, w, t);
        lm_ic_line(c, 12, 21, 21, 16, w, t);
        break;
    case BG_ICON_SLIDERS:
        lm_ic_line(c, 4, 6.5f, 20, 6.5f, w, t);
        lm_ic_line(c, 4, 12, 20, 12, w, t);
        lm_ic_line(c, 4, 17.5f, 20, 17.5f, w, t);
        lm_fill_circle(c, 9, 6.5f, 2, t);
        lm_fill_circle(c, 15, 12, 2, t);
        lm_fill_circle(c, 7, 17.5f, 2, t);
        break;
    case BG_ICON_TOGGLE:
        lm_ic_line(c, 7, 7, 17, 7, w, t);
        lm_ic_arc(c, 17, 12, 5, -BG_PI * 0.5f, BG_PI * 0.5f, w, t);
        lm_ic_line(c, 17, 17, 7, 17, w, t);
        lm_ic_arc(c, 7, 12, 5, BG_PI * 0.5f, BG_PI * 1.5f, w, t);
        lm_fill_circle(c, 16, 12, 2.2f, t);
        break;
    case BG_ICON_ZOOM_IN:
        lm_ic_circle(c, 10.5f, 10.5f, 6.5f, w, t);
        lm_ic_line(c, 15.5f, 15.5f, 21, 21, w, t);
        lm_ic_line(c, 7.5f, 10.5f, 13.5f, 10.5f, w, t);
        lm_ic_line(c, 10.5f, 7.5f, 10.5f, 13.5f, w, t);
        break;
    case BG_ICON_ZOOM_OUT:
        lm_ic_circle(c, 10.5f, 10.5f, 6.5f, w, t);
        lm_ic_line(c, 15.5f, 15.5f, 21, 21, w, t);
        lm_ic_line(c, 7.5f, 10.5f, 13.5f, 10.5f, w, t);
        break;
    case BG_ICON_SATELLITE:
        lm_fill_circle(c, 12, 10, 2.4f, t);
        lm_ic_line(c, 12, 7.6f, 12, 4.5f, w, t);
        lm_ic_line(c, 4, 10, 9, 10, w, t);
        lm_ic_line(c, 15, 10, 20, 10, w, t);
        lm_ic_line(c, 6, 7.5f, 6, 12.5f, w, t);
        lm_ic_line(c, 18, 7.5f, 18, 12.5f, w, t);
        lm_ic_arc(c, 12, 18, 4.0f, BG_PI * 0.15f, BG_PI * 0.85f, w, t);
        lm_ic_arc(c, 12, 18, 6.0f, BG_PI * 0.2f, BG_PI * 0.8f, w, t);
        break;
    case BG_ICON_ORBIT:
        lm_ic_circle(c, 12, 12, 7.0f, w, t);
        lm_fill_circle(c, 12, 12, 2.6f, t);
        lm_fill_circle(c, 18.5f, 7.5f, 1.6f, t);
        lm_ic_line(c, 11, 5, 13, 5, w, t);
        break;
    case BG_ICON_TRENDING_DOWN:
        lm_ic_line(c, 3, 6, 3, 20, w, t);
        lm_ic_line(c, 3, 20, 21, 20, w, t);
        lm_ic_line(c, 5, 8, 10, 13, w, t);
        lm_ic_line(c, 10, 13, 14, 11, w, t);
        lm_ic_line(c, 14, 11, 20, 17, w, t);
        lm_ic_line(c, 20, 17, 16.5f, 17, w, t);
        lm_ic_line(c, 20, 17, 20, 13.5f, w, t);
        break;
    case BG_ICON_THERMOMETER:
        lm_ic_arc(c, 12, 18.5f, 3.5f, BG_PI, BG_TAU, w, t);
        lm_fill_circle(c, 12, 18.5f, 2.4f, t);
        lm_ic_line(c, 9.5f, 17, 9.5f, 6, w, t);
        lm_ic_line(c, 14.5f, 17, 14.5f, 6, w, t);
        lm_ic_arc(c, 12, 6, 2.5f, BG_PI, BG_TAU, w, t);
        lm_ic_line(c, 12, 17, 12, 11, w + 1.0f, t);
        break;
    case BG_ICON_USERS:
        lm_ic_circle(c, 9.5f, 9, 3.2f, w, t);
        lm_ic_arc(c, 9.5f, 19.5f, 6.0f, BG_PI, BG_TAU, w, t);
        lm_ic_circle(c, 16.8f, 10, 2.5f, w, t);
        lm_ic_arc(c, 17, 19.0f, 4.4f, BG_PI, BG_TAU, w, t);
        break;
    case BG_ICON_MESSAGE:
        lm_ic_line(c, 4, 5.5f, 20, 5.5f, w, t);
        lm_ic_line(c, 4, 5.5f, 4, 15, w, t);
        lm_ic_line(c, 20, 5.5f, 20, 15, w, t);
        lm_ic_line(c, 4, 15, 11, 15, w, t);
        lm_ic_line(c, 11, 15, 8, 19, w, t);
        lm_ic_line(c, 8, 19, 8.5f, 15, w, t);
        break;
    case BG_ICON_FLAME:
        lm_ic_arc(c, 12, 14.5f, 5.8f, 0, BG_PI, w, t);
        lm_ic_line(c, 6.2f, 14.5f, 12, 3.5f, w, t);
        lm_ic_line(c, 17.8f, 14.5f, 12, 3.5f, w, t);
        lm_ic_arc(c, 12, 15.5f, 2.6f, 0, BG_PI, w, t);
        break;
    case BG_ICON_DROPLET:
        lm_ic_arc(c, 12, 14.5f, 5.5f, 0, BG_PI, w, t);
        lm_ic_line(c, 6.5f, 14.5f, 12, 3.5f, w, t);
        lm_ic_line(c, 17.5f, 14.5f, 12, 3.5f, w, t);
        break;
    case BG_ICON_COMPASS:
        lm_ic_circle(c, 12, 12, 8.5f, w, t);
        lm_ic_line(c, 12, 12, 15.5f, 7.8f, w, t);
        lm_ic_line(c, 12, 12, 8.5f, 16.2f, w, t);
        lm_fill_circle(c, 12, 12, 1.6f, t);
        lm_fill_circle(c, 15.5f, 7.8f, 1.0f, t);
        lm_fill_circle(c, 8.5f, 16.2f, 1.0f, t);
        break;
    case BG_ICON_ROCKET:
        lm_ic_line(c, 12, 3, 16, 11, w, t);
        lm_ic_line(c, 12, 3, 8, 11, w, t);
        lm_ic_line(c, 8, 11, 8, 15.5f, w, t);
        lm_ic_line(c, 16, 11, 16, 15.5f, w, t);
        lm_ic_line(c, 8, 15.5f, 16, 15.5f, w, t);
        lm_ic_line(c, 8, 12.5f, 5, 17, w, t);
        lm_ic_line(c, 16, 12.5f, 19, 17, w, t);
        lm_ic_line(c, 10.5f, 18, 12, 21.5f, w, t);
        lm_ic_line(c, 13.5f, 18, 12, 21.5f, w, t);
        lm_ic_circle(c, 12, 9, 1.9f, w, t);
        break;
    default:
        break;
    }
    lm_canvas_restore(c, &save);
}

static float lm_atan2_approx(float y, float x) {
    /* precision is enough for icons / arcs */
    float ax = lm_absf(x), ay = lm_absf(y);
    float a;
    if (ax < 1e-8f) {
        a = (y >= 0.0f) ? BG_PI * 0.5f : -BG_PI * 0.5f;
        return a;
    }
    float z = (ay < ax) ? ay / ax : ax / ay;
    float s = z * z;
    float r = z * (0.9998660f + s * (-0.3302995f + s * (0.1801410f
              + s * (-0.0851330f + s * 0.0208351f))));
    if (ay > ax) r = BG_PI * 0.5f - r;
    if (x < 0.0f) r = BG_PI - r;
    if (y < 0.0f) r = -r;
    return r;
}

