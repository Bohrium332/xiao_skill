# RP2040 高级定时器

## 适用范围

- **支持板型**：XIAO RP2040 / RP2350
- **框架版本**：arduino-pico (Earle Philhower)
- **库依赖**：无需额外库

## 核心 API 速查表

### Timer（硬件定时器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Timer()` | 无 | - | 创建定时器对象 |
| `begin()` | `period, callback` | `bool` | 启动周期定时器（微秒） |
| `start()` | `callback, period, repeat` | `bool` | 启动定时器 |
| `stop()` | 无 | `void` | 停止定时器 |
| `setPeriod()` | `period` | `void` | 设置周期 |

### Ticker（软件定时器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Ticker()` | 无 | - | 创建 Ticker 对象 |
| `attach()` | `seconds, callback` | `void` | 周期回调（秒） |
| `attach_ms()` | `ms, callback` | `void` | 周期回调（毫秒） |
| `attach_us()` | `us, callback` | `void` | 周期回调（微秒） |
| `once()` | `seconds, callback` | `void` | 单次回调（秒） |
| `once_ms()` | `ms, callback` | `void` | 单次回调（毫秒） |
| `detach()` | 无 | `void` | 停止定时器 |

### 硬件定时器寄存器

| 寄存器 | 说明 |
|--------|------|
| `TIMER->TIMELR` | 定时器低32位 |
| `TIMER->TIMEHR` | 定时器高32位 |
| `TIMER->ALARM[0-3]` | 报警寄存器 |
| `TIMER->ARMED` | 报警使能状态 |
| `TIMER->INTR` | 中断状态 |

### PWM 相关

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `analogWrite()` | `pin, value` | `void` | PWM 输出 |
| `analogWriteFreq()` | `freq` | `void` | 设置 PWM 频率 |
| `analogWriteRange()` | `range` | `void` | 设置 PWM 范围 |
| `analogWriteResolution()` | `bits` | `void` | 设置 PWM 分辨率 |

## 最小示例代码

### 硬件定时器

```cpp
/*
 * 硬件定时器示例
 * 硬件: XIAO RP2040
 * 功能: 使用 RP2040 硬件定时器
 */

#include <hardware/timer.h>

volatile uint32_t counter = 0;

bool timerCallback(struct repeating_timer *t) {
    counter++;
    return true;  // 返回 true 继续定时
}

struct repeating_timer timer;

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 创建周期定时器（1ms = 1000us）
    add_repeating_timer_us(1000, timerCallback, NULL, &timer);

    Serial.println("硬件定时器已启动");
}

void loop() {
    static uint32_t lastCount = 0;
    delay(1000);
    Serial.printf("计数: %lu (增量: %lu)\n", counter, counter - lastCount);
    lastCount = counter;
}
```

### Ticker 软件定时器

```cpp
/*
 * Ticker 软件定时器示例
 * 硬件: XIAO RP2040
 * 功能: 多个软件定时器
 */

#include <Ticker.h>

Ticker ticker1;
Ticker ticker2;
Ticker oneShot;

volatile int count1 = 0;
volatile int count2 = 0;

void callback1() {
    count1++;
}

void callback2() {
    count2++;
}

void singleShot() {
    Serial.println("单次定时器触发！");
}

void setup() {
    Serial.begin(115200);

    // 1秒周期
    ticker1.attach(1.0, callback1);

    // 100ms 周期
    ticker2.attach_ms(100, callback2);

    // 3秒后执行一次
    oneShot.once(3.0, singleShot);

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
 * 硬件: XIAO RP2040
 * 功能: 配置 PWM 频率和占空比
 */

#define PWM_PIN D0

void setup() {
    Serial.begin(115200);

    // 配置 PWM
    analogWriteResolution(8);      // 8位分辨率 (0-255)
    analogWriteFreq(10000);        // 10kHz 频率

    pinMode(PWM_PIN, OUTPUT);

    Serial.println("PWM 已配置");
    Serial.println("频率: 10kHz");
    Serial.println("分辨率: 8位");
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

### 报警定时器（Alarm）

```cpp
/*
 * Alarm 报警定时器示例
 * 硬件: XIAO RP2040
 * 功能: 使用硬件报警功能
 */

#include <hardware/irq.h>
#include <hardware/timer.h>

volatile bool alarmTriggered = false;

void alarm_irq_handler() {
    // 清除中断
    hw_clear_bits(&timer_hw->intr, 1u << 0);
    alarmTriggered = true;

    // 重新设置下一次报警（1秒后）
    timer_hw->alarm[0] = timer_hw->timerawl + 1000000;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 启用报警0中断
    irq_set_exclusive_handler(TIMER_IRQ_0, alarm_irq_handler);
    irq_set_enabled(TIMER_IRQ_0, true);

    // 设置首次报警（1秒后）
    timer_hw->alarm[0] = timer_hw->timerawl + 1000000;

    Serial.println("报警定时器已启动");
}

