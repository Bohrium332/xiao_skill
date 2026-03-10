# ESP32 BLE 高级功能

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C5 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库（内置 BLE 库）

## 核心 API 速查表

### BLE Server（外设）API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `BLEDevice::init(name)` | 设备名称 | `void` | 初始化 BLE 设备 |
| `BLEDevice::createServer()` | 无 | `BLEServer*` | 创建 BLE 服务器 |
| `BLEServer::createService(uuid)` | UUID | `BLEService*` | 创建服务 |
| `BLEService::createCharacteristic(uuid, properties)` | UUID, 属性 | `BLECharacteristic*` | 创建特征 |
| `BLECharacteristic::setValue(value)` | 值 | `void` | 设置特征值 |
| `BLECharacteristic::notify()` | 无 | `void` | 发送通知 |
| `BLEServer::getAdvertising()` | 无 | `BLEAdvertising*` | 获取广播对象 |
| `BLEAdvertising::start()` | 无 | `void` | 开始广播 |

### BLE Client（中心）API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `BLEDevice::getScan()` | 无 | `BLEScan*` | 获取扫描对象 |
| `BLEScan::start(duration, callback)` | 时长, 回调 | `void` | 开始扫描 |
| `BLEClient::connect(address)` | 地址 | `bool` | 连接到设备 |
| `BLEClient::getService(uuid)` | UUID | `BLERemoteService*` | 获取服务 |
| `BLERemoteService::getCharacteristic(uuid)` | UUID | `BLERemoteCharacteristic*` | 获取特征 |
| `BLERemoteCharacteristic::readValue()` | 无 | `std::string` | 读取特征值 |
| `BLERemoteCharacteristic::writeValue(value, response)` | 值, 响应 | `void` | 写入特征值 |

### 特征属性

| 属性 | 值 | 说明 |
|------|-----|------|
| `BLECharacteristic::PROPERTY_READ` | 0x02 | 可读 |
| `BLECharacteristic::PROPERTY_WRITE` | 0x08 | 可写 |
| `BLECharacteristic::PROPERTY_NOTIFY` | 0x10 | 可通知 |
| `BLECharacteristic::PROPERTY_INDICATE` | 0x20 | 可指示 |
| `BLECharacteristic::PROPERTY_WRITE_NR` | 0x04 | 无响应写入 |

## 最小示例代码

### BLE Server（外设）示例

```cpp
/*
 * ESP32 BLE Server 最小示例
 * 硬件: XIAO ESP32S3
 * 功能: 创建 BLE 服务，提供可读写的特征
 */

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

// 自定义服务 UUID
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLEServer* pServer = NULL;
BLECharacteristic* pCharacteristic = NULL;
bool deviceConnected = false;

// 连接回调类
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
        Serial.println("Client connected");
    };
    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
        Serial.println("Client disconnected");
    }
};

void setup() {
    Serial.begin(115200);

    // 初始化 BLE
    BLEDevice::init("XIAO-ESP32S3");

    // 创建服务器
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    // 创建服务
    BLEService *pService = pServer->createService(SERVICE_UUID);

    // 创建特征
    pCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );

    // 设置初始值
    pCharacteristic->setValue("Hello from XIAO ESP32S3");
    pService->start();

    // 开始广播
    BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SERVICE_UUID);
    pAdvertising->setScanResponse(false);
    pAdvertising->setMinPreferred(0x0);
    BLEDevice::startAdvertising();

    Serial.println("BLE Server started, waiting for client...");
}

void loop() {
    if (deviceConnected) {
        // 发送通知
        String value = "Time: " + String(millis());
        pCharacteristic->setValue(value.c_str());
        pCharacteristic->notify();
        delay(1000);
    }
}
```

## 典型应用场景

### 场景1：BLE 数据采集服务

**需求描述**：创建传感器数据采集 BLE 服务，支持通知

