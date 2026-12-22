#pragma once

#include "lvgl.h"
#include "mc_data.h"

#define HUD_DIM 0x43546A
#define HUD_GOLD 0xFFBD52
#define HUD_GREEN 0xABED56
#define HUD_BLUE 0x59D9FF

lv_obj_t *hud_page(int index, lv_obj_t *parent, lv_event_cb_t draw);
lv_obj_t *hud_label(lv_obj_t *root, int x, int y, const lv_font_t *font, unsigned color);
void hud_rect(lv_layer_t *layer, int x, int y, int width, int height, unsigned color);
void hud_icon_fill(lv_layer_t *layer, int x, int y, int scale, const char *pixels,
                   unsigned color, int fill, bool from_right);
static inline void hud_icon(lv_layer_t *layer, int x, int y, int scale, const char *pixels,
                            unsigned color, int fill)
{
    hud_icon_fill(layer, x, y, scale, pixels, color, fill, false);
}
void hud_meter(lv_layer_t *layer, int x, int y, int width, int height,
               mc_data_value_t value, int maximum, unsigned color);
