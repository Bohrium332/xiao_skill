# MG24 高级定时器

## 适用范围

- **支持板型**：XIAO MG24 / MG24 Sense
- **框架版本**：Silicon Labs Arduino 2.2.x / 2.3.x
- **库依赖**：无需额外库

## 核心 API 速查表

### Timer（硬件定时器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Timer()` | `num` | - | 创建定时器对象 |
| `begin()` | `period, callback` | `bool` | 启动周期定时器（毫秒） |
| `begin_us()` | `period, callback` | `bool` | 启动周期定时器（微秒） |
| `stop()` | 无 | `void` | 停止定时器 |
| `setPeriod()` | `period` | `void` | 设置周期 |
| `getPeriod()` | 无 | `uint32_t` | 获取周期 |

### Ticker（软件定时器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Ticker()` | 无 | - | 创建 Ticker 对象 |
| `attach()` | `seconds, callback` | `void` | 周期回调（秒） |
| `attach_ms()` | `ms, callback` | `void` | 周期回调（毫秒） |
| `once()` | `seconds, callback` | `void` | 单次回调（秒） |
| `once_ms()` | `ms, callback` | `void` | 单次回调（毫秒） |
| `detach()` | 无 | `void` | 停止定时器 |

### PWM 相关

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `analogWrite()` | `pin, value` | `void` | PWM 输出 |
| `analogWriteResolution()` | `bits` | `void` | 设置分辨率 |
| `analogWriteFreq()` | `freq` | `void` | 设置频率 |

### 低功耗定时器

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `LowPower.begin()` | 无 | `void` | 初始化低功耗管理 |
| `LowPower.sleep()` | `ms` | `void` | 睡眠模式（保持 RAM） |
| `LowPower.deepSleep()` | `ms` | `void` | 深度睡眠（RAM 丢失） |

## 最小示例代码

### Timer 基本使用

```cpp
/*
 * Timer 硬件定时器示例
 * 硬件: XIAO MG24
 * 功能: 周期性定时中断
 */

#include <Timer.h>

Timer timer1;
Timer timer2;

volatile uint32_t counter1 = 0;
volatile uint32_t counter2 = 0;

void onTimer1() {
    counter1++;
}

void onTimer2() {
    counter2++;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 定时器1：1秒周期
    timer1.begin(1000, onTimer1);  // 1000ms = 1s

    // 定时器2：100ms 周期
    timer2.begin(100, onTimer2);

    Serial.println("定时器已启动");
}

void loop() {
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 2000) {
        Serial.printf("定时器1: %lu, 定时器2: %lu\n",
                      counter1, counter2);
        lastPrint = millis();
    }
}
```

### Ticker 软件定时器

```cpp
/*
 * Ticker 软件定时器示例
 * 硬件: XIAO MG24
 * 功能: 多个软件定时器
 */

#include <Ticker.h>

Ticker ticker1;
Ticker ticker2;
Ticker oneShot;

int count1 = 0;
int count2 = 0;

void callback1() {
    count1++;
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void callback2() {
    count2++;
}

void singleShot() {
    Serial.println("单次定时器触发！");
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    // 500ms 周期
    ticker1.attach_ms(500, callback1);

    // 200ms 周期
    ticker2.attach_ms(200, callback2);

    // 5秒后执行一次
    oneShot.once(5.0, singleShot);

    Serial.println("Ticker 定时器已启动");
}

void loop() {
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 2000) {
        Serial.printf("计数1: %d, 计数2: %d\n", count1, count2);
        lastPrint = millis();
    }
}
```

### PWM 输出

```cpp
/*
 * PWM 输出示例
 * 硬件: XIAO MG24
 * 功能: 配置 PWM 输出
 */

#define PWM_PIN D0

void setup() {
    Serial.begin(115200);

    // 配置 PWM
    analogWriteResolution(8);      // 8位分辨率 (0-255)
    pinMode(PWM_PIN, OUTPUT);

    Serial.println("PWM 已配置");
}

void loop() {
    // 呼吸灯效果
    for (int duty = 0; duty <= 255; duty++) {
        analogWrite(PWM_PIN, duty);
        delay(5);
    }

    for (int duty = 255; duty >= 0; duty--) {
        analogWrite(PWM_PIN, duty);
        delay(5);
    }
}
```

### 低功耗定时器

```cpp
/*
 * 低功耗定时器示例
 * 硬件: XIAO MG24
 * 功能: 使用低功耗模式定时唤醒
 */

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("低功耗定时器示例");
    Serial.println("每10秒唤醒一次");
}

void loop() {
    Serial.printf("唤醒时间: %lu\n", millis());
    Serial.println("执行任务...");

    // 执行任务
    delay(1000);

    Serial.println("进入深度睡眠...");

    // 深度睡眠10秒
    LowPower.deepSleep(10000);
}
```

