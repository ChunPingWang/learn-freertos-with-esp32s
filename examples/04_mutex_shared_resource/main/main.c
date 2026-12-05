/*
 * 範例 04：Mutex（互斥鎖）—— 保護共享資源
 * -------------------------------------------------
 * 情境：
 *   兩個 Task 都想使用同一條「匯流排」（這裡用 UART/console 輸出模擬，
 *   真實世界可能是 I2C、SPI 匯流排或一塊共享記憶體）。
 *   如果兩個 Task 同時輸出，訊息會交錯、混在一起。
 *   用 Mutex 確保「同一時間只有一個 Task 能使用匯流排」。
 *
 * 重點 API：
 *   - xSemaphoreCreateMutex()
 *   - xSemaphoreTake() / xSemaphoreGive()
 *
 * Mutex vs Semaphore：
 *   Mutex 專門用來「保護資源」，具有「優先權繼承」機制，可降低優先權反轉問題。
 *   只要是「這段程式同時只能一個 Task 進入」就用 Mutex。
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"

static const char *TAG = "MUTEX";

static SemaphoreHandle_t s_bus_mutex = NULL;

/* 模擬「使用共享匯流排送一段資料」——送的過程需要數個步驟，中間不能被打斷 */
static void use_shared_bus(const char *who, int value)
{
    /* 取得鎖；拿不到就一直等（portMAX_DELAY） */
    xSemaphoreTake(s_bus_mutex, portMAX_DELAY);

    /* ===== 臨界區（critical section）開始 ===== */
    ESP_LOGI(TAG, ">> %s 取得匯流排，開始傳輸 value=%d", who, value);
    vTaskDelay(pdMS_TO_TICKS(100));   /* 模擬傳輸第一段 */
    ESP_LOGI(TAG, "   %s 傳輸中... (若沒有 Mutex，這裡會被別人插隊)", who);
    vTaskDelay(pdMS_TO_TICKS(100));   /* 模擬傳輸第二段 */
    ESP_LOGI(TAG, "<< %s 傳輸完成，釋放匯流排", who);
    /* ===== 臨界區結束 ===== */

    xSemaphoreGive(s_bus_mutex);      /* 一定要記得釋放！否則別人永遠拿不到 */
}

static void task_a(void *pv)
{
    int v = 0;
    while (1) {
        use_shared_bus("Task-A", v++);
        vTaskDelay(pdMS_TO_TICKS(300));
    }
}

static void task_b(void *pv)
{
    int v = 1000;
    while (1) {
        use_shared_bus("Task-B", v++);
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}

void app_main(void)
{
    s_bus_mutex = xSemaphoreCreateMutex();
    if (s_bus_mutex == NULL) {
        ESP_LOGE(TAG, "Mutex 建立失敗");
        return;
    }

    xTaskCreate(task_a, "task_a", 2560, NULL, 5, NULL);
    xTaskCreate(task_b, "task_b", 2560, NULL, 5, NULL);
}
