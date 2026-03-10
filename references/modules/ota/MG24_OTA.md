# MG24 OTA 固件升级

## 适用范围

- **支持板型**：XIAO MG24 / MG24 Sense
- **框架版本**：Silicon Labs Arduino Core 2.x+
- **库依赖**：依赖 Gecko Bootloader 和 OTA 库

## 核心 API 速查表

### Gecko Bootloader OTA API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `bootloader_init()` | 无 | `int` | 初始化 Bootloader |
| `bootloader_verifyImage(address, result)` | 地址, 结果 | `int` | 验证固件镜像 |
| `bootloader_setImageToBootAtStartup(address)` | 地址 | `int` | 设置启动镜像 |
| `bootloader_rebootAndInstall()` | 无 | `void` | 重启并安装新固件 |

### Silicon Labs OTA 相关

| 概念 | 说明 |
|------|------|
| **GBL 文件** | Gecko Bootloader 格式的固件包 |
| **OTA Storage** | 内部 Flash / 外部 Flash |
| **Bootloader** | Gecko Bootloader（需预烧录） |

*(⚠️ 维护注记：MG24 的 OTA 主要依赖 Silicon Labs Gecko Bootloader，具体实现可能因 Bootloader 配置而异)*

## 最小示例代码

### 基础 OTA 支持

```cpp
/*
 * MG24 OTA 基础示例
 * 硬件: XIAO MG24
 * 功能: 演示 OTA 更新基础框架
 */

#include <Arduino.h>

#define FIRMWARE_VERSION "1.0.0"

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n=== MG24 OTA Example ===");
    Serial.println("Firmware Version: " + String(FIRMWARE_VERSION));
    Serial.println("Build Date: " + String(__DATE__ " " __TIME__));
    Serial.println("========================\n");

    Serial.println("OTA Update Methods:");
    Serial.println("1. SWD/J-Link: Use Simplicity Studio or OpenOCD");
    Serial.println("2. USB: Use bootloader mode");
    Serial.println("3. OTA: Via Bluetooth (requires Gecko Bootloader)");
    Serial.println("");
}

void loop() {
    // 主程序逻辑
    Serial.println("Running firmware v" + String(FIRMWARE_VERSION));
    delay(5000);
}
```

### BLE OTA 服务（使用 ArduinoBLE）

```cpp
/*
 * MG24 BLE OTA 示例
 * 硬件: XIAO MG24
 * 功能: 通过 BLE 接收固件并更新
 *
 * 注意：此示例演示概念，实际 OTA 需要配合 Gecko Bootloader
 */

#include <ArduinoBLE.h>

// OTA 服务 UUID（自定义）
#define OTA_SERVICE_UUID     "0000FE00-0000-1000-8000-00805F9B34FB"
#define OTA_DATA_CHAR_UUID   "0000FE01-0000-1000-8000-00805F9B34FB"
#define OTA_CONTROL_CHAR_UUID "0000FE02-0000-1000-8000-00805F9B34FB"

#define FIRMWARE_VERSION "1.0.0"

BLEService otaService(OTA_SERVICE_UUID);
BLEByteCharacteristic otaControlChar(OTA_CONTROL_CHAR_UUID, BLERead | BLEWrite);
BLECharacteristic otaDataChar(OTA_DATA_CHAR_UUID, BLEWriteWithoutResponse, 256);

// OTA 状态
enum OTAState {
    OTA_IDLE,
    OTA_RECEIVING,
    OTA_COMPLETE,
    OTA_ERROR
};

OTAState otaState = OTA_IDLE;
uint32_t receivedBytes = 0;

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n=== MG24 BLE OTA ===");
    Serial.println("Firmware: v" + String(FIRMWARE_VERSION));

    if (!BLE.begin()) {
        Serial.println("BLE init failed!");
        while (1);
    }

    BLE.setLocalName("XIAO-MG24-OTA");
    BLE.setAdvertisedService(otaService);

    otaService.addCharacteristic(otaControlChar);
    otaService.addCharacteristic(otaDataChar);

    BLE.addService(otaService);

    otaControlChar.writeValue(OTA_IDLE);

    BLE.advertise();

    Serial.println("BLE OTA Service started");
    Serial.println("Waiting for connection...");
}

void loop() {
    BLEDevice central = BLE.central();

    if (central) {
        Serial.print("Connected: ");
        Serial.println(central.address());

        while (central.connected()) {
            BLE.poll();

            // 处理控制命令
            if (otaControlChar.written()) {
                byte cmd = otaControlChar.value();

                switch (cmd) {
                    case 0x01:  // 开始 OTA
                        otaState = OTA_RECEIVING;
                        receivedBytes = 0;
                        Serial.println("OTA started");
                        break;
                    case 0x02:  // 结束 OTA
                        if (otaState == OTA_RECEIVING) {
                            otaState = OTA_COMPLETE;
                            Serial.println("OTA complete");
                            Serial.println("Total bytes: " + String(receivedBytes));
                            // 实际应用中：触发 Bootloader 更新
                        }
                        break;
                    case 0x03:  // 取消 OTA
                        otaState = OTA_IDLE;
                        Serial.println("OTA cancelled");
                        break;
                }
            }

            // 处理数据
            if (otaState == OTA_RECEIVING && otaDataChar.written()) {
                int len = otaDataChar.valueLength();
                const uint8_t* data = otaDataChar.value();
                receivedBytes += len;

                // 实际应用中：将数据写入 Flash
                // bootloader_writeFlash(address, data, len);

                if (receivedBytes % 4096 == 0) {
                    Serial.println("Received: " + String(receivedBytes) + " bytes");
                }
            }

            delay(1);
        }

        Serial.println("Disconnected");
        otaState = OTA_IDLE;
    }
}
```

