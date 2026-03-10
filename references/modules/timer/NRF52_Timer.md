# nRF52 高级定时器

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense / Plus
- **框架版本**：Seeed nRF52 Boards / Seeed nRF52 mbed-enabled Boards
- **库依赖**：无需额外库

## 核心 API 速查表

### Timer/TimerUS（硬件定时器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Timer()` | 无 | - | 创建毫秒定时器 |
| `TimerUS()` | 无 | - | 创建微秒定时器 |
| `begin()` | `callback, period` | `void` | 启动周期定时器 |
| `start()` | `callback, period, repeat` | `int8_t` | 启动定时器 |
| `stop()` | 无 | `void` | 停止定时器 |
| `setCallback()` | `callback` | `void` | 设置回调函数 |
| `setPeriod()` | `period` | `void` | 设置周期 |

### Ticker（软件定时器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Ticker()` | 无 | - | 创建 Ticker 对象 |
| `attach()` | `seconds, callback` | `void` | 周期回调（秒） |
| `attach_ms()` | `ms, callback` | `void` | 周期回调（毫秒） |
| `once()` | `seconds, callback` | `void` | 单次回调（秒） |
| `once_ms()` | `ms, callback` | `void` | 单次回调（毫秒） |
| `detach()` | 无 | `void` | 停止定时器 |

### NRF_RTC（实时计数器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `NRF_RTC0->TASKS_START` | - | - | 启动 RTC0 |
| `NRF_RTC0->TASKS_STOP` | - | - | 停止 RTC0 |
| `NRF_RTC0->CC[0]` | - | - | 比较寄存器 |
| `NRF_RTC0->EVENTS_COMPARE[0]` | - | - | 比较事件 |

## 最小示例代码

### Timer 基本使用

```cpp
/*
 * Timer 硬件定时器示例
 * 硬件: XIAO nRF52840
 * 功能: 周期性定时中断
 */

#include <Timer.h>

Timer timer1;
TimerUS timer2;  // 微秒精度

volatile uint32_t counterMs = 0;
volatile uint32_t counterUs = 0;

void onTimerMs() {
    counterMs++;
}

void onTimerUs() {
    counterUs++;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 毫秒定时器（100ms 周期）
    timer1.begin(onTimerMs, 100);

    // 微秒定时器（500us 周期）
    timer2.begin(onTimerUs, 500);

    Serial.println("定时器已启动");
}

void loop() {
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 1000) {
        Serial.printf("毫秒计数: %lu, 微秒计数: %lu\n",
                      counterMs, counterUs);
        lastPrint = millis();
    }
}
```

### Ticker 软件定时器

```cpp
/*
 * Ticker 软件定时器示例
 * 硬件: XIAO nRF52840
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

    // 1秒周期
    ticker1.attach(1.0, callback1);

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
 * 硬件: XIAO nRF52840
 * 功能: 使用定时器生成 PWM
 */

void setup() {
    Serial.begin(115200);

    // 配置 PWM 引脚
    pinMode(D0, OUTPUT);

    // 使用 analogWrite 进行 PWM 输出
    // 默认频率 500Hz，8位分辨率

    Serial.println("PWM 已配置");
}

void loop() {
    // 呼吸灯效果
    for (int i = 0; i <= 255; i++) {
        analogWrite(D0, i);
        delay(10);
    }

    for (int i = 255; i >= 0; i--) {
        analogWrite(D0, i);
        delay(10);
    }
}
```

### 低功耗定时器（App Timer）

```cpp
/*
 * App Timer 低功耗定时器示例
 * 硬件: XIAO nRF52840
 * 功能: 低功耗周期唤醒
 */

#include <AppTimer.h>

AppTimer appTimer;

void onAppTimer() {
    // 在此处执行周期性任务
    // 此定时器在低功耗模式下也能工作
    Serial.println("App Timer 触发");
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 启动 App Timer（5秒周期）
    appTimer.begin(onAppTimer, 5000);

    Serial.println("App Timer 已启动");
}

void loop() {
    // 可以进入低功耗模式
    // sd_app_evt_wait();  // 等待事件唤醒
}
```

## 典型应用场景

### 场景1：传感器采样调度

**需求描述**：以不同频率采样多个传感器

