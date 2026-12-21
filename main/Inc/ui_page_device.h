#ifndef __UI_PAGE_DEVICE_H__
#define __UI_PAGE_DEVICE_H__

#include "device_status.h"
#include "lvgl.h"

#ifdef __cplusplus
extern "C" {
#endif

lv_obj_t *ui_page_device_create(lv_obj_t *parent);
void ui_page_device_update(const device_status_snapshot_t *status);

#ifdef __cplusplus
}
#endif

#endif
