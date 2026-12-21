#ifndef __UI_THEME_H__
#define __UI_THEME_H__

#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

lv_color_t ui_color_bg(void);
lv_color_t ui_color_panel(void);
lv_color_t ui_color_accent(void);
lv_color_t ui_color_blue(void);
lv_color_t ui_color_warn(void);
lv_color_t ui_color_ok(void);
lv_color_t ui_color_text(void);
lv_color_t ui_color_muted(void);

const lv_font_t *ui_font_label(void);
const lv_font_t *ui_font_body(void);
const lv_font_t *ui_font_title(void);
const lv_font_t *ui_font_value(void);
const lv_font_t *ui_font_hero(void);

void ui_apply_panel_style(lv_obj_t *obj);
void ui_apply_label_style(
    lv_obj_t *label,
    const lv_font_t *font,
    lv_color_t color,
    lv_text_align_t align);

lv_obj_t *ui_create_decorative_ring(lv_obj_t *parent);

#ifdef __cplusplus
}
#endif

#endif
