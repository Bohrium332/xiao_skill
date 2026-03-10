# RP2040 看门狗定时器 (Watchdog Timer)

## 适用范围

- **支持板型**：XIAO RP2040 / RP2350
- **框架版本**：arduino-pico (earlephilhower) 2.0+
- **库依赖**：无需额外库（内置 `rp2040` 对象）

## 核心 API 速查表

### RP2040 Helper Class API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `rp2040.wdt_begin(delay_ms)` | `uint32_t delay_ms` | `void` | 启用看门狗，设置超时时间（毫秒） |
| `rp2040.wdt_reset()` | 无 | `void` | 喂狗，重置看门狗计数器 |

### 复位原因检测 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `rp2040.getResetReason()` | 无 | `enum` | 获取上次复位原因 |

### 复位原因枚举值

| 值 | 说明 |
|----|------|
| `RESET_REASON_POWER_ON` | 上电复位 |
| `RESET_REASON_RUN_PIN` | RUN 引脚复位 |
| `RESET_REASON_SOFTWARE` | 软件复位 |
| `RESET_REASON_WATCHDOG` | 看门狗复位 |
| `RESET_REASON_UNKNOWN` | 未知原因 |

*(⚠️ 维护注记：API 基于 arduino-pico 核心，请确保使用 2.0+ 版本)*

## 最小示例代码

```cpp
/*
 * RP2040 看门狗 最小示例
 * 硬件: XIAO RP2040
 * 功能: 演示看门狗基本使用
 */

#define WDT_TIMEOUT_MS 30000  // 30秒超时

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 检测上次复位原因
    if (rp2040.getResetReason() == RESET_REASON_WATCHDOG) {
        Serial.println("!!! Watchdog reset detected !!!");
    } else {
        Serial.println("Normal reset");
    }

    // 启用看门狗，30秒超时
    rp2040.wdt_begin(WDT_TIMEOUT_MS);

    Serial.println("Watchdog started with 30s timeout");
}

void loop() {
    // 喂狗
    rp2040.wdt_reset();

    // 你的业务代码
    Serial.println("Running... " + String(millis()));
    delay(1000);
}
```

## 典型应用场景

### 场景1：双核环境下的看门狗

**需求描述**：在 RP2040 双核环境下，两个核心都需要喂狗

**代码示例**：
```cpp
/*
 * RP2040 双核 + 看门狗
 * 硬件: XIAO RP2040
 */

#define WDT_TIMEOUT_MS 30000

// 核心1 的代码
void setup1() {
    // 核心1 的初始化
    Serial1.begin(115200);
}

void loop1() {
    // 核心1 喂狗
    rp2040.wdt_reset();
    Serial1.println("Core 1 running");
    delay(1000);
}

// 核心0 的代码（主核心）
void setup() {
    Serial.begin(115200);
    delay(1000);

    rp2040.wdt_begin(WDT_TIMEOUT_MS);
    Serial.println("Dual-core WDT started");
}

void loop() {
    // 核心0 也需要喂狗
    rp2040.wdt_reset();
    Serial.println("Core 0 running");
    delay(1000);
}
```

### 场景2：条件喂狗 - 任务健康监控

**需求描述**：只有当所有关键任务都正常时才喂狗

**代码示例**：
```cpp
/*
 * 条件喂狗 - 任务健康监控
 * 硬件: XIAO RP2040
 */

#define WDT_TIMEOUT_MS 30000

bool sensorTaskHealthy = false;
bool commTaskHealthy = false;
bool displayTaskHealthy = false;

unsigned long lastSensorTime = 0;
unsigned long lastCommTime = 0;
unsigned long lastDisplayTime = 0;

void checkTasksHealth() {
    unsigned long now = millis();

    // 检查传感器任务（应在5秒内响应）
    if (now - lastSensorTime < 5000) {
        sensorTaskHealthy = true;
    } else {
        sensorTaskHealthy = false;
        Serial.println("Sensor task timeout!");
    }

    // 检查通信任务（应在10秒内响应）
    if (now - lastCommTime < 10000) {
        commTaskHealthy = true;
    } else {
        commTaskHealthy = false;
        Serial.println("Comm task timeout!");
    }

    // 检查显示任务（应在3秒内响应）
    if (now - lastDisplayTime < 3000) {
        displayTaskHealthy = true;
    } else {
        displayTaskHealthy = false;
        Serial.println("Display task timeout!");
    }
}

void feedWDT() {
    checkTasksHealth();

    // 只有所有任务都健康才喂狗
    if (sensorTaskHealthy && commTaskHealthy && displayTaskHealthy) {
        rp2040.wdt_reset();
    } else {
        Serial.println("Task unhealthy, WDT NOT fed!");
        // 不喂狗，等待看门狗重启
    }
}

// 模拟各任务更新心跳
void simulateTasks() {
    static unsigned long lastUpdate = 0;
    if (millis() - lastUpdate > 2000) {
        lastSensorTime = millis();
        lastCommTime = millis();
        lastDisplayTime = millis();
        lastUpdate = millis();
        Serial.println("All tasks updated");
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    rp2040.wdt_begin(WDT_TIMEOUT_MS);
    Serial.println("Conditional WDT started");
}

void loop() {
    simulateTasks();
    feedWDT();
    delay(100);
}
```

