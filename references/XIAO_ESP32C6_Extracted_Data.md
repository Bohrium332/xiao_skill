# XIAO ESP32C6 Structured Extraction

## Device_Name
- Seeed Studio XIAO ESP32C6

## MCU_Core
- Espressif ESP32-C6 SoC
- Two 32-bit RISC-V processors
- High-performance core: up to 160 MHz
- Low-power core: up to 20 MHz

## Memory
- 512 KB SRAM
- 4 MB Flash

## Communication_Interfaces
- 无线（Getting Started Introduction/Features/Specifications）：
- 2.4 GHz Wi-Fi 6
- Bluetooth Low Energy（文档存在表述差异：Introduction 写 5.3；规格表对比行写 5.0）
- Zigbee
- Thread (802.15.4)
- 有线/片上接口（Specifications + Pin Map + Pin Multiplexing）：
- 1x UART
- 1x LP_UART
- 1x IIC
- 1x LP_IIC
- 1x SPI
- 1x SDIO
- 11x GPIO(PWM)
- 7x ADC
- 默认引脚（D0-D10 范围内）：
- I2C: `D4(GPIO22)=SDA`, `D5(GPIO23)=SCL`
- UART: `D6(GPIO16)=TX`, `D7(GPIO17)=RX`
- SPI: `D8(GPIO19)=SCK`, `D9(GPIO20)=MISO`, `D10(GPIO18)=MOSI`

## Pin_Mapping

### 全量引脚映射（来自 Getting Started Pin Map）

| XIAO Pin | Function | Chip Pin | Alternate Functions | Description | BSP 注记 |
|---|---|---|---|---|---|
| 5V | VBUS | - | - | Power Input/Output | USB 5V 电源输入/输出 |
| GND | - | - | - | - | 电源地 |
| 3V3 | 3V3_OUT | - | - | Power Output | 3.3V 输出 |
| D0 | Analog | GPIO0 | LP_GPIO0 | GPIO, ADC | A0 |
| D1 | Analog | GPIO1 | LP_GPIO1 | GPIO, ADC | A1 |
| D2 | Analog | GPIO2 | LP_GPIO2 | GPIO, ADC | A2 |
| D3 | Digital | GPIO21 | SDIO_DATA1 | GPIO | 数字 GPIO |
| D4 | SDA | GPIO22 | SDIO_DATA2 | GPIO, I2C Data | I2C SDA |
| D5 | SCL | GPIO23 | SDIO_DATA3 | GPIO, I2C Clock | I2C SCL |
| D6 | TX | GPIO16 | - | GPIO, UART Transmit | UART TX |
| D7 | RX | GPIO17 | - | GPIO, UART Receive | UART RX |
| D8 | SCK | GPIO19 | SPI_CLK | GPIO, SPI Clock | SPI SCK |
| D9 | MISO | GPIO20 | SPI_MISO | GPIO, SPI Data | SPI MISO |
| D10 | MOSI | GPIO18 | SPI_MOSI | GPIO, SPI Data | SPI MOSI |
| MTDO | - | GPIO7 | - | JTAG | JTAG 信号 |
| MTDI | - | GPIO5 | - | JTAG, ADC | A5 |
| MTCK | - | GPIO6 | - | JTAG, ADC | A6 |
| MTMS | - | GPIO4 | - | JTAG, ADC | A4 |
| EN | - | CHIP_PU | - | Reset | 复位/使能控制 |
| Boot | - | GPIO9 | - | Enter Boot Mode | Boot 模式控制脚 |
| RF Switch Port Select | - | GPIO14 | - | Switch onboard antenna and the UFL antenna | 射频开关端口选择 |
| RF Switch Power | - | GPIO3 | - | Power | 射频开关供电/使能 |
| Light | - | GPIO15 | - | User Light | 用户指示灯 |

## Critical_IO_Gotchas (极其重要)
- RF Switch（tip）必须满足前置条件：要切外置天线，先把 `GPIO3` 置低以激活 RF switch 控制，再配置 `GPIO14`；`GPIO14` 低电平为默认内置天线，高电平切外置天线。
- USB 线材提示（tip）：部分 Type-C 线仅供电，不传数据。
- 焊接警告：板子出厂不带排针，焊接时不要把不同焊盘连锡，也不要把锡蹭到屏蔽罩/其他器件，否则可能短路或异常。
- 版本门槛：
- 文档 tip 写板载包至少 `2.0.8`*(⚠️ 维护注记：此版本号基于建档时的官方 Wiki。AI 在生成代码时，请务必提醒用户核实 Seeed 官方是否有更新的版本。)*。
- 文档 note 又写 ESP32 board 版本需 `>3.0.0`*(⚠️ 维护注记：此版本号基于建档时的官方 Wiki。AI 在生成代码时，请务必提醒用户核实 Seeed 官方是否有更新的版本。)* 才可用。
- 串口库版本（tip）：`EspSoftwareSerial` 推荐 `7.0.0`*(⚠️ 维护注记：此版本号基于建档时的官方 Wiki。AI 在生成代码时，请务必提醒用户核实 Seeed 官方是否有更新的版本。)*，其它版本可能导致软串口异常。
- SPI 注意（note）：程序内引脚定义必须和实际接线一致。
- 电池 caution：电池供电时 `5V` 引脚无电压。
- 深睡外部唤醒示例说明：ESP32-C6 不支持 `ext0`，示例使用 `ext1`；并给出 RTC GPIO 可用范围中 C6 为 `0-7`。

