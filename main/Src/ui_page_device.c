#include "ui_page_device.h"
#include "ui_hud.h"
#include "ui_common.h"
#include "ui_theme.h"

static lv_obj_t *root, *ble, *wifi, *version, *unknown;
static mc_data_value_t battery;

static void draw_device(lv_event_t *event)
{
    lv_layer_t *layer = lv_event_get_layer(event);
    hud_rect(layer, 115, 218, 124, 46, HUD_DIM);
    hud_rect(layer, 239, 230, 7, 22, HUD_DIM);
    hud_meter(layer, 120, 223, 114, 36, battery, 100,
              battery.value <= 20 ? 0xFF4659 : HUD_GREEN);
}

lv_obj_t *ui_page_device_create(lv_obj_t *parent)
{
    root = hud_page(2, parent, draw_device);
    lv_obj_t *chip = hud_label(root, 180, 68, ui_font_title(), HUD_BLUE);
    lv_label_set_text(chip, "ESP32-S3");
    version = hud_label(root, 180, 99, ui_font_label(), 0xCEE0F0);
    lv_obj_set_width(version, 262);
    lv_label_set_long_mode(version, LV_LABEL_LONG_SCROLL_CIRCULAR);
    ble = hud_label(root, 125, 161, ui_font_hero(), HUD_DIM);
    wifi = hud_label(root, 235, 161, ui_font_hero(), HUD_DIM);
    lv_label_set_text(ble, LV_SYMBOL_BLUETOOTH);
    lv_label_set_text(wifi, LV_SYMBOL_WIFI);
    unknown = hud_label(root, 177, 241, ui_font_title(), 0xFFFFFF);
    lv_label_set_text(unknown, "?");
    return root;
}

void ui_page_device_update(const device_status_snapshot_t *status)
{
    if (!status) return;
    ui_label_set_text_if_changed(version, status->firmware_version);
    unsigned bt_color = status->ble == DEVICE_BLE_CONNECTED ? HUD_GREEN :
                        status->ble == DEVICE_BLE_ON ? HUD_BLUE : HUD_DIM;
    unsigned wifi_color = status->wifi == DEVICE_WIFI_CONNECTED ? HUD_GREEN :
                          status->wifi == DEVICE_WIFI_ON ? HUD_BLUE : HUD_DIM;
    lv_obj_set_style_text_color(ble, lv_color_hex(bt_color), 0);
    lv_obj_set_style_text_color(wifi, lv_color_hex(wifi_color), 0);
    battery.valid = status->battery_valid;
    battery.value = status->battery_percent;
    lv_obj_set_hidden(unknown, battery.valid);
    lv_obj_invalidate(root);
}
