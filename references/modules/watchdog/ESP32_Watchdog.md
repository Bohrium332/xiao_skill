# ESP32 看门狗定时器 (Watchdog Timer)

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C5 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库（内置 `esp_task_wdt.h`）

## 核心 API 速查表

### 任务看门狗 (Task Watchdog)

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `esp_task_wdt_init(timeout_s, panic)` | `uint32_t timeout_s`, `bool panic` | `esp_err_t` | 初始化任务看门狗（2.0.x版本） |
| `esp_task_wdt_add(handle)` | `TaskHandle_t handle` | `esp_err_t` | 添加任务到看门狗监控 |
| `esp_task_wdt_reset()` | 无 | `esp_err_t` | 重置看门狗计数器（喂狗） |
| `esp_task_wdt_delete(handle)` | `TaskHandle_t handle` | `esp_err_t` | 从监控中移除任务 |
| `esp_task_wdt_deinit()` | 无 | `esp_err_t` | 注销看门狗 |

### 硬件看门狗 (Hardware Watchdog / Timer Group)

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `timerBegin(num, divider, countUp)` | `uint8_t num`, `uint16_t divider`, `bool countUp` | `hw_timer_t*` | 初始化硬件定时器 |
| `timerWrite(timer, val)` | `hw_timer_t*`, `uint64_t val` | `void` | 设置定时器值 |
| `timerAlarmWrite(timer, val, autoreload)` | `hw_timer_t*`, `uint64_t val`, `bool autoreload` | `void` | 设置报警值 |
| `timerAlarmEnable(timer)` | `hw_timer_t*` | `void` | 启用定时器报警 |

*(⚠️ 维护注记：Arduino ESP32 3.0.x 版本中 `esp_task_wdt_init()` API 有变更，请参考最新文档)*

## 最小示例代码

```cpp
/*
 * ESP32 任务看门狗 最小示例
 * 硬件: XIAO ESP32S3
 * 功能: 演示任务看门狗的基本使用
 */

#include <esp_task_wdt.h>

#define WDT_TIMEOUT 30  // 30秒超时

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 初始化看门狗，30秒超时，超时后重启
    esp_task_wdt_init(WDT_TIMEOUT, true);

    // 将当前任务添加到看门狗监控（NULL = 当前任务）
    esp_task_wdt_add(NULL);

    Serial.println("Watchdog initialized with 30s timeout");
}

void loop() {
    // 喂狗
    esp_task_wdt_reset();

    // 你的业务代码
    Serial.println("Running... " + String(millis()));
    delay(1000);
}
```

## 典型应用场景

### 场景1：多任务环境下的看门狗监控

**需求描述**：在 FreeRTOS 多任务环境中，每个任务独立喂狗，任一任务卡死触发重启

**代码示例**：
```cpp
#include <esp_task_wdt.h>

#define WDT_TIMEOUT 10  // 10秒超时

TaskHandle_t task1Handle;
TaskHandle_t task2Handle;

void task1(void *parameter) {
    while (1) {
        // 任务1的业务逻辑
        Serial.println("Task 1 running");
        esp_task_wdt_reset();  // 任务1喂狗
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void task2(void *parameter) {
    while (1) {
        // 任务2的业务逻辑
        Serial.println("Task 2 running");
        esp_task_wdt_reset();  // 任务2喂狗
        vTaskDelay(2000 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    // 初始化看门狗
    esp_task_wdt_init(WDT_TIMEOUT, true);

    // 创建任务
    xTaskCreate(task1, "Task1", 2048, NULL, 1, &task1Handle);
    xTaskCreate(task2, "Task2", 2048, NULL, 1, &task2Handle);

    // 将任务添加到看门狗监控
    esp_task_wdt_add(task1Handle);
    esp_task_wdt_add(task2Handle);
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景2：检测重启原因

**需求描述**：判断设备是否因看门狗超时而重启

**代码示例**：
```cpp
#include <esp_task_wdt.h>
#include <esp_reset_reason.h>

