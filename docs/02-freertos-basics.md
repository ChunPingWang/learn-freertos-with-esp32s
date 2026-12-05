# 深入：FreeRTOS 核心觀念

> 本文補充主 [README](../README.md) 第 4 章，提供更完整的心智模型。

## 1. Task 的本質

一個 Task 就是一個函式，簽名固定為 `void task(void *param)`。它通常是無窮迴圈，絕不 `return`（若真的要結束，用 `vTaskDelete(NULL)` 刪除自己）。

每個 Task 都有自己的：
- **堆疊（stack）**：存區域變數、函式呼叫。太小會溢位當機。
- **優先權（priority）**：0（最低，idle）到 `configMAX_PRIORITIES-1`。
- **TCB（Task Control Block）**：系統用來記錄 Task 狀態的結構。

### 堆疊要給多少？
- 新手建議從 **2048~4096 bytes** 起跳。
- 用 `uxTaskGetStackHighWaterMark()` 觀察「歷史最少剩餘」，再往下調。
- 用到 `printf`、浮點、較深的函式呼叫，堆疊要留多一點。

## 2. 排程器（Scheduler）

FreeRTOS 是 **優先權搶佔式（priority-based preemptive）**：

1. **永遠執行「Ready 狀態中優先權最高」的 Task。**
2. 高優先權 Task 一旦 Ready，會立刻搶佔（preempt）正在跑的低優先權 Task。
3. 同優先權的多個 Ready Task，用 **時間片輪流（round-robin）**（需開啟 `configUSE_TIME_SLICING`，ESP-IDF 預設開啟）。

### 關鍵心法
> 高優先權 Task **必須** 在不需要 CPU 時進入 Blocked（`vTaskDelay` 或等待事件），否則低優先權 Task 會被餓死。

## 3. Task 的五種狀態

| 狀態 | 意義 |
|------|------|
| **Running** | 正在用 CPU |
| **Ready** | 準備好，排隊等 CPU |
| **Blocked** | 等待中（延遲/Queue/Semaphore），**有 timeout**，不佔 CPU |
| **Suspended** | 被 `vTaskSuspend()` 暫停，不會被排程，直到 `vTaskResume()` |
| **Deleted** | 已被 `vTaskDelete()` 刪除，資源待回收 |

## 4. 時間單位：Tick

- FreeRTOS 的時間基準是 **tick**。ESP-IDF 預設 **1 tick = 1ms**（`CONFIG_FREERTOS_HZ=1000`）。
- 永遠用 `pdMS_TO_TICKS(ms)` 轉換，不要寫死數字，程式才可攜。

```c
vTaskDelay(pdMS_TO_TICKS(500));   // 休息 500ms（相對延遲）
```

### `vTaskDelay` vs `vTaskDelayUntil`
- `vTaskDelay(T)`：從「現在」起算延遲 T，週期會因為前面工作耗時而漂移。
- `vTaskDelayUntil(&last, T)`：固定週期執行，**不漂移**，適合要求精準週期的取樣。

```c
TickType_t last = xTaskGetTickCount();
while (1) {
    do_sampling();
    vTaskDelayUntil(&last, pdMS_TO_TICKS(100));  // 嚴格每 100ms 一次
}
```

## 5. 同步/通訊工具選擇表

| 需求 | 工具 |
|------|------|
| 傳一筆/多筆資料，生產者消費者 | **Queue** |
| 保護共享資源（匯流排、全域變數） | **Mutex** |
| ISR 通知 Task、事件同步、計數 | **Binary / Counting Semaphore** |
| 等待多個條件（AND/OR）、廣播 | **Event Group** |
| 一對一輕量通知 | **Task Notification** |
| 週期性/延遲回呼，省 Task | **Software Timer** |

## 6. ESP32 的雙核心（SMP）補充

ESP32-S3 是雙核心。ESP-IDF FreeRTOS 支援把 Task 指定到某核心：

```c
xTaskCreatePinnedToCore(task, "t", 4096, NULL, 5, NULL, APP_CPU_NUM); // 跑在 Core 1
```

- `tskNO_AFFINITY`：不指定，讓系統自由調度（ESP32-S2 單核心無此問題）。
- 一般初學不必特別指定；進階優化（如把 Wi-Fi 與運算分核）時再用。
