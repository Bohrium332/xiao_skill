# MG24 BLE 高级功能

## 适用范围

- **支持板型**：XIAO MG24 / MG24 Sense
- **框架版本**：Silicon Labs Arduino Core 2.x+
- **库依赖**：使用 ArduinoBLE 库或 Silicon Labs 内置 BLE 库

## 核心 API 速查表

### ArduinoBLE 库 API（推荐）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `BLE.begin()` | 无 | `int` | 初始化 BLE |
| `BLE.end()` | 无 | `void` | 关闭 BLE |
| `BLE.setLocalName(name)` | 名称 | `void` | 设置本地名称 |
| `BLE.setAdvertisedServiceUuid(uuid)` | UUID | `void` | 设置广播服务 UUID |
| `BLE.advertise()` | 无 | `void` | 开始广播 |
| `BLE.stopAdvertise()` | 无 | `void` | 停止广播 |
| `BLE.poll()` | 无 | `void` | 处理 BLE 事件 |
| `BLE.connected()` | 无 | `bool` | 检查是否已连接 |

### 服务和特征 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `BLEService(uuid)` | UUID | 构造函数 | 创建服务 |
| `BLE.addService(service)` | 服务 | `void` | 添加服务 |
| `BLEByteCharacteristic(uuid, properties)` | UUID, 属性 | 构造函数 | 创建字节特征 |
| `BLEIntCharacteristic(uuid, properties)` | UUID, 属性 | 构造函数 | 创建整数特征 |
| `BLEStringCharacteristic(uuid, properties, maxLen)` | UUID, 属性, 最大长度 | 构造函数 | 创建字符串特征 |
| `characteristic.setValue(value)` | 值 | `void` | 设置特征值 |
| `characteristic.writeValue(value)` | 值 | `void` | 写入特征值 |
| `characteristic.writeValue(value, len)` | 数据, 长度 | `void` | 写入字节数组 |
| `service.addCharacteristic(char)` | 特征 | `void` | 添加特征到服务 |

### 特征属性

| 属性 | 值 | 说明 |
|------|-----|------|
| `BLERead` | 0x01 | 可读 |
| `BLEWrite` | 0x02 | 可写 |
| `BLENotify` | 0x04 | 可通知 |
| `BLEIndicate` | 0x08 | 可指示 |
| `BLEWriteWithoutResponse` | 0x10 | 无响应写入 |

### 扫描 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `BLE.scan()` | 无 | `int` | 开始异步扫描 |
| `BLE.scanForName(name)` | 名称 | `int` | 扫描指定名称设备 |
| `BLE.scanForUuid(uuid)` | UUID | `int` | 扫描指定 UUID 设备 |
| `BLE.available()` | 无 | `bool` | 检查是否有扫描结果 |
| `BLE.available()` | 无 | `BLEDevice` | 获取扫描到的设备 |

## 最小示例代码

```cpp
/*
 * MG24 BLE Server 最小示例
 * 硬件: XIAO MG24
 * 功能: 创建 BLE 服务，提供可读写特征
 */

#include <ArduinoBLE.h>

// 自定义服务 UUID
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLEService myService(SERVICE_UUID);
BLEStringCharacteristic myCharacteristic(CHARACTERISTIC_UUID, BLERead | BLEWrite | BLENotify, 20);

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 初始化 BLE
    if (!BLE.begin()) {
        Serial.println("Starting BLE failed!");
        while (1);
    }

    // 设置设备名称
    BLE.setLocalName("XIAO-MG24");

    // 添加服务
    BLE.addService(myService);

    // 添加特征
    myService.addCharacteristic(myCharacteristic);

    // 设置广播服务 UUID
    BLE.setAdvertisedService(myService);

    // 设置初始值
    myCharacteristic.writeValue("Hello from MG24!");

    // 开始广播
    BLE.advertise();

    Serial.println("BLE Server started, advertising...");
}

void loop() {
    // 处理 BLE 事件
    BLEDevice central = BLE.central();

    if (central) {
        Serial.print("Connected to central: ");
        Serial.println(central.address());

        while (central.connected()) {
            // 主循环处理 BLE 事件
            BLE.poll();

            // 检查写入
            if (myCharacteristic.written()) {
                Serial.print("Received: ");
                Serial.println(myCharacteristic.value());
            }

            delay(100);
        }

        Serial.print("Disconnected from central: ");
        Serial.println(central.address());
    }

    delay(100);
}
```

