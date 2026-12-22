#include "ui_common.h"

#include <stdio.h>
#include <string.h>

#include "mc_data.h"
#include "ui_theme.h"

void ui_label_set_text_if_changed(
    lv_obj_t *label,
    const char *text)
{
    if (label == NULL || text == NULL)
    {
        return;
    }

    const char *old_text = lv_label_get_text(label);
    if (old_text == NULL || strcmp(old_text, text) != 0)
    {
        lv_label_set_text(label, text);
    }
}

void ui_format_i32(
    char *buffer,
    size_t size,
    const mc_data_value_t *value)
{
    if (buffer == NULL || size == 0)
    {
        return;
    }

    if (value == NULL || !value->valid)
    {
        snprintf(buffer, size, "--");
    }
    else
    {
        snprintf(buffer, size, "%ld", (long)value->value);
    }
}

void ui_page_create(
    ui_page_t *page,
    lv_obj_t *parent,
    const char *title,
    const char *index_text)
{
    if (page == NULL || parent == NULL)
    {
        return;
    }

    page->root = lv_obj_create(parent);
    lv_obj_set_pos(page->root, 0, 0);
    lv_obj_set_size(page->root, UI_SCREEN_W, UI_SCREEN_H);
    lv_obj_set_style_bg_color(page->root, ui_color_bg(), 0);
    lv_obj_set_style_bg_opa(page->root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(page->root, 0, 0);
    lv_obj_set_style_radius(page->root, 0, 0);
    lv_obj_set_style_pad_all(page->root, 0, 0);
    lv_obj_set_scrollable(page->root, false);

    ui_create_decorative_ring(page->root);

    page->title_label = lv_label_create(page->root);
    lv_obj_set_pos(page->title_label, 60, 17);
    lv_obj_set_size(page->title_label, 240, 24);
    ui_apply_label_style(
        page->title_label,
        ui_font_title(),
        ui_color_accent(),
        LV_TEXT_ALIGN_CENTER);
    lv_obj_set_style_text_letter_space(page->title_label, 2, 0);
    lv_label_set_text(page->title_label, title != NULL ? title : "");

    page->index_label = lv_label_create(page->root);
    lv_obj_set_pos(page->index_label, 130, 42);
    lv_obj_set_size(page->index_label, 100, 18);
    ui_apply_label_style(
        page->index_label,
        ui_font_label(),
        ui_color_muted(),
        LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(page->index_label, index_text != NULL ? index_text : "");

    page->content = lv_obj_create(page->root);
    lv_obj_set_pos(page->content, 0, 0);
    lv_obj_set_size(page->content, UI_SCREEN_W, UI_SCREEN_H);
    lv_obj_set_style_bg_opa(page->content, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(page->content, 0, 0);
    lv_obj_set_style_radius(page->content, 0, 0);
    lv_obj_set_style_pad_all(page->content, 0, 0);
    lv_obj_set_scrollable(page->content, false);
}

void ui_data_row_create(
    ui_data_row_t *row,
    lv_obj_t *parent,
    const char *name,
    lv_coord_t y)
{
    if (row == NULL || parent == NULL)
    {
        return;
    }

    row->row = lv_obj_create(parent);
    lv_obj_set_pos(row->row, 0, y);
    lv_obj_set_size(row->row, UI_CONTENT_W, UI_ROW_H);
    ui_apply_panel_style(row->row);
    lv_obj_set_style_bg_opa(row->row, LV_OPA_50, 0);
    lv_obj_set_style_radius(row->row, 7, 0);

    row->icon_slot = lv_obj_create(row->row);
    lv_obj_set_pos(row->icon_slot, 1, 1);
    lv_obj_set_size(row->icon_slot, UI_ICON_W, UI_ICON_W);
    lv_obj_set_style_bg_opa(row->icon_slot, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(row->icon_slot, 0, 0);
    lv_obj_set_style_radius(row->icon_slot, 0, 0);
    lv_obj_set_style_pad_all(row->icon_slot, 0, 0);
    lv_obj_set_scrollable(row->icon_slot, false);

    row->name_label = lv_label_create(row->row);
    lv_obj_set_pos(row->name_label, 24, 1);
    lv_obj_set_width(row->name_label, 100);
    ui_apply_label_style(
        row->name_label,
        ui_font_label(),
        ui_color_muted(),
        LV_TEXT_ALIGN_LEFT);
    lv_label_set_long_mode(row->name_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(row->name_label, name != NULL ? name : "");

    row->value_label = lv_label_create(row->row);
    lv_obj_set_pos(row->value_label, 128, 0);
    lv_obj_set_size(row->value_label, 120, 18);
    ui_apply_label_style(
        row->value_label,
        ui_font_body(),
        ui_color_text(),
        LV_TEXT_ALIGN_RIGHT);
    lv_label_set_long_mode(row->value_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(row->value_label, "--");
}

void ui_data_row_set_value(
    ui_data_row_t *row,
    const char *value)
{
    ui_data_row_set_value_color(row, value, ui_color_text());
}

void ui_data_row_set_value_color(
    ui_data_row_t *row,
    const char *value,
    lv_color_t color)
{
    if (row == NULL || row->value_label == NULL)
    {
        return;
    }

    ui_label_set_text_if_changed(
        row->value_label,
        value != NULL ? value : "--");
    lv_obj_set_style_text_color(row->value_label, color, 0);
}

void ui_mini_card_create(
    ui_mini_card_t *card,
    lv_obj_t *parent,
    lv_coord_t x,
    lv_coord_t y,
    lv_coord_t w,
    lv_coord_t h,
    const char *name)
{
    if (card == NULL || parent == NULL)
    {
        return;
    }

    card->root = lv_obj_create(parent);
    lv_obj_set_pos(card->root, x, y);
    lv_obj_set_size(card->root, w, h);
    ui_apply_panel_style(card->root);
    lv_obj_set_style_bg_opa(card->root, LV_OPA_60, 0);
    lv_obj_set_style_radius(card->root, 9, 0);

    card->icon_slot = lv_obj_create(card->root);
    lv_obj_set_pos(card->icon_slot, 5, 5);
    lv_obj_set_size(card->icon_slot, 16, 16);
    lv_obj_set_style_bg_opa(card->icon_slot, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(card->icon_slot, 0, 0);
    lv_obj_set_style_radius(card->icon_slot, 0, 0);
    lv_obj_set_style_pad_all(card->icon_slot, 0, 0);
    lv_obj_set_scrollable(card->icon_slot, false);

    card->name_label = lv_label_create(card->root);
    lv_obj_set_pos(card->name_label, 24, 6);
    lv_obj_set_size(card->name_label, w - 28, 16);
    ui_apply_label_style(
        card->name_label,
        ui_font_label(),
        ui_color_muted(),
        LV_TEXT_ALIGN_LEFT);
    lv_label_set_long_mode(card->name_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(card->name_label, name != NULL ? name : "");

    card->value_label = lv_label_create(card->root);
    lv_obj_set_pos(card->value_label, 5, 28);
    lv_obj_set_size(card->value_label, w - 10, 22);
    ui_apply_label_style(
        card->value_label,
        ui_font_value(),
        ui_color_accent(),
        LV_TEXT_ALIGN_CENTER);
    lv_label_set_long_mode(card->value_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(card->value_label, "--");
}

void ui_mini_card_set_value(
    ui_mini_card_t *card,
    const char *value)
{
    if (card == NULL || card->value_label == NULL)
    {
        return;
    }

    ui_label_set_text_if_changed(
        card->value_label,
        value != NULL ? value : "--");
}

void ui_ring_gauge_create(
    ui_ring_gauge_t *gauge,
    lv_obj_t *parent,
    lv_coord_t x,
    lv_coord_t y,
    lv_coord_t size,
    lv_coord_t width,
    const char *unit_text)
{
    if (gauge == NULL || parent == NULL)
    {
        return;
    }

    gauge->arc = lv_arc_create(parent);
    lv_obj_set_pos(gauge->arc, x, y);
    lv_obj_set_size(gauge->arc, size, size);
    lv_obj_set_style_bg_opa(gauge->arc, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(gauge->arc, 0, 0);
    lv_obj_set_style_arc_width(gauge->arc, width, LV_PART_MAIN);
    lv_obj_set_style_arc_width(gauge->arc, width, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(gauge->arc, ui_color_panel(), LV_PART_MAIN);
    lv_obj_set_style_arc_color(gauge->arc, ui_color_accent(), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(gauge->arc, true, LV_PART_INDICATOR);
    lv_arc_set_bg_angles(gauge->arc, 0, 360);
    lv_arc_set_angles(gauge->arc, 0, 360);
    lv_arc_set_range(gauge->arc, 0, 100);
    lv_arc_set_value(gauge->arc, 0);

    gauge->value_label = lv_label_create(parent);
    lv_obj_set_pos(gauge->value_label, x + size / 2 - 70, y + size / 2 - 20);
    lv_obj_set_size(gauge->value_label, 140, 36);
    ui_apply_label_style(
        gauge->value_label,
        ui_font_hero(),
        ui_color_text(),
        LV_TEXT_ALIGN_CENTER);
    lv_label_set_long_mode(gauge->value_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(gauge->value_label, "--");

    gauge->unit_label = lv_label_create(parent);
    lv_obj_set_pos(gauge->unit_label, x + size / 2 - 70, y + size / 2 + 14);
    lv_obj_set_size(gauge->unit_label, 140, 18);
    ui_apply_label_style(
        gauge->unit_label,
        ui_font_label(),
        ui_color_muted(),
        LV_TEXT_ALIGN_CENTER);
    lv_obj_set_style_text_letter_space(gauge->unit_label, 1, 0);
    lv_label_set_text(gauge->unit_label, unit_text != NULL ? unit_text : "");
}

void ui_ring_gauge_update(
    ui_ring_gauge_t *gauge,
    const char *value_text,
    int32_t value,
    int32_t min,
    int32_t max)
{
    if (gauge == NULL)
    {
        return;
    }

    if (max <= min)
    {
        max = min + 1;
    }

    lv_arc_set_range(gauge->arc, min, max);
    if (value < min)
    {
        value = min;
    }
    else if (value > max)
    {
        value = max;
    }
    lv_arc_set_value(gauge->arc, value);

    ui_label_set_text_if_changed(
        gauge->value_label,
        value_text != NULL ? value_text : "--");
}

#include "ui_hud.h"

lv_obj_t *hud_label(lv_obj_t *root, int x, int y, const lv_font_t *font, unsigned color)
{
    lv_obj_t *label = lv_label_create(root);
    ui_apply_label_style(label, font, lv_color_hex(color), LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(label, "");
    lv_obj_align(label, LV_ALIGN_CENTER, x - 180, y - 180);
    return label;
}

lv_obj_t *hud_page(int index, lv_obj_t *parent, lv_event_cb_t draw)
{
    lv_obj_t *root = lv_obj_create(parent);
    lv_obj_remove_style_all(root);
    lv_obj_set_size(root, UI_SCREEN_W, UI_SCREEN_H);
    lv_obj_set_scrollable(root, false);
    lv_obj_add_event_cb(root, draw, LV_EVENT_DRAW_MAIN, NULL);
    ui_create_decorative_ring(root);
    for (int i = 0; i < 3; i++)
    {
        lv_obj_t *dot = lv_obj_create(root);
        lv_obj_remove_style_all(dot);
        lv_obj_set_size(dot, i == index ? 16 : 6, 6);
        lv_obj_align(dot, LV_ALIGN_TOP_MID, (i - 1) * 20, 321);
        lv_obj_set_style_bg_color(dot, lv_color_hex(i == index ? HUD_BLUE : HUD_DIM), 0);
        lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    }
    return root;
}

void hud_rect(lv_layer_t *layer, int x, int y, int width, int height, unsigned color)
{
    if (width <= 0 || height <= 0) return;
    lv_area_t area = {x, y, x + width - 1, y + height - 1};
    lv_draw_rect_dsc_t rect;
    lv_draw_rect_dsc_init(&rect);
    rect.bg_color = lv_color_hex(color);
    lv_draw_rect(layer, &rect, &area);
}

void hud_icon_fill(lv_layer_t *layer, int x, int y, int scale, const char *pixels,
                   unsigned color, int fill, bool from_right)
{
    // 九列图标的中间一列始终保留在亮的一侧。
    const int split = from_right ? 4 : 5;
    for (int row = 0; *pixels; row++, pixels += 9)
    {
        for (int col = 0; col < 9;)
        {
            int start = col;
            char pixel = pixels[col++];
            while (col < 9 && pixels[col] == pixel && col != split) col++;
            if (pixel == '.') continue;
            unsigned tint = color;
            if (fill <= 0 || (fill == 1 && (from_right ? start < split : start >= split))) tint = HUD_DIM;
            else if (pixel == '+') tint = 0xFFF6D8;
            else if (pixel == 's') tint = (color & 0xFEFEFE) >> 1;
            hud_rect(layer, x + start * scale, y + row * scale,
                     (col - start) * scale, scale, tint);
        }
    }
}

void hud_meter(lv_layer_t *layer, int x, int y, int width, int height,
               mc_data_value_t value, int maximum, unsigned color)
{
    hud_rect(layer, x, y, width, height, value.valid ? HUD_DIM : 0x263343);
    if (!value.valid || value.value <= 0) return;
    int filled = value.value >= maximum ? width : width * value.value / maximum;
    hud_rect(layer, x, y, filled, height, color);
}
