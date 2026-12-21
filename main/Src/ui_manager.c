#include "ui_manager.h"

#include <limits.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "device_status.h"
#include "esp_lvgl_port.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "mc_data.h"
#include "rotary_encoder.h"
#include "st77916_lcd.h"
#include "ui_page_device.h"
#include "ui_page_player.h"
#include "ui_page_world.h"
#include "ui_theme.h"

#define PAGE_COUNT      3
#define UI_POLL_MS      30

static const char *TAG = "MC_UI";

static lv_display_t *ui_display;
static lv_obj_t *page_roots[PAGE_COUNT];
static int current_page;

static void ui_show_page_locked(int page_index)
{
    if (page_index < 0 || page_index >= PAGE_COUNT)
    {
        return;
    }

    for (int i = 0; i < PAGE_COUNT; i++)
    {
        if (page_roots[i] == NULL)
        {
            continue;
        }

        if (i == page_index)
        {
            lv_obj_set_hidden(page_roots[i], false);
        }
        else
        {
            lv_obj_set_hidden(page_roots[i], true);
        }
    }

    current_page = page_index;
}

static void ui_change_page(int steps)
{
    int next = (current_page + steps) % PAGE_COUNT;
    if (next < 0)
    {
        next += PAGE_COUNT;
    }

    if (next == current_page)
    {
        return;
    }

    if (lvgl_port_lock(0))
    {
        ui_show_page_locked(next);
        lvgl_port_unlock();
    }

    ESP_LOGI(TAG, "page -> %d/%d (%s, steps=%d)",
             next + 1, PAGE_COUNT,
             steps > 0 ? "CW" : "CCW",
             steps);
}

static void ui_update_task(void *arg)
{
    (void)arg;

    uint32_t last_mc_generation = UINT32_MAX;
    uint32_t last_status_generation = UINT32_MAX;

    while (1)
    {
        int steps = rotary_encoder_take_steps();
        if (steps != 0)
        {
            ui_change_page(steps);
        }

        mc_data_snapshot_t data;
        device_status_snapshot_t status;
        mc_data_get_snapshot(&data);
        device_status_get_snapshot(&status);

        bool update_mc = (data.generation != last_mc_generation);
        bool update_status = (status.generation != last_status_generation);

        if ((update_mc || update_status) && lvgl_port_lock(0))
        {
            if (update_mc)
            {
                ui_page_player_update(&data);
                ui_page_world_update(&data);
                last_mc_generation = data.generation;
            }

            if (update_status)
            {
                ui_page_device_update(&status);
                last_status_generation = status.generation;
            }

            lvgl_port_unlock();
        }

        vTaskDelay(pdMS_TO_TICKS(UI_POLL_MS));
    }
}

esp_err_t mc_ui_start(void)
{
    st77916_lcd_t lcd;
    esp_err_t ret = st77916_lcd_init(&lcd);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "display init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    const lvgl_port_cfg_t port_cfg = {
        .task_priority = 4,
        .task_stack = 8192,
        .task_affinity = -1,
        .task_max_sleep_ms = 100,
        .task_stack_caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_DEFAULT,
        .timer_period_ms = 5,
    };
    ret = lvgl_port_init(&port_cfg);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "lvgl_port_init failed: %s", esp_err_to_name(ret));
        return ret;
    }

    const lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = lcd.io,
        .panel_handle = lcd.panel,
        .control_handle = NULL,
        .buffer_size = ST77916_LCD_H_RES * ST77916_LCD_CHUNK_ROWS,
        .double_buffer = false,
        .trans_size = 0,
        .hres = ST77916_LCD_H_RES,
        .vres = ST77916_LCD_V_RES,
        .monochrome = false,
        .rotation = {
            .swap_xy = false,
            .mirror_x = false,
            .mirror_y = false,
        },
        .color_format = LV_COLOR_FORMAT_RGB565,
        .flags = {
            .buff_dma = true,
            .buff_spiram = false,
            .sw_rotate = false,
            .swap_bytes = true,
            .full_refresh = false,
            .direct_mode = false,
        },
    };

    ui_display = lvgl_port_add_disp(&disp_cfg);
    if (ui_display == NULL)
    {
        ESP_LOGE(TAG, "lvgl_port_add_disp failed");
        return ESP_FAIL;
    }

    ret = rotary_encoder_init();
    if (ret != ESP_OK)
    {
        ESP_LOGW(TAG, "rotary encoder init failed: %s", esp_err_to_name(ret));
    }

    if (!lvgl_port_lock(0))
    {
        return ESP_ERR_TIMEOUT;
    }

    lv_obj_t *screen = lv_display_get_screen_active(ui_display);
    lv_obj_set_style_bg_color(screen, ui_color_bg(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    page_roots[0] = ui_page_player_create(screen);
    page_roots[1] = ui_page_world_create(screen);
    page_roots[2] = ui_page_device_create(screen);

    mc_data_snapshot_t data;
    device_status_snapshot_t status;
    mc_data_get_snapshot(&data);
    device_status_get_snapshot(&status);
    ui_page_player_update(&data);
    ui_page_world_update(&data);
    ui_page_device_update(&status);

    current_page = 0;
    ui_show_page_locked(0);
    lvgl_port_unlock();

    if (xTaskCreate(
            ui_update_task,
            "mc_ui",
            4096,
            NULL,
            3,
            NULL) != pdPASS)
    {
        ESP_LOGE(TAG, "create ui task failed");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "UI started, 3 pages, encoder A=GPIO%d B=GPIO%d",
             GPIO_NUM_4, GPIO_NUM_5);

    return ESP_OK;
}