## 典型应用场景

### 场景1：BLE LED 控制服务

**需求描述**：通过 BLE 控制板载 LED

**代码示例**：
```cpp
/*
 * MG24 BLE LED 控制
 * 硬件: XIAO MG24
 */

#include <ArduinoBLE.h>

#define LED_SERVICE_UUID      "19B10000-E8F2-537E-4F6C-D104768A1214"
#define LED_CHAR_UUID         "19B10001-E8F2-537E-4F6C-D104768A1214"

BLEService ledService(LED_SERVICE_UUID);
BLEByteCharacteristic ledCharacteristic(LED_CHAR_UUID, BLERead | BLEWrite);

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);

    if (!BLE.begin()) {
        Serial.println("Starting BLE failed!");
        while (1);
    }

    BLE.setLocalName("XIAO-LED");
    BLE.setAdvertisedService(ledService);
    ledService.addCharacteristic(ledCharacteristic);
    BLE.addService(ledService);

    ledCharacteristic.writeValue(0);

    BLE.advertise();
    Serial.println("BLE LED Control Service started");
}

void loop() {
    BLEDevice central = BLE.central();

    if (central) {
        Serial.print("Connected: ");
        Serial.println(central.address());

        while (central.connected()) {
            if (ledCharacteristic.written()) {
                byte value = ledCharacteristic.value();

                if (value == 1) {
                    digitalWrite(LED_BUILTIN, HIGH);
                    Serial.println("LED ON");
                } else if (value == 0) {
                    digitalWrite(LED_BUILTIN, LOW);
                    Serial.println("LED OFF");
                }
            }
            BLE.poll();
        }

        Serial.println("Disconnected");
    }
}
```

### 场景2：BLE 环境传感服务

**需求描述**：实现标准环境传感服务

**代码示例**：
```cpp
/*
 * MG24 BLE 环境传感服务
 * 硬件: XIAO MG24
 */

#include <ArduinoBLE.h>

// 标准 UUID
#define ENV_SERVICE_UUID    "181A"
#define TEMP_CHAR_UUID      "2A6E"
#define HUMIDITY_CHAR_UUID  "2A6F"

BLEService envService(ENV_SERVICE_UUID);
BLEIntCharacteristic tempChar(TEMP_CHAR_UUID, BLERead | BLENotify);
BLEIntCharacteristic humidityChar(HUMIDITY_CHAR_UUID, BLERead | BLENotify);

long previousMillis = 0;

void setup() {
    Serial.begin(115200);

    if (!BLE.begin()) {
        Serial.println("Starting BLE failed!");
        while (1);
    }

    BLE.setLocalName("XIAO-EnvSensor");
    BLE.setAdvertisedService(envService);

    envService.addCharacteristic(tempChar);
    envService.addCharacteristic(humidityChar);

    BLE.addService(envService);

    // 初始值
    tempChar.writeValue(0);
    humidityChar.writeValue(0);

    BLE.advertise();
    Serial.println("Environment Sensing Service started");
}

void loop() {
    BLEDevice central = BLE.central();

    if (central) {
        Serial.print("Connected: ");
        Serial.println(central.address());

        while (central.connected()) {
            long currentMillis = millis();

            // 每 2 秒更新一次
            if (currentMillis - previousMillis >= 2000) {
                previousMillis = currentMillis;

                // 模拟传感器数据（温度单位 0.01°C）
                int temperature = random(2000, 3000);
                int humidity = random(4000, 6000);

                tempChar.writeValue(temperature);
                humidityChar.writeValue(humidity);

                Serial.printf("Sent: T=%.2f°C, H=%.2f%%\n",
                             temperature / 100.0, humidity / 100.0);
            }

            BLE.poll();
        }

        Serial.println("Disconnected");
    }
}
```

