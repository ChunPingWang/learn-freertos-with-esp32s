# FreeRTOS × ESP32-S 新手入門教學

> 一份專為「零基礎到能寫出實際專案」設計的中文 FreeRTOS 教學，使用 Espressif 官方的 **ESP-IDF** 框架，範例皆可直接燒錄到 **ESP32-S2 / ESP32-S3** 開發板上執行。

本教學的目標：讓一個只會寫 `Arduino loop()` 或「只寫過單執行緒 C 程式」的人，能理解 **即時作業系統（RTOS）** 的核心觀念，並透過大量「情境 + 範例程式碼 + 開發除錯流程」逐步上手。

---

## 📖 開始之前：四個基本問題

### Q1. 什麼是 RTOS（即時作業系統）？

**RTOS（Real-Time Operating System，即時作業系統）** 是一種專門給微控制器 / 嵌入式裝置使用的「小型作業系統核心」。

它和 Windows、Linux、macOS 這種「通用作業系統」最大的差別在於 **「即時性」** ——

- 通用 OS 追求的是 **吞吐量與公平**：多個程式平均分配資源，偶爾慢個幾十毫秒沒人在意。
- RTOS 追求的是 **可預測的反應時間（deterministic）**：當某個事件發生（例如按鈕按下、感測器觸發），系統能在「保證的時間內」做出反應。這對汽車煞車、醫療儀器、馬達控制等場合至關重要。

RTOS 的核心能力就是前面提到的：把程式拆成多個 **Task**，由 **排程器** 依照 **優先權** 決定誰先用 CPU，並提供 Task 之間溝通（Queue、Semaphore…）的工具。它通常 **非常輕量**（核心只有幾 KB），適合記憶體只有幾十到幾百 KB 的 MCU。

> 一句話：**RTOS = 一個小到能塞進晶片、但能保證「準時反應」的多工核心。**

### Q2. FreeRTOS 的起源？

**FreeRTOS** 由英國工程師 **Richard Barry** 在 **2003 年左右** 開始開發，目標是做一個 **免費、開源、極度精簡、可移植** 的 RTOS 核心。

它的特色讓它迅速成為全世界最廣泛使用的嵌入式 RTOS 之一：

- **免費且開源**：採寬鬆授權（現為 MIT），商用也不需付費或公開原始碼。
- **極小**：核心只有少數幾個 `.c` 檔，可裁剪到幾 KB。
- **高可移植性**：支援數十種 MCU 架構（ARM Cortex-M、Xtensa、RISC-V…），**ESP32 的 Xtensa 核心正是其中之一**。

正因為輕量又免費，晶片原廠（包含 Espressif）大多直接把 FreeRTOS 整合進自家 SDK，這也是為什麼 **ESP-IDF 內建 FreeRTOS**。

### Q3. FreeRTOS 和 AWS（亞馬遜）是什麼關係？

**2017 年，Amazon（AWS）收購了 FreeRTOS**，並接手其維護，創辦人 Richard Barry 也加入 Amazon。從此 FreeRTOS 由 AWS 管理，但做了幾件事保障使用者：

- **授權改為更寬鬆的 MIT**：使用上更自由，完全免費，商用無虞。
- **核心（Kernel）依然獨立開源**：你在 ESP32 上用的 FreeRTOS 核心，跟 AWS 雲端 **沒有任何強制綁定**，不連網也能用。
- **AWS 額外推出 FreeRTOS LTS 長期支援版** 與一組雲端連線函式庫（稱為 **FreeRTOS 的 IoT libraries**，如 MQTT、OTA、裝置連 AWS IoT Core 的套件），方便想把裝置接上 AWS 雲的人使用——**但這些是「選配」，不用就不會被綁定。**

> 總結：
> - FreeRTOS **核心** = 免費開源的即時作業系統，誰都能用，任何晶片、任何雲（或完全不上雲）都可以。
> - **AWS** = 2017 年起的擁有者與維護者，另外提供「想上 AWS 雲」時才需要的選配函式庫。
> - 在本教學中，我們 **只用 FreeRTOS 核心本身**，完全不碰 AWS 雲服務，所以可以放心學習。

