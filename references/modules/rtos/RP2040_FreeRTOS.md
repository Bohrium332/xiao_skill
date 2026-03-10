# RP2040 FreeRTOS SMP 多任务编程

## 适用范围

- **支持板型**：XIAO RP2040 / RP2350
- **框架版本**：arduino-pico (earlephilhower) 3.0+ (支持 FreeRTOS SMP)
- **库依赖**：需要启用 FreeRTOS SMP 支持（在 Arduino IDE 中配置）

## 核心 API 速查表

### 任务管理 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `xTaskCreate(func, name, stack, param, priority, handle)` | 函数指针, 名称, 栈大小, 参数, 优先级, 句柄 | `BaseType_t` | 创建任务 |
| `vTaskDelete(handle)` | `TaskHandle_t` | `void` | 删除任务 |
| `vTaskDelay(ticks)` | `TickType_t` | `void` | 延时 |
| `vTaskDelayUntil(lastWakeTime, period)` | 指针, 周期 | `void` | 周期性延时 |
| `vTaskSuspend(handle)` | `TaskHandle_t` | `void` | 挂起任务 |
| `vTaskResume(handle)` | `TaskHandle_t` | `void` | 恢复任务 |

### SMP 特有 API

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `xTaskCreateAffinitySet(func, name, stack, param, priority, affinity, handle)` | 同 xTaskCreate + 亲和性掩码 | `BaseType_t` | 创建任务并设置核心亲和性 |
| `vTaskCoreAffinitySet(handle, affinity)` | 任务句柄, 亲和性掩码 | `void` | 设置任务核心亲和性 |
| `vTaskCoreAffinityGet(handle)` | 任务句柄 | `UBaseType_t` | 获取任务核心亲和性 |

### 核心亲和性掩码

| 值 | 说明 |
|----|------|
| `1 << 0` (0x01) | 绑定到核心 0 |
| `1 << 1` (0x02) | 绑定到核心 1 |
| `(1 << 0) \| (1 << 1)` (0x03) | 可在任意核心运行 |

### RP2040 双核编程 API

| API | 说明 |
|-----|------|
| `setup1()` | 核心 1 的 setup 函数 |
| `loop1()` | 核心 1 的 loop 函数 |
| `rp2040.fifo.push_nb(value)` | 非阻塞推送数据到 FIFO |
| `rp2040.fifo.pop_nb(&value)` | 非阻塞从 FIFO 弹出数据 |

*(⚠️ 维护注记：RP2040 FreeRTOS SMP 支持 SMP 多核调度，任务可在双核间自动调度)*

## 最小示例代码

```cpp
/*
 * RP2040 FreeRTOS SMP 最小示例
 * 硬件: XIAO RP2040
 * 功能: 创建多个在双核上运行的任务
 */

// 任务句柄
TaskHandle_t task1Handle;
TaskHandle_t task2Handle;
TaskHandle_t task3Handle;

// 任务1：LED 闪烁
void task1(void *parameter) {
    while (1) {
        digitalWrite(LED_BUILTIN, HIGH);
        vTaskDelay(250 / portTICK_PERIOD_MS);
        digitalWrite(LED_BUILTIN, LOW);
        vTaskDelay(250 / portTICK_PERIOD_MS);
        Serial.println("Task 1: LED blink");
    }
}

// 任务2：计数
void task2(void *parameter) {
    int count = 0;
    while (1) {
        Serial.println("Task 2: Count = " + String(count++));
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

// 任务3：核心信息
void task3(void *parameter) {
    while (1) {
        // 获取当前运行的核心
        Serial.println("Task 3: Running on core " + String(portGET_CORE_ID()));
        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    // 创建任务（SMP 模式下自动分配到核心）
    xTaskCreate(task1, "Task1", 256, NULL, 1, &task1Handle);
    xTaskCreate(task2, "Task2", 256, NULL, 1, &task2Handle);
    xTaskCreate(task3, "Task3", 256, NULL, 1, &task3Handle);

    Serial.println("FreeRTOS SMP tasks created");
    Serial.println("Tasks will be scheduled across both cores");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

## 典型应用场景

### 场景1：核心亲和性 - 绑定任务到特定核心

**需求描述**：将特定任务绑定到特定核心，如 I/O 任务在核心0，计算任务在核心1

**代码示例**：
```cpp
/*
 * RP2040 核心亲和性示例
 * 硬件: XIAO RP2040
 */