**代码示例**：
```cpp
/*
 * BLE 传感器数据服务
 * 硬件: XIAO ESP32S3
 */

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

// 服务和特征 UUID
#define SENSOR_SERVICE_UUID      "181A"  // Environmental Sensing Service
#define TEMPERATURE_CHAR_UUID    "2A6E"  // Temperature
#define HUMIDITY_CHAR_UUID       "2A6F"  // Humidity

BLEServer* pServer = NULL;
BLECharacteristic* pTempCharacteristic = NULL;
BLECharacteristic* pHumCharacteristic = NULL;
bool deviceConnected = false;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
        deviceConnected = true;
    };
    void onDisconnect(BLEServer* pServer) {
        deviceConnected = false;
    }
};

void setup() {
    Serial.begin(115200);

    BLEDevice::init("XIAO-Sensor");
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    BLEService* pService = pServer->createService(SENSOR_SERVICE_UUID);

    // 温度特征
    pTempCharacteristic = pService->createCharacteristic(
        TEMPERATURE_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pTempCharacteristic->addDescriptor(new BLE2902());

    // 湿度特征
    pHumCharacteristic = pService->createCharacteristic(
        HUMIDITY_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pHumCharacteristic->addDescriptor(new BLE2902());

    pService->start();

    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(SENSOR_SERVICE_UUID);
    pAdvertising->setScanResponse(false);
    BLEDevice::startAdvertising();

    Serial.println("BLE Sensor Service started");
}

void loop() {
    if (deviceConnected) {
        // 模拟传感器数据
        int16_t temperature = random(200, 300);  // 20.0 - 30.0°C
        int16_t humidity = random(400, 600);     // 40% - 60%

        // 发送温度
        pTempCharacteristic->setValue((uint8_t*)&temperature, 2);
        pTempCharacteristic->notify();

        // 发送湿度
        pHumCharacteristic->setValue((uint8_t*)&humidity, 2);
        pHumCharacteristic->notify();

        Serial.printf("Sent: T=%d, H=%d\n", temperature, humidity);
    }
    delay(2000);
}
```

### 场景2：BLE 客户端扫描和连接

**需求描述**：扫描并连接 BLE 外设设备

**代码示例**：
```cpp
/*
 * BLE 客户端扫描示例
 * 硬件: XIAO ESP32S3
 */

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

int scanTime = 5; // 秒
BLEScan* pBLEScan;

// 扫描回调类
class MyAdvertisedDeviceCallbacks: public BLEAdvertisedDeviceCallbacks {
    void onResult(BLEAdvertisedDevice advertisedDevice) {
        Serial.printf("Advertised Device: %s \n", advertisedDevice.toString().c_str());
    }
};

void setup() {
    Serial.begin(115200);
    Serial.println("Scanning...");

    BLEDevice::init("");
    pBLEScan = BLEDevice::getScan();
    pBLEScan->setAdvertisedDeviceCallbacks(new MyAdvertisedDeviceCallbacks());
    pBLEScan->setActiveScan(true);
    pBLEScan->setInterval(100);
    pBLEScan->setWindow(99);
}

void loop() {
    BLEScanResults foundDevices = pBLEScan->start(scanTime, false);
    Serial.print("Devices found: ");
    Serial.println(foundDevices.getCount());
    Serial.println("Scan done!");
    pBLEScan->clearResults();
    delay(5000);
}
```

### 场景3：BLE 写入控制 LED

**需求描述**：通过 BLE 写入控制板载 LED

**代码示例**：
```cpp
/*
 * BLE LED 控制服务
 * 硬件: XIAO ESP32S3
 */

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

#define SERVICE_UUID           "19B10000-E8F2-537E-4F6C-D104768A1214"
#define CHARACTERISTIC_UUID    "19B10001-E8F2-537E-4F6C-D104768A1214"

BLECharacteristic *pCharacteristic;

// 写入回调类
class MyCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pCharacteristic) {
        String value = pCharacteristic->getValue().c_str();

        if (value.length() > 0) {
            Serial.println("*********");
            Serial.print("New value: ");

            for (int i = 0; i < value.length(); i++) {
                Serial.print(value[i]);
            }
            Serial.println();
            Serial.println("*********");

            // 控制 LED
            if (value == "1" || value == "ON") {
                digitalWrite(LED_BUILTIN, HIGH);
                Serial.println("LED ON");
            } else if (value == "0" || value == "OFF") {
                digitalWrite(LED_BUILTIN, LOW);
                Serial.println("LED OFF");
            }
        }
    }
};

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    BLEDevice::init("XIAO-LED-Control");
    BLEServer *pServer = BLEDevice::createServer();

    BLEService *pService = pServer->createService(SERVICE_UUID);

    pCharacteristic = pService->createCharacteristic(
        CHARACTERISTIC_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE
    );

    pCharacteristic->setCallbacks(new MyCallbacks());
    pCharacteristic->setValue("LED OFF");
    pService->start();

    BLEAdvertising *pAdvertising = pServer->getAdvertising();
    pAdvertising->start();

    Serial.println("BLE LED Control Service started");
    Serial.println("Use a BLE app to connect and write '1' or 'ON' to turn on LED");
}

void loop() {
    delay(2000);
}
```

### 场景4：BLE 多服务

**需求描述**：创建包含多个服务的 BLE 外设

