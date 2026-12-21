#include "MC_Wifi.h"
#include "wifi_ap.h"
#include "wifi_sta.h"
#include "web_server.h"
#include "device_status.h"


#include <string.h>
#include "esp_wifi.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_event.h"


static const char *TAG = "MC_Wifi";
MC_Wifi_Config_t wifi_config;



static void wifi_nvs_init(void);
static bool wifi_load_config(MC_Wifi_Config_t *config);
static bool wifi_scan_match(char *ssid);
static bool wifi_config_valid = false;

bool wifi_wait_connect(void);
bool wifi_connected = false; //用于判断有没有超时

#define WIFI_NVS_NAMESPACE "wifi"
#define WIFI_ENABLED_KEY    "enabled"

static bool wifi_driver_ready = false;
static bool wifi_started = false;
static bool wifi_enabled = false;
static bool wifi_web_server_started = false;

static esp_err_t wifi_save_enabled_state(bool enabled);
static bool wifi_load_enabled_state(void);
static esp_err_t wifi_start_service(void);
static esp_err_t wifi_stop_service(void);


void MC_Wifi_Init(void)
{
    ESP_LOGI(TAG,
             "WiFi Init");
    // TCP/IP协议栈
    ESP_ERROR_CHECK(
        esp_netif_init()
    );
    // 默认事件循环
    ESP_ERROR_CHECK(
        esp_event_loop_create_default()
    );
    // WiFi驱动初始化
    wifi_init_config_t cfg =
        WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(
        esp_wifi_init(&cfg)
    );
    // 创建STA接口
    esp_netif_create_default_wifi_sta();
    // 创建AP接口
    esp_netif_create_default_wifi_ap();
    // 注册事件
    wifi_sta_init();

    /*
        1. 初始化NVS
    */
    wifi_nvs_init();
    wifi_driver_ready = true;

    /*
        2. 读取WiFi开关状态
        第一次没有保存记录时默认关闭
    */
    wifi_enabled = wifi_load_enabled_state();
    if(wifi_enabled)
    {
        esp_err_t ret = wifi_start_service();
        if(ret != ESP_OK)
        {
            wifi_enabled = false;
            device_status_set_wifi(DEVICE_WIFI_OFF);
            ESP_LOGE(TAG,
                     "Restore WiFi state failed: %s",
                     esp_err_to_name(ret));
        }
        else
        {
            device_status_set_wifi(DEVICE_WIFI_ON);
        }
    }
    else
    {
        device_status_set_wifi(DEVICE_WIFI_OFF);
        ESP_LOGI(TAG,
                 "WiFi disabled by saved state");
    }
}