### Q4. 所以 FreeRTOS 一定要搭配 AWS 或 ESP32 嗎？

**不用。** 本教學選 ESP32-S 只是因為開發板便宜、好買、ESP-IDF 已內建 FreeRTOS，適合入門；FreeRTOS 本身 **不綁任何雲端、也不綁任何晶片**，是一個彈性很大的架構：

- **不綁晶片**：官方支援 40 種以上的處理器架構（ARM Cortex-M / Cortex-A / Cortex-R、RISC-V、Xtensa、AVR、PIC32、MSP430…）。STM32、NXP、Microchip、TI、Renesas、Raspberry Pi Pico 等平台的官方 SDK 都有提供 FreeRTOS，甚至能在 PC 上用 Linux / Windows 模擬埠或 QEMU 執行，不需要任何硬體。
- **不綁雲端**：核心完全不需要網路。要連網時，可以接 AWS，也可以接 Azure、Google Cloud、自架的 MQTT Broker 或私有伺服器——像 coreMQTT 這類函式庫本身就是標準協定實作，不限定對象。
- **可裁剪、可擴充**：透過 `FreeRTOSConfig.h` 決定要開哪些功能，小到幾 KB RAM 的 8-bit MCU，大到多核心（SMP）處理器都能用；需要 TCP/IP、檔案系統、命令列等功能時，再按需求加上對應元件即可。
- **可走向高可靠度產品**：除了 MIT 授權的開源版，還有帶商業授權與支援的 OpenRTOS、通過功能安全認證的 SAFERTOS 等衍生版本，API 觀念相通，學到的東西可以一路帶到車用、醫療、工控等領域。

> 重點：你在這份教學學到的 **Task、Queue、Semaphore、Mutex、Timer 等觀念與 API，換到其他晶片幾乎可以原封不動沿用**。會因平台而異的主要是「周邊驅動」與「建置工具」（例如 ESP-IDF 的 `app_main()`、雙核心相關的 `xTaskCreatePinnedToCore()` 是 Espressif 的擴充），核心觀念是通用的。

---

## 📚 目錄