**代码示例**：
```cpp
/*
 * BLE 多服务示例
 * 硬件: XIAO ESP32S3
 */

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>
#include <BLE2902.h>

// 服务 UUID
#define BATTERY_SERVICE_UUID    "180F"
#define DEVICE_INFO_SERVICE_UUID "180A"
#define CUSTOM_SERVICE_UUID     "4fafc201-1fb5-459e-8fcc-c5c9c331914b"

// 特征 UUID
#define BATTERY_LEVEL_UUID      "2A19"
#define MANUFACTURER_UUID       "2A29"
#define CUSTOM_CHAR_UUID        "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLEServer* pServer = NULL;
BLECharacteristic* pBatteryCharacteristic = NULL;
BLECharacteristic* pCustomCharacteristic = NULL;
bool deviceConnected = false;

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) { deviceConnected = true; };
    void onDisconnect(BLEServer* pServer) { deviceConnected = false; }
};

void setup() {
    Serial.begin(115200);

    BLEDevice::init("XIAO-MultiService");
    pServer = BLEDevice::createServer();
    pServer->setCallbacks(new MyServerCallbacks());

    // 电池服务
    BLEService* pBatteryService = pServer->createService(BATTERY_SERVICE_UUID);
    pBatteryCharacteristic = pBatteryService->createCharacteristic(
        BATTERY_LEVEL_UUID,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
    );
    pBatteryCharacteristic->addDescriptor(new BLE2902());
    uint8_t batteryLevel = 85;
    pBatteryCharacteristic->setValue(&batteryLevel, 1);
    pBatteryService->start();

    // 设备信息服务
    BLEService* pDeviceInfoService = pServer->createService(DEVICE_INFO_SERVICE_UUID);
    BLECharacteristic* pManufacturerChar = pDeviceInfoService->createCharacteristic(
        MANUFACTURER_UUID,
        BLECharacteristic::PROPERTY_READ
    );
    pManufacturerChar->setValue("Seeed Studio");
    pDeviceInfoService->start();

    // 自定义服务
    BLEService* pCustomService = pServer->createService(CUSTOM_SERVICE_UUID);
    pCustomCharacteristic = pCustomService->createCharacteristic(
        CUSTOM_CHAR_UUID,
        BLECharacteristic::PROPERTY_READ |
        BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_NOTIFY
    );
    pCustomCharacteristic->addDescriptor(new BLE2902());
    pCustomCharacteristic->setValue("Custom Data");
    pCustomService->start();

    // 开始广播
    BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
    pAdvertising->addServiceUUID(BATTERY_SERVICE_UUID);
    pAdvertising->addServiceUUID(DEVICE_INFO_SERVICE_UUID);
    pAdvertising->addServiceUUID(CUSTOM_SERVICE_UUID);
    BLEDevice::startAdvertising();

    Serial.println("Multi-service BLE started");
}

void loop() {
    if (deviceConnected) {
        // 更新电池电量
        static uint8_t battery = 100;
        battery = (battery > 20) ? battery - 1 : 100;
        pBatteryCharacteristic->setValue(&battery, 1);
        pBatteryCharacteristic->notify();

        // 更新自定义数据
        String data = "Millis: " + String(millis());
        pCustomCharacteristic->setValue(data.c_str());
        pCustomCharacteristic->notify();
    }
    delay(5000);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：BLE 连接参数
- **问题描述**：默认连接参数可能不适合所有应用
- **解决方案**：根据应用调整连接间隔和超时参数

### 陷阱2：MTU 大小限制
- **问题描述**：默认 MTU 为 23 字节（实际数据 20 字节）
- **解决方案**：通过 `BLEDevice::setMTU()` 或客户端请求更大的 MTU

```cpp
// 在 Server 端
BLEDevice::setMTU(517);  // ESP32 支持最大 517 字节
```

### 陷阱3：通知数据大小
- **问题描述**：通知数据超过 MTU 限制会被截断
- **解决方案**：分批发送大数据

### 陷阱4：功耗管理
- **问题描述**：BLE 持续广播会消耗较多电量
- **解决方案**：设置合适的广播间隔，或在不需要时停止广播

```cpp
pAdvertising->setMinInterval(100);  // 100ms
pAdvertising->setMaxInterval(1000); // 1000ms
```

### 陷阱5：BLE 和 WiFi 共存
- **问题描述**：同时使用 BLE 和 WiFi 可能影响性能
- **解决方案**：合理安排两者的使用时间，或降低使用频率

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | 标准 BLE API |
| 3.0.x | 部分内部实现可能有变化，API 基本兼容 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- 官方示例：[arduino-esp32 BLE examples](https://github.com/espressif/arduino-esp32/tree/master/libraries/BLE/examples)
- 教程：[Random Nerd Tutorials - ESP32 BLE](https://randomnerdtutorials.com/esp32-bluetooth-low-energy-ble-arduino-ide/)
- BLE 标准：[Bluetooth SIG Specifications](https://www.bluetooth.com/specifications/)