## 典型应用场景

### 场景1：版本信息服务

**需求描述**：提供固件版本信息供客户端检查更新

**代码示例**：
```cpp
/*
 * MG24 版本信息服务
 * 硬件: XIAO MG24
 */

#include <ArduinoBLE.h>

#define DEVICE_INFO_SERVICE_UUID "180A"
#define FIRMWARE_REV_UUID        "2A26"
#define MANUFACTURER_UUID        "2A29"
#define MODEL_UUID               "2A24"

#define FIRMWARE_VERSION "1.0.0"
#define MANUFACTURER_NAME "Seeed Studio"
#define MODEL_NAME "XIAO MG24"

BLEService deviceInfoService(DEVICE_INFO_SERVICE_UUID);
BLEStringCharacteristic firmwareRevChar(FIRMWARE_REV_UUID, BLERead, 16);
BLEStringCharacteristic manufacturerChar(MANUFACTURER_UUID, BLERead, 32);
BLEStringCharacteristic modelChar(MODEL_UUID, BLERead, 32);

void setup() {
    Serial.begin(115200);

    if (!BLE.begin()) {
        Serial.println("BLE init failed!");
        while (1);
    }

    BLE.setLocalName("XIAO-MG24");

    // Device Information Service
    BLE.setAdvertisedService(deviceInfoService);

    firmwareRevChar.writeValue(FIRMWARE_VERSION);
    manufacturerChar.writeValue(MANUFACTURER_NAME);
    modelChar.writeValue(MODEL_NAME);

    deviceInfoService.addCharacteristic(firmwareRevChar);
    deviceInfoService.addCharacteristic(manufacturerChar);
    deviceInfoService.addCharacteristic(modelChar);

    BLE.addService(deviceInfoService);

    BLE.advertise();

    Serial.println("Device Information Service started");
    Serial.println("Firmware: " + String(FIRMWARE_VERSION));
}

void loop() {
    BLEDevice central = BLE.central();

    if (central) {
        Serial.print("Connected: ");
        Serial.println(central.address());
        while (central.connected()) {
            BLE.poll();
            delay(10);
        }
        Serial.println("Disconnected");
    }
}
```

### 场景2：OTA 状态通知

**需求描述**：在 OTA 过程中向客户端报告进度

**代码示例**：
```cpp
/*
 * MG24 OTA 进度通知
 * 硬件: XIAO MG24
 */

#include <ArduinoBLE.h>

#define OTA_SERVICE_UUID     "0000FE00-0000-1000-8000-00805F9B34FB"
#define OTA_STATUS_CHAR_UUID "0000FE03-0000-1000-8000-00805F9B34FB"
#define OTA_DATA_CHAR_UUID   "0000FE01-0000-1000-8000-00805F9B34FB"

BLEService otaService(OTA_SERVICE_UUID);
BLECharacteristic otaStatusChar(OTA_STATUS_CHAR_UUID, BLERead | BLENotify, 8);
BLECharacteristic otaDataChar(OTA_DATA_CHAR_UUID, BLEWrite, 256);

// 状态结构
struct OTAStatus {
    uint8_t state;      // 0=空闲, 1=接收中, 2=验证中, 3=完成, 4=错误
    uint8_t progress;   // 0-100
    uint16_t error;     // 错误码
    uint32_t totalSize; // 总大小
};

OTAStatus otaStatus = {0, 0, 0, 0};

void sendStatus() {
    otaStatusChar.writeValue((uint8_t*)&otaStatus, sizeof(otaStatus));
}

void setup() {
    Serial.begin(115200);

    if (!BLE.begin()) {
        Serial.println("BLE init failed!");
        while (1);
    }

    BLE.setLocalName("XIAO-MG24-OTA");
    BLE.setAdvertisedService(otaService);

    otaService.addCharacteristic(otaStatusChar);
    otaService.addCharacteristic(otaDataChar);

    BLE.addService(otaService);

    sendStatus();
    BLE.advertise();

    Serial.println("OTA Service with status notification started");
}

void loop() {
    BLEDevice central = BLE.central();

    if (central) {
        Serial.println("Connected");

        while (central.connected()) {
            BLE.poll();

            if (otaDataChar.written()) {
                int len = otaDataChar.valueLength();
                otaStatus.totalSize += len;
                otaStatus.state = 1;  // 接收中
                otaStatus.progress = min(100, (int)(otaStatus.totalSize / 1024));  // 简化进度计算

                sendStatus();

                if (otaStatus.totalSize % 10240 == 0) {
                    Serial.println("Progress: " + String(otaStatus.progress) + "%");
                }
            }

            delay(1);
        }

        Serial.println("Disconnected");
        otaStatus.state = 0;
        otaStatus.progress = 0;
        otaStatus.totalSize = 0;
        sendStatus();
    }
}
```

