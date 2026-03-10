# ESP32 高级定时器

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C5 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库

## 核心 API 速查表

### HardwareTimer（硬件定时器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `HardwareTimer()` | `num` | - | 创建定时器对象（0-3） |
| `setMode()` | `channel, mode, pin` | `void` | 设置通道模式 |
| `setPrescaleFactor()` | `factor` | `void` | 设置预分频 |
| `setOverflow()` | `counts, mode` | `void` | 设置溢出值 |
| `attachInterrupt()` | `handler` | `void` | 绑定中断回调 |
| `detachInterrupt()` | 无 | `void` | 解除中断绑定 |
| `refresh()` | 无 | `void` | 重置计数器 |
| `resume()` | 无 | `void` | 启动定时器 |
| `pause()` | 无 | `void` | 暂停定时器 |
| `getCount()` | 无 | `uint32_t` | 获取当前计数值 |
| `setCount()` | `count` | `void` | 设置计数值 |

### Ticker（软件定时器）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Ticker()` | 无 | - | 创建 Ticker 对象 |
| `attach()` | `seconds, callback` | `void` | 设置周期回调（秒） |
| `attach_ms()` | `ms, callback` | `void` | 设置周期回调（毫秒） |
| `once()` | `seconds, callback` | `void` | 单次延时回调（秒） |
| `once_ms()` | `ms, callback` | `void` | 单次延时回调（毫秒） |
| `detach()` | 无 | `void` | 停止定时器 |
| `active()` | 无 | `bool` | 检查是否活动 |

### ESP32 Timer（IDF 风格）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `timerBegin()` | `num, divider, countUp` | `hw_timer_t*` | 初始化定时器 |
| `timerEnd()` | `timer` | `void` | 释放定时器 |
| `timerAttachInterrupt()` | `timer, func, edge` | `void` | 绑定中断 |
| `timerDetachInterrupt()` | `timer` | `void` | 解除中断 |
| `timerAlarmWrite()` | `timer, count, autoreload` | `void` | 设置报警值 |
| `timerAlarmEnable()` | `timer` | `void` | 使能报警 |
| `timerAlarmDisable()` | `timer` | `void` | 禁用报警 |
| `timerStart()` | `timer` | `void` | 启动 |
| `timerStop()` | `timer` | `void` | 停止 |
| `timerRead()` | `timer` | `uint64_t` | 读取计数值 |

## 最小示例代码

### Ticker 周期性任务

```cpp
/*
 * Ticker 软件定时器示例
 * 硬件: XIAO ESP32S3
 * 功能: 周期性执行任务
 */

#include <Ticker.h>

Ticker ticker1;
Ticker ticker2;
Ticker oneShotTicker;

volatile int counter1 = 0;
volatile int counter2 = 0;

void IRAM_ATTR onTimer1() {
    counter1++;
    // 简单操作，不要在中断中做复杂任务
}

void IRAM_ATTR onTimer2() {
    counter2++;
}

void onOneShot() {
    Serial.println("单次定时器触发！");
}

void setup() {
    Serial.begin(115200);

    // 1秒周期定时器
    ticker1.attach(1.0, onTimer1);

    // 500ms 周期定时器
    ticker2.attach_ms(500, onTimer2);

    // 5秒后触发一次
    oneShotTicker.once(5.0, onOneShot);

    Serial.println("定时器已启动");
}

void loop() {
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 2000) {
        Serial.printf("定时器1: %d, 定时器2: %d\n", counter1, counter2);
        lastPrint = millis();
    }
}
```

### 硬件定时器中断

