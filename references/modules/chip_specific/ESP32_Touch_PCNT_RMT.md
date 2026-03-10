# ESP32 触摸/PCNT/RMT

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库

## 核心 API 速查表

### 触摸传感器（Touch）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `touchRead()` | `pin` | `uint16_t` | 读取触摸值 |
| `touchAttachInterrupt()` | `pin, func, threshold` | `void` | 绑定触摸中断 |
| `touchDetachInterrupt()` | `pin` | `void` | 解除触摸中断 |
| `touchSetThreshold()` | `pin, threshold` | `void` | 设置阈值 |
| `touchInterruptGetLastStatus()` | `pin` | `bool` | 获取中断状态 |

### 脉冲计数器（PCNT）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `pcnt_unit_config()` | `pcnt_config` | `esp_err_t` | 配置 PCNT 单元 |
| `pcnt_counter_pause()` | `unit` | `esp_err_t` | 暂停计数 |
| `pcnt_counter_resume()` | `unit` | `esp_err_t` | 恢复计数 |
| `pcnt_counter_clear()` | `unit` | `esp_err_t` | 清零计数 |
| `pcnt_get_counter_value()` | `unit, count` | `esp_err_t` | 获取计数值 |
| `pcnt_event_enable()` | `unit, evt_type` | `esp_err_t` | 使能事件 |
| `pcnt_set_event_value()` | `unit, evt, value` | `esp_err_t` | 设置事件值 |

### RMT（红外/LED）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `rmt_config()` | `rmt_config` | `esp_err_t` | 配置 RMT |
| `rmt_driver_install()` | `channel, size, intr` | `esp_err_t` | 安装驱动 |
| `rmt_write_items()` | `channel, items, len, wait` | `esp_err_t` | 写入数据 |
| `rmt_rx_start()` | `channel, reset` | `esp_err_t` | 启动接收 |
| `rmt_read_items()` | `channel, items, len, wait` | `esp_err_t` | 读取数据 |

## 最小示例代码

### 触摸传感器

```cpp
/*
 * 触摸传感器示例
 * 硬件: XIAO ESP32S3
 * 功能: 读取触摸引脚并触发中断
 * 触摸引脚: D0(T1), D1(T2), D2(T3), D3(T4), D4(T5), D5(T6), D8(T7), D9(T8), D10(T9), D11(T12)
 */

#define TOUCH_PIN T1  // D0 = GPIO1 = T1

volatile bool touchDetected = false;

void IRAM_ATTR onTouch() {
    touchDetected = true;
}

void setup() {
    Serial.begin(115200);

    // 读取初始值，用于校准
    int baseline = touchRead(TOUCH_PIN);
    Serial.printf("触摸基准值: %d\n", baseline);

    // 设置触摸中断（阈值通常比基准值低 10-20%）
    touchAttachInterrupt(TOUCH_PIN, onTouch, baseline * 0.8);

    Serial.println("触摸传感器已初始化");
    Serial.println("触摸 D0 引脚测试");
}

void loop() {
    if (touchDetected) {
        touchDetected = false;
        Serial.println("触摸检测到！");
    }

    // 持续读取触摸值（调试用）
    static unsigned long lastPrint = 0;
    if (millis() - lastPrint > 500) {
        Serial.printf("触摸值: %d\n", touchRead(TOUCH_PIN));
        lastPrint = millis();
    }
}
```

### 脉冲计数器（编码器）

```cpp
/*
 * PCNT 脉冲计数器示例
 * 硬件: XIAO ESP32S3
 * 功能: 读取旋转编码器
 */

#include <driver/pcnt.h>

#define PCNT_SIG_PIN   D0  // 编码器 A 相
#define PCNT_CTRL_PIN  D1  // 编码器 B 相
#define PCNT_UNIT      PCNT_UNIT_0

int16_t encoderCount = 0;

void setupPCNT() {
    pcnt_config_t pcnt_config = {
        .pulse_gpio_num = PCNT_SIG_PIN,
        .ctrl_gpio_num = PCNT_CTRL_PIN,
        .lctrl_mode = PCNT_MODE_KEEP,
        .hctrl_mode = PCNT_MODE_REVERSE,
        .pos_mode = PCNT_COUNT_INC,
        .neg_mode = PCNT_COUNT_DEC,
        .counter_h_lim = 10000,
        .counter_l_lim = -10000,
        .unit = PCNT_UNIT,
        .channel = PCNT_CHANNEL_0,
    };

    pcnt_unit_config(&pcnt_config);

    // 使能计数器
    pcnt_counter_pause(PCNT_UNIT);
    pcnt_counter_clear(PCNT_UNIT);
    pcnt_counter_resume(PCNT_UNIT);
}

void setup() {
    Serial.begin(115200);
    setupPCNT();
    Serial.println("PCNT 编码器已初始化");
}

void loop() {
    int16_t newCount;
    pcnt_get_counter_value(PCNT_UNIT, &newCount);

    if (newCount != encoderCount) {
        int16_t delta = newCount - encoderCount;
        Serial.printf("计数: %d (变化: %d)\n", newCount, delta);
        encoderCount = newCount;
    }

    delay(100);
}
```

