# RP2040 PIO（可编程 I/O）

## 适用范围

- **支持板型**：XIAO RP2040 / RP2350
- **框架版本**：arduino-pico (Earle Philhower)
- **库依赖**：无需额外库

## 核心 API 速查表

### PIO 实例

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `pio0` | - | - | PIO 实例 0 |
| `pio1` | - | - | PIO 实例 1 |
| `PIO_NUM(pio)` | - | `uint` | 获取 PIO 编号 |

### PIO 配置

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `pio_add_program()` | `pio, program` | `uint` | 添加程序 |
| `pio_remove_program()` | `pio, program, offset` | `void` | 移除程序 |
| `pio_claim_unused_sm()` | `pio, required` | `uint` | 声明状态机 |
| `pio_sm_init()` | `pio, sm, offset, config` | `void` | 初始化状态机 |
| `pio_sm_set_config()` | `pio, sm, config` | `void` | 设置配置 |
| `pio_sm_set_enabled()` | `pio, sm, enabled` | `void` | 使能状态机 |

### 状态机配置

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `pio_default_sm_config` | - | - | 默认配置 |
| `sm_config_set_wrap()` | `c, wrap, wrap_target` | `void` | 设置循环 |
| `sm_config_set_sideset()` | `c, bit_count, optional, pindirs` | `void` | 设置边集 |
| `sm_config_set_in_pins()` | `c, in_base` | `void` | 设置输入引脚 |
| `sm_config_set_out_pins()` | `c, out_base, out_count` | `void` | 设置输出引脚 |
| `sm_config_set_set_pins()` | `c, set_base, set_count` | `void` | 设置 SET 引脚 |
| `sm_config_set_clkdiv()` | `c, div` | `void` | 设置时钟分频 |
| `sm_config_set_fifo_join()` | `c, join` | `void` | 设置 FIFO 合并 |

### 数据传输

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `pio_sm_put()` | `pio, sm, data` | `void` | 写入 TX FIFO |
| `pio_sm_put_blocking()` | `pio, sm, data` | `void` | 阻塞写入 |
| `pio_sm_get()` | `pio, sm` | `uint32_t` | 读取 RX FIFO |
| `pio_sm_get_blocking()` | `pio, sm` | `uint32_t` | 阻塞读取 |
| `pio_sm_is_rx_fifo_empty()` | `pio, sm` | `bool` | RX FIFO 空 |
| `pio_sm_is_tx_fifo_full()` | `pio, sm` | `bool` | TX FIFO 满 |

### DMA 配合

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `pio_get_dreq()` | `pio, sm, is_tx` | `uint` | 获取 DMA 请求号 |

## 最小示例代码

### PIO 汇编基础

```cpp
/*
 * PIO 汇编基础示例
 * 硬件: XIAO RP2040
 * 功能: 简单的 LED 闪烁
 */

// PIO 程序（通常在 .pio 文件中）
// 这里用数组表示编译后的程序
const uint16_t blink_program[] = {
    // .program blink
    // loop:
    //   set pins, 1   ; 点亮 LED
    //   nop [31]      ; 延时
    //   set pins, 0   ; 熄灭 LED
    //   nop [31]      ; 延时
    //   jmp loop      ; 循环

    0xE101,  // set pins, 1
    0xA047,  // nop [31]
    0xE100,  // set pins, 0
    0xA047,  // nop [31]
    0x0000,  // jmp 0
};

const struct pio_program blink_pio_program = {
    .instructions = blink_program,
    .length = 5,
    .origin = -1,
};

void setup() {
    Serial.begin(115200);

    // 添加程序到 PIO
    uint offset = pio_add_program(pio0, &blink_pio_program);

    // 声明状态机
    uint sm = pio_claim_unused_sm(pio0, true);

    // 配置状态机
    pio_sm_config c = pio_get_default_sm_config();
    sm_config_set_set_pins(&c, LED_BUILTIN, 1);
    sm_config_set_clkdiv(&c, 255);  // 慢速

    // 初始化状态机
    pio_sm_init(pio0, sm, offset, &c);

    // 设置引脚方向
    pio_sm_set_set_pins(pio0, sm, LED_BUILTIN, 1);
    gpio_set_dir(LED_BUILTIN, GPIO_OUT);

    // 启动状态机
    pio_sm_set_enabled(pio0, sm, true);

    Serial.println("PIO LED 闪烁已启动");
}

void loop() {
    // CPU 空闲，LED 由 PIO 控制
}
```

### WS2812 LED 灯带

