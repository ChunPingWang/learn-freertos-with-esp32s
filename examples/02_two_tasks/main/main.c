/*
 * 範例 02：兩個 Task 並行 —— LED 閃爍 + 每秒報時
 * -------------------------------------------------
 * 情境：
 *   你希望一顆 LED 穩定地每 250ms 閃一次（代表「系統還活著」的心跳），
 *   同時另一個 Task 每秒印出一次運作秒數。兩者互不干擾。
 *   這展示了 RTOS 最核心的價值：多件事「看起來同時」在跑。
 *
 * 重點：
 *   - 兩個獨立 Task，各有自己的 while(1) 與 vTaskDelay
 *   - 優先權相同時由排程器自動輪流
 *   - 用 GPIO 控制板載 LED（預設 GPIO 2，可依你的板子調整）
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "TWO_TASKS";

#define LED_GPIO  GPIO_NUM_2   /* 依你的開發板修改；很多 S3 板是 GPIO_NUM_48(RGB) */

/* Task A：每 250ms 切換 LED 狀態 */
static void led_task(void *pv)
{
    gpio_reset_pin(LED_GPIO);
    gpio_set_direction(LED_GPIO, GPIO_MODE_OUTPUT);

    int level = 0;
    while (1) {
        level = !level;
        gpio_set_level(LED_GPIO, level);
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}

/* Task B：每 1 秒印出運作秒數 */
static void clock_task(void *pv)
{
    int seconds = 0;
    while (1) {
        ESP_LOGI(TAG, "系統已運作 %d 秒（LED 仍在穩定閃爍）", seconds);
        seconds++;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "建立兩個並行 Task：led_task 與 clock_task");

    /* 兩個 Task 給相同優先權 5，排程器會自動在它們之間切換 */
    xTaskCreate(led_task,   "led",   2048, NULL, 5, NULL);
    xTaskCreate(clock_task, "clock", 2048, NULL, 5, NULL);
}
