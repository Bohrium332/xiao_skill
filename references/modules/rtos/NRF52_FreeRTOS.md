# nRF52 FreeRTOS 多任务编程

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense
- **框架版本**：Seeed nRF52 Boards / Adafruit nRF52 Arduino
- **库依赖**：无需额外库（Adafruit nRF52 Arduino 内置 FreeRTOS）

## 核心 API 速查表

### 任务管理 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `xTaskCreate(func, name, stack, param, priority, handle)` | 函数指针, 名称, 栈大小, 参数, 优先级, 句柄 | `BaseType_t` | 创建任务 |
| `vTaskDelete(handle)` | `TaskHandle_t` | `void` | 删除任务 |
| `vTaskDelay(ticks)` | `TickType_t` | `void` | 延时（任务阻塞） |
| `vTaskSuspend(handle)` | `TaskHandle_t` | `void` | 挂起任务 |
| `vTaskResume(handle)` | `TaskHandle_t` | `void` | 恢复任务 |

### 优先级说明

| 优先级 | 说明 |
|--------|------|
| `0` | 最低优先级 |
| `1` | `loop()` 默认优先级 |
| `2+` | 高优先级任务 |
| `configMAX_PRIORITIES - 1` | 最高优先级 |

### 队列/信号量 API

| API | 说明 |
|-----|------|
| `xQueueCreate(length, itemSize)` | 创建队列 |
| `xQueueSend(queue, item, timeout)` | 发送到队列 |
| `xQueueReceive(queue, buffer, timeout)` | 从队列接收 |
| `xSemaphoreCreateBinary()` | 创建二值信号量 |
| `xSemaphoreCreateMutex()` | 创建互斥量 |

*(⚠️ 维护注记：nRF52 Arduino 使用的是 Nordic 移植的 FreeRTOS，API 与标准 FreeRTOS 兼容)*

## 最小示例代码

```cpp
/*
 * nRF52 FreeRTOS 最小示例
 * 硬件: XIAO nRF52840
 * 功能: 创建并行运行的任务
 */

#include <Adafruit_TinyUSB.h>  // Seeed nRF52 Boards 需要此头文件

// 任务句柄
TaskHandle_t ledTaskHandle;
TaskHandle_t counterTaskHandle;

// LED 闪烁任务
void ledTask(void *parameter) {
    while (1) {
        digitalWrite(LED_BUILTIN, LOW);  // nRF52 LED 低电平点亮
        vTaskDelay(500 / portTICK_PERIOD_MS);

        digitalWrite(LED_BUILTIN, HIGH);
        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

// 计数任务
void counterTask(void *parameter) {
    int count = 0;
    while (1) {
        Serial.println("Count: " + String(count++));
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    // 创建任务
    xTaskCreate(ledTask, "LEDTask", 128, NULL, 1, &ledTaskHandle);
    xTaskCreate(counterTask, "CounterTask", 128, NULL, 1, &counterTaskHandle);

    Serial.println("FreeRTOS tasks created on nRF52840");
}

void loop() {
    // loop() 本身是一个 FreeRTOS 任务
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

## 典型应用场景

### 场景1：BLE + 传感器多任务

**需求描述**：同时维护 BLE 连接和读取传感器数据

**代码示例**：
```cpp
/*
 * nRF52 BLE + 传感器多任务
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <bluefruit.h>

// BLE 服务和特征
BLEService sensorService = BLEService(0x180D);  // Heart Rate Service UUID
BLECharacteristic sensorChar = BLECharacteristic(0x2A37);

TaskHandle_t sensorTaskHandle;
TaskHandle_t bleTaskHandle;

volatile float sensorValue = 0.0;

// 传感器任务
void sensorTask(void *parameter) {
    while (1) {
        // 读取传感器（模拟）
        sensorValue = analogRead(A0) * 3.3 / 1024.0;

        Serial.println("Sensor: " + String(sensorValue) + "V");
        vTaskDelay(100 / portTICK_PERIOD_MS);  // 10Hz 采样
    }
}

// BLE 任务
void bleTask(void *parameter) {
    while (1) {
        // 维护 BLE 连接
        if (Bluefruit.connected()) {
            // 发送传感器数据
            uint8_t data[2];
            data[0] = (uint8_t)(sensorValue * 100);
            sensorChar.notify(data, 1);
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS);  // 1Hz BLE 更新
    }
}

void setup() {
    Serial.begin(115200);

    // 初始化 BLE
    Bluefruit.begin();
    Bluefruit.setName("XIAO-nRF52");

    // 设置服务
    sensorService.begin();
    sensorChar.setProperties(CHR_PROPS_NOTIFY);
    sensorChar.begin();

    // 创建任务
    xTaskCreate(sensorTask, "SensorTask", 256, NULL, 2, &sensorTaskHandle);
    xTaskCreate(bleTask, "BLETask", 256, NULL, 1, &bleTaskHandle);

    // 开始广播
    Bluefruit.Advertising.addName();
    Bluefruit.Advertising.start(0);

    Serial.println("BLE + Sensor tasks running");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景2：低功耗 + 周期性任务

**需求描述**：使用 FreeRTOS 的 Tickless 模式实现低功耗

**代码示例**：
```cpp
/*
 * nRF52 低功耗 + FreeRTOS
 * 硬件: XIAO nRF52840
 *
 * 注意：Adafruit nRF52 Arduino 默认启用 Tickless 模式
 * 使用 delay() 或 vTaskDelay() 会自动进入低功耗
 */

