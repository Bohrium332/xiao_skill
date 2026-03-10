# ESP32 DMA 传输

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C5 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库（部分功能需要 ESP-IDF）

## 核心 API 速查表

### I2S DMA（音频数据传输）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `i2s_driver_install()` | `port, conf, queueSize, queue` | `esp_err_t` | 安装 I2S 驱动 |
| `i2s_set_pin()` | `port, pinConf` | `esp_err_t` | 配置引脚 |
| `i2s_start()` | `port` | `esp_err_t` | 启动 I2S |
| `i2s_stop()` | `port` | `esp_err_t` | 停止 I2S |
| `i2s_read()` | `port, buf, len, bytesread, ticks` | `esp_err_t` | DMA 读取 |
| `i2s_write()` | `port, buf, len, byteswrite, ticks` | `esp_err_t` | DMA 写入 |
| `i2s_driver_uninstall()` | `port` | `esp_err_t` | 卸载驱动 |

### SPI DMA

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `spi_bus_initialize()` | `host, conf, dma_chan` | `esp_err_t` | 初始化 SPI 总线 |
| `spi_bus_add_device()` | `host, devconf, handle` | `esp_err_t` | 添加设备 |
| `spi_device_queue_trans()` | `handle, trans, ticks` | `esp_err_t` | 队列传输 |
| `spi_device_get_trans_result()` | `handle, trans, ticks` | `esp_err_t` | 获取结果 |
| `spi_device_polling_transmit()` | `handle, trans` | `esp_err_t` | 轮询传输 |

### ADC DMA（连续采样）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `adc_digi_initialize()` | `initConfig` | `esp_err_t` | 初始化数字 ADC |
| `adc_digi_controller_config()` | `cfg` | `esp_err_t` | 配置 ADC |
| `adc_digi_start()` | 无 | `esp_err_t` | 启动 DMA |
| `adc_digi_read_bytes()` | `buf, len, ret, ticks` | `esp_err_t` | 读取数据 |
| `adc_digi_stop()` | 无 | `esp_err_t` | 停止 DMA |

## 最小示例代码

### I2S DMA 音频采集

```cpp
/*
 * I2S DMA 音频采集示例
 * 硬件: XIAO ESP32S3 Sense
 * 功能: 使用 DMA 采集麦克风数据
 */

#include <driver/i2s.h>

#define I2S_PORT I2S_NUM_0
#define SAMPLE_RATE 16000
#define DMA_BUF_COUNT 8
#define DMA_BUF_LEN   256

void setupI2S() {
    i2s_config_t i2s_config = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_PDM),
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = DMA_BUF_COUNT,
        .dma_buf_len = DMA_BUF_LEN,
        .use_apll = false,
        .tx_desc_auto_clear = false,
        .fixed_mclk = 0
    };

    i2s_pin_config_t pin_config = {
        .bck_io_num = I2S_PIN_NO_CHANGE,
        .ws_io_num = 42,    // PDM CLK
        .data_out_num = I2S_PIN_NO_CHANGE,
        .data_in_num = 41   // PDM DATA
    };

    i2s_driver_install(I2S_PORT, &i2s_config, 0, NULL);
    i2s_set_pin(I2S_PORT, &pin_config);
}

void setup() {
    Serial.begin(115200);
    setupI2S();
    Serial.println("I2S DMA 已初始化");
}

void loop() {
    size_t bytesRead;
    int16_t buffer[512];

    // DMA 读取音频数据
    i2s_read(I2S_PORT, buffer, sizeof(buffer), &bytesRead, portMAX_DELAY);

    // 计算音量
    int32_t sum = 0;
    int samples = bytesRead / 2;
    for (int i = 0; i < samples; i++) {
        sum += abs(buffer[i]);
    }
    int avgVolume = sum / samples;

    Serial.printf("采样数: %d, 平均音量: %d\n", samples, avgVolume);
}
```

### SPI DMA 传输

