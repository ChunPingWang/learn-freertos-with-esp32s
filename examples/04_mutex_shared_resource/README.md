# 範例 04：Mutex —— 保護共享資源

## 🎯 情境
兩個 Task 都要使用同一條匯流排（I2C/SPI/共享記憶體）。若同時使用會互相插隊、資料錯亂。用 **Mutex** 確保一次只有一個 Task 進入「臨界區」。

## 🧩 用到的 FreeRTOS 功能
- `xSemaphoreCreateMutex()`
- `xSemaphoreTake()` / `xSemaphoreGive()`

## 🔌 接線圖
**不需要任何外接零件**，只用 USB 接上電腦看 log 即可（共享「匯流排」以 console 輸出模擬）。

```
   ESP32-S3 開發板 ──[USB]── 電腦
```

## 🖥️ 預期輸出（有 Mutex：完整不交錯）
```
I (325) MUTEX: >> Task-A 取得匯流排，開始傳輸 value=0
I (425) MUTEX:    Task-A 傳輸中... (若沒有 Mutex，這裡會被別人插隊)
I (525) MUTEX: << Task-A 傳輸完成，釋放匯流排
I (530) MUTEX: >> Task-B 取得匯流排，開始傳輸 value=1000
I (630) MUTEX:    Task-B 傳輸中...
I (730) MUTEX: << Task-B 傳輸完成，釋放匯流排
```
每次傳輸的三行 log 一定「連在一起」，不會被對方插進來。

## 🔧 動手改改看（看壞掉的樣子）
1. **把 `xSemaphoreTake` / `xSemaphoreGive` 兩行都註解掉**，重新燒錄。你會看到 Task-A 和 Task-B 的訊息交錯穿插——這就是沒有保護的共享資源災難。
2. 故意在拿到鎖後忘記 `xSemaphoreGive`（註解掉釋放那行），觀察另一個 Task 從此再也拿不到鎖、永遠卡住（這是真實專案常見的 bug）。

## ⚠️ 使用重點
- **拿了鎖一定要還**：`Take` 和 `Give` 要成對。
- **臨界區越短越好**：持有鎖的時間越久，別的 Task 等越久。
- **不要在 ISR 裡用 Mutex**（ISR 同步請用範例 05 的 Binary Semaphore）。
