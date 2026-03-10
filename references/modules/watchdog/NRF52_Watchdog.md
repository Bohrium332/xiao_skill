# nRF52 看门狗定时器 (Watchdog Timer)

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense / nRF54L15
- **框架版本**：Seeed nRF52 Boards / Seeed nRF52 mbed-enabled Boards
- **库依赖**：
  - **方式A**：使用 `Adafruit_TinyUSB` 库配合 mbed API
  - **方式B**：使用 `Sodaq_wdt` 第三方库

## 核心 API 速查表

### 方式A：使用 Nordic SoftDevice/mbed API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `sd_power_system_off()` | 无 | `uint32_t` | 系统关断（非看门狗，但常配合使用） |
| `NRF_WDT->TASKS_START` | 无 | 无 | 启动看门狗（寄存器级） |
| `NRF_WDT->RELOADVALUE[index]` | `uint32_t` | 无 | 设置重载值 |

### 方式B：使用 Sodaq_wdt 库

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Sodaq_wdt.enable(timeout_ms)` | `uint32_t timeout_ms` | `void` | 启用看门狗 |
| `Sodaq_wdt.reset()` | 无 | `void` | 喂狗 |
| `Sodaq_wdt.disable()` | 无 | `void` | 禁用看门狗 |

*(⚠️ 维护注记：nRF52 的看门狗在 Arduino 框架下需要使用底层 mbed/Nordic API 或第三方库)*

## 最小示例代码

### 方式A：使用寄存器级 API（推荐用于生产环境）

```cpp
/*
 * nRF52 看门狗 最小示例（寄存器级）
 * 硬件: XIAO nRF52840
 * 功能: 使用 Nordic 寄存器配置看门狗
 */

// 看门狗超时时间（秒）
#define WDT_TIMEOUT 30

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("nRF52 Watchdog Example");

    // 配置看门狗
    // 超时 = CRV / 32768 秒
    // 30秒 = 983040
    NRF_WDT->CONFIG = (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos) |
                      (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos);

    NRF_WDT->CRV = 32768 * WDT_TIMEOUT;  // 计数器重载值

    // 启用重载寄存器0
    NRF_WDT->RREN = WDT_RREN_RR0_Msk;

    // 启动看门狗
    NRF_WDT->TASKS_START = 1;

    Serial.println("Watchdog started with 30s timeout");
}

void loop() {
    // 喂狗：写入重载寄存器0
    NRF_WDT->RR[0] = WDT_RR_RR_Reload;

    Serial.println("Running... " + String(millis()));
    delay(1000);
}
```

### 方式B：使用 Sodaq_wdt 库

```cpp
/*
 * nRF52 看门狗 最小示例（Sodaq_wdt库）
 * 硬件: XIAO nRF52840
 * 功能: 使用 Sodaq_wdt 库简化看门狗操作
 *
 * 需要安装：Sodaq_wdt 库
 */

#include <Sodaq_wdt.h>

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("nRF52 Watchdog with Sodaq_wdt");

    // 启用看门狗，30秒超时
    Sodaq_wdt.enable(30000);  // 单位：毫秒
}

void loop() {
    // 喂狗
    Sodaq_wdt.reset();

    Serial.println("Running... " + String(millis()));
    delay(1000);
}
```

## 典型应用场景

### 场景1：结合深度睡眠使用看门狗

**需求描述**：在低功耗场景下，看门狗需要持续运行以检测异常

**代码示例**：
```cpp
/*
 * 看门狗 + 深度睡眠
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>

#define WDT_TIMEOUT 30

// 配置看门狗在睡眠时继续运行
void configureWDT() {
    NRF_WDT->CONFIG = (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos) |
                      (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos);
    NRF_WDT->CRV = 32768 * WDT_TIMEOUT;
    NRF_WDT->RREN = WDT_RREN_RR0_Msk;
    NRF_WDT->TASKS_START = 1;
}

void feedWDT() {
    NRF_WDT->RR[0] = WDT_RR_RR_Reload;
}

void enterDeepSleep() {
    // 喂狗后进入睡眠
    feedWDT();

    // 系统关断
    sd_power_system_off();
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    configureWDT();
    Serial.println("WDT configured");
}

void loop() {
    feedWDT();

    Serial.println("Working...");
    delay(5000);

    // 完成任务后进入深度睡眠
    Serial.println("Entering deep sleep...");
    delay(100);
    enterDeepSleep();
}
```

### 场景2：多任务/FreeRTOS 环境下的看门狗

**需求描述**：在 FreeRTOS 多任务环境中监控任务健康状态

**代码示例**：
```cpp
/*
 * FreeRTOS + 看门狗
 * 硬件: XIAO nRF52840
 *
 * 注意：Adafruit nRF52 Arduino core 内部使用 FreeRTOS
 */

#include <Adafruit_TinyUSB.h>

