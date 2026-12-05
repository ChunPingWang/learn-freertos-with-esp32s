/*
 * 範例 06：Event Group（事件群組）—— 等待多個條件
 * -------------------------------------------------
 * 情境：
 *   一個「上傳 Task」必須在「Wi-Fi 已連線」且「感測器已校正完成」
 *   兩個條件 *同時* 成立時，才開始上傳資料。
 *   Event Group 讓你用一組 bit flag 表示多個事件，並能一次等待
 *   「全部成立(AND)」或「任一成立(OR)」。
 *
 * 重點 API：
 *   - xEventGroupCreate()
 *   - xEventGroupSetBits()   （某條件達成時設定對應 bit）
 *   - xEventGroupWaitBits()  （等待指定的 bits，可選 AND/OR）
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_log.h"

static const char *TAG = "EVTGRP";

/* 用 bit 位置代表不同事件 */
#define BIT_WIFI_CONNECTED   (1 << 0)
#define BIT_SENSOR_READY     (1 << 1)

static EventGroupHandle_t s_event_group = NULL;

/* 模擬 Wi-Fi：2 秒後連上 */
static void wifi_task(void *pv)
{
    vTaskDelay(pdMS_TO_TICKS(2000));
    ESP_LOGI(TAG, "[Wi-Fi] 已連線 ✅ -> 設定 BIT_WIFI_CONNECTED");
    xEventGroupSetBits(s_event_group, BIT_WIFI_CONNECTED);
    vTaskDelete(NULL);   /* 任務完成，刪除自己 */
}

/* 模擬感測器校正：3.5 秒後完成 */
static void sensor_task(void *pv)
{
    vTaskDelay(pdMS_TO_TICKS(3500));
    ESP_LOGI(TAG, "[感測器] 校正完成 ✅ -> 設定 BIT_SENSOR_READY");
    xEventGroupSetBits(s_event_group, BIT_SENSOR_READY);
    vTaskDelete(NULL);
}

/* 上傳 Task：等到「Wi-Fi 且 感測器」都 ready 才動作 */
static void upload_task(void *pv)
{
    ESP_LOGI(TAG, "[上傳] 等待 Wi-Fi 連線 且 感測器就緒 ...");

    EventBits_t bits = xEventGroupWaitBits(
        s_event_group,
        BIT_WIFI_CONNECTED | BIT_SENSOR_READY,  /* 要等的 bits */
        pdFALSE,   /* pdFALSE：等到後「不」清除這些 bit */
        pdTRUE,    /* pdTRUE：要「全部」成立才通過（AND）；pdFALSE 則是任一成立(OR) */
        portMAX_DELAY);

    if ((bits & (BIT_WIFI_CONNECTED | BIT_SENSOR_READY)) ==
        (BIT_WIFI_CONNECTED | BIT_SENSOR_READY)) {
        ESP_LOGI(TAG, "[上傳] 兩個條件都滿足了！開始上傳資料到雲端 🚀");
    }

    vTaskDelete(NULL);
}

void app_main(void)
{
    s_event_group = xEventGroupCreate();
    if (s_event_group == NULL) {
        ESP_LOGE(TAG, "Event Group 建立失敗");
        return;
    }

    xTaskCreate(upload_task, "upload", 2560, NULL, 5, NULL);
    xTaskCreate(wifi_task,   "wifi",   2560, NULL, 5, NULL);
    xTaskCreate(sensor_task, "sensor", 2560, NULL, 5, NULL);
}
