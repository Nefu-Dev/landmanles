#ifndef LANDMANLES_LM_LVGL_H
#define LANDMANLES_LM_LVGL_H

#include "lm_core.h"

LM_NS_BEGIN

/* ---- LVGL compatibility layer -----------------------------------------
 * A self-contained subset of the LVGL v8 API mapped onto Landmanles nodes.
 * It is NOT the real LVGL library: it lets common lv_* application code run
 * (objects, labels, buttons, bars, sliders, switches, charts, styles, events)
 * with no external source tree and no malloc.  Set LM_LVGL_COMPAT 0 to remove
 * it (for example when linking the real LVGL).
 *
 *   lm_lvgl_target(ui);          // the lm_ctx that receives the objects
 *   lv_init();
 *   lv_obj_t* scr = lv_scr_act();
 *   lv_obj_t* btn = lv_btn_create(scr);
 *   lv_obj_set_pos(btn, 20, 20);
 *   lv_obj_set_size(btn, 120, 44);
 *   lv_obj_t* lbl = lv_label_create(btn);
 *   lv_label_set_text(lbl, "Apply");
 *   lv_obj_add_event_cb(btn, on_click, LV_EVENT_CLICKED, NULL);
 *
 * Differences from real LVGL: coordinates are CSS pixels, styles translate to
 * inline CSS, display/indev registration are compatibility stubs (call lm_frame
 * as usual), and the object pool is a fixed static array (LM_LVGL_OBJ_POOL,
 * default 64).  The exported function-name surface follows LVGL v8. */
#ifndef LM_LVGL_COMPAT
#define LM_LVGL_COMPAT 1
#endif
#if LM_LVGL_COMPAT

#ifndef LM_LVGL_OBJ_POOL
#define LM_LVGL_OBJ_POOL 64
#endif
#ifndef LM_LVGL_CHART_POINTS
#define LM_LVGL_CHART_POINTS 16
#endif
#ifndef LM_LVGL_EVENTS
#define LM_LVGL_EVENTS 4
#endif

typedef int16_t lv_coord_t;
typedef struct { uint8_t r, g, b; } lv_color_t;
typedef struct { int32_t x1, y1, x2, y2; } lv_area_t;
typedef struct { int32_t x, y; } lv_point_t;
typedef struct lv_obj_t lv_obj_t;
typedef uint32_t lv_style_selector_t;
typedef uint32_t lv_state_t;
typedef uint32_t lv_event_code_t;
typedef struct lv_event_t lv_event_t;
typedef void (*lv_event_cb_t)(lv_event_t* e);

#define LV_PART_MAIN       0u
#define LV_PART_INDICATOR  1u
#define LV_PART_KNOB       2u
#define LV_STATE_DEFAULT   0u
#define LV_STATE_CHECKED   1u
#define LV_STATE_PRESSED   2u
#define LV_OBJ_FLAG_HIDDEN    1u
#define LV_OBJ_FLAG_CLICKABLE 2u
#define LV_EVENT_ALL            0u
#define LV_EVENT_RELEASED       4u

enum {
    LV_ALIGN_DEFAULT = 0, LV_ALIGN_TOP_LEFT, LV_ALIGN_TOP_MID, LV_ALIGN_TOP_RIGHT,
    LV_ALIGN_LEFT_MID, LV_ALIGN_CENTER, LV_ALIGN_RIGHT_MID,
    LV_ALIGN_BOTTOM_LEFT, LV_ALIGN_BOTTOM_MID, LV_ALIGN_BOTTOM_RIGHT
};
enum { LV_CHART_TYPE_NONE = -1, LV_CHART_TYPE_LINE = 0, LV_CHART_TYPE_BAR = 1,
       LV_CHART_TYPE_AREA = 2 };

void lv_init(void);
void lv_deinit(void);
lv_obj_t* lv_scr_act(void);
lm_ctx*   lm_lvgl_ctx(void);                  /* attached context            */
lv_obj_t* lm_lvgl_obj(lm_ctx* ctx, const char* id);  /* find wrapper by id   */
lm_node*  lv_obj_node(lv_obj_t* obj);                /* underlying DOM node */

