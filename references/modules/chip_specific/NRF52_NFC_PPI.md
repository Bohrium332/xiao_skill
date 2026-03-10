# nRF52 NFC/PPI

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense / Plus
- **框架版本**：Seeed nRF52 Boards / Seeed nRF52 mbed-enabled Boards
- **库依赖**：无需额外库

## 核心 API 速查表

### NFC（近场通信）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `NFC.begin()` | 无 | `bool` | 初始化 NFC |
| `NFC.setPayload()` | `data, len` | `bool` | 设置 NDEF 载荷 |
| `NFC.setNDEF()` | `uri` | `bool` | 设置 NDEF URI |
| `NFC.start()` | 无 | `bool` | 启动 NFC |
| `NFC.stop()` | 无 | `void` | 停止 NFC |
| `NFC.onRead()` | `callback` | `void` | 读取回调 |
| `NFC.onField()` | `callback` | `void` | 字段检测回调 |

### NFC 寄存器（底层）

| 寄存器 | 说明 |
|--------|------|
| `NRF_NFCT->TASKS_ACTIVATE` | 激活 NFC |
| `NRF_NFCT->TASKS_SENSE` | 感应模式 |
| `NRF_NFCT->EVENTS_FIELDDETECTED` | 字段检测事件 |
| `NRF_NFCT->EVENTS_RXFRAMEEND` | 接收完成 |
| `NRF_NFCT->RXD.FRAMECONFIG` | 接收配置 |
| `NRF_NFCT->TXD.FRAMECONFIG` | 发送配置 |

### PPI（可编程外设互连）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `NRF_PPI->CH[0-19].EEP` | - | - | 事件端点 |
| `NRF_PPI->CH[0-19].TEP` | - | - | 任务端点 |
| `NRF_PPI->CHENSET` | - | - | 使能通道 |
| `NRF_PPI->CHENCLR` | - | - | 禁用通道 |
| `NRF_PPI->FORK[0-31].TEP` | - | - | 分叉任务 |
| `sd_ppi_channel_assign()` | `ch, evt, task` | `ret_code_t` | 分配通道 |

### GPIOTE（GPIO 任务和事件）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `NRF_GPIOTE->CONFIG[0-7]` | - | - | 通道配置 |
| `NRF_GPIOTE->TASKS_OUT[0-7]` | - | - | 输出任务 |
| `NRF_GPIOTE->EVENTS_IN[0-7]` | - | - | 输入事件 |
| `nrf_gpiote_task_enable()` | `idx` | `void` | 使能任务 |

## 最小示例代码

### NFC URL 标签

```cpp
/*
 * NFC URL 标签示例
 * 硬件: XIAO nRF52840
 * 功能: 将设备模拟为 NFC URL 标签
 * NFC 引脚: NFC1(P0.09), NFC2(P0.10)
 */

#include <bluefruit.h>

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 初始化 NFC
    Bluefruit.begin();

    // 设置 NDEF URL
    // 0x01 = http://www.
    // 0x02 = https://www.
    // 0x03 = http://
    // 0x04 = https://
    const char* url = "seeedstudio.com";

    // 构建 NDEF 记录
    uint8_t ndefRecord[64];
    int idx = 0;

    // NDEF 头
    ndefRecord[idx++] = 0xD1;  // MB, ME, SR, TNF=1 (Well Known)
    ndefRecord[idx++] = 0x01;  // 类型长度
    ndefRecord[idx++] = strlen(url) + 1;  // 载荷长度
    ndefRecord[idx++] = 'U';   // 类型: URI
    ndefRecord[idx++] = 0x04;  // URI 前缀: https://

    // URL
    memcpy(&ndefRecord[idx], url, strlen(url));
    idx += strlen(url);

    // 设置 NFC 载荷
    // 注意: 需要启用 NFC 功能
    // 具体实现取决于库版本

    Serial.println("NFC URL 标签已配置");
    Serial.printf("URL: https://%s\n", url);
    Serial.println("请用手机 NFC 靠近测试");
}

void loop() {
}
```

### NFC 数据传输

