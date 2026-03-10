# RP2040 USB 功能

## 适用范围

- **支持板型**：XIAO RP2040 / RP2350
- **框架版本**：arduino-pico (Earle Philhower)
- **库依赖**：Adafruit TinyUSB（可选，增强功能）

## 核心 API 速查表

### USB CDC（虚拟串口）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Serial.begin()` | `baud` | `void` | 初始化串口 |
| `Serial.available()` | 无 | `int` | 可读字节数 |
| `Serial.read()` | 无 | `int` | 读取字节 |
| `Serial.write()` | `buf, len` | `size_t` | 写入数据 |
| `Serial.baud()` | 无 | `uint32_t` | 获取波特率 |
| `Serial.baudRate()` | `rate` | `void` | 设置波特率 |

### USB HID（TinyUSB）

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
| `MSC.begin()` | 无 | `bool` | 启动 MSC |
| `MSC.setID()` | `vendor, product, version` | `void` | 设置 ID |
| `MSC.setReadWriteCallback()` | `read, write, flush` | `void` | 设置回调 |

## 最小示例代码

### USB CDC 串口

```cpp
/*
 * USB CDC 串口示例
 * 硬件: XIAO RP2040
 * 功能: 使用 USB 作为虚拟串口
 */

void setup() {
    Serial.begin(115200);

    // 等待 USB 连接（可选）
    while (!Serial) {
        delay(10);  // 等待串口连接
    }

    Serial.println("USB CDC 已就绪");
    Serial.println("芯片: RP2040");
    Serial.printf("Flash: %d MB\n", 2);
    Serial.printf("SRAM: %d KB\n", 264);
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();
        Serial.printf("收到: %c (0x%02X)\n", c, c);
    }
}
```

### USB HID 键盘

```cpp
/*
 * USB HID 键盘示例
 * 硬件: XIAO RP2040
 * 功能: 模拟键盘输入
 */

#include <Keyboard.h>

void setup() {
    Serial.begin(115200);

    Keyboard.begin();

    Serial.println("USB HID 键盘已就绪");
    Serial.println("命令:");
    Serial.println("  1 - 打印 Hello World");
    Serial.println("  2 - 发送 Enter");
    Serial.println("  3 - 发送 Ctrl+C");
    Serial.println("  4 - 发送 Ctrl+V");

    delay(1000);
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();

        switch (c) {
            case '1':
                Keyboard.print("Hello World!");
                Serial.println("已发送: Hello World!");
                break;

            case '2':
                Keyboard.write(KEY_RETURN);
                Serial.println("已发送: Enter");
                break;

            case '3':
                Keyboard.press(KEY_LEFT_CTRL);
                Keyboard.press('c');
                delay(100);
                Keyboard.releaseAll();
                Serial.println("已发送: Ctrl+C");
                break;

            case '4':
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
 * 硬件: XIAO RP2040
 * 功能: 模拟鼠标操作
 */

#include <Mouse.h>

void setup() {
    Serial.begin(115200);

    Mouse.begin();

    Serial.println("USB HID 鼠标已就绪");
    Serial.println("命令:");
    Serial.println("  1 - 移动画正方形");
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
                // 画正方形
                Mouse.move(100, 0, 0);   // 右
                delay(500);
                Mouse.move(0, 100, 0);   // 下
                delay(500);
                Mouse.move(-100, 0, 0);  // 左
                delay(500);
                Mouse.move(0, -100, 0);  // 上
                Serial.println("画正方形完成");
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

### USB MSC（LittleFS）

```cpp
/*
 * USB MSC 示例
 * 硬件: XIAO RP2040
 * 功能: 将 LittleFS 作为 USB 存储设备
 */

#include <LittleFS.h>
#include <Adafruit_TinyUSB.h>

Adafruit_USBD_MSC msc;

#define DISK_BLOCK_NUM  2048  // 1MB
#define DISK_BLOCK_SIZE 512

uint8_t msc_disk[DISK_BLOCK_NUM * DISK_BLOCK_SIZE];

int32_t mscReadCB(uint32_t lba, void* buffer, uint32_t blocks) {
    memcpy(buffer, &msc_disk[lba * DISK_BLOCK_SIZE], blocks * DISK_BLOCK_SIZE);
    return blocks;
}

int32_t mscWriteCB(uint32_t lba, uint8_t* buffer, uint32_t blocks) {
    memcpy(&msc_disk[lba * DISK_BLOCK_SIZE], buffer, blocks * DISK_BLOCK_SIZE);
    return blocks;
}

void mscFlushCB() {
    // 同步到 LittleFS
}

void setup() {
    Serial.begin(115200);

    // 初始化 LittleFS
    LittleFS.begin();

    // 配置 MSC
    msc.setID("Seeed", "XIAO RP2040", "1.0");
    msc.setReadWriteCallback(mscReadCB, mscWriteCB, mscFlushCB);
    msc.setCapacity(DISK_BLOCK_NUM, DISK_BLOCK_SIZE);
    msc.setUnitReady(true);
    msc.begin();

    Serial.println("USB MSC 已就绪");
}

void loop() {
}
```

### USB 按键输入

```cpp
/*
 * USB HID 按键示例
 * 硬件: XIAO RP2040
 * 功能: 使用物理按键触发键盘输入
 */

#include <Keyboard.h>

#define BUTTON_PIN D0

