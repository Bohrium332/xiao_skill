# ESP32 FreeRTOS 多任务编程

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C5 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库（ESP32 Arduino 内置 FreeRTOS）

## 核心 API 速查表

### 任务管理 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `xTaskCreate(func, name, stack, param, priority, handle)` | 函数指针, 名称, 栈大小, 参数, 优先级, 句柄 | `BaseType_t` | 创建任务 |
| `xTaskCreatePinnedToCore(func, name, stack, param, priority, handle, core)` | 同上 + 核心 ID | `BaseType_t` | 创建任务并指定核心 |
| `vTaskDelete(handle)` | `TaskHandle_t` | `void` | 删除任务 |
| `vTaskDelay(ticks)` | `TickType_t` | `void` | 延时（任务阻塞） |
| `vTaskDelayUntil(pxPreviousWakeTime, xTimeIncrement)` | 指针, 周期 | `void` | 周期性延时 |
| `vTaskSuspend(handle)` | `TaskHandle_t` | `void` | 挂起任务 |
| `vTaskResume(handle)` | `TaskHandle_t` | `void` | 恢复任务 |

### 任务优先级

| 优先级 | 说明 |
|--------|------|
| `tskIDLE_PRIORITY` (0) | 空闲任务优先级 |
| 1 | 低优先级（用户任务通常从 1 开始） |
| 2+ | 中高优先级 |
| `configMAX_PRIORITIES - 1` | 最高优先级 |

### 任务核心绑定

| 核心 ID | 说明 |
|---------|------|
| `0` | 核心 0（协议核心，WiFi/BLE 默认在此） |
| `1` | 核心 1（应用核心） |
| `tskNO_AFFINITY` | 不绑定特定核心 |

### 队列 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `xQueueCreate(uxQueueLength, uxItemSize)` | 队列长度, 元素大小 | `QueueHandle_t` | 创建队列 |
| `xQueueSend(xQueue, pvItemToQueue, xTicksToWait)` | 队列句柄, 数据, 超时 | `BaseType_t` | 发送数据到队列 |
| `xQueueReceive(xQueue, pvBuffer, xTicksToWait)` | 队列句柄, 缓冲区, 超时 | `BaseType_t` | 从队列接收数据 |
| `vQueueDelete(xQueue)` | 队列句柄 | `void` | 删除队列 |

### 信号量/互斥量 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `xSemaphoreCreateBinary()` | 无 | `SemaphoreHandle_t` | 创建二值信号量 |
| `xSemaphoreCreateMutex()` | 无 | `SemaphoreHandle_t` | 创建互斥量 |
| `xSemaphoreTake(xSemaphore, xTicksToWait)` | 信号量, 超时 | `BaseType_t` | 获取信号量 |
| `xSemaphoreGive(xSemaphore)` | 信号量 | `BaseType_t` | 释放信号量 |

## 最小示例代码

```cpp
/*
 * ESP32 FreeRTOS 最小示例
 * 硬件: XIAO ESP32S3
 * 功能: 创建两个并行运行的任务
 */

// 任务句柄
TaskHandle_t task1Handle;
TaskHandle_t task2Handle;

// 任务1：LED 闪烁
void task1(void *parameter) {
    while (1) {
        Serial.println("Task 1: LED ON");
        digitalWrite(LED_BUILTIN, HIGH);
        vTaskDelay(500 / portTICK_PERIOD_MS);

        Serial.println("Task 1: LED OFF");
        digitalWrite(LED_BUILTIN, LOW);
        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

// 任务2：计数器
void task2(void *parameter) {
    int count = 0;
    while (1) {
        Serial.println("Task 2: Count = " + String(count++));
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    // 创建任务1（优先级1，默认核心）
    xTaskCreate(
        task1,           // 任务函数
        "Task1",         // 任务名称
        2048,            // 栈大小（字节）
        NULL,            // 参数
        1,               // 优先级
        &task1Handle     // 任务句柄
    );

    // 创建任务2（优先级1，默认核心）
    xTaskCreate(
        task2,
        "Task2",
        2048,
        NULL,
        1,
        &task2Handle
    );

    Serial.println("FreeRTOS tasks created");
}

void loop() {
    // 主循环也是一个 FreeRTOS 任务
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

## 典型应用场景

### 场景1：双核任务分配

**需求描述**：在 ESP32S3 双核上分配任务，最大化利用多核性能

**代码示例**：
```cpp
/*
 * ESP32 双核任务分配
 * 硬件: XIAO ESP32S3
 */