#include <Adafruit_TinyUSB.h>

TaskHandle_t periodicTaskHandle;

// 周期性任务
void periodicTask(void *parameter) {
    while (1) {
        Serial.println("Wake up! Doing work...");
        Serial.println("Time: " + String(millis()));

        // 短暂工作后返回睡眠
        delay(100);  // 工作时间

        Serial.println("Going to sleep...");

        // 长延时期间进入低功耗（Tickless）
        vTaskDelay(5000 / portTICK_PERIOD_MS);  // 睡眠 5 秒
    }
}

void setup() {
    Serial.begin(115200);

    // 创建低功耗周期任务
    xTaskCreate(periodicTask, "PeriodicTask", 256, NULL, 1, &periodicTaskHandle);

    Serial.println("Low-power periodic task started");
    Serial.println("Using FreeRTOS Tickless idle mode");
}

void loop() {
    vTaskDelay(portMAX_DELAY);  // 主任务不占用资源
}
```

### 场景3：队列通信 - 数据采集与处理

**需求描述**：采集任务和处理任务通过队列通信

**代码示例**：
```cpp
/*
 * nRF52 队列通信
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>

// 数据结构
struct SensorPacket {
    uint32_t timestamp;
    float value;
    uint8_t source;
};

QueueHandle_t dataQueue;

// 采集任务
void acquisitionTask(void *parameter) {
    SensorPacket packet;
    packet.source = 0;

    while (1) {
        packet.timestamp = millis();
        packet.value = analogRead(A0) * 3.3 / 1024.0;

        // 发送到队列
        if (xQueueSend(dataQueue, &packet, 0) != pdPASS) {
            Serial.println("Queue full, data lost!");
        }

        vTaskDelay(100 / portTICK_PERIOD_MS);  // 10Hz 采集
    }
}

// 处理任务
void processingTask(void *parameter) {
    SensorPacket receivedPacket;

    while (1) {
        // 从队列接收
        if (xQueueReceive(dataQueue, &receivedPacket, 1000) == pdPASS) {
            // 处理数据
            float processed = receivedPacket.value * 1.5;  // 示例处理

            Serial.println("Processed: " + String(processed) +
                          " at " + String(receivedPacket.timestamp));
        }
    }
}

void setup() {
    Serial.begin(115200);

    // 创建队列（20 个元素）
    dataQueue = xQueueCreate(20, sizeof(SensorPacket));

    // 创建任务
    xTaskCreate(acquisitionTask, "AcqTask", 256, NULL, 2, NULL);
    xTaskCreate(processingTask, "ProcTask", 256, NULL, 1, NULL);

    Serial.println("Queue-based data pipeline started");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景4：互斥量保护 I2C 总线

**需求描述**：多个任务访问共享 I2C 总线

**代码示例**：
```cpp
/*
 * nRF52 互斥量保护 I2C
 * 硬件: XIAO nRF52840
 */

