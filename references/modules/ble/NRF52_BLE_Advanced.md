# nRF52 BLE 高级功能

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense / nRF54L15
- **框架版本**：Seeed nRF52 Boards / Adafruit nRF52 Arduino
- **库依赖**：无需额外库（内置 Bluefruit 库）

## 核心 API 速查表

### Bluefruit 初始化 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Bluefruit.begin()` | 无 | `bool` | 初始化 BLE 栈 |
| `Bluefruit.setName(name)` | 名称字符串 | `void` | 设置设备名称 |
| `Bluefruit.setTxPower(power)` | 功率值 | `void` | 设置发射功率 |
| `Bluefruit.setAppearance(appearance)` | 外观值 | `void` | 设置设备外观 |

### 广播 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Bluefruit.Advertising.addName()` | 无 | `void` | 添加名称到广播数据 |
| `Bluefruit.Advertising.addService(service)` | 服务 | `void` | 添加服务 UUID 到广播 |
| `Bluefruit.Advertising.addFlags(flags)` | 标志 | `void` | 添加广播标志 |
| `Bluefruit.Advertising.setInterval(min, max)` | 最小, 最大间隔 | `void` | 设置广播间隔 |
| `Bluefruit.Advertising.setFastTimeout(seconds)` | 秒数 | `void` | 设置快速广播超时 |
| `Bluefruit.Advertising.start(timeout)` | 超时（0=永远） | `void` | 开始广播 |
| `Bluefruit.Advertising.stop()` | 无 | `void` | 停止广播 |

### 连接 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Bluefruit.connected()` | 无 | `bool` | 检查是否已连接 |
| `Bluefruit.connHandle()` | 无 | `uint16_t` | 获取连接句柄 |
| `Bluefruit.disconnect(handle)` | 连接句柄 | `bool` | 断开连接 |
| `Bluefruit.setConnInterval(min, max)` | 最小, 最大间隔 | `void` | 设置连接间隔 |

### 服务和特征 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `BLEService(uuid)` | UUID | 构造函数 | 创建服务 |
| `BLEService.begin()` | 无 | `err_t` | 启动服务 |
| `BLECharacteristic(uuid, properties, maxLen)` | UUID, 属性, 最大长度 | 构造函数 | 创建特征 |
| `BLECharacteristic.begin()` | 无 | `err_t` | 启动特征 |
| `BLECharacteristic.write(data, len)` | 数据, 长度 | `err_t` | 写入数据 |
| `BLECharacteristic.write32(value)` | 32位值 | `err_t` | 写入32位整数 |
| `BLECharacteristic.notify(data, len)` | 数据, 长度 | `err_t` | 发送通知 |
| `BLECharacteristic.notify32(value)` | 32位值 | `err_t` | 通知32位整数 |

### 特征属性

| 属性 | 值 | 说明 |
|------|-----|------|
| `CHR_PROPS_READ` | 0x02 | 可读 |
| `CHR_PROPS_WRITE` | 0x08 | 可写 |
| `CHR_PROPS_NOTIFY` | 0x10 | 可通知 |
| `CHR_PROPS_INDICATE` | 0x20 | 可指示 |
| `CHR_PROPS_WRITE_WO_RESP` | 0x04 | 无响应写入 |

### 扫描 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Bluefruit.Scanner.setInterval(interval, window)` | 间隔, 窗口 | `void` | 设置扫描参数 |
| `Bluefruit.Scanner.setRxCallback(callback)` | 回调函数 | `void` | 设置扫描回调 |
| `Bluefruit.Scanner.start(timeout)` | 超时 | `void` | 开始扫描 |
| `Bluefruit.Scanner.stop()` | 无 | `void` | 停止扫描 |

## 最小示例代码

