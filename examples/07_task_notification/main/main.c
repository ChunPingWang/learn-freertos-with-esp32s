/*
 * 範例 07：Task Notification（任務通知）—— 最輕量的通知機制
 * -------------------------------------------------
 * 情境：
 *   跟範例 05 一樣是「一個 Task 通知另一個 Task」，但這次不建立
 *   任何 Semaphore 或 Queue 物件。每個 Task 內建一個「通知值」，
 *   直接對它發通知即可。這比 Binary Semaphore 更快、更省記憶體，
 *   是「一對一通知」的首選。
 *
 * 重點 API：
 *   - xTaskNotifyGive() / ulTaskNotifyTake()   （當成輕量 semaphore 用）
 *   - 也可用 xTaskNotify() 傳遞一個 32-bit 值
 *
 * 限制：Task Notification 只能「一對一」（指定通知某個 Task），
 *       不像 Queue/Semaphore 可多個 Task 共用。
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "NOTIFY";

static TaskHandle_t s_worker_handle = NULL;

/* 發送端：每 1 秒通知一次 worker，並附帶一個遞增的值 */
static void sender_task(void *pv)
{
    uint32_t value = 100;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));

        /* 方式一：當成計數 semaphore（只通知，不帶值） */
        /* xTaskNotifyGive(s_worker_handle); */

        /* 方式二：通知並「覆寫」worker 的通知值為 value（eSetValueWithOverwrite） */
        xTaskNotify(s_worker_handle, value, eSetValueWithOverwrite);
        ESP_LOGI(TAG, "[發送] 已通知 worker，value=%lu", value);
        value++;
    }
}

/* 接收端（worker）：被通知才醒來處理 */
static void worker_task(void *pv)
{
    uint32_t received;
    while (1) {
        /* 等待通知；portMAX_DELAY 代表沒通知就一直 Blocked。
         * 回傳值 pdTRUE 表示有收到，received 帶回通知值。 */
        if (xTaskNotifyWait(0x00,            /* 進入時不清除任何 bit */
                            UINT32_MAX,       /* 離開時清除所有 bit */
                            &received,
                            portMAX_DELAY) == pdTRUE) {
            ESP_LOGI(TAG, "    [worker] 收到通知，value=%lu -> 處理完成", received);
        }
    }
}

void app_main(void)
{
    /* 必須先建立 worker 並拿到它的 handle，sender 才知道要通知誰 */
    xTaskCreate(worker_task, "worker", 2560, NULL, 5, &s_worker_handle);
    xTaskCreate(sender_task, "sender", 2560, NULL, 5, NULL);
}
