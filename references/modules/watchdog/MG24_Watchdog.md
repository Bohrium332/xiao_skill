# MG24 看门狗定时器 (Watchdog Timer)

## 适用范围

- **支持板型**：XIAO MG24 / MG24 Sense
- **框架版本**：Silicon Labs Arduino Core 2.x+
- **库依赖**：内置 `WatchdogTimer` 库（需从 `SiliconLabs/arduino` 安装）

## 核心 API 速查表

### WatchdogTimer 库 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `WDT.enable(timeout_ms)` | `uint32_t timeout_ms` | `void` | 启用看门狗，设置超时时间 |
| `WDT.reset()` | 无 | `void` | 喂狗，重置看门狗计数器 |
| `WDT.disable()` | 无 | `void` | 禁用看门狗 |

### 底层 API（Gecko SDK）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `WDOGn_Enable(n, enable)` | `WDOG_TypeDef *n`, `bool enable` | `void` | 启用/禁用指定看门狗 |
| `WDOGn_Feed(n)` | `WDOG_TypeDef *n` | `void` | 喂狗 |

*(⚠️ 维护注记：MG24 使用 Silicon Labs Gecko SDK 的看门狗实现，Arduino 封装可能随版本变化)*

## 最小示例代码

```cpp
/*
 * MG24 看门狗 最小示例
 * 硬件: XIAO MG24
 * 功能: 演示看门狗基本使用
 */

#include <WatchdogTimer.h>

#define WDT_TIMEOUT_MS 30000  // 30秒超时

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("MG24 Watchdog Example");

    // 启用看门狗
    WDT.enable(WDT_TIMEOUT_MS);

    Serial.println("Watchdog started with 30s timeout");
}

void loop() {
    // 喂狗
    WDT.reset();

    // 你的业务代码
    Serial.println("Running... " + String(millis()));
    delay(1000);
}
```

## 典型应用场景

### 场景1：结合低功耗模式使用看门狗

**需求描述**：在低功耗场景下监控设备健康状态

**代码示例**：
```cpp
/*
 * MG24 低功耗 + 看门狗
 * 硬件: XIAO MG24
 */

#include <WatchdogTimer.h>

#define WDT_TIMEOUT_MS 60000  // 60秒超时

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 启用看门狗（在睡眠中继续运行）
    WDT.enable(WDT_TIMEOUT_MS);

    Serial.println("Low-power WDT started");
}

void loop() {
    // 喂狗
    WDT.reset();

    // 执行任务
    Serial.println("Working...");
    delay(1000);

    // 进入睡眠模式
    Serial.println("Entering sleep for 5s...");
    delay(100);  // 等待串口输出

    LowPower.sleep(5000);  // 睡眠 5 秒

    // 唤醒后继续
    Serial.println("Woke up!");
}
```

### 场景2：任务健康监控

**需求描述**：监控多个任务的执行状态，任一任务异常触发重启

