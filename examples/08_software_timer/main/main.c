/*
 * 範例 08：Software Timer（軟體計時器）
 * -------------------------------------------------
 * 情境：
 *   你需要「每 2 秒自動做一次心跳」以及「某事件發生後 5 秒做一次性動作」。
 *   如果每個週期性工作都開一個 Task + vTaskDelay，會浪費記憶體。
 *   Software Timer 讓你註冊回呼函式，由系統的 Timer Service 統一觸發，
 *   不需為每個計時都開一個 Task。
 *
 * 重點 API：
 *   - xTimerCreate()    建立計時器（可選週期性 auto-reload 或單次 one-shot）
 *   - xTimerStart()     啟動
 *   - 回呼函式在「Timer Service Task」中執行
 *
 * ⚠️ 計時器回呼裡「不可以」呼叫會阻塞的 API（例如 vTaskDelay 或無限等待），
 *    否則會卡住整個 Timer Service。回呼要快進快出。
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/timers.h"
#include "esp_log.h"

static const char *TAG = "TIMER";

/* 週期性計時器回呼：每 2 秒觸發一次 */
static void heartbeat_cb(TimerHandle_t xTimer)
{
    static int beat = 0;
    ESP_LOGI(TAG, "💓 心跳 #%d（每 2 秒的週期性計時器）", beat++);
}

/* 單次計時器回呼：只會觸發一次 */
static void oneshot_cb(TimerHandle_t xTimer)
{
    ESP_LOGI(TAG, "⏰ 單次計時器觸發：開機 5 秒後的一次性動作完成");
}

void app_main(void)
{
    /* 週期性計時器：period=2000ms，pdTRUE 代表 auto-reload（重複觸發） */
    TimerHandle_t heartbeat = xTimerCreate(
        "heartbeat",
        pdMS_TO_TICKS(2000),
        pdTRUE,                 /* auto-reload：週期性 */
        NULL,                   /* timer ID（可用來區分多個計時器） */
        heartbeat_cb);

    /* 單次計時器：period=5000ms，pdFALSE 代表 one-shot（只觸發一次） */
    TimerHandle_t oneshot = xTimerCreate(
        "oneshot",
        pdMS_TO_TICKS(5000),
        pdFALSE,                /* one-shot：單次 */
        NULL,
        oneshot_cb);

    if (heartbeat == NULL || oneshot == NULL) {
        ESP_LOGE(TAG, "計時器建立失敗");
        return;
    }

    /* 啟動兩個計時器。第二個參數是「等待命令佇列的 timeout」，填 0 即可 */
    xTimerStart(heartbeat, 0);
    xTimerStart(oneshot, 0);

    ESP_LOGI(TAG, "計時器已啟動：心跳每 2 秒，單次計時 5 秒後觸發一次");
}
