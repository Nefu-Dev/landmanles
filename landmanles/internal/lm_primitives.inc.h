/* Internal implementation fragment. Include only through landmanles.h. */
/* Static memory pool: usable directly on bare metal; users may also pass their own memory. */
static uint8_t lm__static_mem[LM_MEM_BYTES];
static uint8_t lm__layout_mem[LM_LAYOUT_BYTES];

/* ============================================================================
 * Section 2 : Types / math / color
 * ==========================================================================*/

#define BG_PI      3.14159265358979f
#define BG_TAU     6.28318530717959f
#define BG_INF     1e30f

#define BG_ARRAY_COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

#ifndef LM_MIN
#define LM_MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef LM_MAX
#define LM_MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#ifndef LM_CLAMP
#define LM_CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : ((v) > (hi) ? (hi) : (v)))
#endif

typedef struct lm_vec2 { float x, y; } lm_vec2;
typedef struct lm_rgba { uint8_t r, g, b, a; } lm_rgba;
typedef struct lm_edge { float t, r, b, l; } lm_edge;

static float lm_floorf(float x) {
    int i = (int)x;
    if ((float)i > x) i -= 1;
    return (float)i;
}
static float lm_ceilf(float x) {
    int i = (int)x;
    if ((float)i < x) i += 1;
    return (float)i;
}

/* ============================================================================
 * Section 3 : Memory arena / strings / UTF-8
 * ==========================================================================*/

typedef struct lm_arena {
    uint8_t* base;
    size_t   cap;
    size_t   used;
    size_t   peak;
} lm_arena;

static void lm_arena_init(lm_arena* a, void* mem, size_t cap) {
    a->base = (uint8_t*)mem;
    a->cap = cap;
    a->used = 0;
    a->peak = 0;
}
static void* lm_arena_alloc(lm_arena* a, size_t n) {
    size_t aligned = (a->used + 15u) & ~(size_t)15u;
    if (n == 0) n = 1;
    if (aligned + n > a->cap) {
        return NULL;
    }
    void* p = a->base + aligned;
    a->used = aligned + n;
    if (a->used > a->peak) a->peak = a->used;
    return p;
}
static void lm_arena_reset(lm_arena* a) { a->used = 0; }

