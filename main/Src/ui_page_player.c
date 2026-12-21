#include "ui_page_player.h"

#include <stdio.h>

#include "ui_common.h"
#include "ui_theme.h"

static ui_page_t page;
static ui_ring_gauge_t health_gauge;
static ui_mini_card_t card_food;
static ui_mini_card_t card_saturation;
static ui_mini_card_t card_level;
static lv_obj_t *coordinate_panel;
static lv_obj_t *coordinate_label;

lv_obj_t *ui_page_player_create(lv_obj_t *parent)
{
    ui_page_create(&page, parent, "PLAYER STATUS", "01 / 03");

    ui_ring_gauge_create(
        &health_gauge,
        page.root,
        90,
        64,
        180,
        6,
        "HEALTH");

    ui_mini_card_create(&card_food, page.root, 38, 226, 102, 56, "FOOD");
    ui_mini_card_create(&card_saturation, page.root, 130, 226, 102, 56, "SATURATION");
    ui_mini_card_create(&card_level, page.root, 222, 226, 102, 56, "LEVEL");

    coordinate_panel = lv_obj_create(page.root);
    lv_obj_set_pos(coordinate_panel, 64, 290);
    lv_obj_set_size(coordinate_panel, 232, 26);
    ui_apply_panel_style(coordinate_panel);
    lv_obj_set_style_bg_opa(coordinate_panel, LV_OPA_40, 0);
    lv_obj_set_style_radius(coordinate_panel, 8, 0);

    coordinate_label = lv_label_create(coordinate_panel);
    lv_obj_set_pos(coordinate_label, 0, 3);
    lv_obj_set_size(coordinate_label, 232, 20);
    ui_apply_label_style(
        coordinate_label,
        ui_font_body(),
        ui_color_blue(),
        LV_TEXT_ALIGN_CENTER);
    lv_label_set_long_mode(coordinate_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(coordinate_label, "X --  Y --  Z --");

    return page.root;
}

void ui_page_player_update(const mc_data_snapshot_t *data)
{
    if (data == NULL)
    {
        return;
    }

    char value[24];
    char coord_x[24];
    char coord_y[24];
    char coord_z[24];
    char coordinates[96];

    ui_format_i32(value, sizeof(value), &data->health);
    ui_ring_gauge_update(
        &health_gauge,
        value,
        data->health.valid ? data->health.value : 0,
        0,
        20);

    ui_format_i32(value, sizeof(value), &data->food);
    ui_mini_card_set_value(&card_food, value);

    ui_format_i32(value, sizeof(value), &data->saturation);
    ui_mini_card_set_value(&card_saturation, value);

    ui_format_i32(value, sizeof(value), &data->level);
    ui_mini_card_set_value(&card_level, value);

    ui_format_i32(coord_x, sizeof(coord_x), &data->x);
    ui_format_i32(coord_y, sizeof(coord_y), &data->y);
    ui_format_i32(coord_z, sizeof(coord_z), &data->z);
    snprintf(
        coordinates,
        sizeof(coordinates),
        "X %s   Y %s   Z %s",
        coord_x,
        coord_y,
        coord_z);
    ui_label_set_text_if_changed(coordinate_label, coordinates);
}
