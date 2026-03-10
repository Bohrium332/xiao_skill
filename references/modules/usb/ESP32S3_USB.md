# ESP32S3 USB 功能

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库（USB HID/CDC 为内置）

## 核心 API 速查表

### USB CDC（虚拟串口）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Serial.begin()` | `baud` | `void` | 初始化串口 |
| `Serial.available()` | 无 | `int` | 可读字节数 |
| `Serial.read()` | 无 | `int` | 读取字节 |
| `Serial.write()` | `buf, len` | `size_t` | 写入数据 |
| `Serial.print()` | `data` | `size_t` | 打印字符串 |
| `Serial.setRxBufferSize()` | `size` | `void` | 设置接收缓冲区 |
| `Serial.setTxBufferSize()` | `size` | `void` | 设置发送缓冲区 |

### USB HID（人机接口设备）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `USBHID.begin()` | 无 | `void` | 启动 HID |
| `USBHIDKeyboard.begin()` | 无 | `void` | 启动键盘 |
| `USBHIDKeyboard.write()` | `key` | `size_t` | 发送按键 |
| `USBHIDKeyboard.press()` | `key` | `size_t` | 按下按键 |
| `USBHIDKeyboard.release()` | `key` | `size_t` | 释放按键 |
| `USBHIDKeyboard.releaseAll()` | 无 | `void` | 释放所有按键 |
| `USBHIDMouse.move()` | `x, y, wheel` | `void` | 移动鼠标 |
| `USBHIDMouse.click()` | `button` | `void` | 点击 |
| `USBHIDMouse.press()` | `button` | `void` | 按下按钮 |
| `USBHIDMouse.release()` | `button` | `void` | 释放按钮 |

### USB MSC（大容量存储）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `USBMSC.begin()` | 无 | `bool` | 启动 MSC |
| `USBMSC.setID()` | `vendor, product, version` | `void` | 设置设备信息 |
| `USBMSC.setReadWriteCallback()` | `cb` | `void` | 设置回调 |
| `USBMSC.setUnitReady()` | `ready` | `void` | 设置就绪状态 |

### USB WebUSB

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `WebUSB.begin()` | 无 | `bool` | 启动 WebUSB |
| `WebUSB.available()` | 无 | `int` | 可读字节数 |
| `WebUSB.read()` | 无 | `int` | 读取字节 |
| `WebUSB.write()` | `buf, len` | `size_t` | 写入数据 |

## 最小示例代码

### USB CDC 双串口

```cpp
/*
 * USB CDC 双串口示例
 * 硬件: XIAO ESP32S3
 * 功能: 使用 USB CDC 作为串口
 * 注意: 需在 Arduino IDE 中启用 "USB CDC On Boot"
 */

#define USB_SERIAL Serial  // USB CDC

void setup() {
    // USB CDC 串口
    USB_SERIAL.begin(115200);

    // 等待 USB 连接
    while (!USB_SERIAL) {
        delay(10);
    }

    USB_SERIAL.println("USB CDC 已就绪");
    USB_SERIAL.printf("芯片: ESP32-S3\n");
    USB_SERIAL.printf("Flash: %d MB\n", ESP.getFlashChipSize() / 1024 / 1024);
    USB_SERIAL.printf("PSRAM: %d MB\n", ESP.getPsramSize() / 1024 / 1024);
}

void loop() {
    if (USB_SERIAL.available()) {
        char c = USB_SERIAL.read();
        USB_SERIAL.printf("收到: %c (0x%02X)\n", c, c);
    }
}
```

### USB HID 键盘

