#include "st77916_lcd.h"

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st77916.h"
#include "st77916_vendor_init.h"

#define LCD_HOST                SPI2_HOST
#define LCD_PIN_NUM_CS          GPIO_NUM_10
#define LCD_PIN_NUM_SCK         GPIO_NUM_21
#define LCD_PIN_NUM_DATA0       GPIO_NUM_11
#define LCD_PIN_NUM_DATA1       GPIO_NUM_12
#define LCD_PIN_NUM_DATA2       GPIO_NUM_13
#define LCD_PIN_NUM_DATA3       GPIO_NUM_14
#define LCD_PIN_NUM_RST         GPIO_NUM_15

#define LCD_PCLK_HZ             (40 * 1000 * 1000)
#define LCD_MAX_TRANSFER_BYTES  \
    (ST77916_LCD_H_RES * ST77916_LCD_CHUNK_ROWS * (ST77916_LCD_BPP / 8))

static const char *TAG = "ST77916_LCD";

esp_err_t st77916_lcd_init(st77916_lcd_t *lcd)
{
    if (lcd == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    lcd->io = NULL;
    lcd->panel = NULL;

    const spi_bus_config_t buscfg = ST77916_PANEL_BUS_QSPI_CONFIG(
        LCD_PIN_NUM_SCK,
        LCD_PIN_NUM_DATA0,
        LCD_PIN_NUM_DATA1,
        LCD_PIN_NUM_DATA2,
        LCD_PIN_NUM_DATA3,
        LCD_MAX_TRANSFER_BYTES);

    esp_err_t ret = spi_bus_initialize(
        LCD_HOST,
        &buscfg,
        SPI_DMA_CH_AUTO);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "spi_bus_initialize failed: %s", esp_err_to_name(ret));
        return ret;
    }

    /*
     * The event callback is installed by esp_lvgl_port through
     * esp_lcd_panel_io_register_event_callbacks() after this call.
     */
    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = LCD_PIN_NUM_CS,
        .dc_gpio_num = -1,
        .spi_mode = 0,
        .pclk_hz = LCD_PCLK_HZ,
        .trans_queue_depth = 4,
        .on_color_trans_done = NULL,
        .user_ctx = NULL,
        .lcd_cmd_bits = 32,
        .lcd_param_bits = 8,
        .flags = {
            .quad_mode = true,
        },
    };

    ret = esp_lcd_new_panel_io_spi(
        (esp_lcd_spi_bus_handle_t)LCD_HOST,
        &io_config,
        &lcd->io);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "esp_lcd_new_panel_io_spi failed: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    const st77916_vendor_config_t vendor_config = {
        .init_cmds = st77916_boe180_init_cmds,
        .init_cmds_size =
            sizeof(st77916_boe180_init_cmds) /
            sizeof(st77916_lcd_init_cmd_t),
        .flags = {
            .use_qspi_interface = 1,
        },
    };

    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_PIN_NUM_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = ST77916_LCD_BPP,
        .vendor_config = (void *)&vendor_config,
        .flags = {
            .reset_active_high = 0,
        },
    };

    ret = esp_lcd_new_panel_st77916(
        lcd->io,
        &panel_config,
        &lcd->panel);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "esp_lcd_new_panel_st77916 failed: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ret = esp_lcd_panel_reset(lcd->panel);
    if (ret == ESP_OK)
    {
        ret = esp_lcd_panel_init(lcd->panel);
    }
    if (ret == ESP_OK)
    {
        ret = esp_lcd_panel_disp_on_off(lcd->panel, true);
    }
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "ST77916 panel init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "ST77916 ready: QSPI %d MHz, %dx%d RGB565",
             LCD_PCLK_HZ / 1000000,
             ST77916_LCD_H_RES,
             ST77916_LCD_V_RES);

    return ESP_OK;
}