### RMT 红外发送（NEC 协议）

```cpp
/*
 * RMT 红外发送示例
 * 硬件: XIAO ESP32S3
 * 功能: 发送 NEC 红外信号
 */

#include <driver/rmt.h>

#define RMT_TX_PIN D0
#define RMT_TX_CHANNEL RMT_CHANNEL_0

// NEC 协议定义
#define NEC_HDR_MARK    9000
#define NEC_HDR_SPACE   4500
#define NEC_BIT_MARK    562
#define NEC_ONE_SPACE   1687
#define NEC_ZERO_SPACE  562

void setupRMT() {
    rmt_config_t rmt_config = {
        .rmt_mode = RMT_MODE_TX,
        .channel = RMT_TX_CHANNEL,
        .gpio_num = RMT_TX_PIN,
        .clk_div = 80,  // 1MHz (1us per tick)
        .mem_block_num = 1,
        .tx_config = {
            .carrier_en = true,
            .carrier_freq_hz = 38000,
            .carrier_duty_percent = 33,
            .carrier_level = RMT_CARRIER_LEVEL_HIGH,
            .idle_level = RMT_IDLE_LEVEL_LOW,
            .idle_output_en = true,
        }
    };

    rmt_config(&rmt_config);
    rmt_driver_install(RMT_TX_CHANNEL, 0, 0);
}

void sendNEC(uint32_t data) {
    rmt_item32_t items[34];  // 1 header + 32 bits + 1 stop
    int idx = 0;

    // Header
    items[idx].level0 = 1;
    items[idx].duration0 = NEC_HDR_MARK;
    items[idx].level1 = 0;
    items[idx].duration1 = NEC_HDR_SPACE;
    idx++;

    // Data bits
    for (int i = 31; i >= 0; i--) {
        items[idx].level0 = 1;
        items[idx].duration0 = NEC_BIT_MARK;
        items[idx].level1 = 0;

        if (data & (1 << i)) {
            items[idx].duration1 = NEC_ONE_SPACE;
        } else {
            items[idx].duration1 = NEC_ZERO_SPACE;
        }
        idx++;
    }

    // Stop bit
    items[idx].level0 = 1;
    items[idx].duration0 = NEC_BIT_MARK;
    items[idx].level1 = 0;
    items[idx].duration1 = 0;

    rmt_write_items(RMT_TX_CHANNEL, items, 34, true);
}

void setup() {
    Serial.begin(115200);
    setupRMT();
    Serial.println("RMT 红外发送已初始化");
}

void loop() {
    // 发送 NEC 地址 0x00, 命令 0x01
    uint32_t necCode = 0x00FF0001;
    sendNEC(necCode);
    Serial.println("已发送红外信号");

    delay(2000);
}
```

### RMT LED 灯带（WS2812）

```cpp
/*
 * RMT LED 灯带示例
 * 硬件: XIAO ESP32S3
 * 功能: 驱动 WS2812/NeoPixel LED
 */

#include <driver/rmt.h>

#define LED_PIN D0
#define LED_COUNT 8
#define RMT_TX_CHANNEL RMT_CHANNEL_0

rmt_item32_t led_data[LED_COUNT * 24];

void setupRMT() {
    rmt_config_t rmt_config = {
        .rmt_mode = RMT_MODE_TX,
        .channel = RMT_TX_CHANNEL,
        .gpio_num = LED_PIN,
        .clk_div = 2,  // 40MHz
        .mem_block_num = 1,
        .tx_config = {
            .carrier_en = false,
            .idle_level = RMT_IDLE_LEVEL_LOW,
            .idle_output_en = true,
        }
    };

    rmt_config(&rmt_config);
    rmt_driver_install(RMT_TX_CHANNEL, 0, 0);
}

void setPixel(int idx, uint8_t r, uint8_t g, uint8_t b) {
    uint32_t color = (g << 16) | (r << 8) | b;  // GRB 格式

    for (int bit = 23; bit >= 0; bit--) {
        int itemIdx = idx * 24 + (23 - bit);

        if (color & (1 << bit)) {
            // 1: 高电平 0.8us, 低电平 0.4us
            led_data[itemIdx].level0 = 1;
            led_data[itemIdx].duration0 = 32;  // 0.8us @ 40MHz
            led_data[itemIdx].level1 = 0;
            led_data[itemIdx].duration1 = 16;  // 0.4us
        } else {
            // 0: 高电平 0.4us, 低电平 0.8us
            led_data[itemIdx].level0 = 1;
            led_data[itemIdx].duration0 = 16;
            led_data[itemIdx].level1 = 0;
            led_data[itemIdx].duration1 = 32;
        }
    }
}

void showLEDs() {
    rmt_write_items(RMT_TX_CHANNEL, led_data, LED_COUNT * 24, true);
}

void setup() {
    Serial.begin(115200);
    setupRMT();
    Serial.println("RMT LED 已初始化");
}

void loop() {
    // 彩虹效果
    for (int i = 0; i < LED_COUNT; i++) {
        int hue = (i * 256 / LED_COUNT + millis() / 10) % 256;

        // 简化的 HSV 到 RGB
        uint8_t r, g, b;
        if (hue < 85) {
            r = hue * 3;
            g = 255 - hue * 3;
            b = 0;
        } else if (hue < 170) {
            hue -= 85;
            r = 255 - hue * 3;
            g = 0;
            b = hue * 3;
        } else {
            hue -= 170;
            r = 0;
            g = hue * 3;
            b = 255 - hue * 3;
        }

        setPixel(i, r, g, b);
    }
    showLEDs();
    delay(50);
}
```

