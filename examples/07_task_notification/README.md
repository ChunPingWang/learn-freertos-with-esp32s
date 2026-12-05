# 範例 07：Task Notification —— 最輕量的通知

## 🎯 情境
和範例 05 類似是「一個 Task 通知另一個 Task」，但不需要建立任何 Semaphore / Queue 物件。每個 Task 自帶一個通知值，直接對它發通知。速度最快、記憶體最省，是**一對一通知**的首選。

## 🧩 用到的 FreeRTOS 功能
- `xTaskNotify()` / `xTaskNotifyWait()`（可帶一個 32-bit 值）
- `xTaskNotifyGive()` / `ulTaskNotifyTake()`（當輕量 semaphore 用）

## 🔌 接線圖
**不需要任何外接零件**，只用 USB 接上電腦看 log 即可。

```
   ESP32-S3 開發板 ──[USB]── 電腦
```

## 🖥️ 預期輸出
```
I (1305) NOTIFY: [發送] 已通知 worker，value=100
I (1306) NOTIFY:     [worker] 收到通知，value=100 -> 處理完成
I (2305) NOTIFY: [發送] 已通知 worker，value=101
I (2306) NOTIFY:     [worker] 收到通知，value=101 -> 處理完成
```

## ⚖️ 什麼時候用 Task Notification？
| 需求 | 建議 |
|------|------|
| 一對一、單純通知/傳一個值 | ✅ **Task Notification**（最快） |
| 多個 Task 共用、要排隊傳多筆資料 | Queue |
| ISR 通知多個等待者 | Binary/Counting Semaphore |
| 多條件 AND/OR | Event Group |

## ⚠️ 限制
Task Notification 是「指定通知某一個 Task」，無法像 Queue/Semaphore 那樣多對多共用。

## 🔧 動手改改看
1. 把 `xTaskNotify` 改成 `xTaskNotifyGive`、`xTaskNotifyWait` 改成 `ulTaskNotifyTake(pdTRUE, portMAX_DELAY)`，體會「當成 semaphore」的最簡用法。
2. 從 ISR 通知：改用 `vTaskNotifyGiveFromISR()`，即可取代範例 05 的 semaphore 寫法且更輕量。