esp_err_t MC_Wifi_Enable(void)
{
    if(!wifi_driver_ready)
    {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = wifi_save_enabled_state(true);
    if(ret != ESP_OK)
    {
        ESP_LOGE(TAG,
                 "Save WiFi enabled state failed: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ret = wifi_start_service();
    if(ret != ESP_OK)
    {
        wifi_enabled = false;
        device_status_set_wifi(DEVICE_WIFI_OFF);
        wifi_save_enabled_state(false);
        return ret;
    }

    wifi_enabled = true;
    device_status_set_wifi(DEVICE_WIFI_ON);
    return ESP_OK;
}

esp_err_t MC_Wifi_Disable(void)
{
    if(!wifi_driver_ready)
    {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = wifi_save_enabled_state(false);
    if(ret != ESP_OK)
    {
        ESP_LOGE(TAG,
                 "Save WiFi disabled state failed: %s",
                 esp_err_to_name(ret));
        return ret;
    }

    ret = wifi_stop_service();
    if(ret != ESP_OK)
    {
        wifi_enabled = true;
        device_status_set_wifi(DEVICE_WIFI_ON);
        wifi_save_enabled_state(true);
        return ret;
    }

    wifi_enabled = false;
    device_status_set_wifi(DEVICE_WIFI_OFF);
    return ESP_OK;
}

bool MC_Wifi_IsEnabled(void)
{
    return wifi_enabled;
}

static esp_err_t wifi_start_service(void)
{
    if(wifi_started)
    {
        return ESP_OK;
    }

    wifi_connected = false;

    /*
        有保存的STA配置就启动STA并连接；
        没有配置则启动AP配网。
    */
    if(wifi_load_config(&wifi_config))
    {
        ESP_LOGI(TAG,
                 "Found WiFi config: %s",
                 wifi_config.ssid);

        esp_err_t ret = esp_wifi_set_mode(WIFI_MODE_STA);
        if(ret != ESP_OK)
        {
            return ret;
        }

        ret = esp_wifi_start();
        if(ret != ESP_OK)
        {
            return ret;
        }

        wifi_started = true;
        wifi_sta_connect(
            wifi_config.ssid,
            wifi_config.password,
            false);
        ESP_LOGI(TAG,
                 "WiFi STA started");
        return ESP_OK;
    }

    ESP_LOGI(TAG,
             "No WiFi config, starting AP");
    wifi_ap_init();
    wifi_started = true;

    if(!wifi_web_server_started)
    {
        web_server_start();
        wifi_web_server_started = true;
    }

    return ESP_OK;
}

static esp_err_t wifi_stop_service(void)
{
    if(!wifi_started)
    {
        return ESP_OK;
    }

    esp_wifi_disconnect();

    esp_err_t ret = esp_wifi_stop();
    if(ret == ESP_ERR_WIFI_NOT_STARTED)
    {
        ret = ESP_OK;
    }
    if(ret != ESP_OK)
    {
        return ret;
    }

    wifi_started = false;
    wifi_connected = false;
    return ESP_OK;
}

static esp_err_t wifi_save_enabled_state(bool enabled)
{
    nvs_handle_t handle;
    esp_err_t ret = nvs_open(
        WIFI_NVS_NAMESPACE,
        NVS_READWRITE,
        &handle);
    if(ret != ESP_OK)
    {
        return ret;
    }

    ret = nvs_set_u8(handle,
                     WIFI_ENABLED_KEY,
                     enabled ? 1 : 0);
    if(ret == ESP_OK)
    {
        ret = nvs_commit(handle);
    }

    nvs_close(handle);
    return ret;
}

static bool wifi_load_enabled_state(void)
{
    nvs_handle_t handle;
    uint8_t enabled = 0;

    esp_err_t ret = nvs_open(
        WIFI_NVS_NAMESPACE,
        NVS_READONLY,
        &handle);
    if(ret != ESP_OK)
    {
        return false;
    }

    ret = nvs_get_u8(handle,
                     WIFI_ENABLED_KEY,
                     &enabled);
    nvs_close(handle);

    return ret == ESP_OK && enabled != 0;
}


//初始化NVS
static void wifi_nvs_init(void)
{
    esp_err_t ret;
    ret = nvs_flash_init();

    if(ret == ESP_ERR_NVS_NO_FREE_PAGES ||
       ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }

    ESP_ERROR_CHECK(ret);
}


//保存函数
void wifi_save_config(
        const char *ssid,
        const char *password)
{

    nvs_handle_t handle;
    ESP_ERROR_CHECK(
        nvs_open(
            "wifi",
            NVS_READWRITE,
            &handle
        )
    );
    nvs_set_str(
        handle,
        "ssid",
        ssid
    );
    nvs_set_str(
        handle,
        "password",
        password
    );
    nvs_commit(handle);
    nvs_close(handle);
    ESP_LOGI(TAG,
             "WiFi config saved");

}


//读取函数
static bool wifi_load_config(
        MC_Wifi_Config_t *config)
{
    ESP_LOGI(TAG,
         "Load SSID:%s PASSWORD:%s",
         config->ssid,
         config->password);

    nvs_handle_t handle;
    esp_err_t ret;
    ret = nvs_open(
            "wifi",
            NVS_READONLY,
            &handle
    );
    if(ret != ESP_OK)
    {
        return false;
    }

    size_t ssid_len = sizeof(config->ssid);
    size_t pass_len = sizeof(config->password);

    ret = nvs_get_str(
            handle,
            "ssid",
            config->ssid,
            &ssid_len
    );
    if(ret != ESP_OK)
    {
        nvs_close(handle);
        return false;
    }

    ret = nvs_get_str(
            handle,
            "password",
            config->password,
            &pass_len
    );
    nvs_close(handle);
    if(ret != ESP_OK)
    {
        return false;
    }
    return true;
}


// 扫描附近WiFi，目前被超时启动AP替代
static bool wifi_scan_match(char *ssid)
{
    // TODO:
    // 扫描附近WiFi

    return false;
}

//超时判断函数
bool wifi_wait_connect(void)
{
    int timeout = 10;
    while(timeout--)
    {
        if(wifi_connected)
        {
            return true;
        }
        vTaskDelay(
            pdMS_TO_TICKS(1000)
        );
    }
    return false;
}
