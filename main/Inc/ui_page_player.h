#ifndef __UI_PAGE_PLAYER_H__
#define __UI_PAGE_PLAYER_H__

#include "lvgl.h"
#include "mc_data.h"

#ifdef __cplusplus
extern "C" {
#endif

lv_obj_t *ui_page_player_create(lv_obj_t *parent);
void ui_page_player_update(const mc_data_snapshot_t *data);

#ifdef __cplusplus
}
#endif

#endif
