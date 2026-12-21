#ifndef __ST77916_LCD_H__
#define __ST77916_LCD_H__

#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ST77916_LCD_H_RES       360
#define ST77916_LCD_V_RES       360
#define ST77916_LCD_BPP         16
#define ST77916_LCD_CHUNK_ROWS  40

typedef struct
{
    esp_lcd_panel_io_handle_t io;
    esp_lcd_panel_handle_t panel;
} st77916_lcd_t;

esp_err_t st77916_lcd_init(st77916_lcd_t *lcd);

#ifdef __cplusplus
}
#endif

#endif
