# RP2040 DMA 传输

## 适用范围

- **支持板型**：XIAO RP2040 / RP2350
- **框架版本**：arduino-pico (Earle Philhower)
- **库依赖**：无需额外库

## 核心 API 速查表

### DMA 通道寄存器

| 寄存器 | 说明 |
|--------|------|
| `DMA_CH0_CTRL_TRIG` | 通道0 控制寄存器 |
| `DMA_CH0_READ_ADDR` | 通道0 读地址 |
| `DMA_CH0_WRITE_ADDR` | 通道0 写地址 |
| `DMA_CH0_TRANS_COUNT` | 通道0 传输计数 |
| `DMA_CH0_AL1_CTRL` | 通道0 别名1控制 |

### DMA 控制位

| 位 | 说明 |
|----|------|
| `EN` | 通道使能 |
| `HIGH_PRIORITY` | 高优先级 |
| `DATA_SIZE` | 数据大小（8/16/32位） |
| `INCR_READ` | 读地址自增 |
| `INCR_WRITE` | 写地址自增 |
| `RING_SIZE` | 环形缓冲区大小 |
| `CHAIN_TO` | 链接到通道 |
| `TREQ_SEL` | 传输请求选择 |
| `IRQ_QUIET` | 静默中断 |

### SDK DMA API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `dma_channel_claim()` | `channel` | `void` | 声明通道 |
| `dma_channel_unclaim()` | `channel` | `void` | 释放通道 |
| `dma_channel_is_claimed()` | `channel` | `bool` | 检查是否已声明 |
| `dma_channel_set_config()` | `channel, config, trigger` | `void` | 设置配置 |
| `dma_channel_transfer_from_buffer_now()` | `channel, read_addr, count` | `void` | 立即传输 |

## 最小示例代码

### 基础 DMA 内存拷贝

```cpp
/*
 * DMA 内存拷贝示例
 * 硬件: XIAO RP2040
 * 功能: 使用 DMA 进行内存到内存传输
 */

#include <hardware/dma.h>

#define BUFFER_SIZE 256

uint32_t srcBuffer[BUFFER_SIZE];
uint32_t dstBuffer[BUFFER_SIZE];

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 初始化源数据
    for (int i = 0; i < BUFFER_SIZE; i++) {
        srcBuffer[i] = i;
    }

    // 声明 DMA 通道
    int chan = dma_claim_unused_channel(true);

    // 配置 DMA
    dma_channel_config c = dma_channel_get_default_config(chan);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, true);

    // 设置地址和计数
    dma_channel_configure(
        chan,
        &c,
        dstBuffer,       // 写地址
        srcBuffer,       // 读地址
        BUFFER_SIZE,     // 传输计数
        true             // 立即启动
    );

    // 等待完成
    dma_channel_wait_for_finish_blocking(chan);

    // 验证
    bool success = true;
    for (int i = 0; i < BUFFER_SIZE; i++) {
        if (srcBuffer[i] != dstBuffer[i]) {
            success = false;
            break;
        }
    }

    Serial.printf("DMA 拷贝 %s\n", success ? "成功" : "失败");

    dma_channel_unclaim(chan);
}

void loop() {
}
```

### SPI DMA 传输

```cpp
/*
 * SPI DMA 传输示例
 * 硬件: XIAO RP2040
 * 功能: 使用 DMA 进行 SPI 传输
 */

#include <SPI.h>
#include <hardware/dma.h>

#define PIN_CS D3
#define BUFFER_SIZE 256

SPIClass spi(spi0);  // SPI0

uint8_t txBuffer[BUFFER_SIZE];
uint8_t rxBuffer[BUFFER_SIZE];

int spiDmaChannel;

void setupSPI() {
    // 配置 SPI 引脚
    spi.setRX(D9);   // MISO
    spi.setTX(D10);  // MOSI
    spi.setSCK(D8);  // SCK
    spi.begin();

    pinMode(PIN_CS, OUTPUT);
    digitalWrite(PIN_CS, HIGH);

    // 声明 DMA 通道
    spiDmaChannel = dma_claim_unused_channel(true);
}

void spiDMATransfer(uint8_t* txData, uint8_t* rxData, size_t len) {
    digitalWrite(PIN_CS, LOW);

    // 配置 SPI DMA 写通道（TX）
    dma_channel_config txConfig = dma_channel_get_default_config(spiDmaChannel);
    channel_config_set_transfer_data_size(&txConfig, DMA_SIZE_8);
    channel_config_set_read_increment(&txConfig, true);
    channel_config_set_write_increment(&txConfig, false);
    channel_config_set_dreq(&txConfig, spi_get_dreq(spi0, true));

    dma_channel_configure(
        spiDmaChannel,
        &txConfig,
        &spi_get_hw(spi0)->dr,  // 写地址：SPI 数据寄存器
        txData,                  // 读地址：TX 缓冲区
        len,                     // 传输计数
        true                     // 启动
    );

    // 等待完成
    dma_channel_wait_for_finish_blocking(spiDmaChannel);

    digitalWrite(PIN_CS, HIGH);
}

void setup() {
    Serial.begin(115200);
    setupSPI();

    // 初始化测试数据
    for (int i = 0; i < BUFFER_SIZE; i++) {
        txBuffer[i] = i;
    }

    Serial.println("SPI DMA 已初始化");
}

void loop() {
    spiDMATransfer(txBuffer, rxBuffer, BUFFER_SIZE);
    Serial.println("SPI DMA 传输完成");
    delay(1000);
}
```