lv_obj_t* lv_obj_create(lv_obj_t* parent);
void lv_obj_del(lv_obj_t* obj);
void lv_obj_clean(lv_obj_t* obj);
void lv_obj_set_pos(lv_obj_t* obj, lv_coord_t x, lv_coord_t y);
void lv_obj_set_x(lv_obj_t* obj, lv_coord_t x);
void lv_obj_set_y(lv_obj_t* obj, lv_coord_t y);
void lv_obj_set_size(lv_obj_t* obj, lv_coord_t w, lv_coord_t h);
void lv_obj_set_width(lv_obj_t* obj, lv_coord_t w);
void lv_obj_set_height(lv_obj_t* obj, lv_coord_t h);
void lv_obj_align(lv_obj_t* obj, int align, lv_coord_t x_ofs, lv_coord_t y_ofs);
void lv_obj_center(lv_obj_t* obj);
void lv_obj_add_flag(lv_obj_t* obj, uint32_t flag);
void lv_obj_clear_flag(lv_obj_t* obj, uint32_t flag);
int  lv_obj_has_flag(lv_obj_t* obj, uint32_t flag);
void lv_obj_add_state(lv_obj_t* obj, lv_state_t state);
void lv_obj_clear_state(lv_obj_t* obj, lv_state_t state);
int  lv_obj_has_state(lv_obj_t* obj, lv_state_t state);
void lv_obj_set_user_data(lv_obj_t* obj, void* data);
void* lv_obj_get_user_data(lv_obj_t* obj);
void lv_obj_add_event_cb(lv_obj_t* obj, lv_event_cb_t cb,
                         lv_event_code_t code, void* user_data);
int  lv_obj_get_child_cnt(lv_obj_t* obj);
lv_obj_t* lv_obj_get_child(lv_obj_t* obj, int i);
lv_obj_t* lv_obj_get_parent(lv_obj_t* obj);

