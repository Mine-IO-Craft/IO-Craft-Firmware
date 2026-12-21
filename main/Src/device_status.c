#include "device_status.h"

#include <stdio.h>
#include <string.h>

#include "esp_app_desc.h"
#include "freertos/FreeRTOS.h"

static device_status_snapshot_t status_state;
static portMUX_TYPE status_lock = portMUX_INITIALIZER_UNLOCKED;

void device_status_init(void)
{
    taskENTER_CRITICAL(&status_lock);
    memset(&status_state, 0, sizeof(status_state));

    const esp_app_desc_t *app = esp_app_get_description();
    if (app != NULL && app->version[0] != '\0')
    {
        snprintf(status_state.firmware_version,
                 sizeof(status_state.firmware_version),
                 "%s",
                 app->version);
    }
    else
    {
        snprintf(status_state.firmware_version,
                 sizeof(status_state.firmware_version),
                 "unknown");
    }

    status_state.ble = DEVICE_BLE_OFF;
    status_state.wifi = DEVICE_WIFI_OFF;
    status_state.battery_valid = false;
    status_state.battery_percent = 0;
    status_state.generation = 1;
    taskEXIT_CRITICAL(&status_lock);
}

void device_status_set_ble(device_ble_state_t state)
{
    taskENTER_CRITICAL(&status_lock);
    if (status_state.ble != state)
    {
        status_state.ble = state;
        status_state.generation++;
    }
    taskEXIT_CRITICAL(&status_lock);
}

void device_status_set_wifi(device_wifi_state_t state)
{
    taskENTER_CRITICAL(&status_lock);
    if (status_state.wifi != state)
    {
        status_state.wifi = state;
        status_state.generation++;
    }
    taskEXIT_CRITICAL(&status_lock);
}

void device_status_get_snapshot(device_status_snapshot_t *snapshot)
{
    if (snapshot == NULL)
    {
        return;
    }

    taskENTER_CRITICAL(&status_lock);
    memcpy(snapshot, &status_state, sizeof(*snapshot));
    taskEXIT_CRITICAL(&status_lock);
}