TaskHandle_t core0TaskHandle;
TaskHandle_t core1TaskHandle;

// 核心0任务：处理通信
void core0Task(void *parameter) {
    while (1) {
        Serial.println("Core 0: Handling communication...");
        // WiFi/BLE 相关操作
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

// 核心1任务：处理传感器
void core1Task(void *parameter) {
    while (1) {
        Serial.println("Core 1: Reading sensors...");
        // 传感器读取
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    // 将任务绑定到特定核心
    xTaskCreatePinnedToCore(core0Task, "Core0Task", 4096, NULL, 1, &core0TaskHandle, 0);
    xTaskCreatePinnedToCore(core1Task, "Core1Task", 4096, NULL, 1, &core1TaskHandle, 1);

    Serial.println("Dual-core tasks created");
    Serial.println("Core 0: Communication");
    Serial.println("Core 1: Sensors");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景2：任务间队列通信

**需求描述**：使用队列在任务间传递数据

**代码示例**：
```cpp
/*
 * 任务间队列通信
 * 硬件: XIAO ESP32S3
 */

QueueHandle_t dataQueue;

// 数据结构
struct SensorData {
    float temperature;
    float humidity;
    unsigned long timestamp;
};

// 生产者任务：采集数据
void producerTask(void *parameter) {
    SensorData data;
    data.timestamp = 0;

    while (1) {
        // 模拟采集
        data.temperature = random(200, 300) / 10.0;
        data.humidity = random(400, 600) / 10.0;
        data.timestamp = millis();

        // 发送到队列（等待最多 100 ticks）
        if (xQueueSend(dataQueue, &data, 100) == pdPASS) {
            Serial.println("Producer: Data sent");
        } else {
            Serial.println("Producer: Queue full!");
        }

        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

// 消费者任务：处理数据
void consumerTask(void *parameter) {
    SensorData receivedData;

    while (1) {
        // 从队列接收（等待最多 500 ticks）
        if (xQueueReceive(dataQueue, &receivedData, 500) == pdPASS) {
            Serial.println("Consumer: T=" + String(receivedData.temperature) +
                          "C, H=" + String(receivedData.humidity) + "%");
        } else {
            Serial.println("Consumer: No data available");
        }
    }
}

void setup() {
    Serial.begin(115200);

    // 创建队列（可容纳 10 个 SensorData）
    dataQueue = xQueueCreate(10, sizeof(SensorData));

    // 创建任务
    xTaskCreate(producerTask, "Producer", 2048, NULL, 1, NULL);
    xTaskCreate(consumerTask, "Consumer", 2048, NULL, 1, NULL);

    Serial.println("Queue communication started");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景3：互斥量保护共享资源

**需求描述**：多个任务访问共享资源（如 Serial）时使用互斥量

**代码示例**：
```cpp
/*
 * 互斥量保护共享资源
 * 硬件: XIAO ESP32S3
 */

SemaphoreHandle_t serialMutex;

// 任务1：打印信息
void task1(void *parameter) {
    while (1) {
        // 获取互斥量
        if (xSemaphoreTake(serialMutex, 100) == pdTRUE) {
            Serial.println("Task 1: Accessing shared resource");
            Serial.println("Task 1: Doing work...");
            delay(100);  // 模拟工作

            // 释放互斥量
            xSemaphoreGive(serialMutex);
        }

        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

// 任务2：打印信息
void task2(void *parameter) {
    while (1) {
        if (xSemaphoreTake(serialMutex, 100) == pdTRUE) {
            Serial.println("Task 2: Accessing shared resource");
            Serial.println("Task 2: Doing other work...");
            delay(50);

            xSemaphoreGive(serialMutex);
        }

        vTaskDelay(700 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    // 创建互斥量
    serialMutex = xSemaphoreCreateMutex();

    // 创建任务
    xTaskCreate(task1, "Task1", 2048, NULL, 1, NULL);
    xTaskCreate(task2, "Task2", 2048, NULL, 1, NULL);

    Serial.println("Mutex example started");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景4：周期性精确任务

**需求描述**：使用 `vTaskDelayUntil` 实现精确的周期性任务

**代码示例**：
```cpp
/*
 * 周期性精确任务
 * 硬件: XIAO ESP32S3
 */

void periodicTask(void *parameter) {
    const TickType_t period = 100 / portTICK_PERIOD_MS;  // 100ms 周期
    TickType_t lastWakeTime = xTaskGetTickCount();

    int executionCount = 0;

    while (1) {
        // 精确周期延时
        vTaskDelayUntil(&lastWakeTime, period);

        // 执行任务
        executionCount++;

        if (executionCount % 10 == 0) {
            Serial.println("Tick: " + String(executionCount) +
                          " at " + String(millis()) + "ms");
        }
    }
}

void setup() {
    Serial.begin(115200);

    xTaskCreate(periodicTask, "PeriodicTask", 2048, NULL, 2, NULL);

    Serial.println("Periodic task started (100ms period)");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景5：任务通知（轻量级同步）

**需求描述**：使用任务通知替代信号量，实现更高效的任务同步

**代码示例**：
```cpp
/*
 * 任务通知（轻量级同步）
 * 硬件: XIAO ESP32S3
 */

TaskHandle_t workerTaskHandle;

// 工作任务：等待通知后执行
void workerTask(void *parameter) {
    while (1) {
        // 等待通知（无限等待）
        uint32_t notificationValue = ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        if (notificationValue > 0) {
            Serial.println("Worker: Notification received, doing work...");
            delay(500);  // 模拟工作
            Serial.println("Worker: Work done!");
        }
    }
}

// 主任务：发送通知
void setup() {
    Serial.begin(115200);

    // 创建工作任务
    xTaskCreate(workerTask, "WorkerTask", 2048, NULL, 1, &workerTaskHandle);

    delay(1000);
    Serial.println("Main: Sending notification...");
    xTaskNotifyGive(workerTaskHandle);  // 发送通知

    delay(2000);
    Serial.println("Main: Sending another notification...");
    xTaskNotifyGive(workerTaskHandle);
}

void loop() {
    vTaskDelay(5000 / portTICK_PERIOD_MS);

    // 每5秒发送一次通知
    static int count = 0;
    Serial.println("Main: Periodic notification #" + String(++count));
    xTaskNotifyGive(workerTaskHandle);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：栈大小不足
- **问题描述**：任务栈太小导致栈溢出，引发崩溃或未定义行为
- **解决方案**：根据任务需要分配足够栈空间，使用 `uxTaskGetStackHighWaterMark()` 监控

```cpp
void checkStackUsage() {
    UBaseType_t stackRemaining = uxTaskGetStackHighWaterMark(NULL);
    Serial.println("Stack remaining: " + String(stackRemaining) + " words");
}
```

### 陷阱2：优先级反转
- **问题描述**：低优先级任务持有互斥量，高优先级任务被中优先级任务阻塞
- **解决方案**：使用互斥量（而非二值信号量），FreeRTOS 的 Mutex 带优先级继承

### 陷阱3：在中断中调用阻塞 API
- **问题描述**：在中断中调用带阻塞的 FreeRTOS API 会导致崩溃
- **解决方案**：使用 `FromISR` 后缀的 API，超时设置为 0

```cpp
void IRAM_ATTR myISR() {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    // 使用 FromISR 版本
    xSemaphoreGiveFromISR(mySemaphore, &xHigherPriorityTaskWoken);

    // 如果唤醒了更高优先级任务，触发上下文切换
    if (xHigherPriorityTaskWoken) {
        portYIELD_FROM_ISR();
    }
}
```

### 陷阱4：`delay()` vs `vTaskDelay()`
- **问题描述**：`delay()` 会阻塞整个核心，`vTaskDelay()` 只阻塞当前任务
- **解决方案**：在 FreeRTOS 任务中使用 `vTaskDelay()`

### 陷阱5：任务饿死
- **问题描述**：高优先级任务一直运行，低优先级任务得不到执行
- **解决方案**：确保高优先级任务有阻塞状态（如 `vTaskDelay`）

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| ESP32 Arduino 2.0.x | FreeRTOS v10.x |
| ESP32 Arduino 3.0.x | FreeRTOS 版本可能有更新 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- 官方文档：[ESP-IDF FreeRTOS](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/freertos.html)
- FreeRTOS 官方：[FreeRTOS.org](https://www.freertos.org/)
- 教程：[Random Nerd Tutorials - ESP32 FreeRTOS](https://randomnerdtutorials.com/esp32-freertos-arduino-tasks/)
- GitHub：[arduino-esp32 FreeRTOS examples](https://github.com/espressif/arduino-esp32/tree/master/libraries/ESP32/examples)
