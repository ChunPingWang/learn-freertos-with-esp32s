# 範例 01：Hello Task

## 🎯 情境
你剛裝好環境，想確認「能不能建立一個 Task 並看到它在跑」。本範例建立一個 Task，每秒印出一次問候與計數。

## 🧩 用到的 FreeRTOS 功能
- `xTaskCreate()`：建立 Task
- `vTaskDelay()` + `pdMS_TO_TICKS()`：讓 Task 休息、不佔 CPU

## 🔌 接線圖
**不需要任何外接零件**，只要用 USB 把開發板接上電腦即可（供電 + 燒錄 + 看 log）。

```
   ESP32-S3 開發板 ──[USB]── 電腦
```

## ▶️ 編譯與執行
```bash
idf.py set-target esp32s3      # ESP32-S2 請改成 esp32s2
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

## 🖥️ 預期輸出
```
I (300) HELLO: app_main 啟動，準備建立 hello_task ...
I (305) HELLO: app_main 建立完成，即將結束（hello_task 會繼續跑）
I (325) HELLO: Hello from FreeRTOS task! count = 0
I (1325) HELLO: Hello from FreeRTOS task! count = 1
I (2325) HELLO: Hello from FreeRTOS task! count = 2
```
注意兩次輸出間隔約 1000ms（看 log 前面的毫秒數）。

## 🔧 動手改改看
1. 把 `vTaskDelay` 改成 500ms，觀察輸出變快。
2. 把 stack size 從 2048 改成 512，再在 Task 裡放一個大陣列，觀察堆疊溢位當機（Stack canary）。
3. 再 `xTaskCreate` 第二個 Task，印不同訊息，看兩個 Task 交錯輸出。
