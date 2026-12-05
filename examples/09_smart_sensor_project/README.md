# 範例 09：🏆 智慧感測器整合專案

前面 8 個範例的綜合實戰，模擬一個真實的小型 IoT 節點。**一次用上所有 FreeRTOS 核心機制。**

## 🗺️ 系統架構
```
[感測 Task] 每秒讀溫溼度 ──(Queue)──► [處理 Task] 判斷門檻
                                            │
                                   設定/清除告警事件
                                            ▼  (Event Group)
[按鈕 ISR] 按 BOOT ─(Binary Sem)─► [按鈕 Task] 切換靜音(Mutex 保護)
                                            │
[告警 Task] 等待告警事件 ──► 閃 LED + 印警告（未靜音時）

[心跳 Timer] 每 5 秒印 free heap
```

## 🧩 用到的 FreeRTOS 功能（全餐）
| 機制 | 用途 |
|------|------|
| Task ×4 | 感測 / 處理 / 告警 / 按鈕 |
| Queue | 感測資料傳給處理 Task |
| Event Group | 告警事件通知 |
| Binary Semaphore + ISR | 按鈕中斷 |
| Mutex | 保護共享的「靜音」狀態 |
| Software Timer | 週期性健康檢查 |

## 🔌 硬體與接線圖
- BOOT 按鈕（GPIO0，內建免接線）
- LED（GPIO2，依板子調整；沒有也能看 log）

```
  兩者都用板載元件 → 免接線，直接燒錄即可。若要外接：

   ESP32-S3
   ┌──────────┐
   │  GPIO2 ──┼──[330Ω]──►│──┐        （LED，長腳接 GPIO、短腳接 GND）
   │          │          LED │
   │  GPIO0 ──┼──[按鈕]──┐    │        （按鈕另一端接 GND）
   │   GND ───┼──────────┴────┘
   └──────────┘
```

### 選配：接真實 I2C 溫溼度感測器（延伸挑戰）
預設用模擬資料，不接也能跑。若要接 SHT3x / BME280：

```
   ESP32-S3                      SHT3x / BME280 (I2C)
   ┌──────────┐                  ┌──────────────┐
   │   3V3 ───┼──────────────────┤ VCC          │
   │   GND ───┼──────────────────┤ GND          │
   │  GPIO8 ──┼───── SDA ─────────┤ SDA          │
   │  GPIO9 ──┼───── SCL ─────────┤ SCL          │
   └──────────┘                  └──────────────┘
   ※ I2C 需 4.7kΩ 上拉（多數模組已內建）；此時請用 Mutex 保護 I2C 匯流排。
```

## ▶️ 執行
```bash
idf.py set-target esp32s3
idf.py -p /dev/ttyUSB0 flash monitor
```

## 🖥️ 預期輸出（節錄）
```
I (305) SMART: === 智慧感測器整合專案啟動 ===
I (315) SMART: 全部就緒！觀察 log，溫度 >= 30°C 會告警，按 BOOT 可靜音。
I (1325) SMART: 資料 #0  溫度=25.0°C  溼度=50%
I (2325) SMART: 資料 #1  溫度=32.0°C  溼度=53%
W (2330) SMART: 🚨 高溫告警！LED 閃爍中（按 BOOT 可靜音）
I (4100) SMART: 🔘 按鈕按下 -> 告警已靜音 🔇
I (5315) SMART: 🩺 健康檢查：free heap=298xxx bytes
```

## 🔧 延伸挑戰（把它變成真的產品）
1. 把模擬溫度換成真的感測器（如 DHT22 / SHT3x 走 I2C）——這時候 Mutex 就要用來保護 I2C 匯流排。
2. 加一個 Task 把資料透過 Wi-Fi / MQTT 上傳（這時可用範例 06 的 Event Group 等「Wi-Fi 連上才上傳」）。
3. 用 `uxTaskGetStackHighWaterMark()` 在健康檢查裡印出每個 Task 的堆疊水位，調整到剛好夠用。
4. 把告警門檻做成可由按鈕長按調整，並存到 NVS（開機記憶）。

## 🎓 讀完這個範例，你已經具備
- 把一個需求拆解成多個 Task 的能力
- 正確選用 Queue / Semaphore / Mutex / Event Group / Timer 的判斷力
- ISR 與 Task 協作的正確寫法
- 觀察系統健康（heap / stack）的除錯習慣