## 典型应用场景

### 场景1：Matter 设备心跳

**需求描述**：Matter 设备定期发送心跳

**代码示例**：
```cpp
#include <Ticker.h>

Ticker heartbeatTicker;

void sendHeartbeat() {
    // 发送 Matter 心跳
    Serial.println("发送 Matter 心跳");
    // matterSendHeartbeat();
}

void setup() {
    Serial.begin(115200);

    // 每30秒发送心跳
    heartbeatTicker.attach(30.0, sendHeartbeat);
}
```

### 场景2：传感器采样

**需求描述**：多频率传感器采样

**代码示例**：
```cpp
#include <Ticker.h>

Ticker tempTicker;
Ticker imuTicker;

void readTemperature() {
    int raw = analogRead(A0);
    float voltage = raw * 3.3 / 4095.0;
    float temp = voltage * 100;  // 简化换算
    Serial.printf("温度: %.1f°C\n", temp);
}

void readIMU() {
    // 读取 IMU 数据
    // 需要初始化 IMU
    Serial.println("读取 IMU");
}

void setup() {
    Serial.begin(115200);

    // 温度：每秒
    tempTicker.attach(1.0, readTemperature);

    // IMU：每20ms (50Hz)
    imuTicker.attach_ms(20, readIMU);
}
```

### 场景3：Thread 网络维护

**需求描述**：定期维护 Thread 网络

**代码示例**：
```cpp
#include <Ticker.h>

Ticker networkTicker;

void checkNetwork() {
    // 检查 Thread 网络状态
    Serial.println("检查网络状态");

    // 如果断开，尝试重连
    // if (!threadConnected) {
    //     threadReconnect();
    // }
}

void setup() {
    Serial.begin(115200);

    // 每60秒检查网络
    networkTicker.attach(60.0, checkNetwork);
}
```

### 场景4：电池监控

**需求描述**：定期检查电池电压

**代码示例**：
```cpp
#include <Ticker.h>

Ticker batteryTicker;

void checkBattery() {
    // 使能电池电压读取
    pinMode(PD3, OUTPUT);
    digitalWrite(PD3, HIGH);

    delay(10);  // 稳定

    int raw = analogRead(PD4);
    float voltage = raw * (2 * 3.3 / 4095.0);

    digitalWrite(PD3, LOW);

    Serial.printf("电池电压: %.2fV\n", voltage);

    if (voltage < 3.3) {
        Serial.println("低电量警告！");
    }
}

void setup() {
    Serial.begin(115200);

    // 每5分钟检查电池
    batteryTicker.attach(300.0, checkBattery);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：定时器回调限制
- **问题描述**：定时器回调在中断上下文中执行
- **解决方案**：使用标志位在主循环处理复杂逻辑

```cpp
volatile bool flag = false;

void timerCallback() {
    flag = true;
}

void loop() {
    if (flag) {
        flag = false;
        // 在主循环处理
    }
}
```

### 陷阱2：深度睡眠后定时器状态
- **问题描述**：深度睡眠后 RAM 丢失，定时器状态不保留
- **解决方案**：唤醒后重新初始化定时器

### 陷阱3：PWM 分辨率与频率
- **问题描述**：高分辨率和高频率不能同时达到
- **解决方案**：根据应用需求平衡

### 陷阱4：低功耗模式
- **问题描述**：`LowPower.sleep()` 和 `LowPower.deepSleep()` 行为不同
- **解决方案**：
  - `sleep()`：RAM 保留，唤醒后继续执行
  - `deepSleep()`：RAM 丢失，唤醒后重新启动

### 陷阱5：定时器资源冲突
- **问题描述**：某些定时器可能被其他功能占用
- **解决方案**：查看芯片手册了解定时器分配

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.2.x | 基础定时器支持 |
| 2.3.x | 增强低功耗定时器 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 定时器资源总览

| 定时器类型 | 数量 | 分辨率 | 用途 |
|-----------|------|--------|------|
| TIMER | 4 | 32位 | 通用定时、PWM |
| LETIMER | 1 | 24位 | 低功耗定时 |
| RTCC | 1 | 32位 | 实时时钟 |
| WDOG | 2 | 24位 | 看门狗 |

## 相关资源

- MG24 数据手册：https://www.silabs.com/documents/public/data-sheets/mg24-datasheet.pdf
- MG24 参考手册：https://www.silabs.com/documents/public/reference-manuals/mg24-rm.pdf
- Silicon Labs Arduino：https://github.com/SiliconLabs/arduino
