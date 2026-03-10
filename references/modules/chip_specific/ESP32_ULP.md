# ESP32 ULP 协处理器

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库

## 核心 API 速查表

### ULP 初始化

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `ulp_riscv_load_binary()` | `program, size` | `esp_err_t` | 加载 ULP 程序 |
| `ulp_riscv_run()` | 无 | `esp_err_t` | 启动 ULP |
| `ulp_riscv_stop()` | 无 | `esp_err_t` | 停止 ULP |
| `ulp_set_wakeup_period()` | `period_idx, period_us` | `esp_err_t` | 设置唤醒周期 |

### ULP 内存访问

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `RTC_SLOW_MEM` | - | - | ULP 数据内存 |
| `RTC_DATA_ATTR` | - | - | RTC 数据属性 |
| `RTC_RODATA_ATTR` | - | - | RTC 只读数据 |

### ULP FSM（传统 ULP）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `ulp_load_binary()` | `load_addr, program, size` | `esp_err_t` | 加载程序 |
| `ulp_run()` | `entry_point` | `esp_err_t` | 运行 ULP |

## 最小示例代码

### ULP-RISC-V 基本示例

```cpp
/*
 * ULP-RISC-V 基本示例
 * 硬件: XIAO ESP32S3
 * 功能: 使用 ULP 在深睡期间读取 ADC
 */

#include "ulp_main.h"  // 由 ulp 编译生成
#include "ulp_riscv.h"
#include "ulp_riscv_adc.h"

// RTC 变量，与 ULP 共享
RTC_DATA_ATTR uint32_t ulp_adc_result;
RTC_DATA_ATTR uint32_t ulp_wakeup_count;

extern const uint8_t ulp_main_bin_start[] asm("_binary_ulp_main_bin_start");
extern const uint8_t ulp_main_bin_end[]   asm("_binary_ulp_main_bin_end");

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 检查唤醒原因
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

    if (cause == ESP_SLEEP_WAKEUP_ULP) {
        Serial.println("ULP 唤醒");
        Serial.printf("唤醒次数: %lu\n", ulp_wakeup_count);
        Serial.printf("ADC 结果: %lu\n", ulp_adc_result);
    } else {
        Serial.println("首次启动");

        // 加载 ULP 程序
        size_t size = (ulp_main_bin_end - ulp_main_bin_start);
        esp_err_t err = ulp_riscv_load_binary(ulp_main_bin_start, size);
        if (err != ESP_OK) {
            Serial.printf("ULP 加载失败: %d\n", err);
            return;
        }

        // 设置唤醒周期（1秒）
        ulp_set_wakeup_period(0, 1000000);

        // 启动 ULP
        ulp_riscv_run();
    }

    // 进入深度睡眠
    Serial.println("进入深度睡眠...");
    esp_sleep_enable_ulp_wakeup();
    esp_deep_sleep_start();
}

void loop() {
}
```

### ULP 汇编示例（FSM 模式）

```cpp
/*
 * ULP-FSM 汇编示例
 * 硬件: XIAO ESP32S3
 * 功能: 在深睡期间闪烁 LED
 *
 * 注意: ULP 汇编代码需要单独编译
 * 创建 ulp_led.S 文件并配置 CMake
 */

#include "ulp_led.h"

RTC_DATA_ATTR uint32_t ulp_led_state;

extern const uint8_t ulp_led_bin_start[] asm("_binary_ulp_led_bin_start");
extern const uint8_t ulp_led_bin_end[]   asm("_binary_ulp_led_bin_end");

void setup() {
    Serial.begin(115200);

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

    if (cause == ESP_SLEEP_WAKEUP_ULP) {
        Serial.printf("ULP 唤醒，LED 状态: %lu\n", ulp_led_state);
    } else {
        Serial.println("加载 ULP 程序");

        // 加载 ULP 程序
        size_t size = (ulp_led_bin_end - ulp_led_bin_start);
        ulp_load_binary(0, ulp_led_bin_start, size);

        // 设置唤醒周期
        ulp_set_wakeup_period(0, 500000);  // 500ms

        // 启动 ULP
        ulp_run(0);
    }

    Serial.println("进入深睡");
    esp_sleep_enable_ulp_wakeup();
    esp_deep_sleep_start();
}

void loop() {}
```