void loop() {
    if (alarmTriggered) {
        alarmTriggered = false;
        Serial.printf("报警触发！时间: %lu us\n", micros());
    }
}
```

### 多通道 PWM

```cpp
/*
 * 多通道 PWM 示例
 * 硬件: XIAO RP2040
 * 功能: 多个 PWM 输出不同频率
 */

void setup() {
    Serial.begin(115200);

    // D0: 1kHz PWM
    analogWriteFreq(1000);
    analogWriteRange(255);
    analogWrite(D0, 128);  // 50% 占空比

    // D1: 10kHz PWM
    analogWriteFreq(10000);
    analogWrite(D1, 64);   // 25% 占空比

    // D2: 使用不同频率
    analogWriteFreq(5000);
    analogWrite(D2, 192);  // 75% 占空比

    Serial.println("多通道 PWM 已配置");
}
```

## 典型应用场景

### 场景1：舵机控制

**需求描述**：使用 PWM 控制舵机

**代码示例**：
```cpp
#include <Servo.h>

Servo myservo;

void setup() {
    Serial.begin(115200);

    myservo.attach(D0);  // 连接到 D0

    Serial.println("舵机已初始化");
}

void loop() {
    // 扫描 0-180 度
    for (int pos = 0; pos <= 180; pos++) {
        myservo.write(pos);
        delay(15);
    }

    for (int pos = 180; pos >= 0; pos--) {
        myservo.write(pos);
        delay(15);
    }
}
```

### 场景2：精确延时

**需求描述**：微秒级精确延时

**代码示例**：
```cpp
#include <hardware/timer.h>

void delay_us(uint32_t us) {
    uint64_t start = time_us_64();
    while ((time_us_64() - start) < us);
}

void delay_ms(uint32_t ms) {
    sleep_ms(ms);  // 使用 SDK 函数
}

void setup() {
    Serial.begin(115200);

    uint32_t start = micros();
    delay_us(1000);  // 1ms 延时
    uint32_t elapsed = micros() - start;

    Serial.printf("预期: 1000us, 实际: %uus\n", elapsed);
}
```

### 场景3：多任务调度

**需求描述**：使用 Ticker 实现简单任务调度

**代码示例**：
```cpp
#include <Ticker.h>

typedef void (*TaskFunc)();

struct Task {
    Ticker ticker;
    TaskFunc func;
    unsigned long interval;
    bool enabled;
};

Task tasks[5];

void createTask(int id, unsigned long intervalMs, TaskFunc func) {
    if (id >= 0 && id < 5) {
        tasks[id].func = func;
        tasks[id].interval = intervalMs;
        tasks[id].enabled = true;
        tasks[id].ticker.attach_ms(intervalMs, func);
    }
}

void deleteTask(int id) {
    if (id >= 0 && id < 5) {
        tasks[id].ticker.detach();
        tasks[id].enabled = false;
    }
}

// 任务函数
void taskHeartbeat() {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void taskSensor() {
    int value = analogRead(A0);
    Serial.printf("传感器: %d\n", value);
}

void taskNetwork() {
    Serial.println("网络检查...");
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    createTask(0, 500, taskHeartbeat);   // 心跳
    createTask(1, 1000, taskSensor);     // 传感器
    createTask(2, 5000, taskNetwork);    // 网络
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：定时器回调上下文
- **问题描述**：定时器回调在中断上下文中执行
- **解决方案**：避免使用阻塞函数，使用标志位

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

### 陷阱2：PWM 引脚限制
- **问题描述**：RP2040 每个 GPIO 都支持 PWM
- **解决方案**：所有 GPIO 都可用于 PWM 输出

### 陷阱3：定时器精度
- **问题描述**：软件定时器精度受其他中断影响
- **解决方案**：高精度需求使用硬件定时器

### 陷阱4：PWM 频率范围
- **问题描述**：PWM 频率与分辨率相关
- **解决方案**：高频使用低分辨率，低频可使用高分辨率

| 频率 | 推荐分辨率 |
|------|-----------|
| 1kHz | 16位 |
| 10kHz | 10位 |
| 100kHz | 8位 |
| 1MHz | 4位 |

### 陷阱5：双核同步
- **问题描述**：RP2040 双核定时器独立
- **解决方案**：使用共享变量和同步机制

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| arduino-pico 2.x | 基础定时器支持 |
| arduino-pico 3.x | 增强定时器 API |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 定时器资源总览

| 定时器类型 | 数量 | 分辨率 | 用途 |
|-----------|------|--------|------|
| 系统定时器 | 1 | 64位 | 系统时钟 |
| 报警定时器 | 4 | 32位 | 硬件中断 |
| PWM 切片 | 8 | 16位 | PWM 输出 |

## 相关资源

- RP2040 数据手册：https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf
- arduino-pico 文档：https://github.com/earlephilhower/arduino-pico
- Pico SDK 定时器：https://www.raspberrypi.com/documentation/pico-sdk/hardware.html#timer