lv_color_t lv_color_hex(uint32_t hex);
lv_color_t lv_color_make(uint8_t r, uint8_t g, uint8_t b);
void lv_obj_set_style_bg_color(lv_obj_t* obj, lv_color_t color, lv_style_selector_t sel);
void lv_obj_set_style_bg_opa(lv_obj_t* obj, uint8_t opa, lv_style_selector_t sel);
void lv_obj_set_style_text_color(lv_obj_t* obj, lv_color_t color, lv_style_selector_t sel);
void lv_obj_set_style_text_size(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_radius(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_pad_all(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_border_width(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_border_color(lv_obj_t* obj, lv_color_t color, lv_style_selector_t sel);

lv_obj_t* lv_label_create(lv_obj_t* parent);
void lv_label_set_text(lv_obj_t* obj, const char* text);
lv_obj_t* lv_btn_create(lv_obj_t* parent);
lv_obj_t* lv_bar_create(lv_obj_t* parent);
void lv_bar_set_value(lv_obj_t* obj, int32_t value, int anim);
void lv_bar_set_range(lv_obj_t* obj, int32_t min, int32_t max);
lv_obj_t* lv_slider_create(lv_obj_t* parent);
void lv_slider_set_value(lv_obj_t* obj, int32_t value, int anim);
void lv_slider_set_range(lv_obj_t* obj, int32_t min, int32_t max);
int32_t lv_slider_get_value(lv_obj_t* obj);
lv_obj_t* lv_switch_create(lv_obj_t* parent);
lv_obj_t* lv_chart_create(lv_obj_t* parent);
void lv_chart_set_type(lv_obj_t* obj, int type);
void lv_chart_set_range(lv_obj_t* obj, int axis, int32_t min, int32_t max);
void lv_chart_set_next_value(lv_obj_t* obj, int series, int32_t value);
void lv_chart_set_all_value(lv_obj_t* obj, int series, int32_t value);
void lv_chart_refresh(lv_obj_t* obj);

lv_obj_t* lv_event_get_target(lv_event_t* e);
lv_event_code_t lv_event_get_code(lv_event_t* e);
void* lv_event_get_user_data(lv_event_t* e);
void* lv_event_get_param(lv_event_t* e);
void  lv_event_stop_bubbling(lv_event_t* e);
void  lv_event_stop_processing(lv_event_t* e);
lv_obj_t* lv_event_get_current_target(lv_event_t* e);

/* -- extended object / event API ----------------------------------------- */
void lv_obj_align_to(lv_obj_t* obj, lv_obj_t* base, int align,
                     lv_coord_t x_ofs, lv_coord_t y_ofs);
void lv_obj_move_foreground(lv_obj_t* obj);
void lv_obj_move_background(lv_obj_t* obj);
void lv_obj_move_to_index(lv_obj_t* obj, int index);
int  lv_obj_get_index(lv_obj_t* obj);
void lv_obj_set_parent(lv_obj_t* obj, lv_obj_t* parent);
lv_obj_t* lv_obj_get_screen(lv_obj_t* obj);
lv_coord_t lv_obj_get_x(lv_obj_t* obj);
lv_coord_t lv_obj_get_y(lv_obj_t* obj);
lv_coord_t lv_obj_get_width(lv_obj_t* obj);
lv_coord_t lv_obj_get_height(lv_obj_t* obj);
void lv_obj_invalidate(lv_obj_t* obj);
void lv_obj_update_layout(lv_obj_t* obj);
void lv_obj_send_event(lv_obj_t* obj, lv_event_code_t code, void* param);
void lv_event_send(lv_obj_t* obj, lv_event_code_t code, void* param);
void lv_obj_remove_event_cb(lv_obj_t* obj, lv_event_cb_t cb);
void lv_obj_remove_event_cb_with_user_data(lv_obj_t* obj, lv_event_cb_t cb, void* user);
void lv_obj_add_event_cb_ex(lv_obj_t* obj, lv_event_cb_t cb,
                            lv_event_code_t code, void* user, void* filter);

/* -- extended styles ----------------------------------------------------- */
void lv_obj_set_style_shadow_width(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_shadow_color(lv_obj_t* obj, lv_color_t color, lv_style_selector_t sel);
void lv_obj_set_style_shadow_opa(lv_obj_t* obj, uint8_t opa, lv_style_selector_t sel);
void lv_obj_set_style_opa(lv_obj_t* obj, uint8_t opa, lv_style_selector_t sel);
void lv_obj_set_style_pad_top(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_pad_right(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_pad_bottom(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_pad_left(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_pad_row(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_pad_column(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_text_align(lv_obj_t* obj, int align, lv_style_selector_t sel);
void lv_obj_set_style_text_letter_space(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_outline_width(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_outline_color(lv_obj_t* obj, lv_color_t color, lv_style_selector_t sel);
void lv_obj_set_style_outline_opa(lv_obj_t* obj, uint8_t opa, lv_style_selector_t sel);
void lv_obj_set_style_bg_grad_color(lv_obj_t* obj, lv_color_t color, lv_style_selector_t sel);
void lv_obj_set_style_bg_grad_dir(lv_obj_t* obj, int dir, lv_style_selector_t sel);
void lv_obj_set_style_transform_angle(lv_obj_t* obj, lv_coord_t angle, lv_style_selector_t sel);
void lv_obj_set_style_transform_zoom(lv_obj_t* obj, lv_coord_t zoom, lv_style_selector_t sel);
void lv_obj_set_style_translate_x(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_translate_y(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_line_width(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_line_color(lv_obj_t* obj, lv_color_t color, lv_style_selector_t sel);
void lv_obj_set_style_arc_width(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_set_style_arc_color(lv_obj_t* obj, lv_color_t color, lv_style_selector_t sel);
void lv_obj_set_style_bg_main_stop(lv_obj_t* obj, uint32_t v, lv_style_selector_t sel);
void lv_obj_set_style_bg_grad_stop(lv_obj_t* obj, uint32_t v, lv_style_selector_t sel);
void lv_obj_set_style_border_opa(lv_obj_t* obj, uint8_t opa, lv_style_selector_t sel);
void lv_obj_set_style_border_side(lv_obj_t* obj, int side, lv_style_selector_t sel);
void lv_obj_set_style_radius_local(lv_obj_t* obj, lv_coord_t px, lv_style_selector_t sel);
void lv_obj_add_style(lv_obj_t* obj, void* style, lv_style_selector_t sel);
void lv_obj_remove_style_all(lv_obj_t* obj);
void lv_obj_remove_style(lv_obj_t* obj, void* style, lv_style_selector_t sel);

/* -- extra widgets ------------------------------------------------------- */
lv_obj_t* lv_checkbox_create(lv_obj_t* parent);
void lv_checkbox_set_text(lv_obj_t* obj, const char* text);
void lv_checkbox_set_text_static(lv_obj_t* obj, const char* text);
const char* lv_checkbox_get_text(lv_obj_t* obj);

lv_obj_t* lv_textarea_create(lv_obj_t* parent);
void lv_textarea_set_text(lv_obj_t* obj, const char* text);
const char* lv_textarea_get_text(lv_obj_t* obj);
void lv_textarea_add_char(lv_obj_t* obj, uint32_t c);
void lv_textarea_add_text(lv_obj_t* obj, const char* text);
void lv_textarea_set_placeholder_text(lv_obj_t* obj, const char* text);
void lv_textarea_set_password_mode(lv_obj_t* obj, int en);
void lv_textarea_set_one_line(lv_obj_t* obj, int en);
void lv_textarea_set_max_length(lv_obj_t* obj, uint32_t len);
void lv_textarea_set_cursor_pos(lv_obj_t* obj, int32_t pos);
int32_t lv_textarea_get_cursor_pos(lv_obj_t* obj);

lv_obj_t* lv_dropdown_create(lv_obj_t* parent);
void lv_dropdown_set_options(lv_obj_t* obj, const char* options);
void lv_dropdown_clear_options(lv_obj_t* obj);
void lv_dropdown_set_selected(lv_obj_t* obj, uint16_t sel);
uint16_t lv_dropdown_get_selected(lv_obj_t* obj);
const char* lv_dropdown_get_options(lv_obj_t* obj);
void lv_dropdown_open(lv_obj_t* obj);
void lv_dropdown_close(lv_obj_t* obj);
lv_obj_t* lv_roller_create(lv_obj_t* parent);
void lv_roller_set_options(lv_obj_t* obj, const char* options, int mode);
void lv_roller_set_selected(lv_obj_t* obj, uint16_t sel, int anim);
uint16_t lv_roller_get_selected(lv_obj_t* obj);

lv_obj_t* lv_arc_create(lv_obj_t* parent);
void lv_arc_set_value(lv_obj_t* obj, int16_t value);
int16_t lv_arc_get_value(lv_obj_t* obj);
void lv_arc_set_range(lv_obj_t* obj, int16_t min, int16_t max);
void lv_arc_set_bg_angles(lv_obj_t* obj, uint16_t start, uint16_t end);
void lv_arc_set_angles(lv_obj_t* obj, uint16_t start, uint16_t end);
void lv_arc_set_rotation(lv_obj_t* obj, uint16_t rotation);
lv_obj_t* lv_spinner_create(lv_obj_t* parent, uint32_t time, uint32_t arc_length);
lv_obj_t* lv_meter_create(lv_obj_t* parent);
void lv_meter_set_scale_range(lv_obj_t* obj, void* scale, int32_t min,
                              int32_t max, uint32_t angle_range, uint32_t rotation);
void* lv_meter_add_scale(lv_obj_t* obj);
void lv_meter_set_scale_ticks(lv_obj_t* obj, void* scale, uint32_t cnt,
                              uint32_t width, uint32_t len, lv_color_t color);
void lv_meter_set_scale_major_ticks(lv_obj_t* obj, void* scale, uint32_t nth,
                                    uint32_t width, uint32_t len,
                                    lv_color_t color, int32_t label_gap);
void* lv_meter_add_needle_line(lv_obj_t* obj, void* scale, uint32_t width,
                               lv_color_t color, int32_t r_mod);
void lv_meter_set_indicator_value(lv_obj_t* obj, void* indic, int32_t value);

lv_obj_t* lv_led_create(lv_obj_t* parent);
void lv_led_set_color(lv_obj_t* obj, lv_color_t color);
void lv_led_set_brightness(lv_obj_t* obj, uint8_t bright);
void lv_led_on(lv_obj_t* obj);
void lv_led_off(lv_obj_t* obj);
void lv_led_toggle(lv_obj_t* obj);

lv_obj_t* lv_line_create(lv_obj_t* parent);
void lv_line_set_points(lv_obj_t* obj, const lv_point_t points[], uint16_t cnt);
void lv_line_set_y_invert(lv_obj_t* obj, int en);
lv_obj_t* lv_list_create(lv_obj_t* parent);
lv_obj_t* lv_list_add_text(lv_obj_t* list, const char* text);
lv_obj_t* lv_list_add_btn(lv_obj_t* list, const char* icon, const char* text);
lv_obj_t* lv_img_create(lv_obj_t* parent);
/* Simple raster descriptor accepted by lv_img_set_src: RGBA8888 rows. */
typedef struct {
    uint32_t w, h;
    const uint32_t* data;
} lv_img_dsc_t;
void lv_img_set_src(lv_obj_t* obj, const void* src);
int lv_img_set_qoi(lv_obj_t* obj, const void* data, size_t len);
void lv_img_set_zoom(lv_obj_t* obj, uint16_t zoom);
void lv_img_set_angle(lv_obj_t* obj, int16_t angle);
lv_obj_t* lv_keyboard_create(lv_obj_t* parent);
void lv_keyboard_set_textarea(lv_obj_t* kb, lv_obj_t* ta);
lv_obj_t* lv_keyboard_get_textarea(lv_obj_t* kb);
#define LV_KEYBOARD_MODE_TEXT_LOWER 0
#define LV_KEYBOARD_MODE_TEXT_UPPER 1
#define LV_KEYBOARD_MODE_NUMBER     2
void lv_keyboard_set_mode(lv_obj_t* kb, int mode);
lv_obj_t* lv_table_create(lv_obj_t* parent);
void lv_table_set_cell_value(lv_obj_t* obj, uint16_t row, uint16_t col, const char* txt);
const char* lv_table_get_cell_value(lv_obj_t* obj, uint16_t row, uint16_t col);
void lv_table_set_row_cnt(lv_obj_t* obj, uint16_t cnt);
void lv_table_set_col_cnt(lv_obj_t* obj, uint16_t cnt);
void lv_table_set_col_width(lv_obj_t* obj, uint16_t col, lv_coord_t w);
lv_obj_t* lv_btnmatrix_create(lv_obj_t* parent);
void lv_btnmatrix_set_map(lv_obj_t* obj, const char* const map[]);
uint16_t lv_btnmatrix_get_selected_btn(lv_obj_t* obj);
const char* lv_btnmatrix_get_btn_text(lv_obj_t* obj, uint16_t btn);

/* -- chart series / config ----------------------------------------------- */
typedef struct { int dummy; } lv_chart_series_t;
lv_chart_series_t* lv_chart_add_series(lv_obj_t* obj, lv_color_t color, int axis);
void lv_chart_remove_series(lv_obj_t* obj, lv_chart_series_t* series);
void lv_chart_set_point_count(lv_obj_t* obj, uint16_t cnt);
void lv_chart_set_div_line_count(lv_obj_t* obj, uint8_t hdiv, uint8_t vdiv);
void lv_chart_set_update_mode(lv_obj_t* obj, int mode);
void lv_chart_set_series_color(lv_obj_t* obj, lv_chart_series_t* series, lv_color_t color);

/* -- tick, timers, animations -------------------------------------------- */
typedef struct lv_timer_t lv_timer_t;
typedef void (*lv_timer_cb_t)(lv_timer_t*);
typedef struct lv_anim_s lv_anim_t;
typedef void (*lv_anim_exec_xcb_t)(void* var, int32_t value);
typedef void (*lv_anim_ready_cb_t)(lv_anim_t* a);
typedef int32_t (*lv_anim_path_cb_t)(const lv_anim_t* a);

void lv_tick_inc(uint32_t ms);
uint32_t lv_tick_get(void);
uint32_t lv_tick_elaps(uint32_t prev);
lv_timer_t* lv_timer_create(lv_timer_cb_t cb, uint32_t period, void* user_data);
void lv_timer_del(lv_timer_t* t);
void lv_timer_set_period(lv_timer_t* t, uint32_t period);
void lv_timer_ready(lv_timer_t* t);
void lv_timer_pause(lv_timer_t* t);
void lv_timer_resume(lv_timer_t* t);
void* lv_timer_get_user_data(lv_timer_t* t);
uint32_t lv_timer_handler(void);
void lv_task_handler(void);

void lv_anim_init(lv_anim_t* a);
void lv_anim_set_var(lv_anim_t* a, void* var);
void lv_anim_set_exec_cb(lv_anim_t* a, lv_anim_exec_xcb_t cb);
void lv_anim_set_values(lv_anim_t* a, int32_t start, int32_t end);
void lv_anim_set_time(lv_anim_t* a, uint32_t time);
void lv_anim_set_delay(lv_anim_t* a, uint32_t delay);
void lv_anim_set_playback_time(lv_anim_t* a, uint32_t time);
void lv_anim_set_repeat_count(lv_anim_t* a, uint32_t cnt);
void lv_anim_set_path_cb(lv_anim_t* a, lv_anim_path_cb_t cb);
void lv_anim_set_ready_cb(lv_anim_t* a, lv_anim_ready_cb_t cb);
void* lv_anim_start(lv_anim_t* a);
void lv_anim_del(void* var, lv_anim_exec_xcb_t cb);
void lv_anim_del_all(void);
uint16_t lv_anim_count_running(void);
int32_t lv_anim_path_linear(const lv_anim_t* a);
int32_t lv_anim_path_ease_in(const lv_anim_t* a);
int32_t lv_anim_path_ease_out(const lv_anim_t* a);
int32_t lv_anim_path_ease_in_out(const lv_anim_t* a);
int32_t lv_anim_path_overshoot(const lv_anim_t* a);
int32_t lv_anim_path_bounce(const lv_anim_t* a);
int32_t lv_anim_path_step(const lv_anim_t* a);

/* -- display / input / group / font / theme stubs ------------------------ */
typedef struct lv_disp_t lv_disp_t;
typedef struct lv_indev_t lv_indev_t;
typedef struct lv_group_t lv_group_t;
typedef struct { void* buf1; void* buf2; uint32_t size; } lv_disp_draw_buf_t;
typedef struct lv_disp_drv_t {
    void (*flush_cb)(struct lv_disp_drv_t* drv, const lv_area_t* area, uint8_t* px);
    void* user_data;
    uint32_t hor_res, ver_res;
} lv_disp_drv_t;
typedef struct lv_indev_drv_t {
    uint8_t type;
    void (*read_cb)(struct lv_indev_drv_t* drv, lv_indev_t* data);
    void* user_data;
} lv_indev_drv_t;
typedef struct { int dummy; } lv_font_t;
typedef struct {
    uint32_t bg_rgb, txt_rgb, border_rgb;
    int16_t  radius, pad_all, border_w;
    uint8_t  bg_opa;
    uint8_t  has_bg, has_txt, has_border, has_radius, has_pad, has_bw;
} lv_style_t;
typedef struct lv_theme_t lv_theme_t;

void lv_disp_draw_buf_init(lv_disp_draw_buf_t* buf, void* b1, void* b2, uint32_t size);
void lv_disp_drv_init(lv_disp_drv_t* drv);
lv_disp_t* lv_disp_drv_register(lv_disp_drv_t* drv);
void lv_disp_flush_ready(lv_disp_drv_t* drv);
lv_disp_t* lv_disp_get_default(void);
void lv_disp_set_default(lv_disp_t* disp);
lv_coord_t lv_disp_get_hor_res(lv_disp_t* disp);
lv_coord_t lv_disp_get_ver_res(lv_disp_t* disp);
void lv_refr_now(lv_disp_t* disp);
void lv_indev_drv_init(lv_indev_drv_t* drv);
lv_indev_t* lv_indev_drv_register(lv_indev_drv_t* drv);
uint8_t lv_indev_get_type(lv_indev_t* indev);
void lv_indev_get_point(lv_indev_t* indev, lv_point_t* p);
void lv_indev_set_group(lv_indev_t* indev, lv_group_t* group);
void lv_indev_wait_release(lv_indev_t* indev);
lv_group_t* lv_group_create(void);
void lv_group_del(lv_group_t* group);
void lv_group_add_obj(lv_group_t* group, lv_obj_t* obj);
void lv_group_remove_obj(lv_obj_t* obj);
void lv_group_focus_obj(lv_obj_t* obj);
lv_obj_t* lv_group_get_focused(lv_group_t* group);

void lv_style_init(lv_style_t* style);
void lv_style_reset(lv_style_t* style);
void lv_style_set_bg_color(lv_style_t* style, lv_color_t color);
void lv_style_set_bg_opa(lv_style_t* style, uint8_t opa);
void lv_style_set_text_color(lv_style_t* style, lv_color_t color);
void lv_style_set_radius(lv_style_t* style, lv_coord_t px);
void lv_style_set_pad_all(lv_style_t* style, lv_coord_t px);
void lv_style_set_border_width(lv_style_t* style, lv_coord_t px);
void lv_style_set_border_color(lv_style_t* style, lv_color_t color);
lv_theme_t* lv_theme_default_init(lv_disp_t* disp, lv_color_t color_primary,
                                  lv_color_t color_secondary, int dark,
                                  const lv_font_t* font);
void lv_disp_set_theme(lv_disp_t* disp, lv_theme_t* th);
const lv_font_t* lv_font_default(void);
lv_coord_t lv_font_get_line_height(const lv_font_t* font);

void* lv_mem_alloc(size_t size);
void  lv_mem_free(void* p);
void* lv_mem_realloc(void* p, size_t size);
void  lv_mem_init(void);
void  lv_mem_deinit(void);
void lv_log_register_print_cb(void* cb);
uint8_t lv_version_major(void);
uint8_t lv_version_minor(void);
uint8_t lv_version_patch(void);

lv_obj_t* lv_obj_get_focused_obj(void);
lv_obj_t* lv_obj_get_active_screen(void);

/* extra states / flags / events / aligns (LVGL v8 values) */
#define LV_STATE_DISABLED   4u
#define LV_STATE_FOCUSED    8u
#define LV_STATE_EDITED     16u
#define LV_STATE_HOVERED    32u
#define LV_OBJ_FLAG_SCROLLABLE       4u
#define LV_OBJ_FLAG_CLICK_FOCUSABLE  8u
#define LV_OBJ_FLAG_IGNORE_LAYOUT    16u
#define LV_OBJ_FLAG_FLOATING         32u
#define LV_OBJ_FLAG_OVERFLOW_VISIBLE 64u
#define LV_OBJ_FLAG_EVENT_BUBBLE     128u
#define LV_EVENT_PRESSED        3u
#define LV_EVENT_PRESS_LOST     4u
#define LV_EVENT_SHORT_CLICKED  5u
#define LV_EVENT_LONG_PRESSED   6u
#define LV_EVENT_CLICKED        1u
#define LV_EVENT_VALUE_CHANGED  2u
#define LV_EVENT_READY          8u
#define LV_EVENT_CANCEL         9u
#define LV_EVENT_DELETE         10u
#define LV_EVENT_SCROLL         11u
#define LV_EVENT_SCROLL_BEGIN   12u
#define LV_EVENT_SCROLL_END     13u
#define LV_EVENT_FOCUSED        14u
#define LV_EVENT_DEFOCUSED      15u
#define LV_EVENT_DRAW_MAIN      16u
#define LV_EVENT_SIZE_CHANGED   17u
#define LV_EVENT_STYLE_CHANGED  18u
#define LV_ALIGN_OUT_TOP_LEFT 10
#define LV_ALIGN_OUT_TOP_MID 11
#define LV_ALIGN_OUT_TOP_RIGHT 12
#define LV_ALIGN_OUT_BOTTOM_LEFT 13
#define LV_ALIGN_OUT_BOTTOM_MID 14
#define LV_ALIGN_OUT_BOTTOM_RIGHT 15
#define LV_ALIGN_OUT_LEFT_TOP 16
#define LV_ALIGN_OUT_LEFT_MID 17
#define LV_ALIGN_OUT_LEFT_BOTTOM 18
#define LV_ALIGN_OUT_RIGHT_TOP 19
#define LV_ALIGN_OUT_RIGHT_MID 20
#define LV_ALIGN_OUT_RIGHT_BOTTOM 21
#define lv_pct(x) ((lv_coord_t)(x))
#define LV_SIZE_CONTENT ((lv_coord_t)0x7fff)
#define LV_RADIUS_CIRCLE ((lv_coord_t)0x7fff)
#define LV_OPA_TRANSP 0u
#define LV_OPA_10 25u
#define LV_OPA_20 51u
#define LV_OPA_30 76u
#define LV_OPA_40 102u
#define LV_OPA_50 127u
#define LV_OPA_60 153u
#define LV_OPA_70 178u
#define LV_OPA_80 204u
#define LV_OPA_90 229u
#define LV_OPA_COVER 255u
#define LV_GRAD_DIR_NONE 0
#define LV_GRAD_DIR_VER 1
#define LV_GRAD_DIR_HOR 2
#define LV_CHART_UPDATE_MODE_SHIFT 0
#define LV_CHART_UPDATE_MODE_CIRCULAR 1
#define LV_BORDER_SIDE_FULL 0x0f
#define LV_TEXT_ALIGN_LEFT 0
#define LV_TEXT_ALIGN_CENTER 1
#define LV_TEXT_ALIGN_RIGHT 2
#define LV_ANIM_OFF 0
#define LV_ANIM_ON 1

#endif /* LM_LVGL_COMPAT */



LM_NS_END

#endif /* LANDMANLES_LM_LVGL_H */
