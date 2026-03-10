# nRF52 USB 功能

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense / Plus
- **框架版本**：Seeed nRF52 mbed-enabled Boards（推荐）
- **库依赖**：Adafruit TinyUSB 库

## 核心 API 速查表

### USB CDC（虚拟串口）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Serial.begin()` | `baud` | `void` | 初始化串口 |
| `Serial.available()` | 无 | `int` | 可读字节数 |
| `Serial.read()` | 无 | `int` | 读取字节 |
| `Serial.write()` | `buf, len` | `size_t` | 写入数据 |
| `Serial.getChar()` | 无 | `int` | 读取字符 |

### USB HID（Adafruit TinyUSB）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Adafruit_USBD_HID()` | 无 | - | 创建 HID 对象 |
| `hid.begin()` | 无 | `bool` | 启动 HID |
| `hid.setReportDescriptor()` | `desc, len` | `void` | 设置报告描述符 |
| `hid.sendReport()` | `id, data, len` | `bool` | 发送报告 |
| `hid.getReport()` | `id, data, len` | `uint16_t` | 获取报告 |

### USB HID 键盘

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Keyboard.begin()` | 无 | `void` | 启动键盘 |
| `Keyboard.write()` | `key` | `size_t` | 发送按键 |
| `Keyboard.press()` | `key` | `size_t` | 按下按键 |
| `Keyboard.release()` | `key` | `size_t` | 释放按键 |
| `Keyboard.releaseAll()` | 无 | `void` | 释放所有 |
| `Keyboard.print()` | `str` | `size_t` | 打印字符串 |

### USB HID 鼠标

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Mouse.begin()` | 无 | `void` | 启动鼠标 |
| `Mouse.move()` | `x, y, wheel` | `void` | 移动 |
| `Mouse.click()` | `button` | `void` | 点击 |
| `Mouse.press()` | `button` | `void` | 按下 |
| `Mouse.release()` | `button` | `void` | 释放 |

### USB MSC（大容量存储）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Adafruit_USBD_MSC()` | 无 | - | 创建 MSC 对象 |
| `msc.begin()` | 无 | `bool` | 启动 MSC |
| `msc.setID()` | `vendor, product, version` | `void` | 设置 ID |
| `msc.setReadWriteCallback()` | `read, write, flush` | `void` | 设置回调 |
| `msc.setCapacity()` | `blocks, blockSize` | `void` | 设置容量 |

## 最小示例代码

### USB CDC 串口

```cpp
/*
 * USB CDC 串口示例
 * 硬件: XIAO nRF52840
 * 功能: 使用 USB 作为虚拟串口
 * 注意: 使用 Seeed nRF52 mbed-enabled Boards
 */

// mbed 版本中 Serial 即 USB CDC
#define USBSerial Serial

void setup() {
    USBSerial.begin(115200);

    // 等待 USB 连接
    while (!USBSerial) {
        delay(10);
    }

    USBSerial.println("USB CDC 已就绪");
    USBSerial.println("芯片: nRF52840");
}

void loop() {
    if (USBSerial.available()) {
        char c = USBSerial.read();
        USBSerial.printf("收到: %c (0x%02X)\n", c, c);
    }
}
```

### USB HID 键盘

```cpp
/*
 * USB HID 键盘示例
 * 硬件: XIAO nRF52840
 * 功能: 模拟键盘输入
 */

#include <Adafruit_TinyUSB.h>

// HID 键盘对象
Adafruit_USBD_HID usb_hid;
uint8_t const report_desc[] = {
    TUD_HID_REPORT_DESC_KEYBOARD()
};

// 键盘报告
uint8_t _keyReport[8] = {0};

void setup() {
    Serial.begin(115200);

    // 配置 HID
    usb_hid.setPollInterval(2);
    usb_hid.setReportDescriptor(report_desc, sizeof(report_desc));
    usb_hid.begin();

    // 等待 USB 连接
    while (!usb_hid.ready()) {
        delay(10);
    }

    Serial.println("USB HID 键盘已就绪");
}

void sendKey(uint8_t key) {
    _keyReport[0] = 0;        // 修饰键
    _keyReport[2] = key;      // 按键
    usb_hid.sendReport(0, _keyReport, sizeof(_keyReport));

    delay(50);

    _keyReport[2] = 0;        // 释放
    usb_hid.sendReport(0, _keyReport, sizeof(_keyReport));
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();

        switch (c) {
            case '1':
                // 打印 Hello
                const char* hello = "Hello";
                for (int i = 0; hello[i]; i++) {
                    sendKey(hello[i]);
                    delay(50);
                }
                Serial.println("已发送: Hello");
                break;

            case '2':
                // 发送回车
                sendKey(HID_KEY_ENTER);
                Serial.println("已发送: Enter");
                break;
        }
    }
}
```

