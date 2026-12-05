/* Internal implementation fragment. Include only through landmanles.h. */
/* ============================================================================
 * Section 19b : Mini WebGL2-style renderer (fixed pipeline)
 * ----------------------------------------------------------------------------
 * A deliberately small subset of the WebGL2 call shape: ARRAY_BUFFER + vertex
 * attributes, one MVP matrix, depth buffer, alpha blending, back-face culling,
 * two triangles modes, lines, points and one 2D texture.  No shaders, no
 * allocations: the color/depth buffers are caller-owned and vertex data goes
 * into a static float arena inside lmgl_ctx.
 * ==========================================================================*/

static lmgl_ctx lmgl__pool[LMGL_MAX_CONTEXTS];

void lmgl_mat4_identity(float* m) {
    for (int i = 0; i < 16; i++) m[i] = 0.0f;
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

void lmgl_mat4_multiply(float* out, const float* a, const float* b) {
    float t[16];
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            t[c * 4 + r] = a[r] * b[c * 4] + a[4 + r] * b[c * 4 + 1] +
                           a[8 + r] * b[c * 4 + 2] + a[12 + r] * b[c * 4 + 3];
        }
    }
    for (int i = 0; i < 16; i++) out[i] = t[i];
}

void lmgl_mat4_perspective(float* m, float fovy_rad, float aspect, float znear, float zfar) {
    float f = 1.0f / (lm_sinf(fovy_rad * 0.5f) / lm_cosf(fovy_rad * 0.5f));
    for (int i = 0; i < 16; i++) m[i] = 0.0f;
    m[0] = f / aspect;
    m[5] = f;
    m[10] = (zfar + znear) / (znear - zfar);
    m[11] = -1.0f;
    m[14] = (2.0f * zfar * znear) / (znear - zfar);
}

void lmgl_mat4_look_at(float* m, const float eye[3], const float center[3], const float up[3]) {
    float fx = center[0] - eye[0], fy = center[1] - eye[1], fz = center[2] - eye[2];
    float fl = lm_sqrtf_(fx * fx + fy * fy + fz * fz);
    if (fl < 1e-6f) fl = 1e-6f;
    fx /= fl; fy /= fl; fz /= fl;
    float sx = fy * up[2] - fz * up[1];
    float sy = fz * up[0] - fx * up[2];
    float sz = fx * up[1] - fy * up[0];
    float sl = lm_sqrtf_(sx * sx + sy * sy + sz * sz);
    if (sl < 1e-6f) sl = 1e-6f;
    sx /= sl; sy /= sl; sz /= sl;
    float ux = sy * fz - sz * fy;
    float uy = sz * fx - sx * fz;
    float uz = sx * fy - sy * fx;
    m[0] = sx;  m[4] = sy;  m[8]  = sz;  m[12] = -(sx * eye[0] + sy * eye[1] + sz * eye[2]);
    m[1] = ux;  m[5] = uy;  m[9]  = uz;  m[13] = -(ux * eye[0] + uy * eye[1] + uz * eye[2]);
    m[2] = -fx; m[6] = -fy; m[10] = -fz; m[14] =  (fx * eye[0] + fy * eye[1] + fz * eye[2]);
    m[3] = 0.0f; m[7] = 0.0f; m[11] = 0.0f; m[15] = 1.0f;
}

void lmgl_mat4_fps(float* m, const float eye[3], float yaw, float pitch) {
    float cy = lm_cosf(yaw), sy = lm_sinf(yaw);
    float cp = lm_cosf(pitch), sp = lm_sinf(pitch);
    float dir[3] = { sy * cp, sp, -cy * cp };
    float at[3] = { eye[0] + dir[0], eye[1] + dir[1], eye[2] + dir[2] };
    float up[3] = { 0.0f, 1.0f, 0.0f };
    lmgl_mat4_look_at(m, eye, at, up);
}

void lmgl_fps_move(float eye[3], float yaw, float forward, float strafe) {
    float sy = lm_sinf(yaw), cy = lm_cosf(yaw);
    eye[0] += sy * forward + cy * strafe;
    eye[2] += -cy * forward + sy * strafe;
}

void lmgl_polygon_mode(lmgl_ctx* gl, int face, int mode) {
    (void)face;
    if (gl) gl->wire = (mode == LMGL_LINE) ? 1 : 0;
}

void lmgl_depth_func(lmgl_ctx* gl, int func) {
    if (gl) gl->depth_lequal = (func == LMGL_LEQUAL) ? 1 : 0;
}

