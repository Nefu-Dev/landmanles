#ifndef LANDMANLES_LM_GL_H
#define LANDMANLES_LM_GL_H

#include "lm_base.h"

LM_NS_BEGIN

/* ---- Mini WebGL2-style 3D (fixed pipeline, no shaders) ----------------- */
#ifndef LMGL_MAX_CONTEXTS
#define LMGL_MAX_CONTEXTS 4
#endif
#ifndef LMGL_MAX_BUFFERS
#define LMGL_MAX_BUFFERS  8
#endif
#ifndef LMGL_VBO_FLOATS
#define LMGL_VBO_FLOATS   16384
#endif

typedef enum {
    LMGL_POINTS = 0, LMGL_LINES = 1, LMGL_TRIANGLES = 4, LMGL_TRIANGLE_STRIP = 5
} lmgl_mode;
typedef enum {
    LMGL_DEPTH_TEST = 1, LMGL_CULL_FACE = 2, LMGL_BLEND = 3, LMGL_TEXTURE_2D = 4
} lmgl_cap;
typedef enum {
    LMGL_COLOR_BUFFER_BIT = 1, LMGL_DEPTH_BUFFER_BIT = 2
} lmgl_bits;
typedef enum { LMGL_ARRAY_BUFFER = 0 } lmgl_target;
typedef enum { LMGL_STATIC_DRAW = 0, LMGL_DYNAMIC_DRAW = 1 } lmgl_usage;
typedef enum { LMGL_FRONT_AND_BACK = 0 } lmgl_face;
typedef enum { LMGL_FILL = 0, LMGL_LINE = 1 } lmgl_polygon;
typedef enum { LMGL_LESS = 0, LMGL_LEQUAL = 1 } lmgl_depth;

typedef struct lmgl_buffer {
    int used;
    int float_offset;
    int float_count;
} lmgl_buffer;

typedef struct lmgl_ctx {
    uint32_t* color;
    uint16_t* depth;
    int w, h, stride;
    int vx, vy, vw, vh;
    float clear_r, clear_g, clear_b, clear_a;
    int depth_test, cull, blend, tex_on;
    float mvp[16];
    float* attrib[3];
    int attrib_n[3];
    int attrib_stride[3];
    int attrib_buf[3];
    int attrib_off[3];
    lmgl_buffer bufs[LMGL_MAX_BUFFERS];
    int next_id;
    int cur_buf;
    float vbo[LMGL_VBO_FLOATS];
    int vbo_used;
    const uint32_t* tex;
    int tex_w, tex_h;
    int wire;           /* LMGL_LINE polygon mode */
    int depth_lequal;   /* LMGL_LEQUAL instead of LMGL_LESS */
} lmgl_ctx;

lmgl_ctx* lmgl_create(uint32_t* color, uint16_t* depth, int w, int h, int stride);
void lmgl_destroy(lmgl_ctx* gl);
unsigned lmgl_create_buffer(lmgl_ctx* gl);
void lmgl_bind_buffer(lmgl_ctx* gl, int target, unsigned id);
void lmgl_buffer_data(lmgl_ctx* gl, int target, const void* data, size_t bytes, int usage);
void lmgl_vertex_attrib(lmgl_ctx* gl, int index, int size, int stride_bytes, size_t offset_bytes);
void lmgl_uniform_matrix4fv(lmgl_ctx* gl, const float* m);
void lmgl_tex_image_2d(lmgl_ctx* gl, int w, int h, const uint32_t* rgba8888);
void lmgl_enable(lmgl_ctx* gl, int cap);
void lmgl_disable(lmgl_ctx* gl, int cap);
void lmgl_clear_color(lmgl_ctx* gl, float r, float g, float b, float a);
void lmgl_clear(lmgl_ctx* gl, int bits);
void lmgl_viewport(lmgl_ctx* gl, int x, int y, int w, int h);
void lmgl_draw_arrays(lmgl_ctx* gl, int mode, int first, int count);
void lmgl_read_pixels(lmgl_ctx* gl, uint32_t* out);

void lmgl_mat4_identity(float* m);
void lmgl_mat4_multiply(float* out, const float* a, const float* b);
void lmgl_mat4_perspective(float* m, float fovy_rad, float aspect, float znear, float zfar);
void lmgl_mat4_look_at(float* m, const float eye[3], const float center[3], const float up[3]);
void lmgl_mat4_fps(float* m, const float eye[3], float yaw, float pitch);
void lmgl_fps_move(float eye[3], float yaw, float forward, float strafe);
void lmgl_polygon_mode(lmgl_ctx* gl, int face, int mode);
void lmgl_depth_func(lmgl_ctx* gl, int func);


LM_NS_END

#endif /* LANDMANLES_LM_GL_H */