```cpp
/*
 * nRF52 BLE Server 最小示例
 * 硬件: XIAO nRF52840
 * 功能: 创建 BLE 服务，提供可读写特征
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

// 自定义服务 UUID
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define CHARACTERISTIC_UUID "beb5483e-36e1-4688-b7f5-ea07361b26a8"

BLEService service = BLEService(SERVICE_UUID);
BLECharacteristic characteristic = BLECharacteristic(CHARACTERISTIC_UUID);

// 连接回调
void connect_callback(uint16_t conn_handle) {
    Serial.println("Client connected");
}

void disconnect_callback(uint16_t conn_handle, uint8_t reason) {
    Serial.println("Client disconnected");
}

void setup() {
    Serial.begin(115200);

    // 初始化 Bluefruit
    Bluefruit.begin();
    Bluefruit.setName("XIAO-nRF52");
    Bluefruit.setTxPower(4);  // +4dBm

    // 设置连接回调
    Bluefruit.Periph.setConnectCallback(connect_callback);
    Bluefruit.Periph.setDisconnectCallback(disconnect_callback);

    // 配置服务
    service.begin();

    // 配置特征
    characteristic.setProperties(CHR_PROPS_READ | CHR_PROPS_WRITE | CHR_PROPS_NOTIFY);
    characteristic.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    characteristic.setFixedLen(20);
    characteristic.begin();
    characteristic.write("Hello from nRF52!");

    // 配置广播
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addTxPower();
    Bluefruit.Advertising.addService(service);
    Bluefruit.Advertising.addName();

    // 设置广播间隔
    Bluefruit.Advertising.setInterval(32, 244);  // 20ms - 152.5ms
    Bluefruit.Advertising.setFastTimeout(30);    // 30秒快速广播

    // 开始广播
    Bluefruit.Advertising.start(0);  // 0 = 永远广播

    Serial.println("BLE Server started, advertising...");
}

void loop() {
    if (Bluefruit.connected()) {
        // 发送通知
        static uint32_t counter = 0;
        counter++;
        characteristic.notify32(counter);
        Serial.println("Sent: " + String(counter));
        delay(1000);
    } else {
        delay(100);
    }
}
```

## 典型应用场景

### 场景1：BLE UART 服务

**需求描述**：实现 BLE UART 透传服务

**代码示例**：
```cpp
/*
 * nRF52 BLE UART 示例
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

// BLE UART 服务 UUID (Nordic NUS)
#define BLE_UART_SERVICE_UUID     "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_UART_RX_CHAR_UUID     "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_UART_TX_CHAR_UUID     "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

BLEService uartService = BLEService(BLE_UART_SERVICE_UUID);
BLECharacteristic rxChar = BLECharacteristic(BLE_UART_RX_CHAR_UUID);
BLECharacteristic txChar = BLECharacteristic(BLE_UART_TX_CHAR_UUID);

// 写入回调
void rx_write_callback(uint16_t conn_handle, BLECharacteristic* chr, uint8_t* data, uint16_t len) {
    Serial.print("Received: ");
    Serial.write(data, len);
    Serial.println();

    // 回显
    txChar.notify(data, len);
}

void setup() {
    Serial.begin(115200);

    Bluefruit.begin();
    Bluefruit.setName("XIAO-UART");

    // 配置 UART 服务
    uartService.begin();

    // RX 特征（接收）
    rxChar.setProperties(CHR_PROPS_WRITE | CHR_PROPS_WRITE_WO_RESP);
    rxChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    rxChar.setWriteCallback(rx_write_callback);
    rxChar.begin();

    // TX 特征（发送/通知）
    txChar.setProperties(CHR_PROPS_NOTIFY);
    txChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    txChar.begin();

    // 广播
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addTxPower();
    Bluefruit.Advertising.addService(uartService);
    Bluefruit.Advertising.addName();
    Bluefruit.Advertising.start(0);

    Serial.println("BLE UART Service started");
}

void loop() {
    // 从串口读取并发送
    if (Serial.available() && Bluefruit.connected()) {
        String input = Serial.readStringUntil('\n');
        txChar.notify((uint8_t*)input.c_str(), input.length());
    }
    delay(10);
}
```

### 场景2：BLE 环境传感服务

**需求描述**：实现标准环境传感服务