TaskHandle_t ioTaskHandle;
TaskHandle_t computeTaskHandle;

// I/O 任务（绑定到核心 0）
void ioTask(void *parameter) {
    while (1) {
        Serial.println("IO Task on Core " + String(portGET_CORE_ID()));
        // 处理串口、SPI 等 I/O
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}

// 计算任务（绑定到核心 1）
void computeTask(void *parameter) {
    volatile float result = 0;
    while (1) {
        // 密集计算
        for (int i = 0; i < 1000; i++) {
            result += i * 0.001;
        }
        Serial.println("Compute Task on Core " + String(portGET_CORE_ID()) +
                      ", result = " + String(result));
        vTaskDelay(200 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    // 创建任务并设置亲和性
    xTaskCreateAffinitySet(ioTask, "IOTask", 256, NULL, 1, (1 << 0), &ioTaskHandle);       // 核心 0
    xTaskCreateAffinitySet(computeTask, "ComputeTask", 256, NULL, 1, (1 << 1), &computeTaskHandle);  // 核心 1

    Serial.println("Tasks created with core affinity");
    Serial.println("IO Task -> Core 0");
    Serial.println("Compute Task -> Core 1");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景2：混合模式 - Arduino 双核 API + FreeRTOS

**需求描述**：结合 Arduino 的 `setup1()/loop1()` 和 FreeRTOS 任务

**代码示例**：
```cpp
/*
 * RP2040 混合模式：Arduino 双核 + FreeRTOS
 * 硬件: XIAO RP2040
 */

// 核心 0：FreeRTOS 任务
TaskHandle_t freeRtosTaskHandle;

void freeRtosTask(void *parameter) {
    int count = 0;
    while (1) {
        Serial.println("FreeRTOS Task (Core 0): " + String(count++));
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

// 核心 0 的 setup
void setup() {
    Serial.begin(115200);

    // 在核心 0 创建 FreeRTOS 任务
    xTaskCreate(freeRtosTask, "FRTask", 256, NULL, 1, &freeRtosTaskHandle);

    Serial.println("Core 0: FreeRTOS task created");
}

// 核心 0 的 loop
void loop() {
    // Arduino 主循环在核心 0
    static int loopCount = 0;
    Serial.println("Core 0 loop: " + String(loopCount++));
    delay(2000);
}

// 核心 1 的 setup
void setup1() {
    Serial.println("Core 1: Arduino core initialized");
}

// 核心 1 的 loop
void loop1() {
    // Arduino 核心 1 循环
    static int core1Count = 0;
    Serial.println("Core 1 loop: " + String(core1Count++));
    delay(1500);
}
```

### 场景3：队列通信 + 双核

**需求描述**：核心间的任务通过队列传递数据

**代码示例**：
```cpp
/*
 * RP2040 双核队列通信
 * 硬件: XIAO RP2040
 */

QueueHandle_t dataQueue;

// 生产者任务
void producerTask(void *parameter) {
    int value = 0;
    while (1) {
        value++;

        // 发送到队列
        if (xQueueSend(dataQueue, &value, 0) == pdPASS) {
            Serial.println("Producer (Core " + String(portGET_CORE_ID()) +
                          "): Sent " + String(value));
        }

        vTaskDelay(500 / portTICK_PERIOD_MS);
    }
}

// 消费者任务
void consumerTask(void *parameter) {
    int receivedValue;
    while (1) {
        // 从队列接收
        if (xQueueReceive(dataQueue, &receivedValue, 1000) == pdPASS) {
            Serial.println("Consumer (Core " + String(portGET_CORE_ID()) +
                          "): Received " + String(receivedValue));
        }
    }
}

void setup() {
    Serial.begin(115200);

    // 创建队列
    dataQueue = xQueueCreate(10, sizeof(int));

    // 创建生产者和消费者（自动分配核心）
    xTaskCreate(producerTask, "Producer", 256, NULL, 1, NULL);
    xTaskCreate(consumerTask, "Consumer", 256, NULL, 1, NULL);

    Serial.println("Queue communication started");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景4：互斥量保护共享资源

**需求描述**：双核任务访问共享资源（如 Serial）时使用互斥量

**代码示例**：
```cpp
/*
 * RP2040 互斥量保护
 * 硬件: XIAO RP2040
 */

SemaphoreHandle_t serialMutex;

void taskA(void *parameter) {
    while (1) {
        if (xSemaphoreTake(serialMutex, 100) == pdTRUE) {
            Serial.println("Task A on Core " + String(portGET_CORE_ID()));
            Serial.println("Task A: Working with shared resource...");
            delay(100);
            xSemaphoreGive(serialMutex);
        }
        vTaskDelay(300 / portTICK_PERIOD_MS);
    }
}

void taskB(void *parameter) {
    while (1) {
        if (xSemaphoreTake(serialMutex, 100) == pdTRUE) {
            Serial.println("Task B on Core " + String(portGET_CORE_ID()));
            Serial.println("Task B: Using shared resource...");
            delay(50);
            xSemaphoreGive(serialMutex);
        }
        vTaskDelay(400 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    // 创建互斥量
    serialMutex = xSemaphoreCreateMutex();

    // 创建任务
    xTaskCreate(taskA, "TaskA", 256, NULL, 1, NULL);
    xTaskCreate(taskB, "TaskB", 256, NULL, 1, NULL);

    Serial.println("Mutex-protected tasks started");
}

void loop() {
    vTaskDelay(1000 / portTICK_PERIOD_MS);
}
```

### 场景5：使用 FIFO 进行核心间通信

**需求描述**：使用 RP2040 内置 FIFO 进行高效核心间通信

**代码示例**：
```cpp
/*
 * RP2040 FIFO 核心间通信
 * 硬件: XIAO RP2040
 *
 * 注意：FIFO 是 8 字节深度的硬件队列
 */

// 核心 0 发送数据
void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println("Core 0: Sending data via FIFO");

    uint32_t dataToSend = 0x12345678;
    rp2040.fifo.push_nb(dataToSend);

    Serial.println("Core 0: Data sent");
}

void loop() {
    // 检查是否有来自核心 1 的数据
    uint32_t receivedData;
    if (rp2040.fifo.pop_nb(&receivedData)) {
        Serial.println("Core 0 received: 0x" + String(receivedData, HEX));
    }
    delay(100);
}

// 核心 1 接收并回复
void setup1() {
    delay(500);  // 等待核心 0 初始化
}

void loop1() {
    uint32_t receivedData;
    if (rp2040.fifo.pop_nb(&receivedData)) {
        // 处理数据
        Serial.println("Core 1 received: 0x" + String(receivedData, HEX));

        // 回复数据
        uint32_t reply = receivedData + 1;
        rp2040.fifo.push_nb(reply);
    }
    delay(100);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：FreeRTOS SMP 需要启用
- **问题描述**：默认情况下 arduino-pico 可能未启用 FreeRTOS SMP
- **解决方案**：在 Arduino IDE 中选择正确的配置或使用正确的库

### 陷阱2：核心亲和性设置时机
- **问题描述**：任务创建后立即设置亲和性可能无效
- **解决方案**：使用 `xTaskCreateAffinitySet()` 在创建时设置

### 陷阱3：FIFO 深度有限
- **问题描述**：RP2040 FIFO 只有 8 个条目深度
- **解决方案**：使用 FreeRTOS 队列进行大数据量通信

### 陷阱4：双核访问同一外设
- **问题描述**：两个核心同时访问同一外设（如 SPI）可能导致冲突
- **解决方案**：使用互斥量或绑定外设访问到特定核心

### 陷阱5：`delay()` vs `vTaskDelay()`
- **问题描述**：`delay()` 会阻塞当前核心，`vTaskDelay()` 只阻塞当前任务
- **解决方案**：在 FreeRTOS 任务中使用 `vTaskDelay()`

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| arduino-pico 2.x | 无 FreeRTOS SMP |
| arduino-pico 3.x+ | 支持 FreeRTOS SMP |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- 官方文档：[Arduino-Pico FreeRTOS SMP](https://arduino-pico.readthedocs.io/en/latest/freertos.html)
- GitHub：[earlephilhower/arduino-pico](https://github.com/earlephilhower/arduino-pico)
- 数据手册：[RP2040 Datasheet - Multicore](https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf)
- FreeRTOS SMP：[FreeRTOS SMP Documentation](https://www.freertos.org/smp-directions.html)
