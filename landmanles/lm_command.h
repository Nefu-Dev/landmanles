#ifndef LANDMANLES_LM_COMMAND_H
#define LANDMANLES_LM_COMMAND_H

#include "lm_core.h"

LM_NS_BEGIN

/* ---- Mini command runner (LVGL / foreign toolkit scripting) -------------
 * Execute semicolon separated statements.  Two kinds of commands exist:
 *
 *  1. Built-in LVGL-style widget commands, applied to the context selected by
 *     lm_lvgl_target(ui):
 *       text(id,"..")   value(id,"..")   attr(id,name,value)  style(id,"css")
 *       pos(id,x,y)     size(id,w,h)     show(id)  hide(id)   del(id)
 *       addclass(id,cls)  rmclass(id,cls)
 *     LVGL spellings also work: lv_label_set_text, lv_textarea_set_text,
 *     lv_obj_set_pos, lv_obj_set_size, lv_obj_set_attr, lv_obj_set_style,
 *     lv_obj_add_flag(id,hidden), lv_obj_clear_flag(id,hidden), lv_obj_del,
 *     lv_obj_add_class, lv_obj_remove_class.
 *
 *  2. User handlers bound by name:
 *       lm_cmd_bind("fan_on", my_fan_on, NULL);
 *
 *     lm_lvgl_target(ui);
 *     lm_lvgl_run("text(clock,\"12:30\");pos(badge,20,8);hide(old);fan_on();");
 *
 * Arguments are text (one outer quote pair stripped); the handler parses them.
 * No compiler, JIT or libc is involved. */
#ifndef LM_MAX_COMMANDS
#define LM_MAX_COMMANDS 16
#endif
typedef void (*lm_cmd_fn)(const char* args, void* user);
int lm_cmd_bind(const char* name, lm_cmd_fn fn, void* user);
int lm_cmd_unbind(const char* name);
void lm_lvgl_target(lm_ctx* ctx);      /* context used by built-in commands */
lm_ctx* lm_lvgl_target_ctx(void);
int lm_lvgl_run(const char* script);   /* returns executed statement count */


LM_NS_END

#endif /* LANDMANLES_LM_COMMAND_H */