**代码示例**：
```cpp
/*
 * nRF52 BLE 环境传感服务
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

// 标准服务 UUID
#define ENV_SENSING_SERVICE_UUID  "181A"
#define TEMP_CHAR_UUID            "2A6E"
#define HUMIDITY_CHAR_UUID        "2A6F"

BLEService envService = BLEService(ENV_SENSING_SERVICE_UUID);
BLECharacteristic tempChar = BLECharacteristic(TEMP_CHAR_UUID);
BLECharacteristic humidityChar = BLECharacteristic(HUMIDITY_CHAR_UUID);

void setup() {
    Serial.begin(115200);

    Bluefruit.begin();
    Bluefruit.setName("XIAO-EnvSensor");
    Bluefruit.setAppearance(BLE_APPEARANCE_GENERIC_THERMOMETER);

    // 环境传感服务
    envService.begin();

    // 温度特征（signed 16-bit, 0.01°C 单位）
    tempChar.setProperties(CHR_PROPS_READ | CHR_PROPS_NOTIFY);
    tempChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    tempChar.setFixedLen(2);
    tempChar.begin();

    // 湿度特征（unsigned 16-bit, 0.01% 单位）
    humidityChar.setProperties(CHR_PROPS_READ | CHR_PROPS_NOTIFY);
    humidityChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    humidityChar.setFixedLen(2);
    humidityChar.begin();

    // 广播
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addTxPower();
    Bluefruit.Advertising.addService(envService);
    Bluefruit.Advertising.addName();
    Bluefruit.Advertising.start(0);

    Serial.println("Environment Sensing Service started");
}

void loop() {
    if (Bluefruit.connected()) {
        // 模拟传感器数据
        int16_t temperature = random(2000, 3000);  // 20.00 - 30.00°C
        uint16_t humidity = random(4000, 6000);    // 40.00 - 60.00%

        // 发送通知
        tempChar.notify16(temperature);
        humidityChar.notify16(humidity);

        Serial.printf("Sent: T=%.2f°C, H=%.2f%%\n", temperature/100.0, humidity/100.0);
    }
    delay(2000);
}
```

### 场景3：BLE 扫描器

**需求描述**：扫描周围的 BLE 设备

**代码示例**：
```cpp
/*
 * nRF52 BLE 扫描器
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

// 扫描回调
void scan_callback(ble_gap_evt_adv_report_t* report) {
    Serial.println("------------- Device Found -------------");

    // MAC 地址
    Serial.printf("MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
        report->peer_addr.addr[5], report->peer_addr.addr[4],
        report->peer_addr.addr[3], report->peer_addr.addr[2],
        report->peer_addr.addr[1], report->peer_addr.addr[0]);

    // RSSI
    Serial.printf("RSSI: %d dBm\n", report->rssi);

    // 解析广播数据中的名称
    uint8_t buffer[32];
    memset(buffer, 0, sizeof(buffer));
    if (Bluefruit.Scanner.parseReportByType(report, BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME, buffer, sizeof(buffer))) {
        Serial.printf("Name: %s\n", buffer);
    }

    // 解析服务 UUID
    if (Bluefruit.Scanner.parseReportByType(report, BLE_GAP_AD_TYPE_16BIT_SERVICE_UUID_MORE_AVAILABLE, buffer, sizeof(buffer))) {
        Serial.print("16-bit UUIDs: ");
        for (int i = 0; i < report->data.len; i += 2) {
            Serial.printf("%04X ", *(uint16_t*)(buffer + i));
        }
        Serial.println();
    }

    Serial.println("----------------------------------------");

    // 继续扫描
    Bluefruit.Scanner.resume();
}

void setup() {
    Serial.begin(115200);

    Bluefruit.begin();
    Bluefruit.setTxPower(4);

    // 配置扫描
    Bluefruit.Scanner.setInterval(160, 80);  // 100ms interval, 50ms window
    Bluefruit.Scanner.setRxCallback(scan_callback);
    Bluefruit.Scanner.restartOnDisconnect(true);
    Bluefruit.Scanner.filterRssi(-80);       // 只显示 RSSI > -80dBm 的设备

    Serial.println("Starting BLE scan...");
    Bluefruit.Scanner.start(0);  // 0 = 持续扫描
}

void loop() {
    delay(100);
}
```