```cpp
/*
 * PIO WS2812 LED 灯带示例
 * 硬件: XIAO RP2040
 * 功能: 使用 PIO 驱动 WS2812 LED
 */

#include <hardware/pio.h>
#include <hardware/dma.h>

// WS2812 PIO 程序
const uint16_t ws2812_program[] = {
    // .program ws2812
    // .side_set 1
    // bitloop:
    //   out x, 1       side 0 [2]
    //   jmp !x, do_zero side 1 [1]
    // do_one:
    //   jmp bitloop    side 1 [2]
    // do_zero:
    //   nop            side 0 [2]

    0x6021,  // out x, 1 side 0 [2]
    0x1023,  // jmp !x, 2 side 1 [1]
    0x1000,  // jmp 0 side 1 [2]
    0xA042,  // nop side 0 [2]
};

#define LED_PIN D0
#define NUM_LEDS 8
#define LED_FREQ 800000  // 800kHz

PIO pio = pio0;
uint sm;
uint dma_chan;

uint32_t led_buffer[NUM_LEDS];

void setupWS2812() {
    // 添加程序
    const struct pio_program program = {
        .instructions = ws2812_program,
        .length = 4,
        .origin = -1,
    };
    uint offset = pio_add_program(pio, &program);

    // 声明状态机
    sm = pio_claim_unused_sm(pio, true);

    // 配置
    pio_sm_config c = pio_get_default_sm_config();
    sm_config_set_sideset_pins(&c, LED_PIN);
    sm_config_set_out_shift(&c, false, true, 24);  // 左移，自动填充，24位
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_TX);

    // 时钟分频 (800kHz * 10 cycles per bit)
    float div = (float)clock_get_hz(clk_sys) / (LED_FREQ * 10);
    sm_config_set_clkdiv(&c, div);

    // 初始化
    pio_gpio_init(pio, LED_PIN);
    pio_sm_set_consecutive_pindirs(pio, sm, LED_PIN, 1, true);
    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);

    // 配置 DMA
    dma_chan = dma_claim_unused_channel(true);
}

void setPixel(int idx, uint8_t r, uint8_t g, uint8_t b) {
    // WS2812 使用 GRB 格式
    led_buffer[idx] = ((uint32_t)g << 16) | ((uint32_t)r << 8) | b;
}

void showLEDs() {
    dma_channel_config c = dma_channel_get_default_config(dma_chan);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, pio_get_dreq(pio, sm, true));

    dma_channel_configure(dma_chan, &c,
                          &pio->txf[sm],
                          led_buffer,
                          NUM_LEDS,
                          true);
}

void setup() {
    Serial.begin(115200);
    setupWS2812();
    Serial.println("WS2812 PIO 已初始化");
}

void loop() {
    // 彩虹效果
    for (int offset = 0; offset < 256; offset++) {
        for (int i = 0; i < NUM_LEDS; i++) {
            int hue = (i * 32 + offset) % 256;

            // HSV to RGB (简化)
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
        delay(20);
    }
}
```

### UART 输出

```cpp
/*
 * PIO UART 输出示例
 * 硬件: XIAO RP2040
 * 功能: 使用 PIO 实现 UART 发送
 */

#include <hardware/pio.h>

// UART TX PIO 程序
const uint16_t uart_tx_program[] = {
    // .program uart_tx
    // .side_set 1 opt
    // pull block      side 1 [7]
    // set x, 7        side 0 [7]
    // bitloop:
    //   out pins, 1
    //   jmp x-- bitloop [6]
    //   jmp !osre, bitloop [6]
    //   out pins, 1    side 1 [6]

    0x8081,  // pull block side 1 [7]
    0xE027,  // set x, 7 side 0 [7]
    0x6001,  // out pins, 1
    0x0044,  // jmp x--, 2 [6]
    0x0144,  // jmp !osre, 2 [6]
    0x7081,  // out pins, 1 side 1 [6]
};

#define UART_TX_PIN D0
#define BAUD_RATE 115200

PIO pio = pio0;
uint sm;

void setupPIOUART() {
    const struct pio_program program = {
        .instructions = uart_tx_program,
        .length = 6,
        .origin = -1,
    };
    uint offset = pio_add_program(pio, &program);

    sm = pio_claim_unused_sm(pio, true);

    pio_sm_config c = pio_get_default_sm_config();
    sm_config_set_out_pins(&c, UART_TX_PIN, 1);
    sm_config_set_sideset_pins(&c, UART_TX_PIN);
    sm_config_set_out_shift(&c, true, false, 8);

    float div = (float)clock_get_hz(clk_sys) / (BAUD_RATE * 8);
    sm_config_set_clkdiv(&c, div);

    pio_gpio_init(pio, UART_TX_PIN);
    pio_sm_set_consecutive_pindirs(pio, sm, UART_TX_PIN, 1, true);
    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);
}

void pioPutchar(char c) {
    pio_sm_put_blocking(pio, sm, c);
}

void pioPrint(const char* str) {
    while (*str) {
        pioPutchar(*str++);
    }
}

void setup() {
    Serial.begin(115200);
    setupPIOUART();

    Serial.println("PIO UART 已初始化");
    pioPrint("Hello from PIO UART!\r\n");
}

void loop() {
    pioPrint("PIO UART test\r\n");
    delay(1000);
}
```