### 场景3：串口触发 Bootloader

**需求描述**：通过串口命令触发进入 Bootloader 模式

**代码示例**：
```cpp
/*
 * MG24 串口触发 Bootloader
 * 硬件: XIAO MG24
 */

#define FIRMWARE_VERSION "1.0.0"

void enterBootloader() {
    Serial.println("Entering bootloader mode...");
    delay(100);

    // MG24 进入 Bootloader 的方法
    // 方法1：设置复位原因并重启
    // RMU->CMD = RMU_CMD_RCCLR;

    // 方法2：直接跳转到 Bootloader
    // 这需要知道 Bootloader 的地址，通常由 Silicon Labs 工具链配置

    // 实际应用中，请参考 Silicon Labs 文档
    // 这里仅作为示例
    NVIC_SystemReset();
}

void printHelp() {
    Serial.println("\n=== MG24 Bootloader Commands ===");
    Serial.println("help     - Show this help");
    Serial.println("version  - Show firmware version");
    Serial.println("bootloader - Enter bootloader mode");
    Serial.println("reset    - Reset device");
    Serial.println("================================\n");
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("\n=== MG24 Firmware ===");
    Serial.println("Version: " + String(FIRMWARE_VERSION));
    printHelp();
}

void loop() {
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();
        cmd.toLowerCase();

        if (cmd == "help") {
            printHelp();
        } else if (cmd == "version") {
            Serial.println("Firmware Version: " + String(FIRMWARE_VERSION));
        } else if (cmd == "bootloader" || cmd == "dfu") {
            enterBootloader();
        } else if (cmd == "reset") {
            Serial.println("Resetting...");
            NVIC_SystemReset();
        } else if (cmd.length() > 0) {
            Serial.println("Unknown command: " + cmd);
            Serial.println("Type 'help' for available commands");
        }
    }

    delay(10);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：需要 Gecko Bootloader
- **问题描述**：OTA 功能依赖于预烧录的 Gecko Bootloader
- **解决方案**：确保 Bootloader 已正确烧录到设备

### 陷阱2：GBL 文件格式
- **问题描述**：OTA 更新需要 GBL 格式的固件包
- **解决方案**：使用 Simplicity Studio 或 `commander` 工具生成 GBL 文件

```bash
# 使用 Simplicity Studio Commander 生成 GBL
commander gbl create firmware.gbl --app firmware.hex
```

### 陷阱3：Flash 空间分配
- **问题描述**：OTA 需要额外的 Flash 空间存储新固件
- **解决方案**：确保 Bootloader 配置了正确的 OTA 存储区域

### 陷阱4：电源稳定性
- **问题描述**：OTA 过程中断电可能导致设备变砖
- **解决方案**：确保更新过程中电源稳定，使用双 bank 更新

### 陷阱5：Matter OTA
- **问题描述**：MG24 支持 Matter，Matter OTA 与 BLE OTA 不同
- **解决方案**：根据应用选择正确的 OTA 方案

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| Silicon Labs Arduino 2.0.x | 基础 OTA 支持 |
| Silicon Labs Arduino 2.2.0+ | 可能增强 OTA 功能 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- Silicon Labs 文档：[Gecko Bootloader](https://docs.silabs.com/gecko-bootloader/)
- Silicon Labs 文档：[Bluetooth OTA](https://docs.silabs.com/bluetooth/)
- GitHub：[Silicon Labs Arduino](https://github.com/SiliconLabs/arduino)
- Seeed Wiki：[XIAO MG24 Getting Started](https://wiki.seeedstudio.com/xiao_mg24_getting_started/)
- Silicon Labs：[Matter OTA](https://docs.silabs.com/matter/)