static void* lm_memcpy_(void* dst, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}
static void* lm_memset_(void* dst, int v, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    for (size_t i = 0; i < n; i++) d[i] = (uint8_t)v;
    return dst;
}
static int lm_memcmp_(const void* a, const void* b, size_t n) {
    const uint8_t* x = (const uint8_t*)a;
    const uint8_t* y = (const uint8_t*)b;
    for (size_t i = 0; i < n; i++) {
        if (x[i] != y[i]) return (int)x[i] - (int)y[i];
    }
    return 0;
}
static size_t lm_strlen_(const char* s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}
static int lm_streq_(const char* a, const char* b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return *a == 0 && *b == 0;
}
static int lm_strne_(const char* a, const char* b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i]) return 0;
        if (a[i] == 0) return 1;
    }
    return 1;
}
static int lm_startswith_(const char* s, const char* prefix) {
    size_t n = lm_strlen_(prefix);
    return lm_strne_(s, prefix, n);
}
static const char* lm_strstr_(const char* hay, const char* needle) {
    if (!*needle) return hay;
    for (; *hay; hay++) {
        const char* h = hay;
        const char* n = needle;
        while (*h && *n && *h == *n) { h++; n++; }
        if (!*n) return hay;
    }
    return NULL;
}
static char* lm_arena_strndup(lm_arena* a, const char* s, size_t n) {
    char* p = (char*)lm_arena_alloc(a, n + 1);
    if (!p) return NULL;
    lm_memcpy_(p, s, n);
    p[n] = 0;
    return p;
}
static char* lm_arena_strdup(lm_arena* a, const char* s) {
    if (!s) return NULL;
    return lm_arena_strndup(a, s, lm_strlen_(s));
}
static int lm_is_space(int c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}
static int lm_is_digit(int c) { return c >= '0' && c <= '9'; }
static int lm_is_alpha(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-';
}
static int lm_is_alnum(int c) { return lm_is_alpha(c) || lm_is_digit(c); }
static int lm_tolower_(int c) { return (c >= 'A' && c <= 'Z') ? c + 32 : c; }
static int lm_toupper_(int c) { return (c >= 'a' && c <= 'z') ? c - 32 : c; }
static float lm_atof_(const char* s, const char** end_out) {
    float sign = 1.0f, val = 0.0f, frac = 0.1f;
    const char* p = s;
    int has = 0;
    while (lm_is_space((unsigned char)*p)) p++;
    if (*p == '-') { sign = -1.0f; p++; }
    else if (*p == '+') p++;
    while (lm_is_digit((unsigned char)*p)) { val = val * 10.0f + (*p - '0'); p++; has = 1; }
    if (*p == '.') {
        p++;
        while (lm_is_digit((unsigned char)*p)) {
            val += (*p - '0') * frac;
            frac *= 0.1f;
            p++;
            has = 1;
        }
    }
    if (end_out) *end_out = p;
    if (!has) return 0.0f;
    return val * sign;
}
static int lm_atoi_(const char* s) {
    int sign = 1, v = 0;
    const char* p = s;
    while (lm_is_space((unsigned char)*p)) p++;
    if (*p == '-') { sign = -1; p++; }
    else if (*p == '+') p++;
    while (lm_is_digit((unsigned char)*p)) { v = v * 10 + (*p - '0'); p++; }
    return v * sign;
}
static char* lm_trim(char* s) {
    if (!s) return s;
    while (*s && lm_is_space((unsigned char)*s)) s++;
    size_t n = lm_strlen_(s);
    while (n > 0 && lm_is_space((unsigned char)s[n - 1])) s[--n] = 0;
    return s;
}
static void lm_strlcpy_(char* dst, const char* src, size_t cap) {
    if (cap == 0) return;
    size_t i = 0;
    if (src) {
        while (src[i] && i + 1 < cap) { dst[i] = src[i]; i++; }
    }
    dst[i] = 0;
}

/* ---- UTF-8 ------------------------------------------------------------ */
static int lm_utf8_decode(const char* s, int len, uint32_t* cp_out) {
    if (len <= 0) { *cp_out = 0; return 0; }
    const unsigned char* p = (const unsigned char*)s;
    unsigned char c = p[0];
    if (c < 0x80) { *cp_out = c; return 1; }
    if ((c & 0xE0) == 0xC0 && len >= 2) {
        *cp_out = ((uint32_t)(c & 0x1F) << 6) | (p[1] & 0x3F);
        return 2;
    }
    if ((c & 0xF0) == 0xE0 && len >= 3) {
        *cp_out = ((uint32_t)(c & 0x0F) << 12) |
                  ((uint32_t)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
        return 3;
    }
    if ((c & 0xF8) == 0xF0 && len >= 4) {
        *cp_out = ((uint32_t)(c & 0x07) << 18) |
                  ((uint32_t)(p[1] & 0x3F) << 12) |
                  ((uint32_t)(p[2] & 0x3F) << 6) | (p[3] & 0x3F);
        return 4;
    }
    *cp_out = '?';
    return 1;
}
static int lm_utf8_encode(uint32_t cp, char* out) {
    if (cp < 0x80) { out[0] = (char)cp; return 1; }
    if (cp < 0x800) {
        out[0] = (char)(0xC0 | (cp >> 6));
        out[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    if (cp < 0x10000) {
        out[0] = (char)(0xE0 | (cp >> 12));
        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        out[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}
static int lm_utf8_prev(const char* s, int pos) {
    if (pos <= 0) return 0;
    pos--;
    while (pos > 0 && (((unsigned char)s[pos]) & 0xC0) == 0x80) pos--;
    return pos;
}
static int lm_utf8_next(const char* s, int len, int pos) {
    uint32_t cp;
    if (pos >= len) return len;
    return pos + lm_utf8_decode(s + pos, len - pos, &cp);
}
static int lm_utf8_count(const char* s, int len) {
    int i = 0, n = 0;
    while (i < len) { i = lm_utf8_next(s, len, i); n++; }
    return n;
}

