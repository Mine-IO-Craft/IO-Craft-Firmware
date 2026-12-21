#include "ui_page_world.h"

#include <stdio.h>

#include "ui_common.h"

static ui_page_t page;
static ui_ring_gauge_t time_gauge;
static ui_data_row_t row_biome;
static ui_data_row_t row_weather;
static ui_data_row_t row_difficulty;
static ui_data_row_t row_day;
static ui_data_row_t row_speed;
static ui_data_row_t row_exp;

static lv_coord_t row_y_pos(int index)
{
    return (lv_coord_t)(index * (UI_ROW_H + UI_ROW_GAP));
}

lv_obj_t *ui_page_world_create(lv_obj_t *parent)
{
    ui_page_create(&page, parent, "WORLD DATA", "02 / 03");

    ui_ring_gauge_create(
        &time_gauge,
        page.root,
        114,
        62,
        132,
        5,
        "GAME TIME");

    lv_obj_set_pos(page.content, UI_SAFE_X, 180);
    lv_obj_set_size(page.content, UI_CONTENT_W, 130);

    ui_data_row_create(&row_biome, page.content, "Biome", row_y_pos(0));
    ui_data_row_create(&row_weather, page.content, "Weather", row_y_pos(1));
    ui_data_row_create(&row_difficulty, page.content, "Difficulty", row_y_pos(2));
    ui_data_row_create(&row_day, page.content, "Day", row_y_pos(3));
    ui_data_row_create(&row_speed, page.content, "Speed", row_y_pos(4));
    ui_data_row_create(&row_exp, page.content, "Exp", row_y_pos(5));

    return page.root;
}

void ui_page_world_update(const mc_data_snapshot_t *data)
{
    if (data == NULL)
    {
        return;
    }

    char value[24];

    ui_format_i32(value, sizeof(value), &data->time);
    ui_ring_gauge_update(
        &time_gauge,
        value,
        data->time.valid ? data->time.value : 0,
        0,
        24000);

    ui_format_i32(value, sizeof(value), &data->biome);
    ui_data_row_set_value(&row_biome, value);

    ui_format_i32(value, sizeof(value), &data->weather);
    ui_data_row_set_value(&row_weather, value);

    ui_format_i32(value, sizeof(value), &data->difficulty);
    ui_data_row_set_value(&row_difficulty, value);

    ui_format_i32(value, sizeof(value), &data->day);
    ui_data_row_set_value(&row_day, value);

    ui_format_i32(value, sizeof(value), &data->speed);
    ui_data_row_set_value(&row_speed, value);

    ui_format_i32(value, sizeof(value), &data->exp);
    ui_data_row_set_value(&row_exp, value);
}
