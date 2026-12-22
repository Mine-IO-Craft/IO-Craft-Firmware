#include "ui_page_world.h"
#include "ui_hud.h"
#include "ui_common.h"
#include "ui_theme.h"

static lv_obj_t *root, *days;
static mc_data_snapshot_t world;

static const char sun[] =
    "....#...."
    ".#.....#."
    "...###..."
    "..#####.."
    "#.#####.#"
    "..#####.."
    "...###..."
    ".#.....#."
    "....#....";
static const char moon[] =
    "...###..."
    "..###...."
    ".###....."
    ".###....."
    ".###....+"
    ".####...."
    "..######."
    "...####..";
static const char cloud[] =
    "...###..."
    "..#####.."
    ".########"
    "#########"
    ".#######.";
static const char sword[] =
    ".......##"
    "......###"
    ".....###."
    "....###.."
    ".#.###..."
    "..###...."
    "..###...."
    ".#...#..."
    "#........";
static const char leaf[] =
    ".....####"
    "...#####s"
    "..####s#s"
    ".####s##s"
    ".###s##s."
    ".##s##s.."
    "..s###..."
    ".s.......";

static void draw_world(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    // The current handler exposes only one byte of the time field.
    // A truncated tick count cannot identify day or night.
    bool complete = world.time.valid && world.time.value > 255;
    mc_data_value_t phase = world.time;
    phase.valid = complete;
    phase.value %= 24000;
    bool night = phase.value >= 12000;
    hud_icon(layer, 77, 122, 7, night ? moon : sun,
             night ? HUD_BLUE : HUD_GOLD, complete ? 2 : 0);
    hud_meter(layer, 69, 197, 80, 5, phase, 24000, HUD_GOLD);

    int weather = world.weather.valid ? world.weather.value : -1;
    if (weather == 0)
        hud_icon(layer, 220, 122, 7, sun, HUD_GOLD, 2);
    else
    {
        hud_icon(layer, 220, 125, 7, cloud, 0xCDE5FF, weather > 0 ? 2 : 0);
        if (weather == 1)
        {
            for (int i = 0; i < 3; i++)
                hud_rect(layer, 231 + 17 * i, 167, 5, 15, HUD_BLUE);
        }
        if (weather == 2)
            hud_icon(layer, 233, 163, 4, "...####.." "..###...." ".#####..." "....###.." "...##...." "..#......", HUD_GOLD, 2);
    }
    if (world.difficulty.valid && world.difficulty.value == 0)
        hud_icon(layer, 157, 234, 5, leaf, HUD_GREEN, 2);
    else
        for (int i = 0; i < 3; i++)
            hud_icon(layer, 110 + 52 * i, 235, 4, sword, 0xFF755C,
                     world.difficulty.valid && world.difficulty.value > i ? 2 : 0);
}

lv_obj_t *ui_page_world_create(lv_obj_t *parent)
{
    root = hud_page(1, parent, draw_world);
    days = hud_label(root, 180, 72, ui_font_hero(), 0xFFF3CC);
    return root;
}

void ui_page_world_update(const mc_data_snapshot_t *data)
{
    if (!data) return;
    world = *data;
    char value[16];
    ui_format_i32(value, sizeof(value), &data->day);
    lv_label_set_text_fmt(days, "DAY %s", value);
    lv_obj_invalidate(root);
}