**代码示例**：
```cpp
/*
 * MG24 任务健康监控
 * 硬件: XIAO MG24
 */

#include <WatchdogTimer.h>

#define WDT_TIMEOUT_MS 30000

// 任务健康标志
struct TaskHealth {
    bool sensorOK;
    bool networkOK;
    bool storageOK;
    unsigned long lastSensorTime;
    unsigned long lastNetworkTime;
    unsigned long lastStorageTime;
};

TaskHealth health = {true, true, true, 0, 0, 0};

// 检查任务健康状态
bool checkHealth() {
    unsigned long now = millis();
    bool allOK = true;

    // 传感器任务：应在 5 秒内响应
    if (now - health.lastSensorTime > 5000) {
        health.sensorOK = false;
        Serial.println("Sensor task failed!");
        allOK = false;
    }

    // 网络任务：应在 10 秒内响应
    if (now - health.lastNetworkTime > 10000) {
        health.networkOK = false;
        Serial.println("Network task failed!");
        allOK = false;
    }

    // 存储任务：应在 3 秒内响应
    if (now - health.lastStorageTime > 3000) {
        health.storageOK = false;
        Serial.println("Storage task failed!");
        allOK = false;
    }

    return allOK;
}

// 更新任务心跳
void updateHeartbeat(const char* task) {
    unsigned long now = millis();
    if (strcmp(task, "sensor") == 0) {
        health.lastSensorTime = now;
        health.sensorOK = true;
    } else if (strcmp(task, "network") == 0) {
        health.lastNetworkTime = now;
        health.networkOK = true;
    } else if (strcmp(task, "storage") == 0) {
        health.lastStorageTime = now;
        health.storageOK = true;
    }
}

// 模拟任务执行
void runTasks() {
    static unsigned long lastSensor = 0;
    static unsigned long lastNetwork = 0;
    static unsigned long lastStorage = 0;

    // 模拟传感器任务（每 2 秒）
    if (millis() - lastSensor > 2000) {
        updateHeartbeat("sensor");
        lastSensor = millis();
    }

    // 模拟网络任务（每 5 秒）
    if (millis() - lastNetwork > 5000) {
        updateHeartbeat("network");
        lastNetwork = millis();
    }

    // 模拟存储任务（每 1 秒）
    if (millis() - lastStorage > 1000) {
        updateHeartbeat("storage");
        lastStorage = millis();
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    WDT.enable(WDT_TIMEOUT_MS);
    Serial.println("Task health monitor started");
}

void loop() {
    runTasks();

    // 只在所有任务健康时喂狗
    if (checkHealth()) {
        WDT.reset();
    } else {
        Serial.println("Waiting for WDT reset...");
        // 不喂狗，等待看门狗重启
    }

    delay(100);
}
```

### 场景3：检测复位原因

**需求描述**：判断设备是否因看门狗超时而重启

**代码示例**：
```cpp
/*
 * MG24 复位原因检测
 * 硬件: XIAO MG24
 */

#include <WatchdogTimer.h>

// EFR32 复位原因定义
#define RMU_RSTCAUSE_PORST      (0x00000001U)  // 上电复位
#define RMU_RSTCAUSE_AVDDBOD    (0x00000002U)  // AVDD BOD
#define RMU_RSTCAUSE_DVDDBOD    (0x00000004U)  // DVDD BOD
#define RMU_RSTCAUSE_DECBOD     (0x00000008U)  // DEC BOD
#define RMU_RSTCAUSE_EXTRST     (0x00000010U)  // 外部复位
#define RMU_RSTCAUSE_WDOGRST    (0x00000020U)  // 看门狗复位
#define RMU_RSTCAUSE_LOCKUPRST  (0x00000040U)  // LOCKUP 复位
#define RMU_RSTCAUSE_SYSREQRST  (0x00000080U)  // 系统请求复位

String getResetReasonString(uint32_t cause) {
    if (cause & RMU_RSTCAUSE_WDOGRST) return "Watchdog";
    if (cause & RMU_RSTCAUSE_PORST) return "Power-On";
    if (cause & RMU_RSTCAUSE_EXTRST) return "External Pin";
    if (cause & RMU_RSTCAUSE_LOCKUPRST) return "LOCKUP";
    if (cause & RMU_RSTCAUSE_SYSREQRST) return "System Request";
    if (cause & RMU_RSTCAUSE_AVDDBOD) return "AVDD BOD";
    if (cause & RMU_RSTCAUSE_DVDDBOD) return "DVDD BOD";
    if (cause & RMU_RSTCAUSE_DECBOD) return "DEC BOD";
    return "Unknown";
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 读取复位原因
    uint32_t resetCause = RMU->RSTCAUSE;

    Serial.println("=== Reset Info ===");
    Serial.println("Cause: " + getResetReasonString(resetCause));
    Serial.println("Raw value: 0x" + String(resetCause, HEX));
    Serial.println("==================");

    // 清除复位原因标志（可选）
    RMU->CMD = RMU_CMD_RCCLR;

    WDT.enable(30000);
}

void loop() {
    WDT.reset();
    delay(1000);
}
```