| 章節 | 主題 | 你會學到 |
|------|------|----------|
| [1. 為什麼需要 FreeRTOS？](#1-為什麼需要-freertos) | 觀念 | 沒有 RTOS 的痛點、RTOS 解決什麼 |
| [2. ESP32-S 與 FreeRTOS 的關係](#2-esp32-s-與-freertos-的關係) | 觀念 | ESP-IDF、雙核心、為何 FreeRTOS 內建、換平台時的差異 |
| [3. 開發環境建置](#3-開發環境建置) | 實作 | 安裝 ESP-IDF、建立專案、燒錄、看 log |
| [4. 核心觀念速成](#4-核心觀念速成) | 觀念 | Task、排程器、優先權、堆疊、狀態 |
| [5. 範例導覽（9 個情境）](#5-範例導覽9-個情境) | 實作 | 從 Hello Task 到完整感測器專案 |
| [6. 開發與除錯流程](#6-開發與除錯流程) | 實作 | monitor、backtrace、常見當機、JTAG |
| [7. 常見錯誤與地雷](#7-常見錯誤與地雷) | 避坑 | 堆疊溢位、優先權反轉、ISR 規則 |
| [8. 延伸學習資源](#8-延伸學習資源) | 資源 | 官方文件、書籍、進階主題 |

> 📁 所有可直接編譯的範例都放在 [`examples/`](examples/)，每個資料夾都是一個獨立的 ESP-IDF 專案。
> 📁 分章節的詳細說明文件放在 [`docs/`](docs/)。

---

## 1. 為什麼需要 FreeRTOS？

### 1-1 沒有 RTOS 的世界：超級大迴圈

初學者寫微控制器程式，通常都是一個「超級大迴圈（super loop）」：

```c
void app_main(void) {
    while (1) {
        read_sensor();      // 讀感測器，假設要 100ms
        update_display();   // 更新螢幕，假設要 50ms
        blink_led();        // 閃 LED
        check_button();     // 偵測按鈕
    }
}
```

這在簡單專案沒問題，但很快就會遇到麻煩：

- **互相拖累**：`read_sensor()` 卡住 100ms 的時候，按鈕完全不會被偵測，使用者按了沒反應。
- **時序難控制**：你想要 LED 剛好每 500ms 閃一次，但迴圈裡其他工作時間不固定，閃爍節奏就亂了。
- **程式碼糾結**：所有邏輯擠在一個迴圈，到處都是 `if (millis() - last > ...)` 的計時判斷，越寫越亂。

### 1-2 RTOS 的解法：把工作切成「任務（Task）」

即時作業系統（Real-Time Operating System）讓你把每件事寫成一個獨立的 **Task**，彷彿每個 Task 都有自己的 CPU：

```c
void app_main(void) {
    xTaskCreate(sensor_task,  "sensor",  4096, NULL, 5, NULL);
    xTaskCreate(display_task, "display", 4096, NULL, 4, NULL);
    xTaskCreate(led_task,     "led",     2048, NULL, 3, NULL);
    xTaskCreate(button_task,  "button",  2048, NULL, 6, NULL);
}
```

每個 Task 內部都可以放心地寫自己的 `while(1)` 無窮迴圈，中間用 `vTaskDelay()` 休息。**排程器（Scheduler）** 會自動在這些 Task 之間切換，讓感測器在讀取時，按鈕 Task 依然能即時反應。

> 💡 **一句話總結**：FreeRTOS 幫你把「一個迴圈做很多事」變成「很多 Task 各做一件事，由系統自動分配 CPU 時間」。

---

## 2. ESP32-S 與 FreeRTOS 的關係

### 2-1 ESP32-S 系列是什麼？

- **ESP32-S2**：單核心 Xtensa LX7、內建 USB OTG、Wi-Fi（無藍牙）。
- **ESP32-S3**：**雙核心** Xtensa LX7、Wi-Fi + Bluetooth LE、對 AI/向量運算有加速指令。

本教學範例以 **ESP32-S3** 為主，但絕大多數都能直接在 **ESP32-S2** 上執行（會特別標註需要雙核心的地方）。

### 2-2 FreeRTOS 是「內建」的

在多數 MCU 平台上，FreeRTOS 是「選用元件」——你要自己把它加進專案、在 `main()` 裡建立 Task 再呼叫 `vTaskStartScheduler()` 啟動排程器。ESP32 則不同：**ESP-IDF 本身就是建構在 FreeRTOS 之上**，排程器在開機時就已啟動，你寫的 `app_main()` 其實已經是一個 FreeRTOS Task 了！

Espressif 使用的是修改版的 FreeRTOS（稱為 **ESP-IDF FreeRTOS**），主要差異是支援 **SMP（對稱多處理）**，能把 Task 分配到兩個核心（Core 0 / Core 1）。

> 📌 本教學所有「標準 FreeRTOS API」（`xTaskCreate`、`xQueueSend`…）在 ESP32 上都能用，另外還有 `xTaskCreatePinnedToCore()` 可以指定 Task 跑在哪個核心。

### 2-3 Arduino 還是 ESP-IDF？

| | Arduino-ESP32 | **ESP-IDF（本教學採用）** |
|---|---|---|
| 上手難度 | 低 | 中 |
| FreeRTOS 可見度 | 隱藏在背後 | 完全暴露、官方原生 |
| 適合 | 快速原型 | 學 RTOS、正式產品 |

> 若你習慣 Arduino，也完全可以把範例中 `app_main()` 的內容搬進 Arduino 的 `setup()`，因為 Arduino-ESP32 底層同樣是 FreeRTOS。本教學選用 ESP-IDF 是為了讓你看清楚 RTOS 的全貌。

### 2-4 FreeRTOS 並不綁定 ESP32

這一章談的是「ESP32 怎麼用 FreeRTOS」，但反過來並不成立：**FreeRTOS 不需要 ESP32**。它同樣跑在 STM32、NXP、Microchip、TI、Renesas、Raspberry Pi Pico、各家 RISC-V 晶片上，甚至能在 PC 上用模擬埠或 QEMU 執行。ESP32 只是本教學選用的載具。

換到其他平台時，哪些能直接沿用、哪些要調整：

| 項目 | 在 ESP-IDF 上 | 在其他平台（原版 FreeRTOS）上 |
|---|---|---|
| Task / Queue / Semaphore / Mutex / Event Group / Notification / Timer 的 API | 標準 API | **完全相同，直接沿用** |
| 程式進入點 | `app_main()`（已是一個 Task） | `main()`，自行建立 Task 後呼叫 `vTaskStartScheduler()` |
| 核心設定 | `idf.py menuconfig` | 直接編輯 `FreeRTOSConfig.h` |
| 堆疊大小單位 | **位元組（byte）** | **字組（word）**，32-bit MCU 上 1 word = 4 bytes |
| 指定核心 | `xTaskCreatePinnedToCore()`（Espressif 擴充） | 單核心不需要；原版 SMP 用 `xTaskCreateAffinitySet()` |
| 記憶體配置 | ESP-IDF 自己的 heap 實作 | 從 `heap_1` ~ `heap_5` 中選一種 |
| 周邊驅動與 log | `driver/gpio.h`、`ESP_LOGI()` 等 | 各家原廠的 HAL / SDK |

> 📌 也就是說，本教學範例裡 **與 FreeRTOS 有關的邏輯可以原封不動帶走**，需要改寫的只有進入點、周邊驅動與建置方式。特別留意 **堆疊大小的單位差異**——把 ESP-IDF 的數值直接搬到其他平台，實際配置的記憶體會變成 4 倍。

---

## 3. 開發環境建置

### 3-1 安裝 ESP-IDF

**方法 A：VS Code 擴充套件（最推薦新手）**

1. 安裝 [VS Code](https://code.visualstudio.com/)。
2. 在擴充套件市集搜尋 **Espressif IDF**，安裝。
3. 開啟命令面板（`Ctrl/Cmd + Shift + P`）→ 執行 `ESP-IDF: Configure ESP-IDF Extension` → 選 **Express** → 選最新穩定版（建議 **v5.x**）。
4. 等它自動下載工具鏈即可。

**方法 B：命令列安裝（Linux / macOS）**

```bash
mkdir -p ~/esp && cd ~/esp
git clone -b v5.3 --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh esp32s3            # 或 esp32s2
. ./export.sh                   # 每次開新終端機都要 source 這個，才有 idf.py
```

> 💡 把 `alias get_idf='. ~/esp/esp-idf/export.sh'` 加到 `~/.zshrc`，之後只要打 `get_idf` 就能啟用環境。

### 3-2 認識一個 ESP-IDF 專案的結構

本教學每個範例都長這樣：

```
01_hello_task/
├── CMakeLists.txt          # 專案層級的 build 設定
└── main/
    ├── CMakeLists.txt      # 元件層級：列出要編譯的 .c 檔
    └── main.c              # 你的程式碼（含 app_main）
```

### 3-3 編譯、燒錄、看輸出（三個核心指令）

把開發板用 USB 接上電腦後：

```bash
cd examples/01_hello_task

idf.py set-target esp32s3        # 第一次要設定晶片（esp32s2 請改這裡）
idf.py build                     # 編譯
idf.py -p /dev/ttyUSB0 flash     # 燒錄（Windows 可能是 COM3；macOS 是 /dev/cu.usbserial-xxx）
idf.py -p /dev/ttyUSB0 monitor   # 看序列埠輸出（log）
```

最常用的懶人指令（一次做完燒錄 + 開 monitor）：

```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

> 🔑 **離開 monitor**：按 `Ctrl + ]`。
> 🔌 **找不到序列埠？** Linux 執行 `ls /dev/ttyUSB* /dev/ttyACM*`；若權限不足：`sudo usermod -aG dialout $USER`（重新登入生效）。ESP32-S3 用內建 USB 時通常是 `/dev/ttyACM0`。

### 3-4 第一次成功的畫面

燒錄 [`examples/01_hello_task`](examples/01_hello_task) 後，monitor 應該會不斷印出：

```
I (325) HELLO: Hello from FreeRTOS task! count = 0
I (1325) HELLO: Hello from FreeRTOS task! count = 1
I (2325) HELLO: Hello from FreeRTOS task! count = 2
```

看到這個，代表你的環境、編譯、燒錄、除錯輸出全部打通了，恭喜！🎉

---

## 4. 核心觀念速成

> 詳細版在 [`docs/02-freertos-basics.md`](docs/02-freertos-basics.md)，這裡先給你一個夠用的心智模型。

### 4-1 Task（任務）

Task 就是一個獨立執行的函式，通常長這樣：

```c
void my_task(void *pvParameters) {
    while (1) {                       // Task 通常是無窮迴圈，不會 return
        do_something();
        vTaskDelay(pdMS_TO_TICKS(500)); // 休息 500ms，把 CPU 讓給別人
    }
}
```

用 `xTaskCreate()` 建立：

```c
xTaskCreate(
    my_task,     // 函式
    "my_task",   // 名稱（除錯用）
    4096,        // 堆疊大小（bytes，ESP-IDF 單位是 byte）
    NULL,        // 傳給 Task 的參數
    5,           // 優先權（數字越大越優先）
    NULL         // 回傳的 handle（不需要就填 NULL）
);
```

### 4-2 排程器與優先權

- **排程器** 負責決定「現在哪個 Task 可以用 CPU」。
- FreeRTOS 採 **優先權搶佔式（preemptive）**：只要有更高優先權的 Task 準備好要執行，它會立刻搶走 CPU。
- 相同優先權的 Task 會用 **時間片（time slicing）** 輪流執行。

### 4-3 Task 的狀態

```
         建立            被排到
 (新) ─────────► Ready ─────────► Running
                  ▲                  │
                  │  時間到/被喚醒     │ vTaskDelay()/等資源
                  └──────────── Blocked ◄──┘
```

- **Running**：正在用 CPU（單核一次只有一個）。
- **Ready**：準備好了，排隊等 CPU。
- **Blocked**：在等某件事（延遲時間到、等 Queue、等 Semaphore）。**這時不佔 CPU**，這正是 RTOS 高效的關鍵。

> ⚠️ **新手最常犯的錯**：在 Task 裡用 `while(1){}` 空轉或忙碌等待，而不是 `vTaskDelay()`。這會讓低優先權 Task 永遠餓死、看門狗（watchdog）重啟系統。

### 4-4 Task 之間怎麼溝通？

| 工具 | 用途 | 範例 |
|------|------|------|
| **Queue（佇列）** | 傳資料、生產者/消費者 | [03](examples/03_queue_producer_consumer) |
| **Mutex（互斥鎖）** | 保護共享資源（如同一個 I2C 匯流排） | [04](examples/04_mutex_shared_resource) |
| **Binary Semaphore（二元號誌）** | ISR 通知 Task、事件同步 | [05](examples/05_binary_semaphore_isr) |
| **Event Group（事件群組）** | 等待多個條件（AND/OR） | [06](examples/06_event_group) |
| **Task Notification（任務通知）** | 最輕量的 Task 間通知 | [07](examples/07_task_notification) |
| **Software Timer（軟體計時器）** | 週期性/延遲回呼 | [08](examples/08_software_timer) |

---

## 5. 範例導覽（9 個情境）

每個範例都是「**情境故事 → 用到的 FreeRTOS 功能 → 完整程式碼 → 預期輸出 → 動手改改看**」的格式。點進資料夾看 `main/main.c` 和該資料夾的 `README.md`。

| # | 範例 | 情境 | 核心觀念 |
|---|------|------|----------|
| 01 | [Hello Task](examples/01_hello_task) | 第一個會呼吸的 Task | `xTaskCreate` / `vTaskDelay` |
| 02 | [雙 Task 搶 CPU](examples/02_two_tasks) | LED 閃爍 + 每秒報時，互不干擾 | 優先權、多 Task 並行 |
| 03 | [生產者/消費者](examples/03_queue_producer_consumer) | 感測器讀值 → 丟給處理 Task | Queue |
| 04 | [共享 I2C 匯流排](examples/04_mutex_shared_resource) | 兩個 Task 搶同一條匯流排 | Mutex 互斥鎖 |
| 05 | [按鈕中斷喚醒 Task](examples/05_binary_semaphore_isr) | 按鈕按下 → ISR → 喚醒處理 Task | Binary Semaphore + ISR |
| 06 | [等多個條件就緒](examples/06_event_group) | Wi-Fi 連上 **且** 感測器就緒才上傳 | Event Group |
| 07 | [最輕量通知](examples/07_task_notification) | 用 Task Notification 取代 Semaphore | Task Notification |
| 08 | [週期性計時器](examples/08_software_timer) | 每 2 秒自動心跳、單次延遲動作 | Software Timer |
| 09 | [🏆 智慧感測器整合專案](examples/09_smart_sensor_project) | 讀溫溼度 → 佇列 → 顯示 + 告警 + 按鈕 | 綜合所有觀念 |

### 建議學習順序

```
01 → 02 → 03 → 04 → 05 → 06 → 07 → 08 → 09(整合實戰)
  基礎 Task     溝通/同步機制          綜合專案
```

### 📐 各範例接線圖

> 好消息：**大部分範例完全不需要外接任何零件**，只要用 USB 把開發板接上電腦就能跑（它們只印 log，或使用開發板上「內建」的 LED 與 BOOT 按鈕）。
> 下面先說明共通的基本連接，再列出需要用到腳位的範例接線。

#### 共通：開發板與電腦（所有範例都一樣）

```
   ┌─────────────────────┐          USB 線          ┌──────────┐
   │   ESP32-S3 / S2      │                          │          │
   │   開發板             │  USB-C / Micro-USB       │   電腦   │
   │            [USB 埠]──┼──────────────────────────┤          │
   │                     │  （供電 + 燒錄 + 看 log） │          │
   └─────────────────────┘                          └──────────┘

   ※ ESP32-S3 內建 USB 時序列埠通常是 /dev/ttyACM0；
     若透過板上 USB-UART 晶片則多為 /dev/ttyUSB0。
```

#### 接線需求總覽

| 範例 | 是否需要外接 | 用到的腳位 |
|------|:---:|------|
| 01 Hello Task | ❌ 不用 | 僅 USB |
| 02 雙 Task（LED） | ⭕ 可選 | 板載 LED `GPIO2`（或外接） |
| 03 Queue | ❌ 不用 | 僅 USB |
| 04 Mutex | ❌ 不用 | 僅 USB |
| 05 按鈕中斷 | ❌ 不用 | 板載 BOOT 按鈕 `GPIO0`（或外接） |
| 06 Event Group | ❌ 不用 | 僅 USB |
| 07 Task Notification | ❌ 不用 | 僅 USB |
| 08 Software Timer | ❌ 不用 | 僅 USB |
| 09 整合專案 | ⭕ 可選 | 板載 BOOT `GPIO0` + LED `GPIO2`（或外接） |

#### 範例 02 / 09：LED 接線（`GPIO2`）

```
  使用「板載 LED」→ 免接線，直接燒錄即可看到閃爍。

  若要「外接 LED」：
                      ┌──────────────┐
         GPIO2 ───────┤ 330Ω 電阻    ├────►│───────┐
                      └──────────────┘   LED          │
                                        (長腳+ 陽極)   │
                                                      │
          GND ────────────────────────────────────────┘
                                        (短腳- 陰極)

  重點：LED 要串一顆限流電阻（220~1kΩ 皆可，常用 330Ω），
        長腳(陽極)接 GPIO 端、短腳(陰極)接 GND，方向不可接反。
```

> 💡 ESP32-S3 開發板的板載 LED 常在 **GPIO48（可定址 RGB LED，WS2812）** 而非普通 GPIO2。若板載 LED 不亮，請把程式裡的 `LED_GPIO` 改成你板子的實際腳位，或直接外接一顆普通 LED 到 GPIO2 測試。

#### 範例 05 / 09：按鈕接線（`GPIO0`）

```
  使用「板載 BOOT 按鈕」→ 免接線，程式已啟用內部上拉，
  直接按開發板上的 BOOT 鍵即可觸發。

  若要「外接按鈕」：
                         ┌───────────┐
         GPIO0 ──────────┤  按鈕     ├────────── GND
                         └───────────┘
                     (按下時 GPIO0 被接到 GND → 下降緣觸發中斷)

  重點：程式已開「內部上拉(pull-up)」，平時 GPIO0 為高電位，
        按下接地變低電位，產生下降緣 (NEGEDGE) 觸發 ISR。
        不需要額外的外接電阻。
```

#### 範例 09 延伸：接「真實溫溼度感測器」(選配挑戰)

> 範例 09 預設用「模擬資料」，不接感測器也能跑。若想進階接真的 I2C 感測器（如 SHT3x / BME280），接線如下，並記得用 **Mutex 保護 I2C 匯流排**：

```
     ESP32-S3                      SHT3x / BME280 (I2C)
     ┌──────────┐                  ┌──────────────┐
     │   3V3 ───┼──────────────────┤ VCC          │
     │   GND ───┼──────────────────┤ GND          │
     │  GPIO8 ──┼───── SDA ─────────┤ SDA          │
     │  GPIO9 ──┼───── SCL ─────────┤ SCL          │
     └──────────┘                  └──────────────┘
       ※ SDA/SCL 腳位依你的板子與 i2c 設定調整；
         I2C 通常需要 4.7kΩ 上拉電阻（多數感測器模組已內建）。
```

---

## 6. 開發與除錯流程

> 完整版在 [`docs/08-debugging.md`](docs/08-debugging.md)。

### 6-1 標準開發循環

```
   寫程式 ──► idf.py build ──► 修正編譯錯誤 ──► idf.py flash monitor
      ▲                                              │
      └──────────── 看 log / 觀察行為 / 改程式 ◄───────┘
```

### 6-2 用 log 除錯（最實用）

ESP-IDF 內建分級 log，請善用而不要只用 `printf`：

```c
#include "esp_log.h"
static const char *TAG = "SENSOR";

ESP_LOGE(TAG, "錯誤：%d", err);   // Error  (紅)
ESP_LOGW(TAG, "警告");            // Warning(黃)
ESP_LOGI(TAG, "資訊：t=%.1f", t); // Info   (綠)  ← 最常用
ESP_LOGD(TAG, "除錯細節");        // Debug
ESP_LOGV(TAG, "超囉嗦");          // Verbose
```

log 開頭的數字 `I (1325)` 是開機後的毫秒數，對判斷時序超有用。

### 6-3 讀懂當機訊息（Guru Meditation / Panic）

ESP32 當機時 monitor 會印出類似：

```
Guru Meditation Error: Core 0 panic'ed (LoadProhibited). Exception was unhandled.
...
Backtrace: 0x400d1234:0x3ffb1234 0x400d5678:0x3ffb5678 ...
```

**除錯步驟：**

1. 看 **錯誤類型**：
   - `LoadProhibited` / `StoreProhibited` → 多半是存取了 NULL 或野指標。
   - `Stack canary watchpoint triggered` → **堆疊溢位**（Task 的 stack size 太小，調大 `xTaskCreate` 的第 3 個參數）。
2. **Backtrace 解碼**：ESP-IDF 的 monitor 會自動把位址對應回你的程式碼行號（需要 build 時的 `.elf`）。直接看 monitor 印出的 `0x400d1234: my_func at main.c:42` 即可定位。
3. 若沒自動解，可手動：
   ```bash
   idf.py monitor        # 新版會自動解 backtrace
   # 或
   xtensa-esp32s3-elf-addr2line -pfiaC -e build/your_app.elf 0x400d1234
   ```

### 6-4 檢查 Task 與記憶體狀態

```c
// 印出所有 Task 的狀態、堆疊剩餘量（需在 menuconfig 開啟相關選項）
char buf[512];
vTaskList(buf);
ESP_LOGI(TAG, "Task List:\n%s", buf);

// 查某個 Task 「歷史最少」還剩多少堆疊（單位：word）
UBaseType_t hw = uxTaskGetStackHighWaterMark(NULL);
ESP_LOGI(TAG, "stack high water mark = %u words", hw);

// 查剩餘可用記憶體
ESP_LOGI(TAG, "free heap = %lu bytes", esp_get_free_heap_size());
```

> 🔧 `idf.py menuconfig` → `Component config → FreeRTOS` 可以開啟 `configUSE_TRACE_FACILITY`、`configGENERATE_RUN_TIME_STATS` 等除錯功能。

### 6-5 進階：JTAG 單步除錯

ESP32-S2/S3 內建 USB-JTAG，不需外接燒錄器即可中斷點除錯：

```bash
idf.py openocd           # 一個終端機跑 OpenOCD
idf.py gdb               # 另一個終端機跑 GDB，可設中斷點、看變數
```

在 VS Code ESP-IDF 擴充套件中，直接按 **Run and Debug（F5）** 更方便。

---

## 7. 常見錯誤與地雷

| 症狀 | 可能原因 | 解法 |
|------|----------|------|
| 一直重開機、印 `Task watchdog got triggered` | Task 裡忙碌等待沒讓出 CPU | 迴圈內加 `vTaskDelay()` |
| `Stack canary watchpoint triggered` 當機 | 堆疊溢位 | 調大 `xTaskCreate` 的 stack size（如 2048→4096） |
| 偶發亂數/資料錯亂 | 多 Task 存取共享變數沒保護 | 用 Mutex 或 Queue |
| 系統卡死不動 | 兩個 Task 互等對方的鎖（死結） | 固定上鎖順序；縮短持鎖時間 |
| 在 ISR 裡呼叫 `xQueueSend()` 當機 | ISR 要用 `FromISR` 版本 | 改用 `xQueueSendFromISR()` |
| 低優先權 Task 永遠不執行 | 高優先權 Task 沒進 Blocked | 高優先權 Task 也要 `vTaskDelay()` 或等事件 |

### 🚨 ISR（中斷服務常式）的三大鐵則

1. **要快**：ISR 裡只做最少的事，複雜處理丟給 Task。
2. **用 `FromISR` 版本 API**：`xQueueSendFromISR`、`xSemaphoreGiveFromISR`…
3. **不能呼叫會阻塞的 API**：ISR 裡絕不能 `vTaskDelay()` 或等待 Queue。

範例 [05](examples/05_binary_semaphore_isr) 完整示範正確的 ISR 寫法。

---

## 8. 延伸學習資源

- 📘 [ESP-IDF 官方文件（FreeRTOS 章節）](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/system/freertos.html)
- 📘 [FreeRTOS 官方 Kernel 文件](https://www.freertos.org/features.html)
- 📗 免費電子書：《Mastering the FreeRTOS Real Time Kernel》（freertos.org 可下載）
- 📺 Espressif 官方 YouTube「ESP32 + ESP-IDF」系列

### 進階主題（本教學之後可自學）

- SMP 雙核心調度與 `xTaskCreatePinnedToCore`
- Stream Buffer / Message Buffer
- 低功耗（light sleep / deep sleep）與 Tickless Idle
- Wi-Fi / MQTT 與 FreeRTOS 整合（IoT 上雲）

---

## 📂 本專案檔案結構

```
freertos-for-esp32-s-tutorial/
├── README.md                          ← 你正在看的主教學
├── docs/                              ← 分章節深入說明
│   ├── 02-freertos-basics.md
│   └── 08-debugging.md
└── examples/                          ← 9 個可編譯燒錄的 ESP-IDF 專案
    ├── 01_hello_task/
    ├── 02_two_tasks/
    ├── 03_queue_producer_consumer/
    ├── 04_mutex_shared_resource/
    ├── 05_binary_semaphore_isr/
    ├── 06_event_group/
    ├── 07_task_notification/
    ├── 08_software_timer/
    └── 09_smart_sensor_project/
```

---

> 本教學以 MIT 授權釋出，歡迎自由修改、散佈於教學用途。
> 有問題或想補充？歡迎開 Issue / PR。祝學習愉快，Happy Hacking! 🚀
