#ifndef __UI_COMMON_H__
#define __UI_COMMON_H__

#include <stddef.h>

#include "lvgl.h"
#include "mc_data.h"

#ifdef __cplusplus
extern "C" {
#endif

#define UI_SCREEN_W             360
#define UI_SCREEN_H             360
#define UI_SAFE_X               54
#define UI_CONTENT_Y            70
#define UI_CONTENT_W            252
#define UI_CONTENT_H            232
#define UI_ROW_H                18
#define UI_ROW_GAP              1
#define UI_ICON_W               16

typedef struct
{
    lv_obj_t *root;
    lv_obj_t *content;
    lv_obj_t *title_label;
    lv_obj_t *index_label;
} ui_page_t;

typedef struct
{
    lv_obj_t *row;
    lv_obj_t *icon_slot;
    lv_obj_t *name_label;
    lv_obj_t *value_label;
} ui_data_row_t;

typedef struct
{
    lv_obj_t *root;
    lv_obj_t *icon_slot;
    lv_obj_t *name_label;
    lv_obj_t *value_label;
} ui_mini_card_t;

typedef struct
{
    lv_obj_t *arc;
    lv_obj_t *value_label;
    lv_obj_t *unit_label;
} ui_ring_gauge_t;

void ui_page_create(
    ui_page_t *page,
    lv_obj_t *parent,
    const char *title,
    const char *index_text);

void ui_data_row_create(
    ui_data_row_t *row,
    lv_obj_t *parent,
    const char *name,
    lv_coord_t y);

void ui_data_row_set_value(
    ui_data_row_t *row,
    const char *value);

void ui_data_row_set_value_color(
    ui_data_row_t *row,
    const char *value,
    lv_color_t color);

void ui_mini_card_create(
    ui_mini_card_t *card,
    lv_obj_t *parent,
    lv_coord_t x,
    lv_coord_t y,
    lv_coord_t w,
    lv_coord_t h,
    const char *name);

void ui_mini_card_set_value(
    ui_mini_card_t *card,
    const char *value);

void ui_ring_gauge_create(
    ui_ring_gauge_t *gauge,
    lv_obj_t *parent,
    lv_coord_t x,
    lv_coord_t y,
    lv_coord_t size,
    lv_coord_t width,
    const char *unit_text);

void ui_ring_gauge_update(
    ui_ring_gauge_t *gauge,
    const char *value_text,
    int32_t value,
    int32_t min,
    int32_t max);

void ui_label_set_text_if_changed(
    lv_obj_t *label,
    const char *text);

void ui_format_i32(
    char *buffer,
    size_t size,
    const mc_data_value_t *value);

#ifdef __cplusplus
}
#endif

#endif
