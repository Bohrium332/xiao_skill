# XIAO RA4M1 Structured Extraction

## Device_Name
- Seeed Studio XIAO RA4M1

## MCU_Core
- Renesas RA4M1（R7FA4M1AB3CNE）
- 32-bit Arm Cortex-M4（with FPU）
- 主频 48 MHz
- 板载转换器能力（文档 Introduction/Features）：
- 14-bit A/D converter（ADC）
- 12-bit D/A converter（DAC）

## Memory
- SRAM: 32 KB
- Flash: 256 KB
- EEPROM: 8 KB（Introduction 段提及）

## Communication_Interfaces
- 无线：文档未提及无线连接能力
- 有线/片上接口（规格表）：
- IIC x2
- UART x2
- SPI x2
- CAN BUS（Introduction/Features 段明确提及）
- USB 2.0（Introduction 段提及）
- 默认引脚（D0-D10 范围内可直接提取）：
- I2C: `D4(P206)=SDA1`, `D5(P100)=SCL1`
- UART: `D6(P302)=TXD2`, `D7(P301)=RXD2`
- SPI: `D8(P111)=SPI1_SCK`, `D9(P110)=SPI1_MISO`, `D10(P109)=SPI1_MOSI`
- 额外复用（超出 D0-D10）：
- `D15(P101)=TXD0`, `D16(P104)=RXD0`

## Pin_Mapping

### 全量引脚映射（来自 XIAO-RA4M1 Pin Map）

| XIAO Pin | Function | Chip Pin | Alternate Functions | Description | Arduino Name | Analog 标记 |
|---|---|---|---|---|---|---|
| 5V | VBUS | - | - | Power Input/Output | - | - |
| GND | - | - | - | - | - | - |
| 3V3 | 3V3_OUT | - | - | Power Output | - | - |
| D0 | Analog | P014 | AN009 | GPIO, ADC | 0 | A0 |
| D1 | Analog | P000 | AN000 | GPIO, ADC | 1 | A1 |
| D2 | Analog | P001 | AN001 | GPIO, ADC | 2 | A2 |
| D3 | Analog | P002 | AN002 | GPIO, ADC | 3 | A3 |
| D4 | SDA1 | P206 | - | GPIO, I2C Data | 4 | - |
| D5 | Analog,SCL1 | P100 | - | GPIO, I2C Clock, ADC | 5 | A5 |
| D6 | TXD2 | P302 | SDA2 | GPIO, UART Transmit,I2C | 6 | - |
| D7 | RXD2 | P301 | SCL2 | GPIO, UART Receive,I2C | 7 | - |
| D8 | SPI1_SCK | P111 | - | GPIO, SPI Clock | 8 | - |
| D9 | SPI1_MISO | P110 | CRX0 | GPIO, SPI Data,UART | 9 | - |
| D10 | SPI1_MOSI | P109 | CTX0 | GPIO, SPI Data,UART | 10 | - |
| D11 | RX9 | P408 | - | GPIO, UART | - | - |
| D12 | TX9 | P409 | - | GPIO,UART | - | - |
| D13 | GPIO | P013 | - | GPIO | - | - |
| D14 | GPIO | P012 | - | GPIO | - | - |
| D15 | TXD0 | P101 | SDA0,AN021,SPI0_MOSI | GPIO, UART Transmit, ADC,SPI,I2C | - | A |
| D16 | RXD0 | P104 | SCL0,SPI0_MISO | GPIO,UART, SPI,I2C | - | - |
| D17 | CRX0 | P102 | AN020,SPI0_SCK | GPIO, UART , ADC,SPI | - | - |
| D18 | CTX0 | P103 | AN019 | GPIO, SPI ,ADC,UART | - | - |
| ADC_BAT | - | P400 | - | Read the BAT voltage value | - | - |
| Reset | - | RES | - | RESET | - | - |
| Boot | - | P201 | - | Enter Boot Mode | - | - |
| RGB LED | - | P112 | - | RGB LED | 20 | - |
| RGB LED | - | P500 | - | RGB LED EN | 21 | - |
| CHARGE_LED | - | VBUS | - | CHG-LED_Red | - | - |
| USER_LED | - | P011 | - | User Light（Y） | 19 | - |

### ADC/DAC 分辨率与 API（原文明确）