#define WDT_TIMEOUT 30

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 检查重启原因
    esp_reset_reason_t reason = esp_reset_reason();

    switch (reason) {
        case ESP_RST_TASK_WDT:
            Serial.println("Reset by Task Watchdog!");
            break;
        case ESP_RST_WDT:
            Serial.println("Reset by Hardware Watchdog!");
            break;
        case ESP_RST_POWERON:
            Serial.println("Power-on Reset");
            break;
        case ESP_RST_SW:
            Serial.println("Software Reset");
            break;
        default:
            Serial.println("Other reset reason: " + String(reason));
    }

    esp_task_wdt_init(WDT_TIMEOUT, true);
    esp_task_wdt_add(NULL);
}

void loop() {
    esp_task_wdt_reset();
    delay(1000);
}
```

### 场景3：使用硬件看门狗定时器

**需求描述**：使用 Timer Group 实现更精确的硬件看门狗

**代码示例**：
```cpp
/*
 * 硬件看门狗定时器示例
 * 使用 Timer0 组0 作为看门狗
 */

#define WDT_TIMEOUT_US 30000000  // 30秒（微秒）

hw_timer_t *timer = NULL;

void IRAM_ATTR resetModule() {
    Serial.println("Watchdog timeout! Rebooting...");
    esp_restart();
}

void setup() {
    Serial.begin(115200);

    // 初始化硬件定时器0（组0）
    timer = timerBegin(0, 80, true);  // 80分频，1MHz计数

    // 设置回调函数
    timerAttachInterrupt(timer, &resetModule, true);

    // 设置报警值（30秒）
    timerAlarmWrite(timer, WDT_TIMEOUT_US, false);

    // 启用报警
    timerAlarmEnable(timer);

    Serial.println("Hardware WDT initialized");
}

void loop() {
    // 重置定时器（喂狗）
    timerWrite(timer, 0);

    Serial.println("Running...");
    delay(1000);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：中断中不能喂狗
- **问题描述**：`esp_task_wdt_reset()` 不能在 ISR（中断服务程序）中调用，会导致系统崩溃
- **解决方案**：在 ISR 中设置标志位，在主循环中检测标志位后喂狗

```cpp
volatile bool needFeed = false;

void IRAM_ATTR ISR_callback() {
    needFeed = true;  // 只设置标志
}

void loop() {
    if (needFeed) {
        esp_task_wdt_reset();  // 在主上下文喂狗
        needFeed = false;
    }
}
```

### 陷阱2：超时时间设置过短
- **问题描述**：超时时间短于最长任务执行时间，导致误重启
- **解决方案**：建议设置为最长任务周期的 2-3 倍

### 陷阱3：panic 参数的影响
- **问题描述**：`panic` 参数为 `true` 时触发重启，`false` 仅打印警告
- **解决方案**：生产环境建议使用 `true`，调试时可使用 `false`

### 陷阱4：忘记添加任务到监控
- **问题描述**：只调用 `esp_task_wdt_init()` 但未调用 `esp_task_wdt_add()`
- **解决方案**：每个需要监控的任务都必须调用 `esp_task_wdt_add()`

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | `esp_task_wdt_init(timeout_s, panic)` 直接使用 |
| 3.0.x | API 变更，`esp_task_wdt_init()` 参数和行为可能有变化，需查看最新文档 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

### 陷阱5：Arduino ESP32 3.0.x 编译错误
- **问题描述**：在 3.0.0 到 3.0.2 版本中，`esp_task_wdt_init()` 可能导致编译错误
- **解决方案**：检查 GitHub Issue #9989 获取最新解决方案

## 相关资源

- 官方文档：[ESP-IDF Watchdogs](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/wdts.html)
- GitHub Issue：[WDT init compilation error #9989](https://github.com/espressif/arduino-esp32/issues/9989)
- 示例代码：[arduino-esp32 ResetReason Example](https://github.com/espressif/arduino-esp32/blob/master/libraries/ESP32/examples/ResetReason)
