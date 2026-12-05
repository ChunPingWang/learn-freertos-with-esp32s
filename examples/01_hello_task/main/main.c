/*
 * 範例 01：Hello Task —— 你的第一個 FreeRTOS Task
 * -------------------------------------------------
 * 情境：
 *   讓一個 Task 每隔 1 秒印出一次問候語與計數。
 *   這是理解「Task = 一個會不斷執行、中間會休息的函式」最基礎的範例。
 *
 * 重點 API：
 *   - xTaskCreate()  建立一個 Task
 *   - vTaskDelay()   讓 Task 休息（進入 Blocked，不佔 CPU）
 *   - pdMS_TO_TICKS() 把毫秒換算成 FreeRTOS 的 tick 數
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "HELLO";

/* 這就是一個 Task：一個「永不 return」的函式 */
static void hello_task(void *pvParameters)
{
    int count = 0;
    while (1) {
        ESP_LOGI(TAG, "Hello from FreeRTOS task! count = %d", count);
        count++;

        /* 休息 1000ms。這段期間 CPU 可以去跑別的 Task，
         * 絕對不要用 while 空轉來等待！ */
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "app_main 啟動，準備建立 hello_task ...");

    /*
     * xTaskCreate 參數說明：
     *   hello_task  : Task 的函式
     *   "hello"     : Task 名稱（除錯/vTaskList 會顯示）
     *   2048        : 堆疊大小（bytes）
     *   NULL        : 傳給 Task 的參數（這裡不用）
     *   5           : 優先權（數字越大越優先，0 是最低的 idle 等級）
     *   NULL        : 回傳的 TaskHandle（不需要就填 NULL）
     */
    xTaskCreate(hello_task, "hello", 2048, NULL, 5, NULL);

    /* 注意：app_main 自己也是一個 Task，它 return 後會被系統回收，
     * 但我們建立的 hello_task 會繼續存活並執行。 */
    ESP_LOGI(TAG, "app_main 建立完成，即將結束（hello_task 會繼續跑）");
}