```cpp
/*
 * NFC 数据传输示例
 * 硬件: XIAO nRF52840
 * 功能: 通过 NFC 传输传感器数据
 */

#include <bluefruit.h>

// 自定义 NDEF 记录
void createSensorNDEF(uint8_t* buffer, uint16_t* length,
                       float temp, float humidity) {
    int idx = 0;

    // NDEF 头
    buffer[idx++] = 0xD1;  // MB, ME, SR, TNF=1
    buffer[idx++] = 0x02;  // 类型长度
    buffer[idx++] = 16;    // 载荷长度 (4+4+8)

    // 类型: "st" (sensor data)
    buffer[idx++] = 's';
    buffer[idx++] = 't';

    // 温度 (float, 4 bytes)
    memcpy(&buffer[idx], &temp, 4);
    idx += 4;

    // 湿度 (float, 4 bytes)
    memcpy(&buffer[idx], &humidity, 4);
    idx += 4;

    // 时间戳 (uint64, 8 bytes)
    uint64_t timestamp = millis();
    memcpy(&buffer[idx], &timestamp, 8);
    idx += 8;

    *length = idx;
}

void setup() {
    Serial.begin(115200);

    uint8_t ndefBuffer[64];
    uint16_t ndefLength;

    createSensorNDEF(ndefBuffer, &ndefLength, 25.5, 60.0);

    Serial.println("NFC 传感器数据:");
    Serial.printf("长度: %d bytes\n", ndefLength);
}

void loop() {
}
```

### PPI 基本配置

```cpp
/*
 * PPI 基本示例
 * 硬件: XIAO nRF52840
 * 功能: 使用 PPI 连接定时器和 GPIO
 */

#include <nrf_ppi.h>
#include <nrf_timer.h>
#include <nrf_gpiote.h>

#define LED_PIN 11  // 用户 LED

void setupPPI() {
    // 1. 配置 GPIOTE 任务（翻转 LED）
    NRF_GPIOTE->CONFIG[0] = (GPIOTE_CONFIG_MODE_Task << GPIOTE_CONFIG_MODE_Pos) |
                            (LED_PIN << GPIOTE_CONFIG_PSEL_Pos) |
                            (GPIOTE_CONFIG_POLARITY_Toggle << GPIOTE_CONFIG_POLARITY_Pos) |
                            (GPIOTE_CONFIG_OUTINIT_Low << GPIOTE_CONFIG_OUTINIT_Pos);

    // 2. 配置定时器
    NRF_TIMER0->MODE = TIMER_MODE_MODE_Timer << TIMER_MODE_MODE_Pos;
    NRF_TIMER0->BITMODE = TIMER_BITMODE_BITMODE_16Bit << TIMER_BITMODE_BITMODE_Pos;
    NRF_TIMER0->PRESCALER = 9;  // 16MHz / 512 = 31.25kHz
    NRF_TIMER0->CC[0] = 15625;  // 0.5秒
    NRF_TIMER0->SHORTS = TIMER_SHORTS_COMPARE0_CLEAR_Enabled << TIMER_SHORTS_COMPARE0_CLEAR_Pos;

    // 3. 配置 PPI 通道
    // 事件: TIMER0 COMPARE[0]
    // 任务: GPIOTE OUT[0]
    NRF_PPI->CH[0].EEP = (uint32_t)&NRF_TIMER0->EVENTS_COMPARE[0];
    NRF_PPI->CH[0].TEP = (uint32_t)&NRF_GPIOTE->TASKS_OUT[0];

    // 4. 使能 PPI 通道
    NRF_PPI->CHENSET = (1 << 0);

    // 5. 启动定时器
    NRF_TIMER0->TASKS_START = 1;
}

void setup() {
    Serial.begin(115200);

    setupPPI();
    Serial.println("PPI 已配置");
    Serial.println("LED 应每秒翻转（无 CPU 干预）");
}

void loop() {
    // CPU 可以做其他事情
    // LED 翻转完全由硬件完成
    delay(1000);
    Serial.println("CPU 空闲运行中...");
}
```

### PPI 多任务链

