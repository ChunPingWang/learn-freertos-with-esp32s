# 範例 08：Software Timer（軟體計時器）

## 🎯 情境
需要「每 2 秒自動心跳」與「開機後 5 秒執行一次性動作」。不必為每個計時都開一個 Task，用 **Software Timer** 註冊回呼即可，由系統統一觸發、省資源。

## 🧩 用到的 FreeRTOS 功能
- `xTimerCreate()`：`pdTRUE` = 週期性 auto-reload；`pdFALSE` = 單次 one-shot
- `xTimerStart()`

## 🔌 接線圖
**不需要任何外接零件**，只用 USB 接上電腦看 log 即可。

```
   ESP32-S3 開發板 ──[USB]── 電腦
```

## 🖥️ 預期輸出
```
I (305) TIMER: 計時器已啟動：心跳每 2 秒，單次計時 5 秒後觸發一次
I (2305) TIMER: 💓 心跳 #0（每 2 秒的週期性計時器）
I (4305) TIMER: 💓 心跳 #1（每 2 秒的週期性計時器）
I (5305) TIMER: ⏰ 單次計時器觸發：開機 5 秒後的一次性動作完成
I (6305) TIMER: 💓 心跳 #2（每 2 秒的週期性計時器）
```
心跳每 2 秒出現；單次計時器只在 5 秒處出現一次，之後不再觸發。

## ⚠️ 重要限制
計時器回呼在「Timer Service Task」中執行，**回呼裡不可呼叫會阻塞的 API**（如 `vTaskDelay`、無限等待的 `xQueueReceive`），否則會卡住所有計時器。回呼要「快進快出」，耗時工作請改用通知喚醒其他 Task。

## 🔧 動手改改看
1. 用 `xTimerChangePeriod()` 動態改變心跳頻率。
2. 用 `xTimerStop()` / `xTimerStart()` 做「暫停/繼續」。
3. 用 timer ID（`pvTimerGetTimerID`）讓多個計時器共用同一個回呼函式並加以區分。

## 💡 與 esp_timer 的差異
ESP-IDF 另有高精度的 `esp_timer`（微秒等級）。FreeRTOS Software Timer 精度為 tick 等級（預設 1ms），適合一般週期性邏輯；需要高精度或在 ISR 情境時考慮 `esp_timer`。