### 场景3：检测复位原因并记录

**需求描述**：记录每次复位的原因，用于故障分析

**代码示例**：
```cpp
/*
 * 复位原因检测与记录
 * 硬件: XIAO RP2040
 */

#define WDT_TIMEOUT_MS 30000

// 使用 RTC RAM 存储重启计数（RP2040 没有真正的 RTC RAM，这里用普通变量模拟）
// 注意：看门狗重启不会清除普通 RAM，但掉电会

uint32_t bootCount = 0;
String lastResetReason = "";

String getResetReasonString() {
    switch (rp2040.getResetReason()) {
        case RESET_REASON_POWER_ON:
            return "Power-On";
        case RESET_REASON_RUN_PIN:
            return "RUN Pin";
        case RESET_REASON_SOFTWARE:
            return "Software";
        case RESET_REASON_WATCHDOG:
            return "Watchdog";
        default:
            return "Unknown";
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    lastResetReason = getResetReasonString();
    bootCount++;

    Serial.println("=== Boot Info ===");
    Serial.println("Boot count: " + String(bootCount));
    Serial.println("Last reset: " + lastResetReason);
    Serial.println("=================");

    rp2040.wdt_begin(WDT_TIMEOUT_MS);
}

void loop() {
    rp2040.wdt_reset();
    delay(1000);
}
```

### 场景4：长时间任务期间的喂狗策略

**需求描述**：在执行长时间阻塞任务时仍需定期喂狗

**代码示例**：
```cpp
/*
 * 长时间任务 + 喂狗
 * 硬件: XIAO RP2040
 */

#define WDT_TIMEOUT_MS 30000

// 模拟一个长时间任务，但定期喂狗
void longRunningTask() {
    Serial.println("Starting long task...");

    for (int i = 0; i < 100; i++) {
        // 每次循环都喂狗
        rp2040.wdt_reset();

        // 模拟工作
        Serial.println("Processing: " + String(i) + "%");
        delay(500);  // 每次迭代 500ms，总共 50 秒
    }

    Serial.println("Long task completed!");
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    rp2040.wdt_begin(WDT_TIMEOUT_MS);
}

void loop() {
    rp2040.wdt_reset();

    // 执行长时间任务
    longRunningTask();

    Serial.println("Waiting for next cycle...");
    delay(5000);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：喂狗间隔超过超时时间
- **问题描述**：喂狗间隔超过 `wdt_begin()` 设置的超时时间，导致意外重启
- **解决方案**：确保喂狗间隔小于超时时间的 50%

```cpp
// 错误示例：30秒超时但 40 秒才喂狗
rp2040.wdt_begin(30000);
delay(40000);  // 已经超时重启了！
rp2040.wdt_reset();

// 正确示例：30秒超时，每 10 秒喂狗
rp2040.wdt_begin(30000);
// 在循环中每 10 秒喂一次
```

### 陷阱2：中断中喂狗
- **问题描述**：虽然技术上可行，但不推荐在中断中喂狗
- **解决方案**：在中断中设置标志，主循环检测后喂狗

```cpp
volatile bool needFeed = false;

void IRAM_ATTR myISR() {
    needFeed = true;
}

void loop() {
    if (needFeed) {
        rp2040.wdt_reset();
        needFeed = false;
    }
}
```

### 陷阱3：双核不同步
- **问题描述**：两个核心喂狗时机不同步可能导致问题
- **解决方案**：在一个核心中统一管理喂狗逻辑

### 陷阱4：看门狗无法禁用
- **问题描述**：一旦调用 `wdt_begin()`，无法通过 API 禁用看门狗
- **解决方案**：只能通过持续喂狗来维持运行

### 陷阱5：OTA 更新期间的看门狗
- **问题描述**：OTA 更新可能耗时较长，触发看门狗重启
- **解决方案**：在 OTA 更新过程中定期喂狗

```cpp
void performOTA() {
    // OTA 开始前喂狗
    rp2040.wdt_reset();

    while (updateInProgress()) {
        // OTA 过程中定期喂狗
        rp2040.wdt_reset();
        processOTAChunk();
    }
}
```

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| arduino-pico 2.x | `wdt_begin()` / `wdt_reset()` 可用 |
| arduino-pico 3.x+ | API 相同，可能增加更多功能 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- 官方文档：[Arduino-Pico RP2040 Helper Class](https://arduino-pico.readthedocs.io/en/latest/rp2040.html)
- GitHub：[earlephilhower/arduino-pico](https://github.com/earlephilhower/arduino-pico)
- 数据手册：[RP2040 Datasheet - Watchdog](https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf)