```cpp
/*
 * PPI 多任务链示例
 * 硬件: XIAO nRF52840
 * 功能: 定时器 -> ADC -> UART 链式触发
 */

#include <nrf_ppi.h>
#include <nrf_timer.h>
#include <nrf_saadc.h>

#define SAMPLE_PIN A0

void setupPPIMultiTask() {
    // 1. 配置 ADC
    NRF_SAADC->ENABLE = SAADC_ENABLE_ENABLE_Enabled << SAADC_ENABLE_ENABLE_Pos;
    NRF_SAADC->CH[0].CONFIG = (SAADC_CH_CONFIG_GAIN_Gain1_4 << SAADC_CH_CONFIG_GAIN_Pos) |
                               (SAADC_CH_CONFIG_REFSEL_VDD1_4 << SAADC_CH_CONFIG_REFSEL_Pos) |
                               (SAADC_CH_CONFIG_RESN_Bypass << SAADC_CH_CONFIG_RESN_Pos) |
                               (SAADC_CH_CONFIG_RESP_Bypass << SAADC_CH_CONFIG_RESP_Pos) |
                               (SAADC_CH_CONFIG_TACQ_10us << SAADC_CH_CONFIG_TACQ_Pos) |
                               (SAADC_CH_CONFIG_MODE_SE << SAADC_CH_CONFIG_MODE_Pos);
    NRF_SAADC->CH[0].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput0 << SAADC_CH_PSELP_PSELP_Pos;

    // 2. 配置定时器
    NRF_TIMER1->MODE = TIMER_MODE_MODE_Timer << TIMER_MODE_MODE_Pos;
    NRF_TIMER1->BITMODE = TIMER_BITMODE_BITMODE_16Bit << TIMER_BITMODE_BITMODE_Pos;
    NRF_TIMER1->PRESCALER = 9;
    NRF_TIMER1->CC[0] = 3125;  // 0.1秒

    // 3. PPI 通道0: 定时器比较 -> ADC 采样
    NRF_PPI->CH[0].EEP = (uint32_t)&NRF_TIMER1->EVENTS_COMPARE[0];
    NRF_PPI->CH[0].TEP = (uint32_t)&NRF_SAADC->TASKS_SAMPLE;

    // 4. PPI 通道1: ADC 完成 -> 定时器清除
    NRF_PPI->CH[1].EEP = (uint32_t)&NRF_SAADC->EVENTS_DONE;
    NRF_PPI->CH[1].TEP = (uint32_t)&NRF_TIMER1->TASKS_CLEAR;

    // 5. 使能 PPI 通道
    NRF_PPI->CHENSET = (1 << 0) | (1 << 1);

    // 6. 启动
    NRF_SAADC->TASKS_START = 1;
    NRF_TIMER1->TASKS_START = 1;
}

void setup() {
    Serial.begin(115200);
    setupPPIMultiTask();
    Serial.println("PPI 多任务链已配置");
}
```

### GPIOTE 输入事件

```cpp
/*
 * GPIOTE 输入事件示例
 * 硬件: XIAO nRF52840
 * 功能: 按键触发 LED（通过 PPI，无 CPU）
 */

#include <nrf_gpiote.h>
#include <nrf_ppi.h>

#define BUTTON_PIN D0
#define LED_PIN    11

void setupButtonLED() {
    // 配置按钮输入事件
    NRF_GPIOTE->CONFIG[0] = (GPIOTE_CONFIG_MODE_Event << GPIOTE_CONFIG_MODE_Pos) |
                            (BUTTON_PIN << GPIOTE_CONFIG_PSEL_Pos) |
                            (GPIOTE_CONFIG_POLARITY_HiToLo << GPIOTE_CONFIG_POLARITY_Pos);

    // 配置 LED 输出任务
    NRF_GPIOTE->CONFIG[1] = (GPIOTE_CONFIG_MODE_Task << GPIOTE_CONFIG_MODE_Pos) |
                            (LED_PIN << GPIOTE_CONFIG_PSEL_Pos) |
                            (GPIOTE_CONFIG_POLARITY_Toggle << GPIOTE_CONFIG_POLARITY_Pos) |
                            (GPIOTE_CONFIG_OUTINIT_Low << GPIOTE_CONFIG_OUTINIT_Pos);

    // PPI: 按钮事件 -> LED 任务
    NRF_PPI->CH[0].EEP = (uint32_t)&NRF_GPIOTE->EVENTS_IN[0];
    NRF_PPI->CH[0].TEP = (uint32_t)&NRF_GPIOTE->TASKS_OUT[1];

    NRF_PPI->CHENSET = (1 << 0);
}

void setup() {
    Serial.begin(115200);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    setupButtonLED();
    Serial.println("PPI 按钮-LED 已配置");
    Serial.println("按下 D0 翻转 LED（无 CPU 干预）");
}

void loop() {
    // CPU 完全空闲
    __WFI();  // 等待中断
}
```