void setup() {
    Serial.begin(115200);

    pinMode(BUTTON_PIN, INPUT_PULLUP);
    Keyboard.begin();

    Serial.println("按键触发器已就绪");
    Serial.println("按下 D0 按键发送预设文本");
}

void loop() {
    static bool lastState = HIGH;
    bool currentState = digitalRead(BUTTON_PIN);

    // 检测下降沿
    if (lastState == HIGH && currentState == LOW) {
        delay(50);  // 防抖

        if (digitalRead(BUTTON_PIN) == LOW) {
            // 发送预设文本
            Keyboard.print("Hello from XIAO RP2040!");
            Keyboard.write(KEY_RETURN);
            Serial.println("已发送文本");
        }
    }

    lastState = currentState;
}
```

## 典型应用场景

### 场景1：快捷键宏

**需求描述**：创建快捷键宏键盘

**代码示例**：
```cpp
#include <Keyboard.h>

// 宏定义
struct Macro {
    uint8_t pin;
    const char* sequence;
};

Macro macros[] = {
    {D0, "Ctrl+C"},    // 复制
    {D1, "Ctrl+V"},    // 粘贴
    {D2, "Ctrl+Z"},    // 撤销
    {D3, "Ctrl+S"},    // 保存
};

void executeMacro(const char* macro) {
    if (strcmp(macro, "Ctrl+C") == 0) {
        Keyboard.press(KEY_LEFT_CTRL);
        Keyboard.press('c');
    } else if (strcmp(macro, "Ctrl+V") == 0) {
        Keyboard.press(KEY_LEFT_CTRL);
        Keyboard.press('v');
    }
    // ... 更多宏

    delay(100);
    Keyboard.releaseAll();
}

void setup() {
    Keyboard.begin();

    for (int i = 0; i < 4; i++) {
        pinMode(macros[i].pin, INPUT_PULLUP);
    }
}

void loop() {
    for (int i = 0; i < 4; i++) {
        if (digitalRead(macros[i].pin) == LOW) {
            executeMacro(macros[i].sequence);
            delay(300);  // 防抖
        }
    }
}
```

### 场景2：串口监视器

**需求描述**：通过 USB CDC 监视设备状态

**代码示例**：
```cpp
#define LED_PIN LED_BUILTIN

void setup() {
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);

    Serial.println("串口监视器已就绪");
    Serial.println("命令: on/off/status");
}

void loop() {
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        cmd.toLowerCase();

        if (cmd == "on") {
            digitalWrite(LED_PIN, HIGH);
            Serial.println("LED 已开启");
        } else if (cmd == "off") {
            digitalWrite(LED_PIN, LOW);
            Serial.println("LED 已关闭");
        } else if (cmd == "status") {
            Serial.printf("LED: %s\n", digitalRead(LED_PIN) ? "ON" : "OFF");
            Serial.printf("运行时间: %lu ms\n", millis());
            Serial.printf("可用内存: %d\n", rp2040.getFreeHeap());
        } else {
            Serial.println("未知命令");
        }
    }
}
```

### 场景3：数据采集器

**需求描述**：通过 USB 发送采集数据

**代码示例**：
```cpp
#define SAMPLE_PIN A0
#define SAMPLE_RATE 100  // Hz

void setup() {
    Serial.begin(115200);
    analogReadResolution(12);
}

void loop() {
    static unsigned long lastSample = 0;
    unsigned long interval = 1000 / SAMPLE_RATE;

    if (millis() - lastSample >= interval) {
        uint16_t value = analogRead(SAMPLE_PIN);
        float voltage = value * 3.3 / 4095.0;

        // CSV 格式输出
        Serial.printf("%lu,%.3f\n", millis(), voltage);

        lastSample = millis();
    }
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：USB 串口等待
- **问题描述**：`while(!Serial)` 会阻塞直到 USB 连接
- **解决方案**：调试时保留，发布时可移除或添加超时

```cpp
// 带超时的等待
unsigned long start = millis();
while (!Serial && (millis() - start < 3000)) {
    delay(10);
}
```

### 陷阱2：HID 延迟
- **问题描述**：连续发送 HID 报告太快可能丢失
- **解决方案**：在发送间添加延迟

```cpp
Keyboard.write('A');
delay(10);  // 重要
Keyboard.write('B');
```

### 陷阱3：键盘布局
- **问题描述**：不同系统的键盘布局可能不同
- **解决方案**：使用标准 ASCII 字符或 HID 键码

### 陷阱4：USB 重连
- **问题描述**：程序重启后 USB 可能需要时间重新枚举
- **解决方案**：在 `setup()` 开头添加延迟

### 陷阱5：缓冲区大小
- **问题描述**：USB CDC 缓冲区有限
- **解决方案**：大数据分块发送

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| arduino-pico 2.x | 基础 USB HID 支持 |
| arduino-pico 3.x | 增强键盘/鼠标支持 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## USB 功能总览

| 功能 | 说明 | 用途 |
|------|------|------|
| CDC | 虚拟串口 | 调试、数据传输 |
| HID Keyboard | 键盘 | 文字输入 |
| HID Mouse | 鼠标 | 光标控制 |
| MSC | 大容量存储 | 文件传输 |
| MIDI | 音乐设备 | 音乐控制 |

## 相关资源

- arduino-pico 文档：https://github.com/earlephilhower/arduino-pico
- Adafruit TinyUSB：https://github.com/adafruit/Adafruit_TinyUSB_Arduino
- RP2040 USB：https://www.raspberrypi.com/documentation/pico-sdk/group__pico__usb__device.html