### USB HID 鼠标

```cpp
/*
 * USB HID 鼠标示例
 * 硬件: XIAO nRF52840
 * 功能: 模拟鼠标操作
 */

#include <Adafruit_TinyUSB.h>

Adafruit_USBD_HID usb_hid;
uint8_t const mouse_report_desc[] = {
    TUD_HID_REPORT_DESC_MOUSE()
};

int8_t mouseReport[4] = {0, 0, 0, 0};  // buttons, x, y, wheel

void setup() {
    Serial.begin(115200);

    usb_hid.setPollInterval(2);
    usb_hid.setReportDescriptor(mouse_report_desc, sizeof(mouse_report_desc));
    usb_hid.begin();

    while (!usb_hid.ready()) {
        delay(10);
    }

    Serial.println("USB HID 鼠标已就绪");
}

void moveMouse(int8_t x, int8_t y) {
    mouseReport[0] = 0;  // 无按钮
    mouseReport[1] = x;
    mouseReport[2] = y;
    mouseReport[3] = 0;  // 无滚轮
    usb_hid.sendReport(0, mouseReport, sizeof(mouseReport));
}

void clickMouse(uint8_t button) {
    mouseReport[0] = button;
    mouseReport[1] = 0;
    mouseReport[2] = 0;
    mouseReport[3] = 0;
    usb_hid.sendReport(0, mouseReport, sizeof(mouseReport));

    delay(50);

    mouseReport[0] = 0;  // 释放
    usb_hid.sendReport(0, mouseReport, sizeof(mouseReport));
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();

        switch (c) {
            case '1':
                // 画正方形
                for (int i = 0; i < 50; i++) { moveMouse(2, 0); delay(10); }
                for (int i = 0; i < 50; i++) { moveMouse(0, 2); delay(10); }
                for (int i = 0; i < 50; i++) { moveMouse(-2, 0); delay(10); }
                for (int i = 0; i < 50; i++) { moveMouse(0, -2); delay(10); }
                Serial.println("画正方形完成");
                break;

            case '2':
                clickMouse(MOUSE_BUTTON_LEFT);
                Serial.println("左键点击");
                break;

            case '3':
                clickMouse(MOUSE_BUTTON_RIGHT);
                Serial.println("右键点击");
                break;
        }
    }
}
```

### USB MSC（SD 卡）

```cpp
/*
 * USB MSC 示例
 * 硬件: XIAO nRF52840 Sense
 * 功能: 将 SD 卡作为 USB 存储设备
 */

#include <Adafruit_TinyUSB.h>
#include <SD.h>

Adafruit_USBD_MSC msc;

int32_t mscReadCB(uint32_t lba, void* buffer, uint32_t blocks) {
    return SD.readRAW((uint8_t*)buffer, lba) ? blocks : -1;
}

int32_t mscWriteCB(uint32_t lba, uint8_t* buffer, uint32_t blocks) {
    return SD.writeRAW(buffer, lba) ? blocks : -1;
}

void mscFlushCB() {
    // 同步操作
}

void setup() {
    Serial.begin(115200);

    // 初始化 SD 卡
    if (!SD.begin(21)) {  // 使用扩展板 SD 卡槽
        Serial.println("SD 卡初始化失败");
        return;
    }

    Serial.printf("SD 卡容量: %llu MB\n", SD.cardSize() / 1024 / 1024);

    // 配置 MSC
    msc.setID("Seeed", "XIAO nRF52840", "1.0");
    msc.setReadWriteCallback(mscReadCB, mscWriteCB, mscFlushCB);
    msc.setCapacity(SD.numSectors(), 512);
    msc.setUnitReady(true);
    msc.begin();

    Serial.println("USB MSC 已就绪");
}

void loop() {
}
```

