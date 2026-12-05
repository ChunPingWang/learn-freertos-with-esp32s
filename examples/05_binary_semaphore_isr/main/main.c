/*
 * 範例 05：Binary Semaphore + ISR —— 按鈕中斷喚醒 Task
 * -------------------------------------------------
 * 情境：
 *   接一顆按鈕到 GPIO。當按鈕被按下時，會觸發硬體中斷（ISR）。
 *   ISR 必須很快，所以它「只做一件事」：發出一個 Binary Semaphore 通知；
 *   真正耗時的處理交給一個 Task 去做。這是嵌入式最經典的
 *   「ISR 快速通知 → Task 慢慢處理」模式。
 *
 * 重點：
 *   - gpio ISR 的註冊與 FromISR 版本 API
 *   - Binary Semaphore 當「事件旗標」
 *   - portYIELD_FROM_ISR()：讓被喚醒的高優先權 Task 立刻執行
 *
 * ISR 三大鐵則：
 *   1. 要快      2. 用 FromISR 版 API   3. 不能呼叫會阻塞的 API
 */

#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "BTN_ISR";

#define BUTTON_GPIO  GPIO_NUM_0   /* 多數開發板的 BOOT 按鈕就是 GPIO0，方便直接測試 */

static SemaphoreHandle_t s_button_sem = NULL;

/* ISR：按鈕按下時由硬體自動呼叫。放在 IRAM 中以求最快。
 * 注意：這裡「只」釋放 semaphore，不做任何耗時或會阻塞的事。 */
static void IRAM_ATTR button_isr_handler(void *arg)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    /* 從 ISR 發出 semaphore，一定要用 FromISR 版本 */
    xSemaphoreGiveFromISR(s_button_sem, &higher_priority_task_woken);

    /* 如果被喚醒的 Task 優先權比目前更高，要求立刻切換過去 */
    if (higher_priority_task_woken == pdTRUE) {
        portYIELD_FROM_ISR();
    }
}

/* 處理 Task：平常 Blocked 在 semaphore 上，被按鈕喚醒才動作 */
static void button_handler_task(void *pv)
{
    int press_count = 0;
    while (1) {
        /* 等待 ISR 發出的 semaphore，沒事件時完全不佔 CPU */
        if (xSemaphoreTake(s_button_sem, portMAX_DELAY) == pdTRUE) {
            press_count++;
            ESP_LOGI(TAG, "按鈕被按下！這是第 %d 次（在 Task 裡慢慢處理）", press_count);
            /* 簡單的軟體去彈跳：處理後休息一下，忽略短時間的連續抖動 */
            vTaskDelay(pdMS_TO_TICKS(200));
        }
    }
}

void app_main(void)
{
    /* 1) 建立 Binary Semaphore */
    s_button_sem = xSemaphoreCreateBinary();
    if (s_button_sem == NULL) {
        ESP_LOGE(TAG, "Semaphore 建立失敗");
        return;
    }

    /* 2) 設定按鈕 GPIO：輸入 + 內部上拉 + 下降緣觸發中斷 */
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_NEGEDGE,   /* 按下接地 → 下降緣 */
    };
    gpio_config(&io_conf);

    /* 3) 建立處理 Task（給較高優先權 10，一有事件就能馬上處理） */
    xTaskCreate(button_handler_task, "btn_handler", 2560, NULL, 10, NULL);

    /* 4) 安裝 GPIO ISR 服務，並註冊我們的 handler */
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_GPIO, button_isr_handler, NULL);

    ESP_LOGI(TAG, "準備完成！請按下 BOOT 按鈕（GPIO0）試試看。");
}