### 场景4：低功耗 BLE

**需求描述**：配置低功耗 BLE 参数

**代码示例**：
```cpp
/*
 * nRF52 低功耗 BLE
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

BLEService batteryService = BLEService(0x180F);
BLECharacteristic batteryChar = BLECharacteristic(0x2A19);

void setup() {
    Serial.begin(115200);

    Bluefruit.begin();
    Bluefruit.setName("XIAO-LowPower");

    // 低功耗配置
    Bluefruit.setTxPower(-4);  // 降低发射功率

    // 电池服务
    batteryService.begin();
    batteryChar.setProperties(CHR_PROPS_READ | CHR_PROPS_NOTIFY);
    batteryChar.setPermission(SECMODE_OPEN, SECMODE_OPEN);
    batteryChar.setFixedLen(1);
    batteryChar.begin();

    uint8_t battery = 100;
    batteryChar.write(&battery, 1);

    // 配置广播（更长间隔以省电）
    Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
    Bluefruit.Advertising.addTxPower();
    Bluefruit.Advertising.addService(batteryService);
    Bluefruit.Advertising.addName();

    // 低功耗广播间隔（1秒 - 2秒）
    Bluefruit.Advertising.setInterval(1600, 3200);

    // 配置连接参数（长间隔以省电）
    Bluefruit.Periph.setConnInterval(100, 200);  // 100ms - 200ms

    Bluefruit.Advertising.start(0);

    Serial.println("Low-power BLE started");
}

void loop() {
    if (Bluefruit.connected()) {
        static uint8_t battery = 100;
        static unsigned long lastUpdate = 0;

        // 每 60 秒更新一次电池电量
        if (millis() - lastUpdate > 60000) {
            battery = (battery > 0) ? battery - 1 : 100;
            batteryChar.notify(&battery, 1);
            lastUpdate = millis();
            Serial.println("Battery: " + String(battery) + "%");
        }
    }

    // 使用 FreeRTOS 的低功耗模式
    delay(1000);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：`Adafruit_TinyUSB.h` 必需
- **问题描述**：使用 Seeed nRF52 Boards 时，不包含此头文件会导致编译错误
- **解决方案**：在代码开头添加 `#include <Adafruit_TinyUSB.h>`

### 陷阱2：特征长度限制
- **问题描述**：特征值的最大长度有限制（默认 20 字节）
- **解决方案**：使用 `setFixedLen()` 或 `setMaxLen()` 设置合适长度

### 陷阱3：广播数据大小
- **问题描述**：广播数据最大 31 字节
- **解决方案**：精简广播数据，使用 Scan Response 携带额外信息

### 陷阱4：连接间隔影响功耗
- **问题描述**：较短的连接间隔导致较高功耗
- **解决方案**：根据应用需求设置合适的连接间隔

```cpp
// 低功耗：长间隔
Bluefruit.Periph.setConnInterval(100, 200);  // 100-200ms

// 低延迟：短间隔
Bluefruit.Periph.setConnInterval(6, 12);  // 7.5-15ms
```

### 陷阱5：Notify 需要客户端启用
- **问题描述**：通知功能需要客户端订阅才能生效
- **解决方案**：确保客户端应用正确订阅特征

### 版本差异

| 库版本 | 差异说明 |
|--------|----------|
| Seeed nRF52 Boards | 需要 `Adafruit_TinyUSB.h` |
| Seeed nRF52 mbed-enabled | 可直接使用 Serial |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- Adafruit 教程：[Bluefruit nRF52 Feather Learning Guide](https://learn.adafruit.com/bluefruit-nrf52-feather-learning-guide)
- GitHub：[Adafruit_nRF52_Arduino](https://github.com/adafruit/Adafruit_nRF52_Arduino)
- Nordic Infocenter：[nRF5 SDK BLE](https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.sdk5.v15.3.0/group__ble__sdk__srv.html)
- Seeed Wiki：[XIAO nRF52840 Getting Started](https://wiki.seeedstudio.com/XIAO_BLE/)
