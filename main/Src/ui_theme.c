#include "ui_theme.h"

extern const lv_font_t lv_font_montserrat_14;
extern const lv_font_t lv_font_montserrat_16;
extern const lv_font_t lv_font_montserrat_20;
extern const lv_font_t lv_font_montserrat_24;
extern const lv_font_t lv_font_montserrat_32;

lv_color_t ui_color_bg(void)
{
    return lv_color_hex(0x101719);
}

lv_color_t ui_color_panel(void)
{
    return lv_color_hex(0x1D2929);
}

lv_color_t ui_color_accent(void)
{
    return lv_color_hex(0x65D6A0);
}

lv_color_t ui_color_blue(void)
{
    return lv_color_hex(0x57C7E8);
}

lv_color_t ui_color_warn(void)
{
    return lv_color_hex(0xF2AD54);
}

lv_color_t ui_color_ok(void)
{
    return lv_color_hex(0x8AF29B);
}

lv_color_t ui_color_text(void)
{
    return lv_color_hex(0xE7ECE9);
}

lv_color_t ui_color_muted(void)
{
    return lv_color_hex(0x82938D);
}

const lv_font_t *ui_font_label(void)
{
    return &lv_font_montserrat_14;
}

const lv_font_t *ui_font_body(void)
{
    return &lv_font_montserrat_16;
}

const lv_font_t *ui_font_title(void)
{
    return &lv_font_montserrat_20;
}

const lv_font_t *ui_font_value(void)
{
    return &lv_font_montserrat_24;
}

const lv_font_t *ui_font_hero(void)
{
    return &lv_font_montserrat_32;
}

void ui_apply_panel_style(lv_obj_t *obj)
{
    if (obj == NULL)
    {
        return;
    }

    lv_obj_set_style_bg_color(obj, ui_color_panel(), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(obj, ui_color_muted(), 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_radius(obj, 10, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_scrollable(obj, false);
}

void ui_apply_label_style(
    lv_obj_t *label,
    const lv_font_t *font,
    lv_color_t color,
    lv_text_align_t align)
{
    if (label == NULL)
    {
        return;
    }

    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    lv_obj_set_style_text_align(label, align, 0);
}

lv_obj_t *ui_create_decorative_ring(lv_obj_t *parent)
{
    if (parent == NULL)
    {
        return NULL;
    }

    lv_obj_t *ring = lv_arc_create(parent);
    lv_obj_set_pos(ring, 8, 8);
    lv_obj_set_size(ring, 344, 344);
    lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(ring, 0, 0);
    lv_obj_set_style_arc_width(ring, 1, LV_PART_MAIN);
    lv_obj_set_style_arc_width(ring, 1, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(ring, ui_color_panel(), LV_PART_MAIN);
    lv_obj_set_style_arc_color(ring, ui_color_panel(), LV_PART_INDICATOR);
    lv_arc_set_bg_angles(ring, 0, 360);
    lv_arc_set_angles(ring, 0, 360);
    lv_arc_set_range(ring, 0, 100);
    lv_arc_set_value(ring, 100);
    return ring;
}