### ULP 读取内部传感器

```cpp
/*
 * ULP 读取温度传感器
 * 硬件: XIAO ESP32S3
 * 功能: ULP 读取内部温度并唤醒主 CPU
 */

#include "ulp_temp.h"

RTC_DATA_ATTR uint32_t ulp_temperature;
RTC_DATA_ATTR uint32_t ulp_threshold = 50;  // 温度阈值

extern const uint8_t ulp_temp_bin_start[] asm("_binary_ulp_temp_bin_start");
extern const uint8_t ulp_temp_bin_end[]   asm("_binary_ulp_temp_bin_end");

void setup() {
    Serial.begin(115200);

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

    if (cause == ESP_SLEEP_WAKEUP_ULP) {
        Serial.println("ULP 温度唤醒");
        Serial.printf("温度: %lu (原始值)\n", ulp_temperature);

        // 转换为实际温度
        float temp_c = (ulp_temperature - 32) * 5.0 / 9.0;
        Serial.printf("温度: %.1f°C\n", temp_c);
    } else {
        Serial.println("初始化 ULP 温度监控");

        size_t size = (ulp_temp_bin_end - ulp_temp_bin_start);
        ulp_riscv_load_binary(ulp_temp_bin_start, size);

        // 每 10 秒检查一次
        ulp_set_wakeup_period(0, 10000000);
        ulp_riscv_run();
    }

    delay(5000);  // 保持唤醒 5 秒

    Serial.println("进入深睡");
    esp_sleep_enable_ulp_wakeup();
    esp_deep_sleep_start();
}

void loop() {}
```

### ULP GPIO 操作

```cpp
/*
 * ULP GPIO 监控示例
 * 硬件: XIAO ESP32S3
 * 功能: ULP 监控 GPIO 并在变化时唤醒
 */

#include "ulp_gpio.h"

RTC_DATA_ATTR uint32_t ulp_gpio_state;
RTC_DATA_ATTR uint32_t ulp_gpio_count;

extern const uint8_t ulp_gpio_bin_start[] asm("_binary_ulp_gpio_bin_start");
extern const uint8_t ulp_gpio_bin_end[]   asm("_binary_ulp_gpio_bin_end");

void setup() {
    Serial.begin(115200);

    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();

    if (cause == ESP_SLEEP_WAKEUP_ULP) {
        Serial.println("GPIO 变化唤醒");
        Serial.printf("GPIO 状态: %lu\n", ulp_gpio_state);
        Serial.printf("变化次数: %lu\n", ulp_gpio_count);
    } else {
        Serial.println("初始化 ULP GPIO 监控");

        // 配置 RTC GPIO
        rtc_gpio_init(GPIO_NUM_0);
        rtc_gpio_set_direction(GPIO_NUM_0, RTC_GPIO_MODE_INPUT_ONLY);
        rtc_gpio_pullup_en(GPIO_NUM_0);

        size_t size = (ulp_gpio_bin_end - ulp_gpio_bin_start);
        ulp_riscv_load_binary(ulp_gpio_bin_start, size);

        ulp_set_wakeup_period(0, 100000);  // 100ms 检查一次
        ulp_riscv_run();
    }

    delay(2000);

    Serial.println("进入深睡");
    esp_sleep_enable_ulp_wakeup();
    esp_deep_sleep_start();
}

void loop() {}
```

## 典型应用场景

### 场景1：低功耗传感器监控

**需求描述**：ULP 定期读取传感器，超阈值时唤醒

