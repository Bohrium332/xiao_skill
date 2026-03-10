# nRF52 DMA 传输

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense / Plus
- **框架版本**：Seeed nRF52 Boards / Seeed nRF52 mbed-enabled Boards
- **库依赖**：无需额外库

## 核心 API 速查表

### PPI（可编程外设互连）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `NRF_PPI->CH[0-19].EEP` | - | - | 事件端点 |
| `NRF_PPI->CH[0-19].TEP` | - | - | 任务端点 |
| `NRF_PPI->CHENSET` | - | - | 使能通道 |
| `NRF_PPI->CHENCLR` | - | - | 禁用通道 |
| `NRF_PPI->FORK[0-19].TEP` | - | - | 分叉任务端点 |

### SPIM（SPI 主机 DMA）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `NRF_SPIM0->TXD.PTR` | - | - | TX 缓冲区指针 |
| `NRF_SPIM0->TXD.MAXCNT` | - | - | TX 数据长度 |
| `NRF_SPIM0->RXD.PTR` | - | - | RX 缓冲区指针 |
| `NRF_SPIM0->RXD.MAXCNT` | - | - | RX 数据长度 |
| `NRF_SPIM0->TASKS_START` | - | - | 启动传输 |
| `NRF_SPIM0->EVENTS_END` | - | - | 传输完成事件 |

### UARTE（UART EasyDMA）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `NRF_UARTE0->TXD.PTR` | - | - | TX 缓冲区指针 |
| `NRF_UARTE0->TXD.MAXCNT` | - | - | TX 数据长度 |
| `NRF_UARTE0->RXD.PTR` | - | - | RX 缓冲区指针 |
| `NRF_UARTE0->RXD.MAXCNT` | - | - | RX 数据长度 |
| `NRF_UARTE0->TASKS_STARTTX` | - | - | 启动 TX |
| `NRF_UARTE0->TASKS_STARTRX` | - | - | 启动 RX |

### SAADC（ADC DMA）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `NRF_SAADC->RESULT.PTR` | - | - | 结果缓冲区指针 |
| `NRF_SAADC->RESULT.MAXCNT` | - | - | 最大采样数 |
| `NRF_SAADC->TASKS_START` | - | - | 启动采样 |
| `NRF_SAADC->TASKS_SAMPLE` | - | - | 触发采样 |
| `NRF_SAADC->EVENTS_END` | - | - | 采样完成 |

## 最小示例代码

### SPI DMA 传输

```cpp
/*
 * SPI DMA 传输示例
 * 硬件: XIAO nRF52840
 * 功能: 使用 EasyDMA 进行 SPI 传输
 */

#include <SPI.h>

#define PIN_CS D3

SPIClass spi(NRF_SPIM0, D8, D9, D10);  // SCK, MISO, MOSI

void setup() {
    Serial.begin(115200);
    pinMode(PIN_CS, OUTPUT);
    digitalWrite(PIN_CS, HIGH);

    spi.begin();
    spi.setFrequency(8000000);  // 8MHz
    spi.setDataMode(SPI_MODE0);

    Serial.println("SPI DMA 已初始化");
}

void spiDMATransfer(uint8_t* txBuf, uint8_t* rxBuf, size_t len) {
    digitalWrite(PIN_CS, LOW);

    // 使用 SPI 库的 DMA 传输
    spi.transfer(txBuf, rxBuf, len);

    digitalWrite(PIN_CS, HIGH);
}

void loop() {
    uint8_t txData[256];
    uint8_t rxData[256];

    // 填充测试数据
    for (int i = 0; i < 256; i++) {
        txData[i] = i;
    }

    // DMA 传输
    spiDMATransfer(txData, rxData, 256);

    Serial.println("DMA 传输完成");
    delay(1000);
}
```

### ADC DMA 连续采样

