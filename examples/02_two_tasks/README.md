# 範例 02：兩個 Task 並行（LED 閃爍 + 報時）

## 🎯 情境
LED 要穩定每 250ms 閃一次（系統心跳），同時每秒印出運作秒數。兩件事互不拖累——這正是超級大迴圈做不好的事。

## 🧩 用到的 FreeRTOS 功能
- 多個 `xTaskCreate()` 並行
- 相同優先權時的時間片輪流

## 🔌 硬體與接線圖
- 板載 LED（程式預設 `GPIO_NUM_2`）。若你的板子 LED 在別的腳位（如 S3 常見 GPIO 48 的 RGB LED），請修改 `LED_GPIO`。
- 沒有 LED 也沒關係，報時 log 照常運作。

```
  使用板載 LED → 免接線。若要外接：

                      ┌──────────────┐
         GPIO2 ───────┤ 330Ω 電阻    ├────►│───────┐
                      └──────────────┘   LED          │
                                        (長腳+ 陽極)   │
          GND ────────────────────────────────────────┘
                                        (短腳- 陰極)

  ※ 務必串一顆限流電阻(220~1kΩ)；LED 有極性，長腳接 GPIO、短腳接 GND。
```

## ▶️ 執行
```bash
idf.py set-target esp32s3
idf.py -p /dev/ttyUSB0 flash monitor
```

## 🖥️ 預期輸出
```
I (305) TWO_TASKS: 建立兩個並行 Task：led_task 與 clock_task
I (325) TWO_TASKS: 系統已運作 0 秒（LED 仍在穩定閃爍）
I (1325) TWO_TASKS: 系統已運作 1 秒（LED 仍在穩定閃爍）
```
同時 LED 以約 2Hz 的頻率閃爍。

## 🔧 動手改改看
1. 把 `clock_task` 的優先權改成 10（比 led 高）。因為它每秒都會 Blocked 1 秒，所以 led 仍能正常跑——理解「高優先權只要會 Blocked 就不會餓死別人」。
2. 故意在 `clock_task` 裡把 `vTaskDelay` 拿掉改成 `while(1){}` 空轉，觀察看門狗（Task WDT）重啟系統。