### ADC DMA 采样

```cpp
/*
 * ADC DMA 采样示例
 * 硬件: XIAO RP2040
 * 功能: 使用 DMA 进行 ADC 连续采样
 */

#include <hardware/adc.h>
#include <hardware/dma.h>

#define SAMPLE_COUNT 256

uint16_t adcBuffer[SAMPLE_COUNT];
int adcDmaChannel;
dma_channel_config adcDmaConfig;

void setupADC() {
    // 初始化 ADC
    adc_init();
    adc_gpio_init(26);  // GPIO26 = A0 (D0)
    adc_select_input(0);

    // 设置 ADC 时钟分频（采样率）
    adc_set_clkdiv(0);  // 最大速度

    // 声明 DMA 通道
    adcDmaChannel = dma_claim_unused_channel(true);

    // 配置 DMA
    adcDmaConfig = dma_channel_get_default_config(adcDmaChannel);
    channel_config_set_transfer_data_size(&adcDmaConfig, DMA_SIZE_16);
    channel_config_set_read_increment(&adcDmaConfig, false);
    channel_config_set_write_increment(&adcDmaConfig, true);
    channel_config_set_dreq(&adcDmaConfig, DREQ_ADC);

    // 使能 ADC FIFO
    adc_fifo_setup(
        true,    // 使能 FIFO
        true,    // DMA 请求使能
        1,       // DREQ 阈值
        false,   // 错误位
        false    // 8位模式
    );
}

void startADCSampling() {
    // 配置 DMA 通道
    dma_channel_configure(
        adcDmaChannel,
        &adcDmaConfig,
        adcBuffer,         // 写地址
        &adc_hw->fifo,     // 读地址：ADC FIFO
        SAMPLE_COUNT,      // 传输计数
        true               // 启动
    );

    // 启动 ADC 自由运行模式
    adc_run(true);
}

void waitForCompletion() {
    dma_channel_wait_for_finish_blocking(adcDmaChannel);
    adc_run(false);
}

void setup() {
    Serial.begin(115200);
    setupADC();
    Serial.println("ADC DMA 已初始化");
}

void loop() {
    startADCSampling();
    waitForCompletion();

    // 计算平均值
    uint32_t sum = 0;
    for (int i = 0; i < SAMPLE_COUNT; i++) {
        sum += adcBuffer[i];
    }
    uint16_t avg = sum / SAMPLE_COUNT;

    Serial.printf("采样完成，平均值: %d\n", avg);
    delay(1000);
}
```

### DMA 链式传输

```cpp
/*
 * DMA 链式传输示例
 * 硬件: XIAO RP2040
 * 功能: 一个传输完成后自动启动另一个
 */

#include <hardware/dma.h>

#define SIZE1 128
#define SIZE2 128

uint32_t buffer1[SIZE1];
uint32_t buffer2[SIZE2];
uint32_t destBuffer[SIZE1 + SIZE2];

int dmaChan1, dmaChan2;

void setup() {
    Serial.begin(115200);

    // 初始化数据
    for (int i = 0; i < SIZE1; i++) buffer1[i] = 0x1000 + i;
    for (int i = 0; i < SIZE2; i++) buffer2[i] = 0x2000 + i;

    // 声明通道
    dmaChan1 = dma_claim_unused_channel(true);
    dmaChan2 = dma_claim_unused_channel(true);

    // 配置通道2（第二个传输）
    dma_channel_config config2 = dma_channel_get_default_config(dmaChan2);
    channel_config_set_transfer_data_size(&config2, DMA_SIZE_32);
    channel_config_set_read_increment(&config2, true);
    channel_config_set_write_increment(&config2, true);
    channel_config_set_chain_to(&config2, dmaChan1);  // 完成后不链到其他通道

    dma_channel_configure(
        dmaChan2,
        &config2,
        &destBuffer[SIZE1],  // 写到第二个位置
        buffer2,
        SIZE2,
        false                // 不立即启动
    );

    // 配置通道1（第一个传输）
    dma_channel_config config1 = dma_channel_get_default_config(dmaChan1);
    channel_config_set_transfer_data_size(&config1, DMA_SIZE_32);
    channel_config_set_read_increment(&config1, true);
    channel_config_set_write_increment(&config1, true);
    channel_config_set_chain_to(&config1, dmaChan2);  // 完成后启动通道2

    dma_channel_configure(
        dmaChan1,
        &config1,
        destBuffer,
        buffer1,
        SIZE1,
        true                 // 立即启动
    );

    Serial.println("链式 DMA 已启动");

    // 等待两个传输都完成
    dma_channel_wait_for_finish_blocking(dmaChan2);

    Serial.println("链式 DMA 完成");
}

void loop() {
}
```

