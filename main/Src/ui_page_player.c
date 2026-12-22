#include "ui_page_player.h"
#include "ui_hud.h"
#include "ui_common.h"
#include "ui_theme.h"

static lv_obj_t *root, *level, *axes[3];
static mc_data_snapshot_t player;

// Nine pixels per row. Lowercase marks shadows and + marks highlights.
static const char heart[] =
    ".##...##."
    "####.####"
    "#++######"
    "#+######s"
    ".######s."
    "..####s.."
    "...##s..."
    "....s....";

static const char drumstick[] =
    ".....###."
    "....#+###"
    "...##+###"
    "...#####s"
    "...####s."
    "..+..ss.."
    "+++......"
    ".++......";

static const char runner[] =
    "......##."
    "......##."
    "..####..."
    ".##.###.."
    "...###.##"
    "...##...."
    "..####..."
    ".##..##.."
    "##....#.."
    "......##.";

static void draw_player(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    hud_icon(layer, 162, 35, 4,
             "#########" "#########" "##.....##" "#.......#"
             ".+#...#+." "....s...." "..s...s.." "...sss...", 0xF9BB80, 2);
    for (int i = 0; i < 10; i++)
    {
        int x = 41 + 28 * i;
        int health = player.health.valid ? player.health.value - 2 * i : -1;
        int food = player.food.valid ? player.food.value - 2 * (9 - i) : -1;
        hud_icon(layer, x, 89, 3, heart, 0xFF4659, health);
        hud_icon_fill(layer, x, 127, 3, drumstick, 0xEF913C, food, true);
        mc_data_value_t saturation = player.saturation;
        saturation.value -= 2 * (9 - i);
        hud_meter(layer, x + 2, 158, 22, 4, saturation, 2, HUD_GOLD);
    }
    hud_meter(layer, 48, 202, 264, 8, player.exp, 100, HUD_GREEN);
    hud_icon(layer, 65, 226, 4, runner, HUD_BLUE, 2);
    hud_meter(layer, 115, 239, 178, 14, player.speed, 10, HUD_BLUE);
}

lv_obj_t *ui_page_player_create(lv_obj_t *parent)
{
    root = hud_page(0, parent, draw_player);
    level = hud_label(root, 180, 183, ui_font_value(), HUD_GREEN);
    for (int i = 0; i < 3; i++)
    {
        axes[i] = hud_label(root, 99 + 81 * i, 278, ui_font_label(), HUD_BLUE);
    }
    return root;
}

void ui_page_player_update(const mc_data_snapshot_t *data)
{
    if (!data) return;
    player = *data;
    char value[16];
    ui_format_i32(value, sizeof(value), &data->level);
    ui_label_set_text_if_changed(level, value);
    const mc_data_value_t coords[] = {data->x, data->y, data->z};
    for (int i = 0; i < 3; i++)
    {
        ui_format_i32(value, sizeof(value), &coords[i]);
        lv_label_set_text_fmt(axes[i], "%c\n%s", "XYZ"[i], value);
    }
    lv_obj_invalidate(root);
}
