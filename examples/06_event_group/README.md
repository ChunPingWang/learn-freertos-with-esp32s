# 範例 06：Event Group —— 等待多個條件

## 🎯 情境
上傳資料前，必須「Wi-Fi 已連線」**且**「感測器已校正完成」。這兩件事由不同 Task 在不同時間完成。用 **Event Group** 等待多個條件同時成立。

## 🧩 用到的 FreeRTOS 功能
- `xEventGroupCreate()`
- `xEventGroupSetBits()`：某事件達成時點亮對應 bit
- `xEventGroupWaitBits()`：一次等待多個 bit，可選 AND / OR

## 🔌 接線圖
**不需要任何外接零件**，只用 USB 接上電腦看 log 即可（Wi-Fi/感測器皆以模擬呈現）。

```
   ESP32-S3 開發板 ──[USB]── 電腦
```

## 🖥️ 預期輸出
```
I (305) EVTGRP: [上傳] 等待 Wi-Fi 連線 且 感測器就緒 ...
I (2305) EVTGRP: [Wi-Fi] 已連線 ✅ -> 設定 BIT_WIFI_CONNECTED
I (3805) EVTGRP: [感測器] 校正完成 ✅ -> 設定 BIT_SENSOR_READY
I (3806) EVTGRP: [上傳] 兩個條件都滿足了！開始上傳資料到雲端 🚀
```
注意上傳 Task 一直等到「第二個」條件（3.5 秒的感測器）也完成後，才在 3806ms 放行。

## 🔧 動手改改看
1. 把 `xEventGroupWaitBits` 的第 4 個參數（`xWaitForAllBits`）改成 `pdFALSE`（OR 邏輯），上傳會在「第一個」條件達成（Wi-Fi，2 秒）就放行。
2. 把第 3 個參數（`xClearOnExit`）改成 `pdTRUE`，等到後會自動清除 bit——適合「每輪都要重新等齊」的場景。
3. 加上第三個條件 `BIT_TIME_SYNCED`，體會多條件組合。

## 💡 Event Group vs Queue/Semaphore
- Queue：傳「資料」。
- Semaphore：單一事件計數/同步。
- **Event Group：多個布林條件的組合判斷（AND/OR），且可同時喚醒多個等待者。**