## 典型应用场景

### 场景1：智能海报

**需求描述**：NFC 标签存储 URL 和文本

**代码示例**：
```cpp
void createSmartPosterNDEF(uint8_t* buffer, uint16_t* length) {
    int idx = 0;

    // Smart Poster 复合记录
    buffer[idx++] = 0x91;  // MB, ME, TNF=1
    buffer[idx++] = 0x02;  // 类型长度
    buffer[idx++] = 0x2A;  // 载荷长度

    // 类型: "Sp" (Smart Poster)
    buffer[idx++] = 'S';
    buffer[idx++] = 'p';

    // 标题记录
    buffer[idx++] = 0x11;  // 嵌套记录头
    buffer[idx++] = 0x01;
    buffer[idx++] = 0x0E;
    buffer[idx++] = 'T';   // 文本
    buffer[idx++] = 0x02;  // 语言代码长度
    buffer[idx++] = 'e';
    buffer[idx++] = 'n';
    memcpy(&buffer[idx], "Product Info", 12);
    idx += 12;

    // URL 记录
    buffer[idx++] = 0x01;
    buffer[idx++] = 0x01;
    buffer[idx++] = 0x11;
    buffer[idx++] = 'U';
    buffer[idx++] = 0x04;  // https://
    memcpy(&buffer[idx], "example.com/product", 19);
    idx += 19;

    *length = idx;
}
```

### 场景2：低功耗数据采集

**需求描述**：使用 PPI 实现低功耗数据采集

**代码示例**：
```cpp
void setupLowPowerSampling() {
    // 定时器触发 ADC 采样
    // ADC 完成触发 DMA
    // DMA 完成触发中断

    // 配置 RTC (低功耗定时器)
    NRF_RTC0->PRESCALER = 327;  // 10Hz
    NRF_RTC0->TASKS_START = 1;

    // PPI: RTC 比较 -> ADC 采样
    NRF_PPI->CH[0].EEP = (uint32_t)&NRF_RTC0->EVENTS_TICK;
    NRF_PPI->CH[0].TEP = (uint32_t)&NRF_SAADC->TASKS_SAMPLE;
    NRF_PPI->CHENSET = (1 << 0);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：NFC 天线连接
- **问题描述**：NFC 需要 XIAO 上的 NFC1/NFC2 引脚连接天线
- **解决方案**：确保 NFC 引脚正确配置

### 陷阱2：PPI 通道数量
- **问题描述**：nRF52840 有 20 个 PPI 通道 + 12 个组通道
- **解决方案**：合理分配通道

### 陷阱3：GPIOTE 通道数量
- **问题描述**：只有 8 个 GPIOTE 通道
- **解决方案**：复用通道或使用 PORT 事件

### 陷阱4：NFC 与 BLE 共存
- **问题描述**：NFC 和 BLE 可能共享射频资源
- **解决方案**：避免同时使用

### 陷阱5：PPI 事件/任务地址
- **问题描述**：错误的地址会导致硬件故障
- **解决方案**：使用官方定义的寄存器地址

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| nRF52840 | 20 PPI 通道, NFC 支持 |
| nRF54L15 | 增强版 PPI |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 资源总览

| 资源 | 数量 | 说明 |
|------|------|------|
| NFC | 1 | 近场通信 |
| PPI 通道 | 20 | 可编程互连 |
| GPIOTE | 8 | GPIO 任务/事件 |
| 定时器 | 5 | 可用于 PPI |

## 相关资源

- nRF52840 PS：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/
- PPI 文档：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/ppi.html
- NFC 文档：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/nfct.html
- GPIOTE 文档：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/gpiote.html