```cpp
/*
 * SPI DMA 传输示例
 * 硬件: XIAO ESP32S3
 * 功能: 使用 DMA 进行 SPI 传输
 */

#include <driver/spi_master.h>

#define SPI_HOST SPI2_HOST
#define PIN_MISO 8
#define PIN_MOSI 9
#define PIN_SCLK 7
#define PIN_CS   3

spi_device_handle_t spiHandle;

void setupSPI() {
    spi_bus_config_t buscfg = {
        .miso_io_num = PIN_MISO,
        .mosi_io_num = PIN_MOSI,
        .sclk_io_num = PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };

    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 10 * 1000 * 1000,  // 10MHz
        .mode = 0,
        .spics_io_num = PIN_CS,
        .queue_size = 7,
    };

    spi_bus_initialize(SPI_HOST, &buscfg, SPI_DMA_CH_AUTO);
    spi_bus_add_device(SPI_HOST, &devcfg, &spiHandle);
}

void spiDMATransfer(uint8_t* txData, uint8_t* rxData, size_t len) {
    spi_transaction_t trans = {
        .length = len * 8,
        .tx_buffer = txData,
        .rx_buffer = rxData,
    };

    spi_device_polling_transmit(spiHandle, &trans);
}

void setup() {
    Serial.begin(115200);
    setupSPI();
    Serial.println("SPI DMA 已初始化");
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
 * ADC DMA 连续采样示例
 * 硬件: XIAO ESP32S3
 * 功能: 使用 DMA 进行高速 ADC 采样
 */

#include <driver/adc.h>
#include <esp_adc_cal.h>

#define ADC1_CHANNEL ADC1_CHANNEL_0  // GPIO1 (D0)
#define SAMPLE_COUNT 256

uint8_t dmaBuffer[SAMPLE_COUNT * 2];  // 每个样本 2 字节

void setupADCDMA() {
    adc_digi_init_config_t adc_init_cfg = {
        .max_store_buf_size = 1024,
        .conv_num_each_intr = SAMPLE_COUNT,
        .adc1_chan_mask = BIT(ADC1_CHANNEL),
    };
    adc_digi_initialize(&adc_init_cfg);

    adc_digi_configuration_t digi_cfg = {
        .conv_limit_num = SAMPLE_COUNT,
        .sample_freq_hz = 10 * 1000,  // 10kHz
        .conv_mode = ADC_CONV_SINGLE_UNIT_1,
        .format = ADC_DIGI_FORMAT_12BIT,
    };

    adc_digi_controller_config(&digi_cfg);
    adc_set_data_width(ADC_UNIT_1, ADC_WIDTH_BIT_12);
    adc1_config_channel_atten(ADC1_CHANNEL, ADC_ATTEN_DB_11);
}

void setup() {
    Serial.begin(115200);
    setupADCDMA();
    Serial.println("ADC DMA 已初始化");
}

void loop() {
    uint32_t retNum = 0;

    adc_digi_start();

    // 读取 DMA 数据
    esp_err_t ret = adc_digi_read_bytes(dmaBuffer, sizeof(dmaBuffer),
                                         &retNum, 1000 / portTICK_PERIOD_MS);

    adc_digi_stop();

    if (ret == ESP_OK) {
        Serial.printf("读取 %lu 个样本\n", retNum / 2);

        // 处理数据
        for (int i = 0; i < retNum / 2; i++) {
            uint16_t sample = (dmaBuffer[i * 2 + 1] << 8) | dmaBuffer[i * 2];
            Serial.printf("%d ", sample & 0x0FFF);
        }
        Serial.println();
    }

    delay(1000);
}
```

## 典型应用场景

### 场景1：显示屏驱动（SPI DMA）

**需求描述**：使用 DMA 驱动 TFT 显示屏

**代码示例**：
```cpp
#include <driver/spi_master.h>

#define DISPLAY_WIDTH  240
#define DISPLAY_HEIGHT 320

spi_device_handle_t displaySPI;

void sendDisplayCommand(uint8_t cmd) {
    spi_transaction_t trans = {
        .length = 8,
        .tx_buffer = &cmd,
    };
    spi_device_polling_transmit(displaySPI, &trans);
}

void sendDisplayData(uint8_t* data, size_t len) {
    spi_transaction_t trans = {
        .length = len * 8,
        .tx_buffer = data,
    };
    spi_device_polling_transmit(displaySPI, &trans);
}

void fillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    uint32_t numPixels = w * h;

    // DMA 传输颜色数据
    uint16_t* lineBuffer = (uint16_t*)heap_caps_malloc(w * 2, MALLOC_CAP_DMA);
    for (int i = 0; i < w; i++) {
        lineBuffer[i] = color;
    }

    // 逐行传输
    for (int row = 0; row < h; row++) {
        sendDisplayData((uint8_t*)lineBuffer, w * 2);
    }

    free(lineBuffer);
}
```

