#include "lcd_test.h"

#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_attr.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st77916.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "rotary_encoder.h"
#include "st77916_vendor_init.h"

/*
 * ST77916 360x360 QSPI 最小刷屏测试
 *
 * 引脚：
 *   CS  = GPIO10
 *   SCK = GPIO21
 *   D0  = GPIO11
 *   D1  = GPIO12
 *   D2  = GPIO13
 *   D3  = GPIO14
 *   RST = GPIO15
 *   TE  = GPIO9（最小测试不使用）
 */
#define LCD_HOST                SPI2_HOST
#define LCD_H_RES               360
#define LCD_V_RES               360
#define LCD_BITS_PER_PIXEL      16
#define LCD_TEST_CHUNK_ROWS     40
#define LCD_TEST_CHUNK_PIXELS   (LCD_H_RES * LCD_TEST_CHUNK_ROWS)
#define LCD_TEST_CHUNK_BYTES    (LCD_TEST_CHUNK_PIXELS * sizeof(uint16_t))

#define LCD_PIN_NUM_CS          GPIO_NUM_10
#define LCD_PIN_NUM_SCK         GPIO_NUM_21
#define LCD_PIN_NUM_DATA0       GPIO_NUM_11
#define LCD_PIN_NUM_DATA1       GPIO_NUM_12
#define LCD_PIN_NUM_DATA2       GPIO_NUM_13
#define LCD_PIN_NUM_DATA3       GPIO_NUM_14
#define LCD_PIN_NUM_RST         GPIO_NUM_15

#define LCD_PCLK_HZ             (40 * 1000 * 1000)

/*
 * 0: automatic by panel register 0x04
 * 1: force Variant 1 sequence
 * 2: force Variant 2 sequence
 */
#define LCD_TEST_FORCE_VARIANT  3

static const char *TAG = "LCD_TEST";
static SemaphoreHandle_t color_done_sem;

IRAM_ATTR static bool lcd_color_done_cb(
    esp_lcd_panel_io_handle_t panel_io,
    esp_lcd_panel_io_event_data_t *edata,
    void *user_ctx)
{
    (void)panel_io;
    (void)edata;
    (void)user_ctx;

    BaseType_t need_yield = pdFALSE;
    xSemaphoreGiveFromISR(color_done_sem, &need_yield);
    return need_yield == pdTRUE;
}

static esp_err_t lcd_fill_color(
    esp_lcd_panel_handle_t panel,
    uint8_t *row_buffer,
    uint16_t rgb565)
{
    uint8_t high = (uint8_t)(rgb565 >> 8);
    uint8_t low  = (uint8_t)(rgb565 & 0xFF);

    for (int i = 0; i < LCD_TEST_CHUNK_PIXELS; i++)
    {
        row_buffer[i * 2]     = high;
        row_buffer[i * 2 + 1] = low;
    }

    for (int y = 0; y < LCD_V_RES; y += LCD_TEST_CHUNK_ROWS)
    {
        int y_end = y + LCD_TEST_CHUNK_ROWS;
        if (y_end > LCD_V_RES)
        {
            y_end = LCD_V_RES;
        }

        esp_err_t ret = esp_lcd_panel_draw_bitmap(
            panel,
            0,
            y,
            LCD_H_RES,
            y_end,
            row_buffer);
        if (ret != ESP_OK)
        {
            return ret;
        }

        if (xSemaphoreTake(color_done_sem, pdMS_TO_TICKS(2000)) != pdTRUE)
        {
            ESP_LOGE(TAG, "wait color transfer timeout at y=%d", y);
            return ESP_ERR_TIMEOUT;
        }
    }

    return ESP_OK;
}

static void lcd_test_task(void *arg)
{
    (void)arg;

    esp_err_t ret = rotary_encoder_init();
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "rotary encoder init failed: %s; display stays on white",
                 esp_err_to_name(ret));
    }

    color_done_sem = xSemaphoreCreateBinary();
    if (color_done_sem == NULL)
    {
        ESP_LOGE(TAG, "create semaphore failed");
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "Initialize ST77916 QSPI bus");
    const spi_bus_config_t buscfg = ST77916_PANEL_BUS_QSPI_CONFIG(
        LCD_PIN_NUM_SCK,
        LCD_PIN_NUM_DATA0,
        LCD_PIN_NUM_DATA1,
        LCD_PIN_NUM_DATA2,
        LCD_PIN_NUM_DATA3,
        LCD_TEST_CHUNK_BYTES);

    ret = spi_bus_initialize(
        LCD_HOST,
        &buscfg,
        SPI_DMA_CH_AUTO);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "spi_bus_initialize failed: %s", esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }

    gpio_config_t reset_config = {
        .pin_bit_mask = 1ULL << LCD_PIN_NUM_RST,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ret = gpio_config(&reset_config);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "LCD reset gpio config failed: %s", esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }
    gpio_set_level(LCD_PIN_NUM_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(LCD_PIN_NUM_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));

    esp_lcd_panel_io_handle_t io_handle = NULL;
    esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = LCD_PIN_NUM_CS,
        .dc_gpio_num = -1,
        .spi_mode = 0,
        .pclk_hz = 3 * 1000 * 1000,
        .trans_queue_depth = 4,
        .on_color_trans_done = lcd_color_done_cb,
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
        &io_handle);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "esp_lcd_new_panel_io_spi failed: %s", esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }

    uint8_t panel_reg04[4] = {0};
    const int read_reg04_cmd = (0x0B << 24) | (0x04 << 8);
    const st77916_lcd_init_cmd_t *panel_init_cmds;
    uint16_t panel_init_cmds_size;
    const char *panel_variant;

    ret = esp_lcd_panel_io_rx_param(
        io_handle,
        read_reg04_cmd,
        panel_reg04,
        sizeof(panel_reg04));
    if (ret == ESP_OK)
    {
        ESP_LOGI(TAG, "panel reg 0x04: %02X %02X %02X %02X",
                 panel_reg04[0], panel_reg04[1],
                 panel_reg04[2], panel_reg04[3]);
    }
    else
    {
        ESP_LOGW(TAG, "read panel reg 0x04 failed: %s",
                 esp_err_to_name(ret));
    }

