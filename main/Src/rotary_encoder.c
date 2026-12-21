#include "rotary_encoder.h"

#include <stdbool.h>

#include "driver/gpio.h"
#include "driver/pulse_cnt.h"
#include "esp_log.h"

#define ENCODER_GPIO_A                  GPIO_NUM_4
#define ENCODER_GPIO_B                  GPIO_NUM_5

/* Mechanical encoder uses quadrature; enable internal pull-ups to 3.3V. */
#define ENCODER_USE_PULLUP              1
/* Two quadrature edges per detent. */
#define ENCODER_COUNTS_PER_DETENT       2
/* Set to 1 if clockwise direction reports negative steps. */
#define ENCODER_DIRECTION_INVERTED      0

#define ENCODER_PCNT_HIGH_LIMIT         10000
#define ENCODER_PCNT_LOW_LIMIT          (-10000)
#define ENCODER_GLITCH_FILTER_NS        5000

static const char *TAG = "ENCODER";

static pcnt_unit_handle_t pcnt_unit = NULL;
static pcnt_channel_handle_t pcnt_chan_a = NULL;
static pcnt_channel_handle_t pcnt_chan_b = NULL;
static int last_count = 0;
static int residual_count = 0;
static bool encoder_initialized = false;

esp_err_t rotary_encoder_init(void)
{
    if (encoder_initialized)
    {
        return ESP_OK;
    }

    gpio_config_t io_config = {
        .pin_bit_mask = (1ULL << ENCODER_GPIO_A) |
                        (1ULL << ENCODER_GPIO_B),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = ENCODER_USE_PULLUP ?
                      GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    esp_err_t ret = gpio_config(&io_config);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "gpio_config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    pcnt_unit_config_t unit_config = {
        .high_limit = ENCODER_PCNT_HIGH_LIMIT,
        .low_limit = ENCODER_PCNT_LOW_LIMIT,
    };
    ret = pcnt_new_unit(&unit_config, &pcnt_unit);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "pcnt_new_unit failed: %s", esp_err_to_name(ret));
        return ret;
    }

    pcnt_glitch_filter_config_t filter_config = {
        .max_glitch_ns = ENCODER_GLITCH_FILTER_NS,
    };
    ret = pcnt_unit_set_glitch_filter(pcnt_unit, &filter_config);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "pcnt_unit_set_glitch_filter failed: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    pcnt_chan_config_t chan_a_config = {
        .edge_gpio_num = ENCODER_GPIO_A,
        .level_gpio_num = ENCODER_GPIO_B,
    };
    ret = pcnt_new_channel(pcnt_unit, &chan_a_config, &pcnt_chan_a);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "create PCNT channel A failed: %s", esp_err_to_name(ret));
        return ret;
    }

    pcnt_chan_config_t chan_b_config = {
        .edge_gpio_num = ENCODER_GPIO_B,
        .level_gpio_num = ENCODER_GPIO_A,
    };
    ret = pcnt_new_channel(pcnt_unit, &chan_b_config, &pcnt_chan_b);
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "create PCNT channel B failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ret = pcnt_channel_set_edge_action(
        pcnt_chan_a,
        PCNT_CHANNEL_EDGE_ACTION_DECREASE,
        PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    if (ret == ESP_OK)
    {
        ret = pcnt_channel_set_level_action(
            pcnt_chan_a,
            PCNT_CHANNEL_LEVEL_ACTION_KEEP,
            PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
    }
    if (ret == ESP_OK)
    {
        ret = pcnt_channel_set_edge_action(
            pcnt_chan_b,
            PCNT_CHANNEL_EDGE_ACTION_INCREASE,
            PCNT_CHANNEL_EDGE_ACTION_DECREASE);
    }
    if (ret == ESP_OK)
    {
        ret = pcnt_channel_set_level_action(
            pcnt_chan_b,
            PCNT_CHANNEL_LEVEL_ACTION_KEEP,
            PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
    }
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "PCNT channel action config failed: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ret = pcnt_unit_enable(pcnt_unit);
    if (ret == ESP_OK)
    {
        ret = pcnt_unit_clear_count(pcnt_unit);
    }
    if (ret == ESP_OK)
    {
        ret = pcnt_unit_start(pcnt_unit);
    }
    if (ret != ESP_OK)
    {
        ESP_LOGE(TAG, "start PCNT failed: %s", esp_err_to_name(ret));
        return ret;
    }

    last_count = 0;
    residual_count = 0;
    encoder_initialized = true;

    ESP_LOGI(TAG, "PCNT rotary encoder initialized (A=GPIO%d, B=GPIO%d)",
             ENCODER_GPIO_A, ENCODER_GPIO_B);
    return ESP_OK;
}

int rotary_encoder_take_steps(void)
{
    if (!encoder_initialized)
    {
        return 0;
    }

    int current_count = 0;
    if (pcnt_unit_get_count(pcnt_unit, &current_count) != ESP_OK)
    {
        return 0;
    }

    int delta = current_count - last_count;
    last_count = current_count;
    residual_count += delta;

    int steps = residual_count / ENCODER_COUNTS_PER_DETENT;
    residual_count -= steps * ENCODER_COUNTS_PER_DETENT;

#if ENCODER_DIRECTION_INVERTED
    steps = -steps;
#endif

    return steps;
}
