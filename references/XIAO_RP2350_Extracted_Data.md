# XIAO RP2350 Structured Extraction

## Device_Name
- Seeed Studio XIAO RP2350

## MCU_Core
- Raspberry Pi RP2350
- Symmetric dual Arm Cortex-M33
- 主频 150 MHz（文档写 `@150MHz`）
- 支持 FPU（Features/Specification 明确）

## Memory
- SRAM: 520 kB
- Flash: 2 MB

## Communication_Interfaces
- 无线：文档未提及无线连接能力。
- 有线/片上接口（以 RP2350 列为准）：
- Digital: 19
- Analog: 3
- PWM: 19（文档写 `All PWM`）
- I2C: 2
- UART: 2
- SPI: 2
- D0-D10 范围内默认接口（来自 Pin Map）：
- I2C: `D4(GPIO6)=SDA1`, `D5(GPIO7)=SCL1`
- UART: `D6(GPIO0)=TX0`, `D7(GPIO1)=RX0`
- SPI: `D3(GPIO5)=SPI0_CSn`, `D8(GPIO2)=SPI0_SCK`, `D9(GPIO4)=SPI0_MISO`, `D10(GPIO3)=SPI0_MOSI`
- 额外复用（超出 D0-D10）：
- UART1: `D11(GPIO21)=RX1`, `D12(GPIO20)=TX1`
- I2C0: `D13(GPIO17)=SCL0`, `D14(GPIO16)=SDA0`
- SPI1: `D15(GPIO11)=MOSI`, `D16(GPIO12)=MISO`, `D17(GPIO10)=SCK`, `D18(GPIO9)=CSn`

## Pin_Mapping

### 全量引脚映射（来自 XIAO-RP2350-with-Arduino Pin Map）

| XIAO Pin | Function | Chip Pin | Alternate Functions | Description | Analog 标记 |
|---|---|---|---|---|---|
| 5V | VBUS | - | - | Power Input/Output | - |
| GND | - | - | - | - | - |
| 3V3 | 3V3_OUT | - | - | Power Output | - |
| D0 | Analog | GPIO26 | - | GPIO, ADC | A0 |
| D1 | Analog | GPIO27 | - | GPIO, ADC | A1 |
| D2 | Analog | GPIO28 | - | GPIO, ADC | A2 |
| D3 | SPIO_CSn | GPIO5 | - | GPIO, SPI | - |
| D4 | SDA1 | GPIO6 | - | GPIO, I2C Data | - |
| D5 | SCL1 | GPIO7 | - | GPIO, I2C Clock | - |
| D6 | TX0 | GPIO0 | - | GPIO, UART Transmit | - |
| D7 | RX0 | GPIO1 | - | GPIO, UART Receive | - |
| D8 | SPIO_SCK | GPIO2 | - | GPIO, SPI Clock | - |
| D9 | SPIO_MISO | GPIO4 | - | GPIO, SPI Data | - |
| D10 | SPIO_MOSI | GPIO3 | - | GPIO, SPI Data | - |
| D11 | RX1 | GPIO21 | - | GPIO, UART Receive | - |
| D12 | TX1 | GPIO20 | - | GPIO, UART Transmit | - |
| D13 | SCL0 | GPIO17 | - | GPIO, I2C Clock | - |
| D14 | SDA0 | GPIO16 | - | GPIO, I2C Data | - |
| D15 | SPI1_MOSI | GPIO11 | - | GPIO, SPI Data | - |
| D16 | SPI1_MISO | GPIO12 | - | GPIO, SPI Data | - |
| D17 | SPI1_SCK | GPIO10 | - | GPIO, SPI Clock | - |
| D18 | SPI1_Csn | GPIO9 | Csn | - | - |
| ADC_BAT | - | GPIO29 | - | Read the BAT voltage value | A |
| Reset | - | RUN | - | RUN | - |
| Boot | - | RP2040_BOOT | - | Enter Boot Mode | - |
| CHARGE_LED | - | NCHG | - | CHG-LED_Red | - |
| RGB LED | - | GPIO22 | - | RGB LED | - |
| USER_LED | - | GPIO25 | - | User Light_Yellow | - |

### ADC/DAC 分辨率与 API（原文可提取）

- ADC：
- Pin Multiplexing 的 Analog 段文字写到 `12 bit ADC`（该段出现 “XIAO MG24(Sense)” 字样，但仍位于 RP2350 文档内）。
- 示例使用 `analogRead(A0)` 读取模拟值。
- PWM：
- 文档明确所有 GPIO 支持 PWM。
- 示例使用 `analogWrite(pin, value)`，示例范围 `0~255`。
- 文档未给出：
- `analogReadResolution(...)`
- `analogWriteResolution(...)`
- DAC：文档未提及 DAC 引脚/分辨率/API。