#if LCD_TEST_FORCE_VARIANT == 1
    panel_init_cmds = st77916_vendor_init_default_cmds;
    panel_init_cmds_size =
        sizeof(st77916_vendor_init_default_cmds) /
        sizeof(st77916_lcd_init_cmd_t);
    panel_variant = "variant 1 (forced)";
#elif LCD_TEST_FORCE_VARIANT == 2
    panel_init_cmds = st77916_vendor_init_cmds;
    panel_init_cmds_size =
        sizeof(st77916_vendor_init_cmds) / sizeof(st77916_lcd_init_cmd_t);
    panel_variant = "variant 2 (forced)";
#elif LCD_TEST_FORCE_VARIANT == 3
    panel_init_cmds = st77916_boe180_init_cmds;
    panel_init_cmds_size =
        sizeof(st77916_boe180_init_cmds) / sizeof(st77916_lcd_init_cmd_t);
    panel_variant = "BOE180 (forced)";
#else
    panel_init_cmds = st77916_vendor_init_cmds;
    panel_init_cmds_size =
        sizeof(st77916_vendor_init_cmds) / sizeof(st77916_lcd_init_cmd_t);
    panel_variant = "variant 2";
    if (ret == ESP_OK &&
        panel_reg04[0] == 0x00 &&
        panel_reg04[1] == 0x7F &&
        panel_reg04[2] == 0x7F &&
        panel_reg04[3] == 0x7F)
    {
        panel_init_cmds = st77916_vendor_init_default_cmds;
        panel_init_cmds_size =
            sizeof(st77916_vendor_init_default_cmds) /
            sizeof(st77916_lcd_init_cmd_t);
        panel_variant = "variant 1 (auto)";
    }
#endif

    esp_lcd_panel_io_del(io_handle);
    io_handle = NULL;
    io_config.pclk_hz = LCD_PCLK_HZ;
    ret = esp_lcd_new_panel_io_spi(
        (esp_lcd_spi_bus_handle_t)LCD_HOST,
        &io_config,
        &io_handle);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "esp_lcd_new_panel_io_spi at 20MHz failed: %s",
                 esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }

    st77916_vendor_config_t vendor_config = {
        .init_cmds = panel_init_cmds,
        .init_cmds_size = panel_init_cmds_size,
        .flags = {
            .use_qspi_interface = 1,
        },
    };
    ESP_LOGI(TAG, "use ST77916 %s init (%u cmds)",
             panel_variant, vendor_config.init_cmds_size);
    ESP_LOGI(TAG, "QSPI clock: %d MHz", LCD_PCLK_HZ / 1000000);

    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = LCD_PIN_NUM_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = LCD_BITS_PER_PIXEL,
        .vendor_config = (void *)&vendor_config,
        .flags = {
            .reset_active_high = 0,
        },
    };

    esp_lcd_panel_handle_t panel_handle = NULL;
    ret = esp_lcd_new_panel_st77916(
        io_handle,
        &panel_config,
        &panel_handle);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "esp_lcd_new_panel_st77916 failed: %s", esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }

    ret = esp_lcd_panel_reset(panel_handle);
    if (ret == ESP_OK)
    {
        ret = esp_lcd_panel_init(panel_handle);
    }
    if (ret == ESP_OK)
    {
        ret = esp_lcd_panel_disp_on_off(panel_handle, true);
    }
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "ST77916 panel init failed: %s", esp_err_to_name(ret));
        vTaskDelete(NULL);
        return;
    }

    uint8_t *row_buffer = heap_caps_malloc(
        LCD_TEST_CHUNK_BYTES,
        MALLOC_CAP_DMA);
    if (row_buffer == NULL)
    {
        ESP_LOGE(TAG, "alloc LCD DMA buffer failed");
        vTaskDelete(NULL);
        return;
    }

    ESP_LOGI(TAG, "ST77916 initialized, encoder controls color");

    static const uint16_t colors[] = {
        0xFFFF, // white
        0xF800, // red
        0x07E0, // green
        0x001F, // blue
        0x0000, // black
    };
    static const char *color_names[] = {
        "white",
        "red",
        "green",
        "blue",
        "black",
    };

    int color_index = 0;
    const int color_count =
        (int)(sizeof(colors) / sizeof(colors[0]));

    ESP_LOGI(TAG, "fill %s", color_names[color_index]);
    ret = lcd_fill_color(
        panel_handle,
        row_buffer,
        colors[color_index]);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "initial fill failed: %s", esp_err_to_name(ret));
    }

    while (1)
    {
        int steps = rotary_encoder_take_steps();
        if (steps != 0)
        {
            color_index = (color_index + steps) % color_count;
            if (color_index < 0)
            {
                color_index += color_count;
            }

            ESP_LOGI(TAG, "encoder %s, steps=%d -> %s",
                     steps > 0 ? "CW" : "CCW",
                     steps,
                     color_names[color_index]);

            ret = lcd_fill_color(
                panel_handle,
                row_buffer,
                colors[color_index]);
            if (ret != ESP_OK)
            {
                ESP_LOGE(TAG, "fill %s failed: %s",
                         color_names[color_index], esp_err_to_name(ret));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

void LCD_Test_Start(void)
{
    xTaskCreate(
        lcd_test_task,
        "lcd_test",
        4096,
        NULL,
        4,
        NULL);
}