### 场景2：高速数据采集

**需求描述**：使用 I2S DMA 高速采集传感器数据

**代码示例**：
```cpp
#include <driver/i2s.h>

#define BUFFER_SIZE 1024

void setupHighSpeedADC() {
    i2s_config_t adcI2SConfig = {
        .mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX | I2S_MODE_ADC_BUILT_IN),
        .sample_rate = 44100,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
        .communication_format = I2S_COMM_FORMAT_I2S_MSB,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = BUFFER_SIZE,
    };

    i2s_driver_install(I2S_NUM_0, &adcI2SConfig, 0, NULL);
    i2s_set_adc_mode(ADC_UNIT_1, ADC1_CHANNEL_0);
    adc1_config_channel_atten(ADC1_CHANNEL_0, ADC_ATTEN_DB_11);
}

void readADCSamples(uint16_t* buffer, size_t count) {
    size_t bytesRead;
    i2s_read(I2S_NUM_0, buffer, count * 2, &bytesRead, portMAX_DELAY);
}
```

### 场景3：音频播放

**需求描述**：使用 I2S DMA 播放音频

**代码示例**：
```cpp
#include <driver/i2s.h>

void playAudioBuffer(int16_t* samples, size_t count) {
    size_t bytesWritten;
    i2s_write(I2S_NUM_0, samples, count * 2, &bytesWritten, portMAX_DELAY);
}

void playTone(int frequency, int durationMs) {
    int samples = (16000 * durationMs) / 1000;
    int16_t* buffer = (int16_t*)malloc(samples * 2);

    for (int i = 0; i < samples; i++) {
        float t = (float)i / 16000.0;
        buffer[i] = (int16_t)(32767 * sin(2 * M_PI * frequency * t));
    }

    playAudioBuffer(buffer, samples);
    free(buffer);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：DMA 缓冲区对齐
- **问题描述**：DMA 缓冲区必须对齐到 4 字节边界
- **解决方案**：使用 `heap_caps_malloc(size, MALLOC_CAP_DMA)` 分配

```cpp
uint8_t* dmaBuffer = (uint8_t*)heap_caps_malloc(1024, MALLOC_CAP_DMA);
```

### 陷阱2：DMA 缓冲区位置
- **问题描述**：DMA 缓冲区必须在可 DMA 访问的内存区域
- **解决方案**：使用 `MALLOC_CAP_DMA` 或 `MALLOC_CAP_INTERNAL`

### 陷阱3：SPI DMA 通道冲突
- **问题描述**：多个 SPI 设备共享 DMA 通道
- **解决方案**：使用 `SPI_DMA_CH_AUTO` 自动分配

### 陷阱4：I2S 缓冲区大小
- **问题描述**：缓冲区太小会导致数据丢失
- **解决方案**：根据采样率和处理能力合理设置

### 陷阱5：版本 API 差异
- **问题描述**：ESP32 2.0.x 和 3.0.x 的 I2S API 不同
- **解决方案**：根据版本使用对应 API

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | 使用 `i2s_driver_install()` 传统 API |
| 3.0.x | 推荐使用新的 I2S Driver API |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## DMA 通道分配

| 外设 | DMA 通道 | 说明 |
|------|---------|------|
| SPI2 | 通道 0/1 | 可选 |
| SPI3 | 通道 2/3 | 可选 |
| I2S0 | 专用 | 内置 |
| I2S1 | 专用 | 内置 |

## 相关资源

- ESP-IDF DMA 文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/dma.html
- I2S 文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/i2s.html
- SPI 主机文档：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/spi_master.html