## Critical_IO_Gotchas (极其重要)
- 版本门槛（note）：Arduino core 需 `4.2.0`*(⚠️ 维护注记：此版本号基于建档时的官方 Wiki。AI 在生成代码时，请务必提醒用户核实 Seeed 官方是否有更新的版本。)* 或更高，才能完整支持 XIAO RP2350。
- 兼容性修复步骤（Preparation 段）：文档明确 4.2.0*(⚠️ 维护注记：此版本号基于建档时的官方 Wiki。AI 在生成代码时，请务必提醒用户核实 Seeed 官方是否有更新的版本。)* 存在引脚使用兼容问题；在 4.2.1*(⚠️ 维护注记：此版本号基于建档时的官方 Wiki。AI 在生成代码时，请务必提醒用户核实 Seeed 官方是否有更新的版本。)* 发布前，需要手动替换 `Arduino15/packages/rp2040/hardware/rp2040/4.2.0/variants/seeed_xiao_rp2350`*(⚠️ 维护注记：此版本号基于建档时的官方 Wiki。AI 在生成代码时，请务必提醒用户核实 Seeed 官方是否有更新的版本。)* 中的文件。
- Boot 模式是上传前关键步骤：文档要求上传前先进入 BOOT 模式（见 Bootloader_Mode 两种方法）。
- 串口使用提示（tip）：
- `Serial` 用于设备与电脑通信。
- 设备与设备间通信应使用 `Serial1`（示例使用 D6/D7）。
- 模拟能力信息差异需注意：
- Getting Started 规格写 `3x Analog`；
- Pin Map 的 D0/D1/D2 标注 ADC，另外还有 `ADC_BAT(GPIO29)` 用于电池电压读取；
- 但文档未给出完整 `A1/A2/A3` 到 GPIO 对照表。

## LED_Status
- 规格表：`1x user LED` + `1x power LED` + `1x RGB LED`
- Pin Map：
- `USER_LED -> GPIO25`（User Light_Yellow）
- `RGB LED -> GPIO22`
- `CHARGE_LED -> NCHG`（CHG-LED_Red）
- 文档未说明 USER/RGB LED 的高低电平点亮逻辑。

## Power_&_Battery
- Features 描述：
- 睡眠模式功耗约 `50 μA`
- 支持电池供电
- 支持通过内部 IO 直接测量电池电压（用于 BMS）
- Pin Map 电池采样信息：
- `ADC_BAT -> GPIO29`（Read the BAT voltage value）
- 电源引脚：
- `5V(VBUS)`：Power Input/Output
- `3V3(3V3_OUT)`：Power Output
- 文档未给出：
- 电池电压读取示例代码/换算公式
- 5V/3.3V 最大输出电流上限数值

## Sleep_&_Wakeup
- 文档仅给出睡眠功耗级别描述：约 `50 μA`（Features）。
- 这两份文档未给出睡眠/深睡 API、唤醒源、唤醒引脚或触发电平配置说明。

## Bootloader_Mode
- 文档给出的 BOOT 进入方式（Uploading a Sketch）：
1. 方法一：按住 `BOOT` -> 插入 USB 线 -> 松开 `BOOT`。
2. 方法二：设备已连接时，按住 `BOOT` -> 点击 `RESET` -> 松开 `BOOT`。
- Pin Map 也明确 `Boot -> RP2040_BOOT -> Enter Boot Mode`。

## Low_Power_Usage
- 文档中的低功耗信息：
- Features 写明睡眠功耗约 `50 μA`。
- Assets 提供 `XIAO RP2350 Low Power Test Firmware`（UF2）下载资源。
- 这两份文档未给出低功耗 C/C++ API 代码（如进入睡眠、配置唤醒源的函数）。

## Source_Files
- Wiki: [Getting Started with Seeed Studio XIAO RP2350(Arduino)](https://wiki.seeedstudio.com/xiao_rp2350_arduino/)
- Wiki: [Pin Multiplexing (Arduino)](https://wiki.seeedstudio.com/XIAO_RP2350_Pin_Multiplexing/)
- Datasheet: [Raspberry Pi RP2350 Datasheet](https://datasheets.raspberrypi.com/rp2350/rp2350-datasheet.pdf)
- Schematic: [XIAO RP2350 Schematic](https://files.seeedstudio.com/wiki/XIAO-RP2350/res/Seeed-Studio-XIAO-RP2350-v1.0.pdf)