```cpp
/*
 * USB HID 键盘示例
 * 硬件: XIAO ESP32S3
 * 功能: 模拟键盘输入
 */

#include <USBHID.h>
#include <USBHIDKeyboard.h>

USBHIDKeyboard Keyboard;

void setup() {
    Serial.begin(115200);

    Keyboard.begin();
    USBHID.begin();

    Serial.println("USB HID 键盘已就绪");
    delay(1000);
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();

        switch (c) {
            case '1':
                // 打印 Hello World
                Keyboard.print("Hello World!");
                Serial.println("已发送: Hello World!");
                break;

            case '2':
                // 发送回车
                Keyboard.write(KEY_RETURN);
                Serial.println("已发送: Enter");
                break;

            case '3':
                // 组合键: Ctrl+C
                Keyboard.press(KEY_LEFT_CTRL);
                Keyboard.press('c');
                delay(100);
                Keyboard.releaseAll();
                Serial.println("已发送: Ctrl+C");
                break;

            case '4':
                // 组合键: Ctrl+V
                Keyboard.press(KEY_LEFT_CTRL);
                Keyboard.press('v');
                delay(100);
                Keyboard.releaseAll();
                Serial.println("已发送: Ctrl+V");
                break;
        }
    }
}
```

### USB HID 鼠标

```cpp
/*
 * USB HID 鼠标示例
 * 硬件: XIAO ESP32S3
 * 功能: 模拟鼠标操作
 */

#include <USBHID.h>
#include <USBHIDMouse.h>

USBHIDMouse Mouse;

void setup() {
    Serial.begin(115200);

    Mouse.begin();
    USBHID.begin();

    Serial.println("USB HID 鼠标已就绪");
    Serial.println("命令:");
    Serial.println("  1 - 移动鼠标");
    Serial.println("  2 - 左键点击");
    Serial.println("  3 - 右键点击");
    Serial.println("  4 - 双击");
    delay(1000);
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();

        switch (c) {
            case '1':
                // 移动鼠标画正方形
                Mouse.move(100, 0, 0);   // 右
                delay(500);
                Mouse.move(0, 100, 0);   // 下
                delay(500);
                Mouse.move(-100, 0, 0);  // 左
                delay(500);
                Mouse.move(0, -100, 0);  // 上
                Serial.println("鼠标移动完成");
                break;

            case '2':
                Mouse.click(MOUSE_LEFT);
                Serial.println("左键点击");
                break;

            case '3':
                Mouse.click(MOUSE_RIGHT);
                Serial.println("右键点击");
                break;

            case '4':
                Mouse.click(MOUSE_LEFT);
                delay(100);
                Mouse.click(MOUSE_LEFT);
                Serial.println("双击");
                break;
        }
    }
}
```

### USB MSC（大容量存储）

```cpp
/*
 * USB MSC 示例
 * 硬件: XIAO ESP32S3 Sense
 * 功能: 将 SD 卡作为 USB 大容量存储设备
 */

#include <USBMSC.h>
#include <SD.h>

USBMSC MSC;

int32_t onRead(uint32_t lba, uint32_t offset, uint8_t* buffer, uint32_t bufsize) {
    return SD.readRAW(buffer, lba) ? bufsize : -1;
}

int32_t onWrite(uint32_t lba, uint32_t offset, uint8_t* buffer, uint32_t bufsize) {
    return SD.writeRAW(buffer, lba) ? bufsize : -1;
}

void setup() {
    Serial.begin(115200);

    // 初始化 SD 卡
    if (!SD.begin(21)) {
        Serial.println("SD 卡初始化失败");
        return;
    }

    Serial.println("SD 卡已挂载");
    Serial.printf("卡容量: %llu MB\n", SD.cardSize() / 1024 / 1024);

    // 配置 MSC
    MSC.setID("Seeed", "XIAO ESP32S3", "1.0");
    MSC.setReadWriteCallback(onRead, onWrite);
    MSC.setBlockSize(512);
    MSC.setSectorCount(SD.numSectors());
    MSC.setUnitReady(true);
    MSC.begin();

    Serial.println("USB MSC 已就绪");
}

void loop() {
}
```

## 典型应用场景

### 场景1：HID 自定义设备

**需求描述**：创建自定义 HID 设备