## 典型应用场景

### 场景1：自定义 HID 设备

**需求描述**：创建自定义 HID 设备（如游戏手柄）

**代码示例**：
```cpp
#include <Adafruit_TinyUSB.h>

Adafruit_USBD_HID usb_hid;

// 自定义游戏手柄报告描述符
uint8_t const desc_hid_report[] = {
    TUD_HID_REPORT_DESC_GAMEPAD()
};

// 游戏手柄报告
hid_gamepad_report_t gp_report = {0};

void setup() {
    usb_hid.setReportDescriptor(desc_hid_report, sizeof(desc_hid_report));
    usb_hid.begin();
}

void loop() {
    if (usb_hid.ready()) {
        // 设置按键和摇杆
        gp_report.x = 0;      // X 轴 (-127 to 127)
        gp_report.y = 0;      // Y 轴
        gp_report.buttons = 0x01;  // 按钮 1

        usb_hid.sendReport(0, &gp_report, sizeof(gp_report));
    }
}
```

### 场景2：USB 串口桥

**需求描述**：USB 到 UART 桥接器

**代码示例**：
```cpp
// USB CDC 到 UART 桥
#define USB_SERIAL Serial    // USB CDC
#define UART_SERIAL Serial1  // 硬件 UART (D6=TX, D7=RX)

void setup() {
    USB_SERIAL.begin(115200);
    UART_SERIAL.begin(115200);
}

void loop() {
    // USB -> UART
    while (USB_SERIAL.available()) {
        UART_SERIAL.write(USB_SERIAL.read());
    }

    // UART -> USB
    while (UART_SERIAL.available()) {
        USB_SERIAL.write(UART_SERIAL.read());
    }
}
```

### 场景3：数据记录器

**需求描述**：通过 USB CDC 接收数据并存储

**代码示例**：
```cpp
#include <LittleFS.h>

File dataFile;

void setup() {
    Serial.begin(115200);
    while (!Serial) delay(10);

    LittleFS.begin();

    dataFile = LittleFS.open("/log.txt", "a");
    if (dataFile) {
        Serial.println("日志文件已打开");
    }
}

void loop() {
    if (Serial.available()) {
        String line = Serial.readStringUntil('\n');
        dataFile.println(line);
        dataFile.flush();  // 立即写入
        Serial.println("已记录: " + line);
    }
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：库选择
- **问题描述**：`Seeed nRF52 Boards` 和 `mbed-enabled Boards` 的 USB API 不同
- **解决方案**：推荐使用 `mbed-enabled Boards`，USB 支持更完善

### 陷阱2：USB 连接等待
- **问题描述**：程序启动时 USB 可能未就绪
- **解决方案**：添加等待代码

```cpp
while (!Serial) {
    delay(10);
}
```

### 陷阱3：HID 报告大小
- **问题描述**：HID 报告大小必须与描述符匹配
- **解决方案**：使用标准宏定义报告描述符

### 陷阱4：MSC 回调
- **问题描述**：MSC 回调在 USB 中断上下文执行
- **解决方案**：回调函数要快速返回

### 陷阱5：USB 与 BLE 冲突
- **问题描述**：同时使用 USB 和 BLE 可能有问题
- **解决方案**：确保两者初始化顺序正确

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| Seeed nRF52 Boards | 需要手动配置 USB，可能需要 `#include <Adafruit_TinyUSB.h>` |
| mbed-enabled Boards | USB 自动配置，Serial 即 USB CDC |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## USB 功能总览

| 功能 | 说明 | 库 |
|------|------|-----|
| CDC | 虚拟串口 | 内置 |
| HID | 人机接口 | Adafruit TinyUSB |
| MSC | 大容量存储 | Adafruit TinyUSB |
| MIDI | 音乐设备 | Adafruit TinyUSB |
| WebUSB | Web 连接 | Adafruit TinyUSB |

## 相关资源

- Adafruit TinyUSB：https://github.com/adafruit/Adafruit_TinyUSB_Arduino
- Seeed nRF52 Boards：https://github.com/Seeed-Studio/Seeed_Arduino_Boards
- TinyUSB 文档：https://docs.tinyusb.org/