lmgl_ctx* lmgl_create(uint32_t* color, uint16_t* depth, int w, int h, int stride) {
    if (!color || w <= 0 || h <= 0) return NULL;
    if (stride <= 0) stride = w;
    for (int i = 0; i < LMGL_MAX_CONTEXTS; i++) {
        lmgl_ctx* g = &lmgl__pool[i];
        if (g->color) continue;
        lm_memset_(g, 0, sizeof(*g));
        g->color = color;
        g->depth = depth;
        g->w = w; g->h = h; g->stride = stride;
        g->vw = w; g->vh = h;
        g->clear_a = 1.0f;
        g->depth_test = 1;
        g->blend = 1;
        g->cur_buf = -1;
        lmgl_mat4_identity(g->mvp);
        return g;
    }
    return NULL;
}

void lmgl_destroy(lmgl_ctx* gl) {
    if (!gl) return;
    lm_memset_(gl, 0, sizeof(*gl));
}

unsigned lmgl_create_buffer(lmgl_ctx* gl) {
    if (!gl) return 0;
    for (int i = 0; i < LMGL_MAX_BUFFERS; i++) {
        if (!gl->bufs[i].used) {
            gl->bufs[i].used = 1;
            gl->bufs[i].float_offset = gl->vbo_used;
            gl->bufs[i].float_count = 0;
            return (unsigned)(i + 1);
        }
    }
    return 0;
}

void lmgl_bind_buffer(lmgl_ctx* gl, int target, unsigned id) {
    (void)target;
    if (!gl) return;
    if (id == 0) { gl->cur_buf = -1; return; }
    if (id <= LMGL_MAX_BUFFERS) gl->cur_buf = (int)id - 1;
}

void lmgl_buffer_data(lmgl_ctx* gl, int target, const void* data, size_t bytes, int usage) {
    (void)target; (void)usage;
    if (!gl || !data || gl->cur_buf < 0) return;
    lmgl_buffer* b = &gl->bufs[gl->cur_buf];
    int n = (int)(bytes / sizeof(float));
    if (n > LMGL_VBO_FLOATS) n = LMGL_VBO_FLOATS;
    if (b->float_count < n) {
        if (gl->vbo_used + n > LMGL_VBO_FLOATS) return;
        b->float_offset = gl->vbo_used;
        gl->vbo_used += n;
    }
    b->float_count = n;
    const float* src = (const float*)data;
    for (int i = 0; i < n; i++) gl->vbo[b->float_offset + i] = src[i];
}

void lmgl_vertex_attrib(lmgl_ctx* gl, int index, int size, int stride_bytes, size_t offset_bytes) {
    if (!gl || index < 0 || index > 2) return;
    if (gl->cur_buf < 0) return;
    gl->attrib_buf[index] = gl->cur_buf;
    gl->attrib_n[index] = size;
    gl->attrib_stride[index] = stride_bytes;
    gl->attrib_off[index] = (int)(offset_bytes / sizeof(float));
    gl->attrib[index] = gl->vbo + gl->bufs[gl->cur_buf].float_offset + gl->attrib_off[index];
}

void lmgl_uniform_matrix4fv(lmgl_ctx* gl, const float* m) {
    if (!gl || !m) return;
    for (int i = 0; i < 16; i++) gl->mvp[i] = m[i];
}

void lmgl_tex_image_2d(lmgl_ctx* gl, int w, int h, const uint32_t* rgba8888) {
    if (!gl) return;
    gl->tex = rgba8888; gl->tex_w = w; gl->tex_h = h;
}

void lmgl_enable(lmgl_ctx* gl, int cap) {
    if (!gl) return;
    if (cap == LMGL_DEPTH_TEST) gl->depth_test = 1;
    else if (cap == LMGL_CULL_FACE) gl->cull = 1;
    else if (cap == LMGL_BLEND) gl->blend = 1;
    else if (cap == LMGL_TEXTURE_2D) gl->tex_on = 1;
}

void lmgl_disable(lmgl_ctx* gl, int cap) {
    if (!gl) return;
    if (cap == LMGL_DEPTH_TEST) gl->depth_test = 0;
    else if (cap == LMGL_CULL_FACE) gl->cull = 0;
    else if (cap == LMGL_BLEND) gl->blend = 0;
    else if (cap == LMGL_TEXTURE_2D) gl->tex_on = 0;
}

void lmgl_clear_color(lmgl_ctx* gl, float r, float g, float b, float a) {
    if (!gl) return;
    gl->clear_r = r; gl->clear_g = g; gl->clear_b = b; gl->clear_a = a;
}