```cpp
/*
 * SAADC DMA 采样示例
 * 硬件: XIAO nRF52840
 * 功能: 使用 DMA 进行 ADC 采样
 */

#include <nrf_saadc.h>

#define SAMPLES 256
int16_t adcBuffer[SAMPLES];
volatile bool samplingDone = false;

void SAADC_IRQHandler() {
    if (NRF_SAADC->EVENTS_END) {
        NRF_SAADC->EVENTS_END = 0;
        samplingDone = true;
    }
}

void setupSAADC() {
    // 配置 SAADC 通道
    NRF_SAADC->CH[0].CONFIG = (SAADC_CH_CONFIG_GAIN_Gain1_4 << SAADC_CH_CONFIG_GAIN_Pos) |
                               (SAADC_CH_CONFIG_REFSEL_VDD1_4 << SAADC_CH_CONFIG_REFSEL_Pos) |
                               (SAADC_CH_CONFIG_RESN_Bypass << SAADC_CH_CONFIG_RESN_Pos) |
                               (SAADC_CH_CONFIG_RESP_Bypass << SAADC_CH_CONFIG_RESP_Pos) |
                               (SAADC_CH_CONFIG_TACQ_3us << SAADC_CH_CONFIG_TACQ_Pos) |
                               (SAADC_CH_CONFIG_MODE_SE << SAADC_CH_CONFIG_MODE_Pos);

    NRF_SAADC->CH[0].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput0 << SAADC_CH_PSELP_PSELP_Pos;  // AIN0 (D0)

    // 配置 DMA 缓冲区
    NRF_SAADC->RESULT.PTR = (uint32_t)adcBuffer;
    NRF_SAADC->RESULT.MAXCNT = SAMPLES;

    // 使能中断
    NRF_SAADC->INTENSET = SAADC_INTENSET_END_Msk;
    NVIC_EnableIRQ(SAADC_IRQn);

    // 使能 SAADC
    NRF_SAADC->ENABLE = SAADC_ENABLE_ENABLE_Enabled << SAADC_ENABLE_ENABLE_Pos;

    // 启动
    NRF_SAADC->TASKS_START = 1;
}

void startSampling() {
    samplingDone = false;
    NRF_SAADC->TASKS_SAMPLE = 1;
}

void setup() {
    Serial.begin(115200);
    setupSAADC();
    Serial.println("SAADC DMA 已初始化");
}

void loop() {
    startSampling();

    // 等待采样完成
    while (!samplingDone);

    // 计算平均值
    int32_t sum = 0;
    for (int i = 0; i < SAMPLES; i++) {
        sum += adcBuffer[i];
    }
    int16_t avg = sum / SAMPLES;

    Serial.printf("采样完成，平均值: %d\n", avg);
    delay(1000);
}
```

### UART DMA 传输

```cpp
/*
 * UART DMA 传输示例
 * 硬件: XIAO nRF52840
 * 功能: 使用 UARTE EasyDMA
 */

#include <Uart.h>

Uart Serial1(NRF_UARTE0, D6, D7);  // TX, RX

#define BUFFER_SIZE 256
uint8_t txBuffer[BUFFER_SIZE];
uint8_t rxBuffer[BUFFER_SIZE];

void setup() {
    Serial.begin(115200);
    Serial1.begin(115200);

    Serial.println("UART DMA 已初始化");
}

void loop() {
    // 准备数据
    for (int i = 0; i < BUFFER_SIZE; i++) {
        txBuffer[i] = i;
    }

    // DMA 发送
    Serial1.write(txBuffer, BUFFER_SIZE);

    Serial.println("DMA 发送完成");
    delay(1000);
}
```

### PPI 配置示例

```cpp
/*
 * PPI 可编程外设互连示例
 * 硬件: XIAO nRF52840
 * 功能: 使用 PPI 连接定时器和 GPIO
 */

#include <nrf_ppi.h>
#include <nrf_timer.h>

void setupPPI() {
    // 配置 PPI 通道0：
    // TIMER0 比较事件 -> GPIO 输出翻转

    // 设置事件端点：TIMER0 COMPARE[0]
    NRF_PPI->CH[0].EEP = (uint32_t)&NRF_TIMER0->EVENTS_COMPARE[0];

    // 设置任务端点：GPIOTE 任务
    NRF_GPIOTE->CONFIG[0] = (GPIOTE_CONFIG_MODE_Task << GPIOTE_CONFIG_MODE_Pos) |
                            (31 << GPIOTE_CONFIG_PSEL_Pos) |  // LED 引脚
                            (GPIOTE_CONFIG_POLARITY_Toggle << GPIOTE_CONFIG_POLARITY_Pos) |
                            (GPIOTE_CONFIG_OUTINIT_Low << GPIOTE_CONFIG_OUTINIT_Pos);

    NRF_PPI->CH[0].TEP = (uint32_t)&NRF_GPIOTE->TASKS_OUT[0];

    // 使能 PPI 通道
    NRF_PPI->CHENSET = (1 << 0);

    // 配置定时器
    NRF_TIMER0->MODE = TIMER_MODE_MODE_Timer << TIMER_MODE_MODE_Pos;
    NRF_TIMER0->BITMODE = TIMER_BITMODE_BITMODE_16Bit << TIMER_BITMODE_BITMODE_Pos;
    NRF_TIMER0->PRESCALER = 8;  // 16MHz / 2^8 = 62.5kHz
    NRF_TIMER0->CC[0] = 31250;  // 0.5秒
    NRF_TIMER0->SHORTS = TIMER_SHORTS_COMPARE0_CLEAR_Enabled << TIMER_SHORTS_COMPARE0_CLEAR_Pos;
    NRF_TIMER0->TASKS_START = 1;
}

void setup() {
    Serial.begin(115200);
    setupPPI();
    Serial.println("PPI 已配置，LED 应每秒翻转");
}
```

