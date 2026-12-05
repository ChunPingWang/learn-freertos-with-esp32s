/*
 * 範例 03：Queue —— 生產者 / 消費者
 * -------------------------------------------------
 * 情境：
 *   一個「感測器 Task」每 500ms 產生一筆讀值（這裡用假資料模擬），
 *   透過 Queue（佇列）把資料安全地傳給「處理 Task」去分析與印出。
 *   Queue 是 Task 之間「傳資料」最常用、也最安全的方式
 *   （它內部已處理好互斥，你不用自己加鎖）。
 *
 * 重點 API：
 *   - xQueueCreate()  建立佇列
 *   - xQueueSend()    放入資料（滿了會依 timeout 等待）
 *   - xQueueReceive() 取出資料（空了會進入 Blocked 等待，不佔 CPU）
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

static const char *TAG = "QUEUE";

/* 我們要傳遞的資料結構：一筆感測讀值 */
typedef struct {
    int    id;          /* 第幾筆 */
    float  temperature; /* 溫度 */
} sensor_reading_t;

static QueueHandle_t s_queue = NULL;

/* 生產者：模擬感測器，每 500ms 產生一筆資料丟進 Queue */
static void producer_task(void *pv)
{
    int id = 0;
    while (1) {
        sensor_reading_t reading = {
            .id = id++,
            /* 用 id 做一個會變動的假溫度，省得引入亂數 */
            .temperature = 25.0f + (float)(id % 10) * 0.5f,
        };

        /* 放進 Queue，最多等 100ms。若 Queue 滿了且超時會回傳 pdFALSE */
        if (xQueueSend(s_queue, &reading, pdMS_TO_TICKS(100)) == pdTRUE) {
            ESP_LOGI(TAG, "[生產者] 送出 id=%d, temp=%.1f", reading.id, reading.temperature);
        } else {
            ESP_LOGW(TAG, "[生產者] Queue 滿了，資料丟失！");
        }

        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/* 消費者：從 Queue 取資料來處理。故意比生產者慢，示範 Queue 的緩衝效果 */
static void consumer_task(void *pv)
{
    sensor_reading_t reading;
    while (1) {
        /* portMAX_DELAY：Queue 沒資料時就一直 Blocked 等待，不浪費 CPU */
        if (xQueueReceive(s_queue, &reading, portMAX_DELAY) == pdTRUE) {
            ESP_LOGI(TAG, "    [消費者] 收到 id=%d, temp=%.1f -> 處理中...",
                     reading.id, reading.temperature);
            /* 模擬處理需要 800ms（比生產速度 500ms 慢） */
            vTaskDelay(pdMS_TO_TICKS(800));
        }
    }
}

void app_main(void)
{
    /* 建立一個最多可放 5 筆 sensor_reading_t 的 Queue */
    s_queue = xQueueCreate(5, sizeof(sensor_reading_t));
    if (s_queue == NULL) {
        ESP_LOGE(TAG, "Queue 建立失敗（記憶體不足）");
        return;
    }

    xTaskCreate(producer_task, "producer", 2560, NULL, 5, NULL);
    xTaskCreate(consumer_task, "consumer", 2560, NULL, 5, NULL);
}
