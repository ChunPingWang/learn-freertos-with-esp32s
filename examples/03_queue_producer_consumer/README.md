# 範例 03：Queue —— 生產者 / 消費者

## 🎯 情境
感測器每 500ms 產生一筆資料，交給另一個處理較慢（800ms）的 Task。用 **Queue** 當中間緩衝區，資料不會錯亂、不會遺失（除非塞爆）。

## 🧩 用到的 FreeRTOS 功能
- `xQueueCreate()` / `xQueueSend()` / `xQueueReceive()`
- `portMAX_DELAY`：沒資料時 Blocked 等待，不佔 CPU

## 💡 為什麼不用全域變數就好？
如果兩個 Task 直接讀寫同一個全域變數，可能在「寫到一半」時被切換，導致資料錯亂（race condition）。Queue 內部已經處理好互斥與同步，是最安全的作法。

## 🔌 接線圖
**不需要任何外接零件**，只用 USB 接上電腦看 log 即可。

```
   ESP32-S3 開發板 ──[USB]── 電腦
```

## ▶️ 執行
```bash
idf.py set-target esp32s3
idf.py -p /dev/ttyUSB0 flash monitor
```

## 🖥️ 預期輸出
```
I (325) QUEUE: [生產者] 送出 id=0, temp=25.5
I (330) QUEUE:     [消費者] 收到 id=0, temp=25.5 -> 處理中...
I (825) QUEUE: [生產者] 送出 id=1, temp=26.0
I (1130) QUEUE:     [消費者] 收到 id=1, temp=26.0 -> 處理中...
...
W (xxxx) QUEUE: [生產者] Queue 滿了，資料丟失！   ← 消費者太慢，緩衝區塞滿後才會出現
```
因為消費者比生產者慢，一段時間後 Queue 會被塞滿，開始看到警告——這正是真實系統要處理的「背壓（backpressure）」。

## 🔧 動手改改看
1. 把 Queue 容量從 5 改成 1，警告會更快出現。
2. 把消費者的處理時間改成 300ms（比生產快），Queue 永遠不會滿。
3. 用 `uxQueueMessagesWaiting(s_queue)` 印出目前 Queue 裡還積了幾筆。
