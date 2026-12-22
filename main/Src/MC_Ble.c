/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements.  See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership.  The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License.  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

/*
 * BLE 功能参考 ESP-IDF bleprph 示例（Apache-2.0）编写：
 * https://github.com/espressif/esp-idf/tree/master/examples/bluetooth/nimble/bleprph
 */

#include "esp_log.h"

#include "host/ble_hs.h"
#include "host/util/util.h"

#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"

#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#include "MC_Ble.h"
#include "MC_Protocol.h"
#include "device_status.h"

#define TAG "MC_Ble"
#define DEVICE_NAME "Orange_Ble"
#define GAME_SERVICE     0xFFF0
#define CONTROL_SERVICE  0xFFE0
#define MAP_SERVICE      0xFFD0

typedef struct
{
    uint16_t tx_handle;
    uint8_t receipt[3];
} ble_channel_t;

static ble_channel_t game, control;
static bool ble_adv_active = false;

static bool accepts_module(const ble_channel_t *channel, uint8_t module)
{
    if (channel == &game)
        return module == MC_MODULE_MCDATA;

    return module == MC_MODULE_SYSTEM || module == MC_MODULE_WS2812 ||
           module == MC_MODULE_GPIO || module == MC_MODULE_SENSOR ||
           module == MC_MODULE_MOTOR || module == MC_MODULE_DISPLAY ||
           module == MC_MODULE_AUDIO;
}

static int channel_access(uint16_t conn_handle, uint16_t attr_handle,
                          struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    ble_channel_t *channel = arg;
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR)
    {
        return os_mbuf_append(ctxt->om, channel->receipt, sizeof(channel->receipt))
               ? BLE_ATT_ERR_INSUFFICIENT_RES : 0;
    }
    if (ctxt->op != BLE_GATT_ACCESS_OP_WRITE_CHR)
        return BLE_ATT_ERR_REQ_NOT_SUPPORTED;

    uint8_t buffer[MC_PACKET_DATA_SIZE + MCL];
    uint16_t len = OS_MBUF_PKTLEN(ctxt->om);
    if (len < MCL || len > sizeof(buffer))
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    if (os_mbuf_copydata(ctxt->om, 0, len, buffer) != 0)
        return BLE_ATT_ERR_UNLIKELY;

    // 一次写入可带多帧。先检查整批，避免错通道的尾帧导致前半批已执行。
    uint8_t count = 0;
    for (uint16_t pos = 0; pos < len;)
    {
        if (len - pos < MCL || buffer[pos + 2] > len - pos - MCL)
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        if (!accepts_module(channel, buffer[pos]))
            return BLE_ATT_ERR_WRITE_NOT_PERMITTED;
        pos += MCL + buffer[pos + 2];
        count++;
    }

    MC_Stream_Parse(buffer, len);
    // 各通道独立回传最近一次接收摘要：[首帧模块, 首帧命令, 帧数]。
    // 只表示帧已交给协议层，硬件执行结果由具体指令定义。
    channel->receipt[0] = buffer[0];
    channel->receipt[1] = buffer[1];
    channel->receipt[2] = count;
    ble_gatts_chr_updated(channel->tx_handle);
    return 0;
}

// 地图服务仅供发现，读取返回空值，暂不接收数据。
static int map_access(uint16_t conn_handle, uint16_t attr_handle,
                      struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    return 0;
}

//蓝牙连接处理函数                             
static int gap_event_hand(struct ble_gap_event *event, void *arg)
{
    //判断事件类型
    if (event->type == BLE_GAP_EVENT_CONNECT) 
    {
        //判断连接状态
        if (event->connect.status == 0) 
        {
            ESP_LOGI(TAG, "蓝牙连接成功");
            ble_adv_active = false; //连接成功，停止广播
            device_status_set_ble(DEVICE_BLE_CONNECTED);
        } 
        else 
        {
            ESP_LOGE(TAG, "连接失败，状态码: %d", event->connect.status);
            if (!ble_adv_active)//如果没有广播，重新启动广播
            {
                start_advertising();
            }
            device_status_set_ble(ble_adv_active ? DEVICE_BLE_ON : DEVICE_BLE_OFF);
        }
    } 
    else if (event->type == BLE_GAP_EVENT_DISCONNECT) 
    {
        ESP_LOGI(TAG, "断开连接，原因: %d", event->disconnect.reason);
        if (!ble_adv_active)//如果没有广播，重新启动广播
        {
             start_advertising();
        }
        device_status_set_ble(ble_adv_active ? DEVICE_BLE_ON : DEVICE_BLE_OFF);
    } 
    else if (event->type == BLE_GAP_EVENT_ADV_COMPLETE)
    {
        ESP_LOGI(TAG, "广播完成");
        ble_adv_active = false;
        device_status_set_ble(DEVICE_BLE_OFF);
    }
    return 0;
} 