### I2C 实现

```cpp
/*
 * PIO I2C 示例
 * 硬件: XIAO RP2040
 * 功能: 使用 PIO 实现 I2C
 */

#include <hardware/pio.h>

// 简化的 I2C PIO 程序
const uint16_t i2c_program[] = {
    // 完整的 I2C PIO 程序较长
    // 这里是简化版本
    0x80A0,  // pull block
    0xE040,  // set y, 0
    // ... 更多指令
};

#define I2C_SDA_PIN D4
#define I2C_SCL_PIN D5

void setup() {
    Serial.begin(115200);
    Serial.println("PIO I2C 示例");
    // 完整实现需要更复杂的程序
}
```

## 典型应用场景

### 场景1：红外接收

**需求描述**：使用 PIO 解码红外信号

**代码示例**：
```cpp
// PIO 程序测量脉冲宽度
const uint16_t ir_rx_program[] = {
    // wait 0 pin   ; 等待起始位
    // loop:
    //   in pins, 1  ; 采样
    //   jmp loop
};

void decodeIR() {
    // PIO 自动采样红外信号
    // CPU 读取 FIFO 获取脉冲宽度
}
```

### 场景2：SPI 从机

**需求描述**：使用 PIO 实现 SPI 从机

**代码示例**：
```cpp
const uint16_t spi_slave_program[] = {
    // wait 1 cs    ; 等待 CS
    // loop:
    //   in pins, 1 ; 采样 MOSI
    //   out pins, 1; 输出到 MISO
    //   jmp loop
};
```

### 场景3：VGA 输出

**需求描述**：使用 PIO 生成 VGA 信号

**代码示例**：
```cpp
// VGA 需要精确的时序
// PIO 非常适合这种应用
const uint16_t vga_program[] = {
    // HSYNC 和 VSYNC 生成
    // 像素数据输出
};
```

## 关键注意事项 (Gotchas)

### 陷阱1：PIO 指令限制
- **问题描述**：每个 PIO 程序最多 32 条指令
- **解决方案**：优化代码，使用 JMP 循环

### 陷阱2：FIFO 深度
- **问题描述**：每个状态机只有 4 个 TX 和 4 个 RX FIFO
- **解决方案**：使用 DMA 或合并 FIFO

### 陷阱3：引脚分配
- **问题描述**：不同指令使用的引脚范围有限制
- **解决方案**：仔细规划引脚分配

| 指令 | 引脚数量限制 |
|------|-------------|
| SET | 0-5 |
| OUT | 0-32 |
| IN | 0-32 |
| SIDESET | 0-5 |

### 陷阱4：时钟分频
- **问题描述**：时钟分频精度影响时序
- **解决方案**：使用浮点分频，验证时序

### 陷阱5：状态机数量
- **问题描述**：每个 PIO 只有 4 个状态机
- **解决方案**：复用状态机或使用两个 PIO

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| RP2040 | 2 个 PIO，每个 4 个 SM |
| RP2350 | 增强版 PIO |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## PIO 指令集

| 指令 | 说明 |
|------|------|
| JMP | 条件跳转 |
| WAIT | 等待引脚/IRQ |
| IN | 从引脚/寄存器移入 |
| OUT | 移出到引脚/寄存器 |
| PUSH | 推送 ISR 到 RX FIFO |
| PULL | 从 TX FIFO 拉取到 OSR |
| MOV | 寄存器间移动 |
| IRQ | 设置/清除中断 |
| SET | 设置引脚/寄存器 |
| NOP | 空操作 |

## 资源总览

| 资源 | 数量 | 说明 |
|------|------|------|
| PIO 实例 | 2 | 独立的 PIO 块 |
| 状态机 | 4/PIO | 可独立运行 |
| 指令内存 | 32/PIO | 程序存储 |
| FIFO | 4 TX + 4 RX/SM | 数据缓冲 |

## 相关资源

- RP2040 数据手册：https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf（第3章 PIO）
- Pico SDK PIO：https://www.raspberrypi.com/documentation/pico-sdk/hardware.html#picoio
- PIO 汇编器：https://www.raspberrypi.com/documentation/pico-sdk/sdk.html#pio_assembler
- arduino-pico PIO 示例：https://github.com/earlephilhower/arduino-pico/tree/master/libraries/PIO