void lmgl_viewport(lmgl_ctx* gl, int x, int y, int w, int h) {
    if (!gl) return;
    gl->vx = x; gl->vy = y; gl->vw = w; gl->vh = h;
}

void lmgl_clear(lmgl_ctx* gl, int bits) {
    if (!gl) return;
    if (bits & LMGL_COLOR_BUFFER_BIT) {
        unsigned r = (unsigned)(gl->clear_r * 255.0f + 0.5f) & 255u;
        unsigned g = (unsigned)(gl->clear_g * 255.0f + 0.5f) & 255u;
        unsigned b = (unsigned)(gl->clear_b * 255.0f + 0.5f) & 255u;
        unsigned a = (unsigned)(gl->clear_a * 255.0f + 0.5f) & 255u;
        uint32_t col = (r << 24) | (g << 16) | (b << 8) | a;
        for (int y = 0; y < gl->h; y++) {
            uint32_t* row = gl->color + (size_t)y * gl->stride;
            for (int x = 0; x < gl->w; x++) row[x] = col;
        }
    }
    if ((bits & LMGL_DEPTH_BUFFER_BIT) && gl->depth) {
        for (int y = 0; y < gl->h; y++) {
            uint16_t* row = gl->depth + (size_t)y * gl->w;
            for (int x = 0; x < gl->w; x++) row[x] = 0xFFFFu;
        }
    }
}

/* ---- vertex fetch / transform ------------------------------------------ */
typedef struct lmgl__vtx {
    float x, y, z;      /* screen space + ndc depth */
    float iw;           /* 1 / clip.w */
    float r, g, b, a;   /* already multiplied by iw */
    float u, v;
} lmgl__vtx;

static int lmgl__fetch(lmgl_ctx* g, int idx, lmgl__vtx* o) {
    float px = 0, py = 0, pz = 0;
    float cr = 1, cg = 1, cb = 1, ca = 1;
    float u = 0, v = 0;
    for (int k = 0; k < 3; k++) {
        if (!g->attrib[k]) continue;
        int stride = g->attrib_stride[k] ? g->attrib_stride[k] / 4 : g->attrib_n[k];
        const float* p = g->attrib[k] + (size_t)idx * (size_t)stride;
        int n = g->attrib_n[k];
        if (k == 0) {
            px = p[0]; py = n > 1 ? p[1] : 0.0f; pz = n > 2 ? p[2] : 0.0f;
        } else if (k == 1) {
            cr = p[0]; cg = n > 1 ? p[1] : cr; cb = n > 2 ? p[2] : cr;
            ca = n > 3 ? p[3] : 1.0f;
        } else {
            u = p[0]; v = n > 1 ? p[1] : 0.0f;
        }
    }
    const float* m = g->mvp;
    float cx = m[0] * px + m[4] * py + m[8]  * pz + m[12];
    float cy = m[1] * px + m[5] * py + m[9]  * pz + m[13];
    float cz = m[2] * px + m[6] * py + m[10] * pz + m[14];
    float cw = m[3] * px + m[7] * py + m[11] * pz + m[15];
    if (cw <= 1e-5f) return 0;
    float iw = 1.0f / cw;
    float nx = cx * iw, ny = cy * iw, nz = cz * iw;
    o->x = (nx * 0.5f + 0.5f) * (float)g->vw + (float)g->vx;
    o->y = (0.5f - ny * 0.5f) * (float)g->vh + (float)g->vy;
    o->z = nz * 0.5f + 0.5f;
    o->iw = iw;
    o->r = cr * iw; o->g = cg * iw; o->b = cb * iw; o->a = ca * iw;
    o->u = u * iw; o->v = v * iw;
    return 1;
}

static uint32_t lmgl__texel(lmgl_ctx* g, float u, float vv) {
    if (u < 0.0f) u = 0.0f;
    if (u > 1.0f) u = 1.0f;
    if (vv < 0.0f) vv = 0.0f;
    if (vv > 1.0f) vv = 1.0f;
    int tx = (int)(u * (float)(g->tex_w - 1) + 0.5f);
    int ty = (int)(vv * (float)(g->tex_h - 1) + 0.5f);
    return g->tex[(size_t)ty * (size_t)g->tex_w + (size_t)tx];
}