```cpp
/*
 * 硬件定时器中断示例
 * 硬件: XIAO ESP32S3
 * 功能: 高精度定时中断
 */

#include <driver/timer.h>

#define TIMER_DIVIDER 80        // 80MHz / 80 = 1MHz (1us)
#define TIMER_ALARM_VALUE 1000  // 1000us = 1ms

volatile uint32_t isrCounter = 0;

void IRAM_ATTR onTimer() {
    isrCounter++;
}

void setup() {
    Serial.begin(115200);

    // 初始化定时器0
    timer_config_t config = {
        .divider = TIMER_DIVIDER,
        .counter_dir = TIMER_COUNT_UP,
        .counter_en = TIMER_PAUSE,
        .alarm_en = TIMER_ALARM_EN,
        .auto_reload = TIMER_AUTORELOAD_EN,
    };

    timer_init(TIMER_GROUP_0, TIMER_0, &config);
    timer_set_counter_value(TIMER_GROUP_0, TIMER_0, 0);
    timer_set_alarm_value(TIMER_GROUP_0, TIMER_0, TIMER_ALARM_VALUE);
    timer_enable_intr(TIMER_GROUP_0, TIMER_0);
    timer_isr_callback_add(TIMER_GROUP_0, TIMER_0, onTimer, NULL, 0);
    timer_start(TIMER_GROUP_0, TIMER_0);

    Serial.println("硬件定时器已启动 (1ms 周期)");
}

void loop() {
    static uint32_t lastCount = 0;
    delay(1000);
    uint32_t currentCount = isrCounter;
    Serial.printf("ISR 触发次数: %lu (速率: %lu/s)\n",
                  currentCount, currentCount - lastCount);
    lastCount = currentCount;
}
```

### PWM 输出（定时器应用）

```cpp
/*
 * PWM 输出示例
 * 硬件: XIAO ESP32S3
 * 功能: 使用 LEDC 生成 PWM 信号
 */

// ESP32 2.0.x 风格
#if ESP_ARDUINO_VERSION_MAJOR < 3
#include <esp32-hal-ledc.h>

void setupPWM_Legacy() {
    // LEDC 通道配置
    ledcSetup(0, 5000, 8);    // 通道0, 5kHz, 8位分辨率
    ledcAttachPin(D0, 0);      // D0 连接到通道0

    ledcSetup(1, 10000, 10);   // 通道1, 10kHz, 10位分辨率
    ledcAttachPin(D1, 1);
}
#else
// ESP32 3.0.x 风格
void setupPWM_New() {
    // 直接使用 analogWrite
    analogWriteResolution(8);
    analogWriteFreq(5000);
}
#endif

void setup() {
    Serial.begin(115200);

#if ESP_ARDUINO_VERSION_MAJOR < 3
    setupPWM_Legacy();
#else
    setupPWM_New();
#endif

    Serial.println("PWM 已配置");
}

void loop() {
    // 呼吸灯效果
    for (int duty = 0; duty <= 255; duty++) {
#if ESP_ARDUINO_VERSION_MAJOR < 3
        ledcWrite(0, duty);
#else
        analogWrite(D0, duty);
#endif
        delay(10);
    }

    for (int duty = 255; duty >= 0; duty--) {
#if ESP_ARDUINO_VERSION_MAJOR < 3
        ledcWrite(0, duty);
#else
        analogWrite(D0, duty);
#endif
        delay(10);
    }
}
```

## 典型应用场景

### 场景1：多任务调度器

**需求描述**：使用 Ticker 实现简单任务调度

**代码示例**：
```cpp
#include <Ticker.h>

typedef void (*TaskCallback)();

struct ScheduledTask {
    Ticker ticker;
    TaskCallback callback;
    unsigned long interval;
    bool active;
};

ScheduledTask tasks[5];

void scheduleTask(int id, unsigned long intervalMs, TaskCallback cb) {
    if (id >= 0 && id < 5) {
        tasks[id].callback = cb;
        tasks[id].interval = intervalMs;
        tasks[id].active = true;
        tasks[id].ticker.attach_ms(intervalMs, cb);
    }
}

void stopTask(int id) {
    if (id >= 0 && id < 5) {
        tasks[id].ticker.detach();
        tasks[id].active = false;
    }
}

// 示例任务
void taskReadSensor() {
    Serial.println("读取传感器...");
}

void taskSendData() {
    Serial.println("发送数据...");
}

void taskCheckBattery() {
    Serial.println("检查电池...");
}

void setup() {
    Serial.begin(115200);

    scheduleTask(0, 1000, taskReadSensor);    // 每秒读取
    scheduleTask(1, 5000, taskSendData);      // 每5秒发送
    scheduleTask(2, 60000, taskCheckBattery); // 每分钟检查
}
```

### 场景2：精确频率生成

**需求描述**：生成精确的方波信号

