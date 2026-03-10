# nRF52 BLE DFU 固件升级

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense / nRF54L15
- **框架版本**：Seeed nRF52 Boards / Adafruit nRF52 Arduino
- **库依赖**：需要 Adafruit BLE DFU 服务（内置）

## 核心 API 速查表

### DFU 服务 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Bluefruit.Advertising.addService(dfuService)` | DFU 服务 | `void` | 添加 DFU 服务到广播 |

### DFU 模式进入

| 方法 | 说明 |
|------|------|
| 双击 RESET 按钮 | 进入 DFU 模式（UF2 Bootloader） |
| 软件触发 DFU | `enterDFUMode()` 或等效函数 |

### DFU 文件格式

| 格式 | 说明 |
|------|------|
| `.uf2` | USB Flashing Format（推荐） |
| `.zip` | Nordic DFU Package |
| `.hex` | Intel HEX 格式 |

*(⚠️ 维护注记：nRF52 的 DFU 主要通过 UF2 Bootloader 或 Nordic DFU over BLE 实现)*

## 最小示例代码

### 基础 DFU 服务（BLE DFU）

```cpp
/*
 * nRF52 BLE DFU 最小示例
 * 硬件: XIAO nRF52840
 * 功能: 启用 BLE DFU 服务，支持无线固件更新
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

// DFU 服务（Adafruit nRF52 内置）
BLEDis bledis;  // Device Information Service
BLEDfu bledfu;  // DFU Service

void setup() {
    Serial.begin(115200);

    // 初始化 Bluefruit
    Bluefruit.begin();
    Bluefruit.setName("XIAO-nRF52-DFU");
    Bluefruit.setTxPower(4);

    // 启动 Device Information Service
    bledis.setManufacturer("Seeed Studio");
    bledis.setModel("XIAO nRF52840");
    bledis.begin();

    // 启动 DFU Service
    bledfu.begin();

    // 配置广播
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addTxPower();
    Bluefruit.Advertising.addName();

    // 添加 DFU 服务到广播（可选，让客户端知道支持 DFU）
    // Bluefruit.Advertising.addService(bledfu);

    Bluefruit.Advertising.setInterval(32, 244);
    Bluefruit.Advertising.setFastTimeout(30);
    Bluefruit.Advertising.start(0);

    Serial.println("BLE DFU Service started");
    Serial.println("Use nRF Connect or Adafruit Bluefruit app to perform DFU");
}

void loop() {
    delay(1000);
}
```

### 软件触发进入 DFU 模式

```cpp
/*
 * 软件触发 DFU 模式
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

#define DFU_TRIGGER_PIN D0  // 使用 D0 触发 DFU

BLEDfu bledfu;

void enterBootloader() {
    Serial.println("Entering DFU mode...");
    delay(100);

    // 进入 DFU 模式
    // 方法1：使用软设备 API
    // sd_power_gpregret_set(0, BOOTLOADER_DFU_START);

    // 方法2：使用 NVIC 系统复位到 Bootloader
    // NRF_POWER->GPREGRET = 0xB1;

    // 方法3：对于 Adafruit Bootloader
    enterSerialBootloader();
}

void setup() {
    Serial.begin(115200);
    pinMode(DFU_TRIGGER_PIN, INPUT_PULLUP);

    Bluefruit.begin();
    Bluefruit.setName("XIAO-DFU-Trigger");
    bledfu.begin();

    Bluefruit.Advertising.addName();
    Bluefruit.Advertising.start(0);

    Serial.println("Ready. Pull D0 LOW to enter DFU mode.");
    Serial.println("Or send 'dfu' command via Serial.");
}

void loop() {
    // 检查引脚触发
    if (digitalRead(DFU_TRIGGER_PIN) == LOW) {
        delay(50);  // 消抖
        if (digitalRead(DFU_TRIGGER_PIN) == LOW) {
            enterBootloader();
        }
    }

    // 检查串口命令
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        cmd.toLowerCase();

        if (cmd == "dfu") {
            enterBootloader();
        }
    }

    delay(10);
}
```

## 典型应用场景

### 场景1：UF2 Bootloader 更新（USB）

**需求描述**：通过 USB 进行 UF2 固件更新