static void lmgl__plot(lmgl_ctx* g, int x, int y, float z, float r, float gg, float b, float a) {
    if (x < g->vx || y < g->vy || x >= g->vx + g->vw || y >= g->vy + g->vh) return;
    if (x < 0 || y < 0 || x >= g->w || y >= g->h) return;
    if (g->depth_test && g->depth) {
        uint16_t* d = g->depth + (size_t)y * g->w + x;
        unsigned zz = (unsigned)(z * 65535.0f + 0.5f);
        if (zz > 65535u) zz = 65535u;
        if (g->depth_lequal ? (zz > *d) : (zz >= *d)) return;
        *d = (uint16_t)zz;
    }
    uint32_t* dst = g->color + (size_t)y * g->stride + x;
    float ia = 1.0f - a;
    if (ia <= 0.0f) { *dst = ((uint32_t)(r * 255.0f) << 24) | ((uint32_t)(gg * 255.0f) << 16) |
                             ((uint32_t)(b * 255.0f) << 8) | 255u; return; }
    if (!g->blend) {
        *dst = ((uint32_t)(r * 255.0f) << 24) | ((uint32_t)(gg * 255.0f) << 16) |
               ((uint32_t)(b * 255.0f) << 8) | 255u;
        return;
    }
    uint32_t s0 = *dst;
    float dr = (float)((s0 >> 24) & 255u) / 255.0f;
    float dg = (float)((s0 >> 16) & 255u) / 255.0f;
    float db = (float)((s0 >> 8) & 255u) / 255.0f;
    dr = r * a + dr * ia; dg = gg * a + dg * ia; db = b * a + db * ia;
    unsigned orr = (unsigned)(dr * 255.0f + 0.5f); if (orr > 255u) orr = 255u;
    unsigned og  = (unsigned)(dg * 255.0f + 0.5f); if (og > 255u) og = 255u;
    unsigned ob  = (unsigned)(db * 255.0f + 0.5f); if (ob > 255u) ob = 255u;
    *dst = (orr << 24) | (og << 16) | (ob << 8) | 255u;
}

static void lmgl__tri(lmgl_ctx* g, const lmgl__vtx* a, const lmgl__vtx* b, const lmgl__vtx* c) {
    float area = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
    if (area > -0.0001f && area < 0.0001f) return;
    if (g->cull && area > 0.0f) return;
    int minx = (int)(a->x < b->x ? (a->x < c->x ? a->x : c->x) : (b->x < c->x ? b->x : c->x));
    int maxx = (int)(a->x > b->x ? (a->x > c->x ? a->x : c->x) : (b->x > c->x ? b->x : c->x));
    int miny = (int)(a->y < b->y ? (a->y < c->y ? a->y : c->y) : (b->y < c->y ? b->y : c->y));
    int maxy = (int)(a->y > b->y ? (a->y > c->y ? a->y : c->y) : (b->y > c->y ? b->y : c->y));
    if (minx < g->vx) minx = g->vx;
    if (miny < g->vy) miny = g->vy;
    if (maxx > g->vx + g->vw - 1) maxx = g->vx + g->vw - 1;
    if (maxy > g->vy + g->vh - 1) maxy = g->vy + g->vh - 1;
    if (minx < 0) minx = 0;
    if (miny < 0) miny = 0;
    if (maxx >= g->w) maxx = g->w - 1;
    if (maxy >= g->h) maxy = g->h - 1;
    float inv = 1.0f / area;
    for (int y = miny; y <= maxy; y++) {
        float py = (float)y + 0.5f;
        for (int x = minx; x <= maxx; x++) {
            float px = (float)x + 0.5f;
            /* barycentric weights for a, b, c (edge functions) */
            float w0 = ((c->x - b->x) * (py - b->y) - (c->y - b->y) * (px - b->x)) * inv;
            float w1 = ((a->x - c->x) * (py - c->y) - (a->y - c->y) * (px - c->x)) * inv;
            float w2 = ((b->x - a->x) * (py - a->y) - (b->y - a->y) * (px - a->x)) * inv;
            if (w0 < 0.0f || w1 < 0.0f || w2 < 0.0f) continue;
            float iw = w0 * a->iw + w1 * b->iw + w2 * c->iw;
            if (iw <= 0.0f) continue;
            float r = (w0 * a->r + w1 * b->r + w2 * c->r) / iw;
            float gg = (w0 * a->g + w1 * b->g + w2 * c->g) / iw;
            float bb = (w0 * a->b + w1 * b->b + w2 * c->b) / iw;
            float aa = (w0 * a->a + w1 * b->a + w2 * c->a) / iw;
            float z = (w0 * a->z + w1 * b->z + w2 * c->z);
            if (g->tex_on && g->tex && g->tex_w > 0 && g->tex_h > 0) {
                float u = (w0 * a->u + w1 * b->u + w2 * c->u) / iw;
                float vv = (w0 * a->v + w1 * b->v + w2 * c->v) / iw;
                uint32_t t = lmgl__texel(g, u, vv);
                r *= (float)((t >> 24) & 255u) / 255.0f;
                gg *= (float)((t >> 16) & 255u) / 255.0f;
                bb *= (float)((t >> 8) & 255u) / 255.0f;
            }
            lmgl__plot(g, x, y, z, r, gg, bb, aa);
        }
    }
}

