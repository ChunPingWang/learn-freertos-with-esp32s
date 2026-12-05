/*
 * 範例 09：🏆 智慧感測器整合專案
 * -------------------------------------------------
 * 這是前面所有觀念的綜合實戰，模擬一個真實的小型 IoT 節點：
 *
 *   [感測 Task] 每 1 秒讀一次溫溼度(模擬) ──(Queue)──► [處理 Task]
 *                                                        │
 *                             判斷是否超過告警門檻 ────────┤
 *                                                        ▼
 *   [按鈕 ISR] 按下 BOOT ──(Binary Sem)──► [按鈕 Task] 切換「靜音/取消告警」
 *                                                        │
 *   [告警 Task] 等待告警事件(Event Group) ─► 閃爍 LED + 印警告（除非被靜音）
 *
 *   [心跳 Timer] 每 5 秒印一次系統健康狀態（free heap / stack 水位）
 *
 * 用到：Task、Queue、Mutex、Binary Semaphore + ISR、Event Group、Software Timer
 *
 * 硬體：
 *   - BOOT 按鈕 GPIO0（內建，不用接線）
 *   - LED GPIO2（依板子調整；沒有也能看 log）
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "freertos/timers.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "SMART";

/* ---------- 硬體腳位 ---------- */
#define LED_GPIO     GPIO_NUM_2
#define BUTTON_GPIO  GPIO_NUM_0

/* ---------- 告警門檻 ---------- */
#define TEMP_ALARM_THRESHOLD  30.0f

/* ---------- Event Group bits ---------- */
#define BIT_ALARM_ON   (1 << 0)

/* ---------- 資料結構 ---------- */
typedef struct {
    int   seq;
    float temperature;
    float humidity;
} sensor_data_t;

/* ---------- 全域同步物件 ---------- */
static QueueHandle_t      s_data_queue  = NULL;  /* 感測 -> 處理 */
static SemaphoreHandle_t  s_btn_sem     = NULL;  /* ISR -> 按鈕 Task */
static SemaphoreHandle_t  s_state_mutex = NULL;  /* 保護 s_muted */
static EventGroupHandle_t s_events      = NULL;  /* 告警事件 */

/* 受 Mutex 保護的共享狀態：是否靜音告警 */
static bool s_muted = false;

/* =====================================================================
 * 1) 感測 Task：每秒產生一筆模擬溫溼度，送進 Queue
 * ===================================================================== */
static void sensor_task(void *pv)
{
    int seq = 0;
    while (1) {
        /* 用 seq 做出會上下起伏、偶爾破表的假資料（免用亂數） */
        float t = 25.0f + (float)((seq * 7) % 20);      /* 25 ~ 44 之間跳動 */
        sensor_data_t d = {
            .seq = seq++,
            .temperature = t,
            .humidity = 50.0f + (float)((seq * 3) % 30),
        };
        xQueueSend(s_data_queue, &d, pdMS_TO_TICKS(50));
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/* =====================================================================
 * 2) 處理 Task：從 Queue 取資料，判斷是否超過門檻 -> 設定/清除告警事件
 * ===================================================================== */
static void process_task(void *pv)
{
    sensor_data_t d;
    while (1) {
        if (xQueueReceive(s_data_queue, &d, portMAX_DELAY) == pdTRUE) {
            ESP_LOGI(TAG, "資料 #%d  溫度=%.1f°C  溼度=%.0f%%", d.seq, d.temperature, d.humidity);

            if (d.temperature >= TEMP_ALARM_THRESHOLD) {
                xEventGroupSetBits(s_events, BIT_ALARM_ON);
            } else {
                xEventGroupClearBits(s_events, BIT_ALARM_ON);
            }
        }
    }
}

/* =====================================================================
 * 3) 告警 Task：等待告警事件，閃 LED 並印警告（若未被靜音）
 * ===================================================================== */
static void alarm_task(void *pv)
{
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);

    while (1) {
        /* 等待 BIT_ALARM_ON；設定後不清除，持續成立就持續告警 */
        xEventGroupWaitBits(s_events, BIT_ALARM_ON, pdFALSE, pdTRUE, portMAX_DELAY);

        /* 讀取靜音狀態（共享變數，用 Mutex 保護） */
        bool muted;
        xSemaphoreTake(s_state_mutex, portMAX_DELAY);
        muted = s_muted;
        xSemaphoreGive(s_state_mutex);

        if (!muted) {
            ESP_LOGW(TAG, "🚨 高溫告警！LED 閃爍中（按 BOOT 可靜音）");
            gpio_set_level(LED_GPIO, 1);
            vTaskDelay(pdMS_TO_TICKS(150));
            gpio_set_level(LED_GPIO, 0);
            vTaskDelay(pdMS_TO_TICKS(150));
        } else {
            gpio_set_level(LED_GPIO, 0);
            vTaskDelay(pdMS_TO_TICKS(300));  /* 靜音時降低輪詢頻率 */
        }
    }
}

/* =====================================================================
 * 4) 按鈕 ISR + Task：按 BOOT 切換靜音狀態
 * ===================================================================== */
static void IRAM_ATTR button_isr(void *arg)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(s_btn_sem, &woken);
    if (woken) portYIELD_FROM_ISR();
}