**代码示例**：
```cpp
#include <Ticker.h>

Ticker tempTicker;
Ticker imuTicker;

void readTemperature() {
    float temp = analogRead(A0) * 3.3 / 1024.0 * 100;
    Serial.printf("温度: %.1f°C\n", temp);
}

void readIMU() {
    // 读取 IMU 数据
    // float ax, ay, az;
    // IMU.readAcceleration(ax, ay, az);
    Serial.println("读取 IMU");
}

void setup() {
    Serial.begin(115200);

    // 温度传感器：每秒采样
    tempTicker.attach(1.0, readTemperature);

    // IMU：每10ms采样（100Hz）
    imuTicker.attach_ms(10, readIMU);
}
```

### 场景2：状态机定时器

**需求描述**：使用定时器驱动状态机

**代码示例**：
```cpp
#include <Timer.h>

Timer stateTimer;

enum State {
    STATE_IDLE,
    STATE_CONNECTING,
    STATE_CONNECTED,
    STATE_ERROR
};

State currentState = STATE_IDLE;
int stateCounter = 0;

void stateMachineTick() {
    stateCounter++;

    switch (currentState) {
        case STATE_IDLE:
            if (stateCounter >= 5) {
                currentState = STATE_CONNECTING;
                stateCounter = 0;
                Serial.println("状态: 连接中");
            }
            break;

        case STATE_CONNECTING:
            if (stateCounter >= 3) {
                currentState = STATE_CONNECTED;
                stateCounter = 0;
                Serial.println("状态: 已连接");
            }
            break;

        case STATE_CONNECTED:
            // 保持连接
            break;

        case STATE_ERROR:
            if (stateCounter >= 10) {
                currentState = STATE_IDLE;
                stateCounter = 0;
                Serial.println("状态: 重置");
            }
            break;
    }
}

void setup() {
    Serial.begin(115200);
    stateTimer.begin(stateMachineTick, 1000);  // 每秒检查状态
}
```

### 场景3：BLE 连接超时

**需求描述**：BLE 连接超时处理

**代码示例**：
```cpp
#include <Ticker.h>
#include <bluefruit.h>

Ticker connectionTicker;
Ticker timeoutTicker;

bool connected = false;

void checkConnection() {
    if (Bluefruit.connected()) {
        Serial.println("BLE 已连接");
    }
}

void onTimeout() {
    if (!Bluefruit.connected()) {
        Serial.println("连接超时，进入休眠");
        // 进入低功耗模式
        sd_power_system_off();
    }
}

void setup() {
    Serial.begin(115200);

    Bluefruit.begin();
    Bluefruit.Advertising.start();

    // 每5秒检查连接状态
    connectionTicker.attach(5.0, checkConnection);

    // 60秒超时
    timeoutTicker.once(60.0, onTimeout);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：定时器数量限制
- **问题描述**：nRF52840 硬件定时器数量有限
- **解决方案**：复用定时器或使用 Ticker 软件定时器

### 陷阱2：低功耗模式下的定时器
- **问题描述**：普通 Timer 在低功耗模式下可能停止
- **解决方案**：使用 App Timer 或 RTC 定时器

### 陷阱3：中断上下文
- **问题描述**：定时器回调在中断上下文中执行
- **解决方案**：避免在回调中使用阻塞函数

```cpp
volatile bool flag = false;

void timerCallback() {
    flag = true;  // 只设置标志
}

void loop() {
    if (flag) {
        flag = false;
        // 在主循环处理
    }
}
```

### 陷阱4：PWM 频率限制
- **问题描述**：analogWrite 默认频率较低
- **解决方案**：使用 PWM 库配置更高频率

### 陷阱5：RTC 精度
- **问题描述**：RTC 使用 32.768kHz 晶振，精度受温度影响
- **解决方案**：高精度需求使用 TimerUS

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| Seeed nRF52 Boards | Timer API 完整 |
| mbed-enabled Boards | 部分定时器 API 可能不同 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 定时器资源总览

| 定时器类型 | 数量 | 分辨率 | 用途 |
|-----------|------|--------|------|
| Timer | 5 | 32位 | 通用定时 |
| RTC | 3 | 24位 | 低功耗计时 |
| TimerUS | - | 微秒 | 高精度计时 |

## 相关资源

- Nordic nRF52840 PS：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/
- Seeed nRF52 Boards：https://github.com/Seeed-Studio/Seeed_Arduino_Boards
- App Timer 文档：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.sdk5.v15.3.0/group__app__timer.html