**代码示例**：
```cpp
#include <driver/ledc.h>

#define OUTPUT_PIN D0

void setupFrequencyGenerator(uint32_t frequency) {
    ledc_timer_config_t timer_conf = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_1_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = frequency,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ledc_timer_config(&timer_conf);

    ledc_channel_config_t ledc_conf = {
        .gpio_num = OUTPUT_PIN,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = LEDC_CHANNEL_0,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = LEDC_TIMER_0,
        .duty = 1,
        .hpoint = 0
    };
    ledc_channel_config(&ledc_conf);
}

void setFrequency(uint32_t freq) {
    ledc_set_freq(LEDC_LOW_SPEED_MODE, LEDC_TIMER_0, freq);
}

void setup() {
    Serial.begin(115200);
    setupFrequencyGenerator(1000);  // 1kHz
    Serial.println("频率发生器已启动");

    // 扫频演示
    for (int f = 100; f <= 10000; f += 100) {
        setFrequency(f);
        Serial.printf("频率: %d Hz\n", f);
        delay(100);
    }
}
```

### 场景3：输入捕获（测量脉宽）

**需求描述**：测量外部信号脉宽

**代码示例**：
```cpp
#include <driver/pulse_cnt.h>

#define INPUT_PIN D1

pcnt_unit_handle_t pcnt_unit = NULL;
pcnt_channel_handle_t pcnt_channel = NULL;

void setupPulseCounter() {
    pcnt_unit_config_t unit_config = {
        .high_limit = 10000,
        .low_limit = -10000,
    };
    pcnt_new_unit(&unit_config, &pcnt_unit);

    pcnt_chan_config_t chan_config = {
        .edge_gpio_num = INPUT_PIN,
        .level_gpio_num = -1,
    };
    pcnt_new_channel(pcnt_unit, &chan_config, &pcnt_channel);

    pcnt_channel_set_edge_action(pcnt_channel,
                                  PCNT_CHANNEL_EDGE_ACTION_INCREASE,
                                  PCNT_CHANNEL_EDGE_ACTION_HOLD);
    pcnt_channel_set_level_action(pcnt_channel,
                                   PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                   PCNT_CHANNEL_LEVEL_ACTION_KEEP);

    pcnt_unit_enable(pcnt_unit);
    pcnt_unit_start(pcnt_unit);
}

int readPulseCount() {
    int count = 0;
    pcnt_unit_get_count(pcnt_unit, &count);
    return count;
}

void setup() {
    Serial.begin(115200);
    setupPulseCounter();
    Serial.println("脉冲计数器已启动");
}

void loop() {
    static int lastCount = 0;
    delay(1000);
    int count = readPulseCount();
    Serial.printf("脉冲计数: %d (增量: %d)\n", count, count - lastCount);
    lastCount = count;
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：中断函数限制
- **问题描述**：中断回调中不能使用 Serial、delay 等阻塞函数
- **解决方案**：使用 `IRAM_ATTR` 标记函数，只做简单操作，设置标志位在主循环处理

```cpp
volatile bool flag = false;

void IRAM_ATTR onTimer() {
    flag = true;  // 只设置标志
}

void loop() {
    if (flag) {
        flag = false;
        Serial.println("定时器触发");  // 在主循环处理
    }
}
```

### 陷阱2：Ticker 精度限制
- **问题描述**：Ticker 基于软件实现，精度约 1ms，不适合高精度场景
- **解决方案**：高精度需求使用硬件定时器

### 陷阱3：定时器资源有限
- **问题描述**：ESP32S3 有 4 个通用定时器
- **解决方案**：复用定时器或使用 Ticker 软件定时器

### 陷阱4：LEDC 通道数量
- **问题描述**：LEDC 通道数量有限（ESP32S3 有 8 个）
- **解决方案**：合理规划通道分配

### 陷阱5：定时器溢出
- **问题描述**：64位定时器也会溢出（约 584 年 @ 1MHz）
- **解决方案**：长期运行系统定期重置计数器

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | 使用 `ledcSetup()`, `ledcWrite()` 等 API |
| 3.0.x | 推荐使用 `analogWrite()`, `analogWriteFreq()` |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 定时器资源总览

| 定时器类型 | 数量 | 精度 | 用途 |
|-----------|------|------|------|
| 通用定时器 | 4 | 16位 | 中断、PWM |
| LEDC | 8通道 | 可配置 | PWM、频率生成 |
| Ticker | 无限 | ~1ms | 软件定时 |

## 相关资源

- ESP-IDF 定时器文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/timer.html
- LEDC 文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/ledc.html
- Arduino ESP32 示例：https://github.com/espressif/arduino-esp32/tree/master/libraries/ESP32/examples/Timer