### 场景3：BLE UART 服务

**需求描述**：实现 BLE 串口透传

**代码示例**：
```cpp
/*
 * MG24 BLE UART 服务
 * 硬件: XIAO MG24
 */

#include <ArduinoBLE.h>

// Nordic UART Service UUID
#define NUS_SERVICE_UUID     "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX_CHAR_UUID     "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_TX_CHAR_UUID     "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

BLEService nusService(NUS_SERVICE_UUID);
BLEStringCharacteristic rxChar(NUS_RX_CHAR_UUID, BLEWrite, 256);
BLEStringCharacteristic txChar(NUS_TX_CHAR_UUID, BLERead | BLENotify, 256);

void setup() {
    Serial.begin(115200);

    if (!BLE.begin()) {
        Serial.println("Starting BLE failed!");
        while (1);
    }

    BLE.setLocalName("XIAO-UART");
    BLE.setAdvertisedService(nusService);

    nusService.addCharacteristic(rxChar);
    nusService.addCharacteristic(txChar);

    BLE.addService(nusService);

    BLE.advertise();
    Serial.println("BLE UART Service started");
}

void loop() {
    BLEDevice central = BLE.central();

    if (central) {
        Serial.print("Connected: ");
        Serial.println(central.address());

        while (central.connected()) {
            // 处理接收的数据
            if (rxChar.written()) {
                String received = rxChar.value();
                Serial.print("Received: ");
                Serial.println(received);

                // 回显
                txChar.writeValue("Echo: " + received);
            }

            // 从串口读取并发送
            if (Serial.available()) {
                String input = Serial.readStringUntil('\n');
                txChar.writeValue(input);
            }

            BLE.poll();
        }

        Serial.println("Disconnected");
    }
}
```

### 场景4：BLE 扫描器

**需求描述**：扫描周围的 BLE 设备

**代码示例**：
```cpp
/*
 * MG24 BLE 扫描器
 * 硬件: XIAO MG24
 */

#include <ArduinoBLE.h>

void setup() {
    Serial.begin(115200);

    if (!BLE.begin()) {
        Serial.println("Starting BLE failed!");
        while (1);
    }

    Serial.println("BLE Scan started");
    Serial.println("Scanning...");
}

void loop() {
    // 开始扫描
    BLE.scan();

    // 检查扫描结果
    BLEDevice peripheral = BLE.available();

    if (peripheral) {
        Serial.println("------------- Device Found -------------");

        // MAC 地址
        Serial.print("Address: ");
        Serial.println(peripheral.address());

        // 本地名称
        Serial.print("Name: ");
        Serial.println(peripheral.localName());

        // RSSI
        Serial.print("RSSI: ");
        Serial.print(peripheral.rssi());
        Serial.println(" dBm");

        // 设备外观
        if (peripheral.hasAppearance()) {
            Serial.print("Appearance: 0x");
            Serial.println(peripheral.appearance(), HEX);
        }

        // 广播的服务 UUID
        if (peripheral.hasAdvertisedServiceUUID()) {
            Serial.print("Service UUID: ");
            Serial.println(peripheral.advertisedServiceUuid());
        }

        Serial.println("----------------------------------------");
    }

    delay(100);
}
```

### 场景5：多特征服务

**需求描述**：创建包含多个特征的服务

