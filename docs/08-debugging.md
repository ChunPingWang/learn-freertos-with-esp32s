# 深入：開發與除錯流程

> 本文補充主 [README](../README.md) 第 6 章。嵌入式除錯和 PC 很不一樣——你看不到畫面，主要靠 **序列埠 log** 與 **當機回溯（backtrace）**。

## 1. 開發循環

```
寫程式 → idf.py build → 修編譯錯 → idf.py flash monitor → 看 log/觀察 → 改
   ▲                                                              │
   └──────────────────────────────────────────────────────────────┘
```

常用指令整理：

| 指令 | 作用 |
|------|------|
| `idf.py set-target esp32s3` | 設定晶片（第一次） |
| `idf.py build` | 編譯 |
| `idf.py flash` | 燒錄 |
| `idf.py monitor` | 開序列埠監看（`Ctrl+]` 離開） |
| `idf.py flash monitor` | 燒錄後直接開 monitor |
| `idf.py menuconfig` | 設定專案（FreeRTOS 選項、log 等級…） |
| `idf.py fullclean` | 清空 build，遇到奇怪錯誤時用 |
| `idf.py -p PORT ...` | 指定序列埠 |

## 2. 用 log 除錯

```c
#include "esp_log.h"
static const char *TAG = "MODULE";

ESP_LOGE(TAG, "fatal: %d", err);    // 紅
ESP_LOGW(TAG, "warn");              // 黃
ESP_LOGI(TAG, "info %.1f", v);      // 綠（最常用）
ESP_LOGD(TAG, "debug");             // 預設不顯示
```

### 調整 log 等級
- 全域：`idf.py menuconfig` → `Component config → Log output → Default log verbosity`。
- 單一模組（執行期）：
  ```c
  esp_log_level_set("MODULE", ESP_LOG_DEBUG);
  ```

### log 開頭數字的意義
```
I (1325) MODULE: ...
   ^^^^  開機後的毫秒數 → 判斷時序、量測間隔超好用
```

## 3. 讀懂當機（Panic / Guru Meditation）

當機訊息長這樣：
```
Guru Meditation Error: Core 0 panic'ed (LoadProhibited). Exception was unhandled.
...
Backtrace: 0x400d1234:0x3ffb... 0x400d5678:0x3ffb...
```

### 常見錯誤類型對照
| 訊息 | 多半原因 | 處理 |
|------|----------|------|
| `LoadProhibited` / `StoreProhibited` | 存取 NULL 或野指標 | 檢查指標、陣列越界 |
| `Stack canary watchpoint triggered` | **堆疊溢位** | 調大該 Task 的 stack size |
| `Task watchdog got triggered` | Task 長時間沒讓出 CPU | 迴圈加 `vTaskDelay` |
| `InstrFetchProhibited` | 跳到壞的函式指標 | 檢查 callback/函式指標 |
| `abort() was called` | assert 失敗 | 看前一行的 assert 訊息 |

### Backtrace 解碼
新版 `idf.py monitor` 會自動把位址翻成「函式 + 檔案:行號」：
```
0x400d1234: sensor_task at main.c:42
```
若沒有自動解，手動：
```bash
xtensa-esp32s3-elf-addr2line -pfiaC -e build/<app>.elf 0x400d1234 0x400d5678
```

## 4. 觀察 Task / 記憶體健康

```c
// 剩餘 heap
ESP_LOGI(TAG, "free heap = %lu", (unsigned long)esp_get_free_heap_size());

// 歷史最低 heap（有沒有漏記憶體/尖峰）
ESP_LOGI(TAG, "min free heap = %lu", (unsigned long)esp_get_minimum_free_heap_size());

// 某 Task 堆疊「歷史最少剩餘」(word 為單位，越接近 0 越危險)
UBaseType_t hw = uxTaskGetStackHighWaterMark(NULL);

// 所有 Task 一覽（需 menuconfig 開 configUSE_TRACE_FACILITY + vTaskList）
char buf[640];
vTaskList(buf);
ESP_LOGI(TAG, "\nName          State  Pri  Stack  Num\n%s", buf);
```

> 在 `menuconfig → Component config → FreeRTOS → Kernel` 可開啟 `configUSE_TRACE_FACILITY`、`configGENERATE_RUN_TIME_STATS` 等，才能用 `vTaskList` / `vTaskGetRunTimeStats`。

## 5. JTAG 單步除錯（進階）

ESP32-S2/S3 內建 USB-JTAG，不用外接燒錄器：

```bash
# 終端機 1
idf.py openocd
# 終端機 2
idf.py gdb
```
在 GDB 內：`b main.c:42` 設中斷點、`c` 繼續、`p variable` 看變數、`bt` 看呼叫堆疊。

**VS Code**：安裝 Espressif IDF 擴充後，直接按 `F5`（Run and Debug）即可圖形化下中斷點。

## 6. 除錯心法小抄
1. **先看 log，再猜。** log 的毫秒數常常就說明了問題。
2. **當機先看錯誤類型字串**（上面的對照表），再看 backtrace。
3. **偶發 bug 多半是同步問題**（race / 沒加鎖 / ISR 用錯 API）。
4. **一直重開機先想看門狗與堆疊溢位。**
5. **縮小範圍**：把可疑 Task 停掉或降頻，看問題是否消失。