#include <Adafruit_TinyUSB.h>
#include <Wire.h>

SemaphoreHandle_t i2cMutex;

// 传感器读取任务
void sensorTask(void *parameter) {
    while (1) {
        if (xSemaphoreTake(i2cMutex, 100) == pdTRUE) {
            // 访问 I2C
            Wire.beginTransmission(0x68);  // 示例 I2C 地址
            Wire.write(0x00);
            Wire.endTransmission();

            Wire.requestFrom(0x68, 6);
            while (Wire.available()) {
                Wire.read();
            }

            Serial.println("Sensor: I2C read complete");
            xSemaphoreGive(i2cMutex);
        }

        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

// 显示任务
void displayTask(void *parameter) {
    while (1) {
        if (xSemaphoreTake(i2cMutex, 100) == pdTRUE) {
            // 访问 I2C 显示
            Wire.beginTransmission(0x3C);  // OLED 地址
            Wire.write(0x00);
            Wire.write("Hello");
            Wire.endTransmission();

            Serial.println("Display: I2C write complete");
            xSemaphoreGive(i2cMutex);
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);
    Wire.begin();

    // 创建互斥量
    i2cMutex = xSemaphoreCreateMutex();

    // 创建任务
    xTaskCreate(sensorTask, "SensorTask", 256, NULL, 1, NULL);
    xTaskCreate(displayTask, "DisplayTask", 256, NULL, 1, NULL);

    Serial.println("I2C mutex protection started");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：`#include <Adafruit_TinyUSB.h>` 必需
- **问题描述**：使用 Seeed nRF52 Boards 库时，不包含此头文件会导致 `Serial` 编译失败
- **解决方案**：在代码开头添加 `#include <Adafruit_TinyUSB.h>`

```cpp
// 必须的头文件
#include <Adafruit_TinyUSB.h>
```

### 陷阱2：`loop()` 的优先级
- **问题描述**：`loop()` 默认优先级为 1（NORMAL），高优先级任务可能饿死它
- **解决方案**：关键任务使用优先级 1 或更高，但确保有阻塞状态

### 陷阱3：Tickless 模式影响调试
- **问题描述**：Tickless 模式下 `millis()` 在睡眠期间不更新
- **解决方案**：使用 RTC 或注意睡眠期间时间不连续

### 陷阱4：BLE 栈的优先级
- **问题描述**：BLE 栈需要较高优先级，用户任务不应占用过多 CPU
- **解决方案**：确保 BLE 相关任务有足够的 CPU 时间

### 陷阱5：SoftDevice 与 FreeRTOS 交互
- **问题描述**：Nordic SoftDevice 和 FreeRTOS 共享资源，需要正确配置
- **解决方案**：使用 Adafruit nRF52 Arduino 提供的默认配置

### 版本差异

| 库版本 | 差异说明 |
|--------|----------|
| Seeed nRF52 Boards | 需要 `Adafruit_TinyUSB.h` |
| Seeed nRF52 mbed-enabled | 可直接使用 `Serial` |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- Nordic Infocenter：[nRF5 SDK FreeRTOS](https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.sdk5.v15.3.0/lib_freertos.html)
- Adafruit 学习指南：[Bluefruit nRF52 API](https://learn.adafruit.com/bluefruit-nrf52-feather-learning-guide)
- GitHub：[Adafruit_nRF52_Arduino](https://github.com/adafruit/Adafruit_nRF52_Arduino)
- FreeRTOS 官方：[FreeRTOS.org](https://www.freertos.org/)