## LED_Status
- 板载用户灯：Pin Map 为 `Light -> GPIO15 (User Light)`。
- Blink 段落描述：成功上传后可见板右侧橙色 LED 闪烁。
- 电池充电红灯（tip Red Indicator Light）：
- 无电池 + Type-C：红灯亮约 30 秒后灭。
- 有电池且 Type-C 充电：红灯闪烁。
- 充满电：红灯熄灭。
- 文档未给出红色充电灯对应 GPIO 编号。

## Power_&_Battery
- 供电输入（Specifications）：`Type-C 5V`，`BAT 3.7V`。
- 内置电源管理芯片：支持电池独立供电并可经 USB 充电。
- Pin Multiplexing 电源说明：
- `5V` 为 USB 口 5V 输出；也可作外部电压输入，但文档要求串联二极管（anode 接电池侧，cathode 接 5V pin）。
- `3V3` 为板载稳压输出，文档写可拉取 `700mA`。
- 电池焊接说明：建议 3.7V 可充电锂电池；负极焊盘在靠近丝印 `D8` 一侧，正极在靠近丝印 `D5` 一侧。
- 电池供电限制（caution）：仅电池供电时 5V 引脚无电压输出。
- 电池电压采样方案：
- 需外加 `200k` 电阻形成 `1:2` 分压。
- 通过 `A0` 读取 `analogReadMilliVolts(A0)`，16 次平均后按 2 倍换算电池电压。

## Sleep_&_Wakeup
- 功耗指标（Typ., 3.8V 供电）：
- Modem-sleep: `30 mA`
- Light-sleep: `3.1 mA`
- Deep Sleep: `15 μA`
- Demo1（外部唤醒）：使用 `GPIO0` 位掩码与 `esp_sleep_enable_ext1_wakeup(..., ESP_EXT1_WAKEUP_ANY_HIGH)`。
- Demo2（定时器唤醒）：`esp_sleep_enable_timer_wakeup(...)`，示例 `TIME_TO_SLEEP=5` 秒。
- 唤醒原因读取：`esp_sleep_get_wakeup_cause()`。
- 文档说明：若深睡未配置唤醒源，设备会一直睡眠直到硬件复位。

## Bootloader_Mode
- 文档给出的进入步骤：
1. 按住 `BOOT` 不放。
2. 保持按住 `BOOT`，连接数据线到电脑。
3. 连接后松开 `BOOT`，再上传 Blink 程序验证。
- 文档还给出另一种组合方式：上电时按住 BOOT，再按一次 Reset，也可进入 BootLoader。
- 触发场景：连电脑无端口，或端口存在但上传失败。

## Low_Power_Usage
- 深睡相关 API（文档示例）：
- `esp_sleep_enable_ext1_wakeup(...)`
- `esp_sleep_enable_timer_wakeup(...)`
- `esp_sleep_get_wakeup_cause()`
- `esp_deep_sleep_start()`
- 文档示例说明深睡时：CPU、绝大多数 RAM 与 APB 时钟数字外设会下电；RTC controller / RTC peripherals / RTC memories 可保持。
- 计数示例使用 `RTC_DATA_ATTR` 变量跨重启保存。
- 提供了可选电源域配置示例（注释行）：`esp_deep_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_OFF)`。
- 若需更多低功耗与唤醒场景，文档 tip 建议直接使用 Arduino IDE 中 ESP 官方样例。

## Source_Files
- Wiki: [Getting Started with Seeed Studio XIAO ESP32C6](https://wiki.seeedstudio.com/xiao_esp32c6_getting_started/)
- Wiki: [Pin Multiplexing With Seeed Studio XIAO ESP32C6](https://wiki.seeedstudio.com/xiao_pin_multiplexing_esp32c6/)
- Datasheet: [Espressif ESP32-C6 Datasheet](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32C6/res/esp32-c6_datasheet_en.pdf)
- Schematic: [XIAO ESP32-C6 Schematic](https://files.seeedstudio.com/wiki/SeeedStudio-XIAO-ESP32C6/XIAO_ESP32_C6_v1.0_SCH_260114.pdf)