static void button_task(void *pv)
{
    while (1) {
        if (xSemaphoreTake(s_btn_sem, portMAX_DELAY) == pdTRUE) {
            xSemaphoreTake(s_state_mutex, portMAX_DELAY);
            s_muted = !s_muted;
            bool now = s_muted;
            xSemaphoreGive(s_state_mutex);

            ESP_LOGI(TAG, "🔘 按鈕按下 -> 告警%s", now ? "已靜音 🔇" : "已開啟 🔔");
            vTaskDelay(pdMS_TO_TICKS(200));  /* 簡易去彈跳 */
        }
    }
}

/* =====================================================================
 * 5) 心跳 Timer：每 5 秒印一次系統健康狀態
 * ===================================================================== */
static void health_cb(TimerHandle_t t)
{
    ESP_LOGI(TAG, "🩺 健康檢查：free heap=%lu bytes", (unsigned long)esp_get_free_heap_size());
}

/* =====================================================================
 * app_main：建立所有物件與 Task
 * ===================================================================== */
void app_main(void)
{
    ESP_LOGI(TAG, "=== 智慧感測器整合專案啟動 ===");

    /* 建立同步物件 */
    s_data_queue  = xQueueCreate(10, sizeof(sensor_data_t));
    s_btn_sem     = xSemaphoreCreateBinary();
    s_state_mutex = xSemaphoreCreateMutex();
    s_events      = xEventGroupCreate();

    if (!s_data_queue || !s_btn_sem || !s_state_mutex || !s_events) {
        ESP_LOGE(TAG, "同步物件建立失敗，記憶體不足");
        return;
    }

    /* 設定按鈕中斷 */
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    gpio_config(&io);
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_GPIO, button_isr, NULL);

    /* 建立 Task（優先權：按鈕最高，告警次之，感測/處理一般） */
    xTaskCreate(sensor_task,  "sensor",  3072, NULL, 4, NULL);
    xTaskCreate(process_task, "process", 3072, NULL, 5, NULL);
    xTaskCreate(alarm_task,   "alarm",   3072, NULL, 6, NULL);
    xTaskCreate(button_task,  "button",  2560, NULL, 7, NULL);

    /* 建立並啟動心跳計時器 */
    TimerHandle_t health = xTimerCreate("health", pdMS_TO_TICKS(5000), pdTRUE, NULL, health_cb);
    xTimerStart(health, 0);

    ESP_LOGI(TAG, "全部就緒！觀察 log，溫度 >= %.0f°C 會告警，按 BOOT 可靜音。", TEMP_ALARM_THRESHOLD);
}
