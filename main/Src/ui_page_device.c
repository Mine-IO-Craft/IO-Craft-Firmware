#include "ui_page_device.h"

#include <stdio.h>

#include "ui_common.h"
#include "ui_theme.h"

static ui_page_t page;
static lv_obj_t *core_panel;
static lv_obj_t *core_name_label;
static lv_obj_t *firmware_label;
static ui_data_row_t row_battery;
static ui_data_row_t row_ble;
static ui_data_row_t row_wifi;

static lv_coord_t row_y_pos(int index)
{
    return (lv_coord_t)(index * (UI_ROW_H + UI_ROW_GAP));
}

static const char *ble_state_text(device_ble_state_t state)
{
    switch (state)
    {
        case DEVICE_BLE_ON:        return "ON";
        case DEVICE_BLE_CONNECTED: return "CONNECTED";
        case DEVICE_BLE_OFF:
        default:                   return "OFF";
    }
}

static const char *wifi_state_text(device_wifi_state_t state)
{
    switch (state)
    {
        case DEVICE_WIFI_ON:        return "ON";
        case DEVICE_WIFI_CONNECTED: return "CONNECTED";
        case DEVICE_WIFI_OFF:
        default:                    return "OFF";
    }
}

static lv_color_t ble_state_color(device_ble_state_t state)
{
    switch (state)
    {
        case DEVICE_BLE_ON:        return ui_color_blue();
        case DEVICE_BLE_CONNECTED: return ui_color_ok();
        case DEVICE_BLE_OFF:
        default:                   return ui_color_muted();
    }
}

static lv_color_t wifi_state_color(device_wifi_state_t state)
{
    switch (state)
    {
        case DEVICE_WIFI_ON:        return ui_color_blue();
        case DEVICE_WIFI_CONNECTED: return ui_color_ok();
        case DEVICE_WIFI_OFF:
        default:                    return ui_color_muted();
    }
}

lv_obj_t *ui_page_device_create(lv_obj_t *parent)
{
    ui_page_create(&page, parent, "SYSTEM", "03 / 03");

    core_panel = lv_obj_create(page.root);
    lv_obj_set_pos(core_panel, 44, 70);
    lv_obj_set_size(core_panel, 272, 82);
    ui_apply_panel_style(core_panel);
    lv_obj_set_style_bg_opa(core_panel, LV_OPA_70, 0);

    core_name_label = lv_label_create(core_panel);
    lv_obj_set_pos(core_name_label, 0, 12);
    lv_obj_set_size(core_name_label, 272, 26);
    ui_apply_label_style(
        core_name_label,
        ui_font_title(),
        ui_color_accent(),
        LV_TEXT_ALIGN_CENTER);
    lv_obj_set_style_text_letter_space(core_name_label, 2, 0);
    lv_label_set_text(core_name_label, "ESP32-S3");

    firmware_label = lv_label_create(core_panel);
    lv_obj_set_pos(firmware_label, 0, 48);
    lv_obj_set_size(firmware_label, 272, 22);
    ui_apply_label_style(
        firmware_label,
        ui_font_body(),
        ui_color_muted(),
        LV_TEXT_ALIGN_CENTER);
    lv_label_set_text(firmware_label, "FW --");

    lv_obj_set_pos(page.content, UI_SAFE_X, 180);
    lv_obj_set_size(page.content, UI_CONTENT_W, 64);

    ui_data_row_create(&row_ble, page.content, "BLE", row_y_pos(0));
    ui_data_row_create(&row_wifi, page.content, "Wi-Fi", row_y_pos(1));
    ui_data_row_create(&row_battery, page.content, "Battery", row_y_pos(2));

    return page.root;
}

void ui_page_device_update(const device_status_snapshot_t *status)
{
    if (status == NULL)
    {
        return;
    }

    char value[sizeof(status->firmware_version) + 4];

    snprintf(value, sizeof(value), "FW %s", status->firmware_version);
    ui_label_set_text_if_changed(firmware_label, value);

    ui_data_row_set_value_color(
        &row_ble,
        ble_state_text(status->ble),
        ble_state_color(status->ble));

    ui_data_row_set_value_color(
        &row_wifi,
        wifi_state_text(status->wifi),
        wifi_state_color(status->wifi));

    if (status->battery_valid)
    {
        snprintf(value, sizeof(value), "%d%%", status->battery_percent);
    }
    else
    {
        snprintf(value, sizeof(value), "N/A");
    }
    ui_data_row_set_value_color(&row_battery, value, ui_color_muted());
}