**步骤**：
1. 双击 RESET 按钮进入 UF2 Bootloader
2. 电脑会出现一个名为 `XIAO-SENSE` 或类似的 USB 驱动器
3. 将 `.uf2` 文件拖放到该驱动器
4. 设备自动重启并运行新固件

**代码示例**（用于生成 UF2 文件的信息）：
```cpp
/*
 * UF2 Bootloader 信息
 * 硬件: XIAO nRF52840
 */

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("=== UF2 DFU Instructions ===");
    Serial.println("1. Double-click the RESET button");
    Serial.println("2. A USB drive will appear on your computer");
    Serial.println("3. Copy the .uf2 firmware file to the drive");
    Serial.println("4. The device will reboot automatically");
    Serial.println("=============================");
}

void loop() {}
```

### 场景2：BLE DFU（无线更新）

**需求描述**：通过 BLE 进行无线固件更新

**代码示例**：
```cpp
/*
 * nRF52 BLE DFU 完整示例
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

// 服务
BLEDis bledis;
BLEDfu bledfu;

// 指示灯
#define LED_PIN LED_BUILTIN

void setup() {
    Serial.begin(115200);
    pinMode(LED_PIN, OUTPUT);

    // 初始化
    Bluefruit.begin();
    Bluefruit.setName("XIAO-BLE-DFU");
    Bluefruit.setTxPower(4);

    // Device Information
    bledis.setManufacturer("Seeed Studio");
    bledis.setModel("XIAO nRF52840");
    bledis.setFwRev("1.0.0");
    bledis.begin();

    // DFU Service
    bledfu.begin();

    // 广播
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addTxPower();
    Bluefruit.Advertising.addName();
    Bluefruit.Advertising.addService(bledfu);
    Bluefruit.Advertising.setInterval(32, 244);
    Bluefruit.Advertising.start(0);

    Serial.println("\n=== BLE DFU Service ===");
    Serial.println("Device Name: XIAO-BLE-DFU");
    Serial.println("Firmware: 1.0.0");
    Serial.println("\nTo update firmware:");
    Serial.println("1. Use nRF Connect app");
    Serial.println("2. Connect to this device");
    Serial.println("3. Use DFU feature to upload new firmware");
    Serial.println("========================\n");
}

void loop() {
    // LED 呼吸效果
    static int brightness = 0;
    static int fadeAmount = 5;

    analogWrite(LED_PIN, brightness);
    brightness = brightness + fadeAmount;

    if (brightness <= 0 || brightness >= 255) {
        fadeAmount = -fadeAmount;
    }

    delay(30);
}
```

### 场景3：版本检查 + DFU 提示

**需求描述**：检查固件版本并提示更新

**代码示例**：
```cpp
/*
 * 固件版本 + DFU 提示
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

#define FIRMWARE_VERSION "1.2.3"
#define BUILD_DATE __DATE__ " " __TIME__

BLEDis bledis;
BLEDfu bledfu;

void printDeviceInfo() {
    Serial.println("\n=== Device Information ===");
    Serial.println("Device: XIAO nRF52840");
    Serial.println("Firmware Version: " + String(FIRMWARE_VERSION));
    Serial.println("Build Date: " + String(BUILD_DATE));
    Serial.println("MAC: " + String(Bluefruit.getAddr().toString().c_str()));
    Serial.println("==========================\n");
}

void printDFUInstructions() {
    Serial.println("=== DFU Update Methods ===");
    Serial.println("Method 1 - UF2 (USB):");
    Serial.println("  1. Double-click RESET button");
    Serial.println("  2. Copy .uf2 file to USB drive");
    Serial.println("");
    Serial.println("Method 2 - BLE DFU:");
    Serial.println("  1. Connect via nRF Connect app");
    Serial.println("  2. Use DFU button to upload .zip package");
    Serial.println("==========================\n");
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Bluefruit.begin();
    Bluefruit.setName("XIAO-nRF52");
    Bluefruit.setTxPower(4);

    // 设置版本信息
    bledis.setManufacturer("Seeed Studio");
    bledis.setModel("XIAO nRF52840");
    bledis.setFwRev(FIRMWARE_VERSION);
    bledis.begin();

    bledfu.begin();

    Bluefruit.Advertising.addName();
    Bluefruit.Advertising.start(0);

    printDeviceInfo();
    printDFUInstructions();
}

void loop() {
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        cmd.toLowerCase();

        if (cmd == "info") {
            printDeviceInfo();
        } else if (cmd == "help" || cmd == "dfu") {
            printDFUInstructions();
        }
    }
    delay(10);
}
```