#define WDT_TIMEOUT 60  // 60秒超时

volatile bool task1Healthy = false;
volatile bool task2Healthy = false;

// 模拟任务1
void task1() {
    static unsigned long lastTime = 0;
    if (millis() - lastTime > 5000) {
        // 任务1每5秒执行一次
        Serial.println("Task 1 OK");
        task1Healthy = true;
        lastTime = millis();
    }
}

// 模拟任务2
void task2() {
    static unsigned long lastTime = 0;
    if (millis() - lastTime > 3000) {
        // 任务2每3秒执行一次
        Serial.println("Task 2 OK");
        task2Healthy = true;
        lastTime = millis();
    }
}

void configureWDT() {
    NRF_WDT->CONFIG = (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos) |
                      (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos);
    NRF_WDT->CRV = 32768 * WDT_TIMEOUT;
    NRF_WDT->RREN = WDT_RREN_RR0_Msk;
    NRF_WDT->TASKS_START = 1;
}

void feedWDT() {
    // 只有两个任务都健康才喂狗
    if (task1Healthy && task2Healthy) {
        NRF_WDT->RR[0] = WDT_RR_RR_Reload;
        task1Healthy = false;
        task2Healthy = false;
        Serial.println("WDT fed");
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    configureWDT();
}

void loop() {
    task1();
    task2();
    feedWDT();
    delay(100);
}
```

### 场景3：检测看门狗重启

**需求描述**：判断设备是否因看门狗超时而重启

**代码示例**：
```cpp
/*
 * 检测看门狗重启
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>

#define WDT_TIMEOUT 30

// 使用保留寄存器存储重启标志（在RAM中，掉电丢失但看门狗重启保留）
__attribute__((section(".noinit"))) uint32_t wdt_reset_flag;

void configureWDT() {
    NRF_WDT->CONFIG = (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos) |
                      (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos);
    NRF_WDT->CRV = 32768 * WDT_TIMEOUT;
    NRF_WDT->RREN = WDT_RREN_RR0_Msk;
    NRF_WDT->TASKS_START = 1;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 检查是否为看门狗重启
    // NRF_POWER->RESETREAS 寄存器包含重启原因
    if (NRF_POWER->RESETREAS & POWER_RESETREAS_DOG_Msk) {
        Serial.println("!!! Watchdog reset detected !!!");
        // 清除标志
        NRF_POWER->RESETREAS = POWER_RESETREAS_DOG_Msk;
    } else {
        Serial.println("Normal power-on reset");
    }

    configureWDT();
}

void loop() {
    NRF_WDT->RR[0] = WDT_RR_RR_Reload;
    Serial.println("Running...");
    delay(1000);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：看门狗启动后无法停止
- **问题描述**：nRF52 的看门狗一旦启动就无法通过软件停止
- **解决方案**：确保在看门狗超时前定期喂狗，或在调试时暂不启用看门狗

### 陷阱2：Sleep 模式下的行为
- **问题描述**：默认配置下看门狗在 CPU 睡眠时可能暂停
- **解决方案**：设置 `WDT_CONFIG_SLEEP_Run` 让看门狗在睡眠时继续运行

```cpp
// 睡眠时继续运行
NRF_WDT->CONFIG = (WDT_CONFIG_SLEEP_Run << WDT_CONFIG_SLEEP_Pos);
```

### 陷阱3：重载值计算
- **问题描述**：CRV 值基于 32.768 kHz 低频时钟，计算容易出错
- **解决方案**：使用公式 `CRV = 32768 * 秒数`

### 陷阱4：重载寄存器数量限制
- **问题描述**：nRF52 最多只有 8 个重载寄存器（RR0-RR7）
- **解决方案**：在多任务环境下，使用一个寄存器并在逻辑层检查所有任务状态

### 陷阱5：调试时看门狗干扰
- **问题描述**：断点调试时看门狗仍会超时
- **解决方案**：
  - 方式A：设置 `WDT_CONFIG_HALT_Pause` 在调试暂停时暂停看门狗
  - 方式B：调试时禁用看门狗

```cpp
// 调试暂停时看门狗暂停
NRF_WDT->CONFIG = (WDT_CONFIG_HALT_Pause << WDT_CONFIG_HALT_Pos);
```

### 版本差异

| 库版本 | 差异说明 |
|--------|----------|
| Seeed nRF52 Boards | 需添加 `#include <Adafruit_TinyUSB.h>` |
| Seeed nRF52 mbed-enabled | Serial 可直接使用 |
| Sodaq_wdt 库 | 需单独安装，简化了 API |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- Nordic Infocenter：[nRF52840 WDT Peripheral](https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/wdt.html)
- GitHub：[Sodaq_wdt 库](https://github.com/SodaqMoja/Sodaq_wdt)
- Seeed Wiki：[XIAO nRF52840 Getting Started](https://wiki.seeedstudio.com/XIAO_BLE/)