**代码示例**：
```cpp
#include <USBHID.h>

USBHID HID;

// 自定义 HID 报告描述符
const uint8_t reportDesc[] = {
    0x06, 0x00, 0xFF,  // Usage Page (Vendor Defined)
    0x09, 0x01,        // Usage (Vendor 1)
    0xA1, 0x01,        // Collection (Application)
    0x09, 0x02,        //   Usage (Vendor 2)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x00,  //   Logical Maximum (255)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x40,        //   Report Count (64)
    0x81, 0x02,        //   Input (Data, Var, Abs)
    0x09, 0x03,        //   Usage (Vendor 3)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x00,  //   Logical Maximum (255)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x40,        //   Report Count (64)
    0x91, 0x02,        //   Output (Data, Var, Abs)
    0xC0               // End Collection
};

void setup() {
    HID.begin(reportDesc, sizeof(reportDesc));
}
```

### 场景2：USB 调试器

**需求描述**：使用 USB CDC 作为调试输出

**代码示例**：
```cpp
// 使用宏简化调试输出
#define DEBUG_SERIAL Serial

#ifdef DEBUG_SERIAL
#define DEBUG_PRINT(x) DEBUG_SERIAL.print(x)
#define DEBUG_PRINTLN(x) DEBUG_SERIAL.println(x)
#define DEBUG_PRINTF(...) DEBUG_SERIAL.printf(__VA_ARGS__)
#else
#define DEBUG_PRINT(x)
#define DEBUG_PRINTLN(x)
#define DEBUG_PRINTF(...)
#endif

void setup() {
#ifdef DEBUG_SERIAL
    DEBUG_SERIAL.begin(115200);
    while (!DEBUG_SERIAL) delay(10);
#endif

    DEBUG_PRINTLN("程序启动");
    DEBUG_PRINTF("Free heap: %d\n", ESP.getFreeHeap());
}
```

### 场景3：自动输入工具

**需求描述**：创建自动密码输入器

**代码示例**：
```cpp
#include <USBHIDKeyboard.h>

USBHIDKeyboard Keyboard;

const char* password = "MySecretPassword123!";

void typePassword() {
    delay(500);  // 等待焦点

    // 输入密码
    for (int i = 0; password[i] != '\0'; i++) {
        Keyboard.write(password[i]);
        delay(50);  // 模拟人工输入
    }

    Keyboard.write(KEY_RETURN);
}

void setup() {
    Keyboard.begin();
    USBHID.begin();

    // 等待按键触发
    pinMode(D0, INPUT_PULLUP);
}

void loop() {
    if (digitalRead(D0) == LOW) {
        typePassword();
        delay(1000);  // 防抖
    }
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：USB CDC On Boot
- **问题描述**：默认不启用 USB CDC，导致 Serial 无输出
- **解决方案**：在 Arduino IDE 中启用 `USB CDC On Boot` 选项

### 陷阱2：USB 连接等待
- **问题描述**：USB 未连接时 `Serial` 可能返回 false
- **解决方案**：添加连接等待代码

```cpp
while (!Serial) {
    delay(10);
}
```

### 陷阱3：HID 报告间隔
- **问题描述**：HID 报告发送太快可能丢失
- **解决方案**：在连续发送间添加延迟

### 陷阱4：USB 优先级
- **问题描述**：USB 和 UART 共用 Serial 名称
- **解决方案**：使用 `Serial` 为 USB CDC，`Serial1` 为 UART

### 陷阱5：USB 休眠
- **问题描述**：芯片休眠后 USB 断开
- **解决方案**：避免在 USB 模式下进入深度睡眠

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | USB HID 和 MSC 需要手动配置 |
| 3.0.x | USB API 更完善，自动处理更多情况 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## USB 功能总览

| 功能 | 说明 | 用途 |
|------|------|------|
| CDC | 虚拟串口 | 调试、数据传输 |
| HID | 人机接口 | 键盘、鼠标模拟 |
| MSC | 大容量存储 | SD 卡读写 |
| WebUSB | Web 连接 | 浏览器通信 |

## 相关资源

- ESP32 USB 文档：https://docs.espressif.com/projects/arduino-esp32/en/latest/api/usb.html
- USB HID 示例：https://github.com/espressif/arduino-esp32/tree/master/libraries/USB/src
- ESP-IDF USB：https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-reference/peripherals/usb_device.html