### 场景4：OTA 更新状态通知

**需求描述**：在 DFU 更新过程中提供状态通知

**代码示例**：
```cpp
/*
 * DFU 状态通知
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

BLEDfu bledfu;
BLEService statusService = BLEService(0x1800);  // Generic Access
BLECharacteristic statusChar = BLECharacteristic(0x2A00);

// 连接状态 LED
void connection_callback(uint16_t conn_handle) {
    Serial.println("Client connected - DFU ready");
    digitalWrite(LED_BUILTIN, LOW);  // 点亮 LED
}

void disconnect_callback(uint16_t conn_handle, uint8_t reason) {
    Serial.println("Client disconnected");
    digitalWrite(LED_BUILTIN, HIGH);  // 熄灭 LED
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, HIGH);  // 初始熄灭

    Bluefruit.begin();
    Bluefruit.setName("XIAO-DFU-Status");
    Bluefruit.setTxPower(4);

    Bluefruit.Periph.setConnectCallback(connection_callback);
    Bluefruit.Periph.setDisconnectCallback(disconnect_callback);

    // DFU 服务
    bledfu.begin();

    // 状态服务
    statusService.begin();
    statusChar.setProperties(CHR_PROPS_READ);
    statusChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    statusChar.setFixedLen(1);
    statusChar.begin();
    statusChar.write8(0x01);  // 状态：就绪

    Bluefruit.Advertising.addName();
    Bluefruit.Advertising.addService(bledfu);
    Bluefruit.Advertising.start(0);

    Serial.println("DFU Service with status notification ready");
}

void loop() {
    if (Bluefruit.connected()) {
        // 模拟状态更新
        static unsigned long lastBlink = 0;
        if (millis() - lastBlink > 1000) {
            digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
            lastBlink = millis();
        }
    }
    delay(10);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：Bootloader 版本
- **问题描述**：旧版 Bootloader 可能不支持某些 DFU 功能
- **解决方案**：确保 Bootloader 是最新版本

### 陷阱2：DFU 包格式
- **问题描述**：BLE DFU 需要特定的 `.zip` 包格式
- **解决方案**：使用 `adafruit-nrfutil` 工具生成 DFU 包

```bash
# 生成 DFU 包
adafruit-nrfutil dfu genpkg --dev-type 0x0052 --application firmware.hex dfu-package.zip
```

### 陷阱3：双击 RESET 时机
- **问题描述**：双击间隔不正确可能无法进入 DFU 模式
- **解决方案**：双击间隔约 500ms，观察 LED 变化确认

### 陷阱4：BLE 连接断开
- **问题描述**：DFU 过程中 BLE 连接断开导致更新失败
- **解决方案**：确保设备在更新过程中保持靠近，电量充足

### 陷阱5：固件签名
- **问题描述**：某些 Bootloader 需要签名固件
- **解决方案**：检查 Bootloader 配置，使用正确的签名工具

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| Adafruit nRF52 Bootloader 0.x | 基础 UF2 + BLE DFU |
| Adafruit nRF52 Bootloader 0.6+ | 增强的 DFU 功能 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- Adafruit 教程：[nRF52 Bootloader](https://learn.adafruit.com/introducing-the-adafruit-nrf52840-feather/dfu-bootloader)
- GitHub：[Adafruit_nRF52_Bootloader](https://github.com/adafruit/Adafruit_nRF52_Bootloader)
- nRF Connect App：[iOS](https://apps.apple.com/app/nrf-connect/id1054362403) / [Android](https://play.google.com/store/apps/details?id=no.nordicsemi.android.mcp)
- adafruit-nrfutil：[GitHub](https://github.com/adafruit/Adafruit_nRF52_nrfutil)
- Seeed Wiki：[XIAO nRF52840 DFU](https://wiki.seeedstudio.com/XIAO_BLE/)