static const struct ble_gatt_svc_def gatt_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(GAME_SERVICE),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(0xFFF1),
                .access_cb = channel_access,
                .arg = &game,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BLE_UUID16_DECLARE(0xFFF2),
                .access_cb = channel_access,
                .arg = &game,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &game.tx_handle,
            },
            {0}
        },
    },
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(CONTROL_SERVICE),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(0xFFE1),
                .access_cb = channel_access,
                .arg = &control,
                .flags = BLE_GATT_CHR_F_WRITE,
            },
            {
                .uuid = BLE_UUID16_DECLARE(0xFFE2),
                .access_cb = channel_access,
                .arg = &control,
                .flags = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &control.tx_handle,
            },
            {0}
        },
    },
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = BLE_UUID16_DECLARE(MAP_SERVICE),
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = BLE_UUID16_DECLARE(0xFFD1),
                .access_cb = map_access,
                .flags = BLE_GATT_CHR_F_READ,
            },
            {0}
        },
    },
    {0}
};

void start_advertising(void)
{
    //定义结构体
    struct ble_hs_adv_fields fields = {0};
    fields.name = (uint8_t *)DEVICE_NAME;//设置广播名称
    fields.name_len = strlen(DEVICE_NAME);//设置广播名称长度
    fields.name_is_complete = 1;//设置广播名称完整(0表示不完整，1表示完整)
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;//可以被扫描到|不支持经典蓝牙
    fields.tx_pwr_lvl_is_present = 1;//1广播信号携带发射功率信息，0不携带
    fields.tx_pwr_lvl = BLE_HS_ADV_TX_PWR_LVL_AUTO;//广播信号携带发射功率信息，自动计算
    
    //设置广播内容
    int rc = ble_gap_adv_set_fields(&fields);
    if (rc != 0) {
        ESP_LOGE(TAG, "广播内容设置失败, rc=%d", rc);
        device_status_set_ble(DEVICE_BLE_OFF);
        return;
    }

    //设置广播参数
    struct ble_gap_adv_params adv_params = {
        .conn_mode = BLE_GAP_CONN_MODE_UND,//可连接
        .disc_mode = BLE_GAP_DISC_MODE_GEN,//可被扫描到
        .itvl_min  = BLE_GAP_ADV_ITVL_MS(200),//广播间隔最小值
        .itvl_max  = BLE_GAP_ADV_ITVL_MS(500),//广播间隔最大值

    };
    rc = ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC, NULL, 
                          BLE_HS_FOREVER,
                          &adv_params, 
                          gap_event_hand, 
                          NULL);
    if (rc != 0) 
    {
        ESP_LOGE(TAG, "广播启动失败, rc=%d", rc);
        device_status_set_ble(DEVICE_BLE_OFF);
    }
    else
    {
        ESP_LOGI(TAG, "广播启动成功");
        ble_adv_active = true;
        device_status_set_ble(DEVICE_BLE_ON);
    }
}

//自定义的MC_BLE_Init回调函数，这里是开启广播
static void on_sync(void)
{
    start_advertising();
    ESP_LOGI(TAG, "GATT game FFF0 TX=%u, control FFE0 TX=%u, map FFD0 reserved", game.tx_handle, control.tx_handle);
}


void host_task(void *arg)
{
   nimble_port_run(); //运行NimBle协议栈
}


void MC_BLE_Init(void)
{
    nimble_port_init(); //NimBle协议栈初始化
    ble_svc_gap_init(); //GAP服务初始化
    ble_svc_gatt_init();//GATT服务初始化
    ble_svc_gap_device_name_set(DEVICE_NAME); //设置设备名称
    ESP_ERROR_CHECK(ble_gatts_count_cfg(gatt_svcs));
    ESP_ERROR_CHECK(ble_gatts_add_svcs(gatt_svcs));

    ble_hs_cfg.sync_cb = on_sync; //设置同步回调函数

    nimble_port_freertos_init(host_task); //初始化NimBle协议栈的FreeRTOS任务

    ESP_LOGI(TAG, "BLE initialized");
}