## 典型应用场景

### 场景1：电容触摸按钮

**需求描述**：使用触摸引脚作为按钮

**代码示例**：
```cpp
#define NUM_TOUCH 4
int touchPins[NUM_TOUCH] = {T1, T2, T3, T4};  // D0-D3
int baselines[NUM_TOUCH];

void calibrateTouch() {
    for (int i = 0; i < NUM_TOUCH; i++) {
        long sum = 0;
        for (int j = 0; j < 10; j++) {
            sum += touchRead(touchPins[i]);
            delay(10);
        }
        baselines[i] = sum / 10;
    }
}

bool isTouched(int idx) {
    int value = touchRead(touchPins[idx]);
    return (value < baselines[idx] * 0.7);  // 下降 30% 触发
}
```

### 场景2：电机速度测量

**需求描述**：使用 PCNT 测量电机编码器速度

**代码示例**：
```cpp
#include <driver/pcnt.h>

#define ENCODER_PIN D0

int16_t lastCount = 0;
unsigned long lastTime = 0;

float getEncoderSpeed() {
    int16_t count;
    pcnt_get_counter_value(PCNT_UNIT_0, &count);

    unsigned long now = millis();
    float dt = (now - lastTime) / 1000.0;
    float speed = (count - lastCount) / dt;  // 脉冲/秒

    lastCount = count;
    lastTime = now;

    return speed;
}
```

### 场景3：红外遥控器

**需求描述**：接收红外遥控信号

**代码示例**：
```cpp
#include <driver/rmt.h>

#define RMT_RX_PIN D0
#define RMT_RX_CHANNEL RMT_CHANNEL_0

void setupRMT_RX() {
    rmt_config_t rmt_config = {
        .rmt_mode = RMT_MODE_RX,
        .channel = RMT_RX_CHANNEL,
        .gpio_num = RMT_RX_PIN,
        .clk_div = 80,
        .mem_block_num = 1,
        .rx_config = {
            .idle_threshold = 12000,
            .filter_ticks_thresh = 100,
            .filter_en = true,
        }
    };

    rmt_config(&rmt_config);
    rmt_driver_install(RMT_RX_CHANNEL, 1000, 0);
}

void loop() {
    rmt_item32_t* items;
    size_t length;

    rmt_rx_start(RMT_RX_CHANNEL, true);
    esp_err_t ret = rmt_get_ringbuf_handle(RMT_RX_CHANNEL);

    if (rmt_read_items(RMT_RX_CHANNEL, &items, &length, 1000) == ESP_OK) {
        // 解析红外信号
        Serial.printf("收到 %d 个脉冲\n", length);
    }
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：触摸阈值校准
- **问题描述**：触摸值受环境湿度、温度影响
- **解决方案**：启动时自动校准，或使用动态阈值

### 陷阱2：PCNT 引脚限制
- **问题描述**：不是所有 GPIO 都支持 PCNT
- **解决方案**：查阅数据手册确认 PCNT 引脚

### 陷阱3：RMT 通道数量
- **问题描述**：ESP32S3 有 4 个 RMT 通道
- **解决方案**：合理分配通道

### 陷阱4：触摸中断误触发
- **问题描述**：电源波动可能导致误触发
- **解决方案**：添加软件消抖

### 陷阱5：RMT 时钟分频
- **问题描述**：错误的时钟分频导致时序问题
- **解决方案**：根据协议要求计算正确的分频值

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | 使用传统 RMT API |
| 3.0.x | 推荐使用新的 rmt_driver API |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 资源总览

| 功能 | 数量 | 用途 |
|------|------|------|
| Touch | 14 | 电容触摸 |
| PCNT | 8 单元 | 脉冲计数 |
| RMT | 8 通道 | 红外/LED |

## 相关资源

- ESP32 触摸文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/touch_pad.html
- PCNT 文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/pcnt.html
- RMT 文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/rmt.html