**代码示例**：
```cpp
/*
 * MG24 BLE 多特征服务
 * 硬件: XIAO MG24
 */

#include <ArduinoBLE.h>

#define MULTI_SERVICE_UUID   "A0000001-0000-1000-8000-00805F9B34FB"
#define DATA_CHAR_UUID       "A0000002-0000-1000-8000-00805F9B34FB"
#define CONFIG_CHAR_UUID     "A0000003-0000-1000-8000-00805F9B34FB"
#define STATUS_CHAR_UUID     "A0000004-0000-1000-8000-00805F9B34FB"

BLEService multiService(MULTI_SERVICE_UUID);
BLEIntCharacteristic dataChar(DATA_CHAR_UUID, BLERead | BLENotify);
BLEByteCharacteristic configChar(CONFIG_CHAR_UUID, BLERead | BLEWrite);
BLEByteCharacteristic statusChar(STATUS_CHAR_UUID, BLERead);

void setup() {
    Serial.begin(115200);

    if (!BLE.begin()) {
        Serial.println("Starting BLE failed!");
        while (1);
    }

    BLE.setLocalName("XIAO-MultiChar");
    BLE.setAdvertisedService(multiService);

    multiService.addCharacteristic(dataChar);
    multiService.addCharacteristic(configChar);
    multiService.addCharacteristic(statusChar);

    BLE.addService(multiService);

    // 初始值
    dataChar.writeValue(0);
    configChar.writeValue(0x01);  // 默认配置
    statusChar.writeValue(0x00);  // 状态：空闲

    BLE.advertise();
    Serial.println("Multi-characteristic Service started");
}

void loop() {
    BLEDevice central = BLE.central();

    if (central) {
        Serial.println("Connected");

        while (central.connected()) {
            // 检查配置变化
            if (configChar.written()) {
                byte config = configChar.value();
                Serial.print("Config changed: 0x");
                Serial.println(config, HEX);

                // 更新状态
                statusChar.writeValue(0x01);  // 状态：活跃
            }

            // 根据配置发送数据
            static unsigned long lastUpdate = 0;
            if (millis() - lastUpdate > 1000) {
                int data = random(0, 1000);
                dataChar.writeValue(data);
                lastUpdate = millis();
                Serial.println("Data sent: " + String(data));
            }

            BLE.poll();
        }

        Serial.println("Disconnected");
        statusChar.writeValue(0x00);  // 状态：空闲
    }
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：ArduinoBLE 库版本
- **问题描述**：不同版本的 ArduinoBLE 库 API 可能略有差异
- **解决方案**：使用 Silicon Labs Arduino Core 提供的版本

### 陷阱2：特征值长度限制
- **问题描述**：字符串特征的默认最大长度可能不够
- **解决方案**：在创建特征时指定足够大的最大长度

```cpp
// 256 字节最大长度
BLEStringCharacteristic myChar(UUID, BLERead | BLEWrite, 256);
```

### 陷阱3：必须调用 BLE.poll()
- **问题描述**：不调用 `BLE.poll()` 会导致事件无法处理
- **解决方案**：在主循环中定期调用 `BLE.poll()`

### 陷阱4：MTU 大小
- **问题描述**：默认 MTU 限制了单次传输的数据量
- **解决方案**：大数据需要分包传输

### 陷阱5：BLE 和 Thread/Matter 共存
- **问题描述**：MG24 同时支持多种无线协议，可能产生冲突
- **解决方案**：根据应用场景选择合适的协议栈

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| Silicon Labs Arduino 2.0.x | ArduinoBLE 基本功能 |
| Silicon Labs Arduino 2.2.0+ | 可能增加更多 BLE 特性 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- Silicon Labs Arduino：[GitHub](https://github.com/SiliconLabs/arduino)
- ArduinoBLE 文档：[Arduino Docs](https://docs.arduino.cc/libraries/arduinoble)
- Silicon Labs BLE：[Bluetooth SDK](https://docs.silabs.com/bluetooth/)
- Seeed Wiki：[XIAO MG24 Getting Started](https://wiki.seeedstudio.com/xiao_mg24_getting_started/)