- ADC 能力：
- 文档明确最高 `14-bit ADC`，并说明默认 `10-bit`，可切换为 `12-bit` 与 `14-bit`
- 文档给出的量化范围：
- `10-bit: 0~1024`
- `12-bit: 0~4096`
- `14-bit: 0~16383`
- 文档示例 API：
- `analogReadResolution(10);`
- `analogReadResolution(12);`
- `analogReadResolution(14);`
- DAC 能力：
- 文档明确为 `12-bit D/A converter`

## Critical_IO_Gotchas (极其重要)
- USB 线材提示：文档 tip 明确部分 USB Type-C 线只能供电不能传输数据。
- Bootloader 相关风险：上传失败或端口丢失时需进入 Bootloader 模式恢复（见 Bootloader_Mode）。
- 用户 LED 逻辑为反相：`HIGH` 时灭，`LOW` 时亮（Getting Started 的 note 明确说明）。
- 电池电压读取必须先使能：需将 `BAT_READ_EN/P400` 置高，才能读取 `BAT_DET_PIN/P105`。
- 焊接注意：文档 Troubleshooting 提醒不要把排针焊连、不要让焊锡粘到屏蔽罩/其他器件，否则可能短路或无法工作。
- 双板 CAN 下载注意：文档 tip 明确不允许两块 XIAO RA4M1 同时上电并同时下载程序。
- CAN 波特率限制注意：未焊接终端引脚 P1 时，仅可使用 125 以下的 CAN 波特率（文档 tip）。

## LED_Status
- 规格表：`1x User LED`, `1x Power LED`, `1x RGB LED`
- Pin Map：
- `USER_LED -> P011`（Arduino Name 19）
- `CHARGE_LED -> VBUS`
- `RGB LED -> P112`（Arduino Name 20）
- `RGB LED EN -> P500`（Arduino Name 21）
- 示例宏：
- `RGB_BUILTIN`（RGB LED 数据引脚）
- `PIN_RGB_EN`（RGB LED 使能）
- 用户 LED 电平逻辑：低电平点亮，高电平熄灭。

## Onboard_Buttons
- **无板载用户按钮**
- `BOOT` 按钮 (P201) 仅用于进入 Bootloader 模式，不可作为用户按钮
- 若需按钮交互（如 GPIO 唤醒），必须外接按钮到 IRQ 引脚 (IRQ0-IRQ15)

## Power_&_Battery
- 供电与输出电流限制：文档未给出 5V/3.3V 输出电流上限数值。
- 电池与功耗：
- 文档说明支持锂电池充电管理。
- Low Power (Typ.) 表项：`42.6μA@3.7V`
- Features 段另写：deep sleep 可低至约 `45μA`
- 电池电压读取方案（文档给出）：
- 读取引脚：`BAT_DET_PIN / P105`
- 使能引脚：`BAT_READ_EN / P400`（需先置高）
- 示例计算包含分压因子 `voltageDivider = 2.0`
- 示例电压换算：`voltage = rawValue * (3.3 / 1023.0) * 2.0`

## Sleep_&_Wakeup
- 深度休眠电流数据：
- 规格表：`42.6μA@3.7V`
- Features 段：低至 `45μA`
- GPIO 唤醒可用引脚：文档未给出具体引脚清单。
- 唤醒电平限制/配置函数：文档未提供。

## Bootloader_Mode
- 文档给出的进入方式：
1. 按住 `BOOT` 键不放。
2. 保持按住 `BOOT`，再用数据线连接电脑；连接后松开 `BOOT`。
- 文档还给出组合方式：
1. 上电时按住 `BOOT`。
2. 再按一次 `Reset`，也可进入 BootLoader 模式。

## Low_Power_Usage
- 这两份文档未提供“进入深度休眠/配置唤醒源”的 C/C++ API 示例代码。
- 仅提供低功耗电流指标（42.6μA@3.7V 或约45μA）和功能性描述。

## Source_Files
- Wiki: [Getting Started with Seeed Studio XIAO RA4M1](https://wiki.seeedstudio.com/getting_started_xiao_ra4m1/)
- Wiki: [Pin Multiplexing with Seeed Studio XIAO RA4M1](https://wiki.seeedstudio.com/xiao_ra4m1_pin_multiplexing/)
- Datasheet: [Renesas RA4M1 Datasheet](https://www.renesas.com/us/en/document/dst/ra4m1-group-datasheet)
- Schematic: [XIAO RA4M1 Schematic](https://files.seeedstudio.com/wiki/XIAO-R4AM1/res/XIAO%20RA4M1%20V1.01_SCH_PDF_260114%20.pdf.pdf)