## 典型应用场景

### 场景1：显示驱动

**需求描述**：使用 DMA 驱动 TFT 显示屏

**代码示例**：
```cpp
#include <hardware/dma.h>
#include <SPI.h>

void sendDisplayData(uint16_t* pixels, size_t count) {
    // 配置 DMA 传输到 SPI
    dma_channel_config config = dma_channel_get_default_config(displayDmaChan);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_16);
    channel_config_set_read_increment(&config, true);
    channel_config_set_write_increment(&config, false);
    channel_config_set_dreq(&config, spi_get_dreq(spi0, true));

    dma_channel_configure(
        displayDmaChan,
        &config,
        &spi_get_hw(spi0)->dr,
        pixels,
        count,
        true
    );

    dma_channel_wait_for_finish_blocking(displayDmaChan);
}
```

### 场景2：音频播放

**需求描述**：使用 DMA 播放音频数据

**代码示例**：
```cpp
#include <hardware/pwm.h>
#include <hardware/dma.h>

#define AUDIO_BUFFER_SIZE 512

uint8_t audioBuffer[AUDIO_BUFFER_SIZE];

void playAudioDMA(uint8_t* samples, size_t count) {
    // 配置 PWM DMA
    dma_channel_config config = dma_channel_get_default_config(audioDmaChan);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_8);
    channel_config_set_read_increment(&config, true);
    channel_config_set_write_increment(&config, false);
    channel_config_set_dreq(&config, pwm_get_dreq(pwm_gpio_to_slice_num(AUDIO_PIN)));

    dma_channel_configure(
        audioDmaChan,
        &config,
        &pwm_hw->slice[pwm_gpio_to_slice_num(AUDIO_PIN)].cc,
        samples,
        count,
        true
    );
}
```

### 场景3：环形缓冲区

**需求描述**：使用 DMA 环形模式实现连续采样

**代码示例**：
```cpp
#define RING_BUFFER_SIZE 256
#define RING_BITS 8  // 2^8 = 256

uint16_t ringBuffer[RING_BUFFER_SIZE];

void setupRingBufferDMA() {
    dma_channel_config config = dma_channel_get_default_config(adcDmaChan);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_16);
    channel_config_set_read_increment(&config, false);
    channel_config_set_write_increment(&config, true);
    channel_config_set_ring(&config, true, RING_BITS);  // 环形写入
    channel_config_set_dreq(&config, DREQ_ADC);

    dma_channel_configure(
        adcDmaChan,
        &config,
        ringBuffer,
        &adc_hw->fifo,
        RING_BUFFER_SIZE,
        true
    );
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：缓冲区对齐
- **问题描述**：环形缓冲区地址需要对齐
- **解决方案**：使用 `__attribute__((aligned(size)))`

### 陷阱2：DMA 通道共享
- **问题描述**：多个外设可能竞争同一 DMA 通道
- **解决方案**：使用 `dma_claim_unused_channel()` 自动分配

### 陷阱3：传输请求（DREQ）配置
- **问题描述**：错误的 DREQ 会导致数据丢失或卡死
- **解决方案**：使用正确的 DREQ 值

| 外设 | DREQ |
|------|------|
| SPI0 TX | DREQ_SPI0_TX |
| SPI0 RX | DREQ_SPI0_RX |
| UART0 TX | DREQ_UART0_TX |
| ADC | DREQ_ADC |
| PWM | pwm_get_dreq() |

### 陷阱4：FIFO 溢出
- **问题描述**：ADC/I2S FIFO 满时数据会丢失
- **解决方案**：设置合理的 DMA 阈值

### 陷阱5：内存对齐
- **问题描述**：32位传输要求地址 4 字节对齐
- **解决方案**：使用对齐属性或手动对齐

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| arduino-pico 2.x | 基础 DMA 支持 |
| arduino-pico 3.x | 增强环形缓冲区支持 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## DMA 资源总览

| 资源 | 数量 | 说明 |
|------|------|------|
| DMA 通道 | 12 | 独立可配置 |
| 传输数据大小 | 8/16/32位 | 可选 |
| 寻址模式 | 线性/环形 | 可选 |
| 链式传输 | 支持 | 自动触发 |

## 相关资源

- RP2040 数据手册：https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf（第2章 DMA）
- Pico SDK DMA：https://www.raspberrypi.com/documentation/pico-sdk/hardware.html#dma
- arduino-pico：https://github.com/earlephilhower/arduino-pico