static void lmgl__wire(lmgl_ctx* g, const lmgl__vtx* a, const lmgl__vtx* b) {
    float dx = b->x - a->x, dy = b->y - a->y;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    int steps = (int)(dx + dy);
    if (steps < 1) steps = 1;
    for (int s = 0; s <= steps; s++) {
        float t = (float)s / (float)steps;
        float x = a->x + (b->x - a->x) * t;
        float y = a->y + (b->y - a->y) * t;
        float z = a->z + (b->z - a->z) * t;
        float iw = a->iw + (b->iw - a->iw) * t;
        if (iw <= 0.0f) continue;
        float r = (a->r + (b->r - a->r) * t) / iw;
        float gg = (a->g + (b->g - a->g) * t) / iw;
        float bb = (a->b + (b->b - a->b) * t) / iw;
        lmgl__plot(g, (int)(x + 0.5f), (int)(y + 0.5f), z, r, gg, bb, 1.0f);
    }
}

void lmgl_draw_arrays(lmgl_ctx* gl, int mode, int first, int count) {
    if (!gl || count <= 0 || first < 0) return;
    if (!gl->attrib[0]) return;
    lmgl__vtx a, b, c;
    if (mode == LMGL_TRIANGLES) {
        for (int i = first; i + 2 < first + count; i += 3) {
            if (!lmgl__fetch(gl, i, &a) || !lmgl__fetch(gl, i + 1, &b) || !lmgl__fetch(gl, i + 2, &c)) continue;
            if (gl->wire) { lmgl__wire(gl, &a, &b); lmgl__wire(gl, &b, &c); lmgl__wire(gl, &c, &a); }
            else lmgl__tri(gl, &a, &b, &c);
        }
    } else if (mode == LMGL_TRIANGLE_STRIP) {
        for (int i = first; i + 2 < first + count; i++) {
            if (!lmgl__fetch(gl, i, &a) || !lmgl__fetch(gl, i + 1, &b) || !lmgl__fetch(gl, i + 2, &c)) continue;
            if (gl->wire) {
                lmgl__wire(gl, &a, &b); lmgl__wire(gl, &b, &c); lmgl__wire(gl, &c, &a);
            } else if (i & 1) lmgl__tri(gl, &b, &a, &c);
            else lmgl__tri(gl, &a, &b, &c);
        }
    } else if (mode == LMGL_LINES) {
        for (int i = first; i + 1 < first + count; i += 2) {
            if (!lmgl__fetch(gl, i, &a) || !lmgl__fetch(gl, i + 1, &b)) continue;
            int steps = (int)((a.x > b.x ? a.x - b.x : b.x - a.x) + (a.y > b.y ? a.y - b.y : b.y - a.y));
            if (steps < 1) steps = 1;
            for (int s = 0; s <= steps; s++) {
                float t = (float)s / (float)steps;
                lmgl__plot(gl, (int)(a.x + (b.x - a.x) * t + 0.5f),
                               (int)(a.y + (b.y - a.y) * t + 0.5f),
                               a.z + (b.z - a.z) * t,
                               (a.r + (b.r - a.r) * t) / a.iw,
                               (a.g + (b.g - a.g) * t) / a.iw,
                               (a.b + (b.b - a.b) * t) / a.iw, 1.0f);
            }
        }
    } else if (mode == LMGL_POINTS) {
        for (int i = first; i < first + count; i++) {
            if (!lmgl__fetch(gl, i, &a)) continue;
            lmgl__plot(gl, (int)(a.x + 0.5f), (int)(a.y + 0.5f), a.z,
                       a.r / a.iw, a.g / a.iw, a.b / a.iw, 1.0f);
        }
    }
}

void lmgl_read_pixels(lmgl_ctx* gl, uint32_t* out) {
    if (!gl || !out) return;
    for (int y = 0; y < gl->h; y++) {
        const uint32_t* src = gl->color + (size_t)y * gl->stride;
        for (int x = 0; x < gl->w; x++) out[(size_t)y * gl->w + x] = src[x];
    }
}