## 典型应用场景

### 场景1：高速 SPI 显示

**需求描述**：使用 DMA 驱动 TFT 显示屏

**代码示例**：
```cpp
#include <SPI.h>

SPIClass displaySPI(NRF_SPIM1, D8, D9, D10);

void sendDisplayData(uint16_t* pixels, size_t count) {
    displaySPI.transfer((uint8_t*)pixels, NULL, count * 2);
}

void fillScreen(uint16_t color) {
    static uint16_t lineBuffer[240];

    for (int i = 0; i < 240; i++) {
        lineBuffer[i] = color;
    }

    for (int y = 0; y < 320; y++) {
        sendDisplayData(lineBuffer, 240);
    }
}
```

### 场景2：音频采集

**需求描述**：使用 I2S DMA 采集麦克风数据

**代码示例**：
```cpp
#include <I2S.h>

#define SAMPLE_RATE 16000
#define BUFFER_SIZE 512

int16_t audioBuffer[BUFFER_SIZE];

void setupI2S() {
    I2S.setAllPins(-1, P1_00, P0_16, -1, -1);  // CLK, DIN
    I2S.begin(PDM_MONO_MODE, SAMPLE_RATE, 16);
}

void readAudio() {
    I2S.read((void*)audioBuffer, BUFFER_SIZE * 2);
}
```

### 场景3：多通道 ADC

**需求描述**：使用 DMA 采集多个 ADC 通道

**代码示例**：
```cpp
#define NUM_CHANNELS 4
#define SAMPLES_PER_CHANNEL 64

int16_t adcResults[NUM_CHANNELS * SAMPLES_PER_CHANNEL];

void setupMultiChannelADC() {
    // 配置 SAADC 多通道
    NRF_SAADC->CH[0].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput0;
    NRF_SAADC->CH[1].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput1;
    NRF_SAADC->CH[2].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput2;
    NRF_SAADC->CH[3].PSELP = SAADC_CH_PSELP_PSELP_AnalogInput3;

    // 配置扫描模式
    NRF_SAADC->RESULT.PTR = (uint32_t)adcResults;
    NRF_SAADC->RESULT.MAXCNT = NUM_CHANNELS * SAMPLES_PER_CHANNEL;
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：EasyDMA 缓冲区位置
- **问题描述**：EasyDMA 只能访问 RAM，不能访问 Flash
- **解决方案**：确保缓冲区在 RAM 中，不使用 `const` 或 `PROGMEM`

### 陷阱2：缓冲区对齐
- **问题描述**：DMA 缓冲区应 4 字节对齐
- **解决方案**：使用 `__attribute__((aligned(4)))`

```cpp
__attribute__((aligned(4))) uint8_t dmaBuffer[256];
```

### 陷阱3：PPI 通道数量
- **问题描述**：nRF52840 有 20 个 PPI 通道
- **解决方案**：合理分配，避免冲突

### 陷阱4：SAADC 采样时间
- **问题描述**：采样时间不足会导致数据不准确
- **解决方案**：根据源阻抗设置适当的 TACQ

### 陷阱5：SPI DMA 传输大小
- **问题描述**：EasyDMA 传输大小有限制（8位计数器）
- **解决方案**：大块数据分多次传输

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| Seeed nRF52 Boards | 基础 DMA 支持 |
| mbed-enabled Boards | 更多 EasyDMA 外设支持 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## DMA 资源总览

| 外设 | DMA 类型 | 用途 |
|------|---------|------|
| SPIM | EasyDMA | SPI 传输 |
| SPIS | EasyDMA | SPI 从机 |
| UARTE | EasyDMA | UART 传输 |
| TWIM | EasyDMA | I2C 主机 |
| SAADC | EasyDMA | ADC 采样 |
| PWM | EasyDMA | PWM 输出 |

## 相关资源

- nRF52840 产品规格：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/
- PPI 文档：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/ppi.html
- SAADC 文档：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/saadc.html
