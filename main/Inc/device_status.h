#ifndef __DEVICE_STATUS_H__
#define __DEVICE_STATUS_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    DEVICE_BLE_OFF = 0,
    DEVICE_BLE_ON,
    DEVICE_BLE_CONNECTED,
} device_ble_state_t;

typedef enum
{
    DEVICE_WIFI_OFF = 0,
    DEVICE_WIFI_ON,
    DEVICE_WIFI_CONNECTED,
} device_wifi_state_t;

typedef struct
{
    uint32_t generation;
    char firmware_version[64];
    device_ble_state_t ble;
    device_wifi_state_t wifi;
    bool battery_valid;
    int battery_percent;
} device_status_snapshot_t;

void device_status_init(void);
void device_status_set_ble(device_ble_state_t state);
void device_status_set_wifi(device_wifi_state_t state);
void device_status_get_snapshot(device_status_snapshot_t *snapshot);

#ifdef __cplusplus
}
#endif

#endif
