# 範例 05：Binary Semaphore + ISR —— 按鈕喚醒 Task

## 🎯 情境
按下按鈕觸發硬體中斷（ISR）。ISR 只做最少的事——發出一個訊號；真正的處理交給一個 Task。這是嵌入式最經典的「ISR 快速通知 → Task 慢慢處理」架構。

## 🧩 用到的 FreeRTOS 功能
- `xSemaphoreCreateBinary()`
- `xSemaphoreGiveFromISR()`（ISR 專用版本）
- `portYIELD_FROM_ISR()`
- GPIO 中斷：`gpio_install_isr_service()` / `gpio_isr_handler_add()`

## 🔌 硬體與接線圖
- 直接用開發板上的 **BOOT 按鈕（GPIO0）**，不用額外接線即可測試。
- 若要外接按鈕：一端接 GPIO0，另一端接 GND（程式已啟用內部上拉）。

```
  使用板載 BOOT 按鈕 → 免接線，直接按即可。若要外接：

                         ┌───────────┐
         GPIO0 ──────────┤  按鈕     ├────────── GND
                         └───────────┘
                 (按下時 GPIO0 接到 GND → 下降緣 NEGEDGE 觸發 ISR)

  ※ 程式已啟用內部上拉，平時為高電位，按下變低電位，不需外接電阻。
```

## ▶️ 執行與操作
```bash
idf.py set-target esp32s3
idf.py -p /dev/ttyUSB0 flash monitor
```
燒錄後，**按 BOOT 按鈕**。

## 🖥️ 預期輸出
```
I (305) BTN_ISR: 準備完成！請按下 BOOT 按鈕（GPIO0）試試看。
I (2150) BTN_ISR: 按鈕被按下！這是第 1 次（在 Task 裡慢慢處理）
I (3820) BTN_ISR: 按鈕被按下！這是第 2 次（在 Task 裡慢慢處理）
```

## ⚠️ ISR 三大鐵則（本範例的重點）
1. **要快**：`button_isr_handler` 只發 semaphore，沒有任何 log 或延遲。
2. **用 `FromISR` 版 API**：是 `xSemaphoreGiveFromISR`，不是 `xSemaphoreGive`。
3. **不能阻塞**：ISR 裡絕不能 `vTaskDelay()` 或 `xSemaphoreTake(..., portMAX_DELAY)`。

## 🔧 動手改改看
1. 把處理 Task 的優先權改低（如 2），觀察 `portYIELD_FROM_ISR` 的切換差異。
2. 用機械按鈕時可能看到一次按下觸發多次——這叫「彈跳（bounce）」。試著調整 `vTaskDelay(200)` 的去彈跳時間。