**代码示例**：
```cpp
// ULP 程序（伪代码，需用汇编或 C 编写）
// 每 1 分钟读取 ADC
// 如果值 > 阈值，唤醒主 CPU

RTC_DATA_ATTR uint16_t sensor_readings[60];  // 存储 1 小时数据
RTC_DATA_ATTR uint8_t reading_index;

void ulp_sensor_loop() {
    // 读取 ADC
    uint16_t value = read_adc();

    // 存储数据
    sensor_readings[reading_index] = value;
    reading_index = (reading_index + 1) % 60;

    // 检查阈值
    if (value > ULP_THRESHOLD) {
        // 唤醒主 CPU
        wake_main_cpu();
    }
}
```

### 场景2：按键唤醒

**需求描述**：ULP 监控多个按键

**代码示例**：
```cpp
#define NUM_BUTTONS 3
RTC_DATA_ATTR uint32_t button_states;
RTC_DATA_ATTR uint32_t button_press_count[NUM_BUTTONS];

// ULP 程序检查按键状态
void check_buttons() {
    for (int i = 0; i < NUM_BUTTONS; i++) {
        uint32_t state = read_gpio(BUTTON_PINS[i]);
        if (state == 0) {  // 按下
            button_press_count[i]++;
            if (button_press_count[i] >= 3) {
                wake_main_cpu();
            }
        }
    }
}
```

### 场景3：数据记录

**需求描述**：ULP 定期记录数据到 RTC 内存

**代码示例**：
```cpp
#define MAX_RECORDS 100

struct SensorRecord {
    uint16_t value;
    uint16_t timestamp;  // 简化时间戳
};

RTC_DATA_ATTR SensorRecord records[MAX_RECORDS];
RTC_DATA_ATTR uint16_t record_index;
RTC_DATA_ATTR uint16_t rtc_counter;

void ulp_record_data() {
    records[record_index].value = read_adc();
    records[record_index].timestamp = rtc_counter;
    rtc_counter++;

    record_index = (record_index + 1) % MAX_RECORDS;
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：ULP 内存限制
- **问题描述**：ULP 可用的 RTC 慢速内存有限（8KB）
- **解决方案**：优化程序大小，使用精简代码

### 陷阱2：ULP 时钟速度
- **问题描述**：ULP 运行在低频（17.5 MHz for RISC-V）
- **解决方案**：简化算法，避免复杂计算

### 陷阱3：GPIO 限制
- **问题描述**：ULP 只能访问 RTC GPIO
- **问题描述**：确保使用正确的 RTC GPIO 引脚

| GPIO | RTC GPIO |
|------|----------|
| 0 | 0 |
| 1 | 1 |
| 2 | 2 |
| 3 | 3 |
| 4 | 4 |
| 5 | 5 |
| 6 | 6 |

### 陷阱4：编译配置
- **问题描述**：ULP 程序需要特殊编译配置
- **解决方案**：使用正确的 CMake/Makefile 配置

### 陷阱5：唤醒延迟
- **问题描述**：ULP 唤醒主 CPU 有延迟
- **解决方案**：考虑唤醒时间设计应用逻辑

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| ESP32 | ULP-FSM（汇编） |
| ESP32S3 | ULP-RISC-V（C/汇编） |
| ESP32C3 | ULP-RISC-V-LP |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## ULP 类型对比

| 类型 | 架构 | 语言 | 性能 | 用途 |
|------|------|------|------|------|
| ULP-FSM | 状态机 | 汇编 | 低 | 简单监控 |
| ULP-RISC-V | RISC-V | C/汇编 | 中 | 复杂处理 |
| ULP-LP | 低功耗 | C | 低 | 基础监控 |

## 相关资源

- ESP32 ULP 文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/system/ulp.html
- ULP 编程指南：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/system/ulp_instruction_set.html
- ULP 示例：https://github.com/espressif/esp-idf/tree/master/examples/system/ulp