### 场景4：看门狗触发后的数据保护

**需求描述**：在看门狗重启后保留关键数据

**代码示例**：
```cpp
/*
 * MG24 看门狗 + 数据保护
 * 硬件: XIAO MG24
 */

#include <WatchdogTimer.h>

#define WDT_TIMEOUT_MS 30000

// 使用备份 RAM 存储关键数据（MG24 支持 Backup RAM）
// 注意：需要检查具体配置是否启用
typedef struct {
    uint32_t magic;
    uint32_t bootCount;
    uint32_t lastError;
    uint32_t checksum;
} BackupData;

// 放置在非初始化区域
__attribute__((section(".backup"))) BackupData backupData;

#define BACKUP_MAGIC 0x4D473234  // "MG24"

void initBackupData() {
    if (backupData.magic != BACKUP_MAGIC) {
        // 首次启动，初始化
        backupData.magic = BACKUP_MAGIC;
        backupData.bootCount = 0;
        backupData.lastError = 0;
        backupData.checksum = BACKUP_MAGIC;
        Serial.println("Backup data initialized");
    } else {
        // 看门狗重启或热启动
        backupData.bootCount++;
        Serial.println("Boot count: " + String(backupData.bootCount));
    }
}

void recordError(uint32_t errorCode) {
    backupData.lastError = errorCode;
    backupData.checksum = backupData.magic ^ backupData.bootCount ^ errorCode;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    initBackupData();

    // 检查上次错误
    if (backupData.lastError != 0) {
        Serial.println("Last error code: " + String(backupData.lastError));
    }

    WDT.enable(WDT_TIMEOUT_MS);
}

void loop() {
    WDT.reset();

    // 模拟工作
    Serial.println("Working... Boot #" + String(backupData.bootCount));
    delay(1000);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：看门狗超时时间限制
- **问题描述**：MG24 的看门狗超时时间有最小和最大限制
- **解决方案**：检查具体芯片规格，通常范围在 1ms 到数秒之间

### 陷阱2：睡眠模式下的看门狗行为
- **问题描述**：默认配置下，看门狗在深度睡眠时可能暂停
- **解决方案**：配置看门狗在睡眠时继续运行

```cpp
// 配置看门狗在低功耗模式下继续运行
// 具体配置需要参考 Gecko SDK 文档
```

### 陷阱3：禁用看门狗的限制
- **问题描述**：某些情况下看门狗一旦启用就无法禁用
- **解决方案**：确认 `WDT.disable()` 是否可用，或仅在调试时暂不启用

### 陷阱4：Flash 深度睡眠影响
- **问题描述**：MG24 深睡时若 Flash 进入 Deep Power Down，可能影响看门狗行为
- **解决方案**：避免不必要的 Flash Deep Power Down，或确保唤醒序列正确

### 陷阱5：复位原因清除
- **问题描述**：复位原因寄存器需要在下次复位前清除
- **解决方案**：读取后主动清除

```cpp
// 清除复位原因
RMU->CMD = RMU_CMD_RCCLR;
```

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| Silicon Labs Arduino 2.0.x | WatchdogTimer 库基本功能 |
| Silicon Labs Arduino 2.2.0+ | 可能增加更多配置选项 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- Silicon Labs 文档：[WatchdogTimer Library](https://github.com/SiliconLabs/arduino/blob/main/libraries/WatchdogTimer/readme.md)
- 数据手册：[EFR32MG24 Datasheet](https://www.silabs.com/documents/public/data-sheets/efr32mg24-datasheet.pdf)
- 参考手册：[EFR32MG24 Reference Manual - WDOG](https://www.silabs.com/documents/public/reference-manuals/efr32xg24-rm.pdf)
- GitHub：[Silicon Labs Arduino Core](https://github.com/SiliconLabs/arduino)
