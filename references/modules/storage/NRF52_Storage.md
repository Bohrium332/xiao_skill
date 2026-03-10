# nRF52 存储管理

## 适用范围

- **支持板型**：XIAO nRF52840 / nRF52840 Sense / Plus
- **框架版本**：Seeed nRF52 Boards / Seeed nRF52 mbed-enabled Boards
- **库依赖**：无需额外库（InternalFileSystem、LittleFS 为内置）

## 核心 API 速查表

### InternalFileSystem（内部 Flash）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `InternalFS.begin()` | 无 | `bool` | 初始化内部文件系统 |
| `InternalFS.format()` | 无 | `bool` | 格式化文件系统 |
| `InternalFS.open()` | `path, mode` | `File` | 打开文件 |
| `InternalFS.exists()` | `path` | `bool` | 检查文件/目录是否存在 |
| `InternalFS.remove()` | `path` | `bool` | 删除文件 |
| `InternalFS.mkdir()` | `path` | `bool` | 创建目录 |
| `InternalFS.rmdir()` | `path` | `bool` | 删除目录 |

### LittleFS（外部 2MB Flash）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `LittleFS.begin()` | 无 | `bool` | 挂载 LittleFS |
| `LittleFS.format()` | 无 | `bool` | 格式化 |
| `LittleFS.open()` | `path, mode` | `File` | 打开文件 |
| `LittleFS.exists()` | `path` | `bool` | 检查文件是否存在 |
| `LittleFS.remove()` | `path` | `bool` | 删除文件 |

### File 对象操作

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `file.available()` | 无 | `int` | 可读取字节数 |
| `file.read()` | 无 | `int` | 读取一个字节 |
| `file.write()` | `data, len` | `size_t` | 写入数据 |
| `file.println()` | `str` | `size_t` | 写入一行 |
| `file.close()` | 无 | `void` | 关闭文件 |
| `file.size()` | 无 | `size_t` | 获取文件大小 |
| `file.name()` | 无 | `const char*` | 获取文件名 |

## 最小示例代码

### 内部 Flash 文件操作

```cpp
/*
 * InternalFileSystem 示例
 * 硬件: XIAO nRF52840
 * 功能: 演示内部 Flash 文件读写
 */

#include <Adafruit_LittleFS.h>
#include <InternalFileSystem.h>

using namespace Adafruit_LittleFS_Namespace;

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 初始化内部文件系统
    InternalFS.begin();

    // 写入文件
    File file(InternalFS);
    if (file.open("config.txt", FILE_O_WRITE)) {
        file.println("device=XIAO_nRF52840");
        file.println("version=1.0");
        file.close();
        Serial.println("配置文件已写入");
    }

    // 读取文件
    if (file.open("config.txt", FILE_O_READ)) {
        Serial.println("配置文件内容:");
        while (file.available()) {
            Serial.write(file.read());
        }
        file.close();
    }
}

void loop() {
}
```

### LittleFS 外部 Flash 操作

```cpp
/*
 * LittleFS 外部 Flash 示例
 * 硬件: XIAO nRF52840
 * 功能: 使用板载 2MB 外部 Flash
 */

#include <Adafruit_LittleFS.h>
#include <Adafruit_LittleFS_File.h>

using namespace Adafruit_LittleFS_Namespace;

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 初始化 LittleFS（使用外部 Flash）
    if (!LittleFS.begin()) {
        Serial.println("LittleFS 挂载失败，正在格式化...");
        LittleFS.format();
        LittleFS.begin();
    }

    // 写入数据
    File file = LittleFS.open("data.txt", "w");
    if (file) {
        file.println("传感器数据日志");
        file.println("时间,温度,湿度");
        file.close();
        Serial.println("文件写入成功");
    }

    // 读取数据
    file = LittleFS.open("data.txt", "r");
    if (file) {
        Serial.println("文件内容:");
        while (file.available()) {
            Serial.write(file.read());
        }
        file.close();
    }

    // 列出根目录
    Serial.println("\n根目录文件:");
    File root = LittleFS.open("/", "r");
    File entry = root.openNextFile();
    while (entry) {
        Serial.printf("  %s (%d bytes)\n", entry.name(), entry.size());
        entry = root.openNextFile();
    }
}

void loop() {
}
```

### 键值对存储（模拟 Preferences）

```cpp
/*
 * 配置存储示例
 * 硬件: XIAO nRF52840
 * 功能: 使用文件模拟键值存储
 */

#include <Adafruit_LittleFS.h>
#include <Adafruit_LittleFS_File.h>

// 简单的键值存储类
class SimpleConfig {
private:
    const char* filename;

public:
    SimpleConfig(const char* fname) : filename(fname) {}

    void begin() {
        LittleFS.begin();
    }

    void putInt(const char* key, int value) {
        String path = String("/") + key + ".cfg";
        File file = LittleFS.open(path.c_str(), "w");
        if (file) {
            file.println(value);
            file.close();
        }
    }

    int getInt(const char* key, int defaultValue = 0) {
        String path = String("/") + key + ".cfg";
        File file = LittleFS.open(path.c_str(), "r");
        if (file) {
            String content = file.readStringUntil('\n');
            file.close();
            return content.toInt();
        }
        return defaultValue;
    }

    void putString(const char* key, const char* value) {
        String path = String("/") + key + ".cfg";
        File file = LittleFS.open(path.c_str(), "w");
        if (file) {
            file.println(value);
            file.close();
        }
    }

    String getString(const char* key, const char* defaultValue = "") {
        String path = String("/") + key + ".cfg";
        File file = LittleFS.open(path.c_str(), "r");
        if (file) {
            String content = file.readStringUntil('\n');
            file.close();
            return content;
        }
        return String(defaultValue);
    }
};

SimpleConfig config("app");

void setup() {
    Serial.begin(115200);
    delay(1000);

    config.begin();

    // 读取/写入启动计数
    int bootCount = config.getInt("bootCount", 0);
    bootCount++;
    config.putInt("bootCount", bootCount);

    Serial.printf("启动次数: %d\n", bootCount);

    // 保存设备配置
    config.putString("deviceId", "XIAO-NRF52-001");
    Serial.printf("设备ID: %s\n", config.getString("deviceId", "未设置").c_str());
}

void loop() {
}
```

## 典型应用场景

### 场景1：BLE 配置持久化

**需求描述**：通过 BLE 修改设备配置并持久保存

**代码示例**：
```cpp
#include <bluefruit.h>
#include <Adafruit_LittleFS.h>

// 配置结构
struct DeviceConfig {
    char name[32];
    uint16_t interval;
    uint8_t enabled;
};

DeviceConfig config;

bool saveConfig() {
    File file = LittleFS.open("/device.cfg", "w");
    if (file) {
        file.write((uint8_t*)&config, sizeof(config));
        file.close();
        return true;
    }
    return false;
}

bool loadConfig() {
    File file = LittleFS.open("/device.cfg", "r");
    if (file && file.size() == sizeof(config)) {
        file.read((uint8_t*)&config, sizeof(config));
        file.close();
        return true;
    }
    // 默认配置
    strcpy(config.name, "XIAO-nRF52");
    config.interval = 1000;
    config.enabled = 1;
    return false;
}
```

### 场景2：传感器数据缓冲

**需求描述**：BLE 连接断开时缓存传感器数据

**代码示例**：
```cpp
#include <Adafruit_LittleFS.h>

#define MAX_BUFFER 100

struct SensorData {
    uint32_t timestamp;
    float temperature;
    float humidity;
};

void bufferSensorData(SensorData &data) {
    File file = LittleFS.open("/buffer.dat", "a");
    if (file) {
        file.write((uint8_t*)&data, sizeof(data));
        file.close();
    }
}

int getBufferedCount() {
    File file = LittleFS.open("/buffer.dat", "r");
    if (file) {
        size_t count = file.size() / sizeof(SensorData);
        file.close();
        return count;
    }
    return 0;
}

void clearBuffer() {
    LittleFS.remove("/buffer.dat");
}
```

### 场景3：OTA 固件存储

**需求描述**：接收 OTA 数据并存储到外部 Flash

**代码示例**：
```cpp
#include <Adafruit_LittleFS.h>

// 写入 OTA 数据块
bool writeOTAChunk(uint32_t offset, uint8_t* data, size_t len) {
    File file = LittleFS.open("/firmware.bin", "a");
    if (file) {
        size_t written = file.write(data, len);
        file.close();
        return (written == len);
    }
    return false;
}

// 验证固件大小
uint32_t getOTASize() {
    File file = LittleFS.open("/firmware.bin", "r");
    if (file) {
        uint32_t size = file.size();
        file.close();
        return size;
    }
    return 0;
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：Flash 深度睡眠模式
- **问题描述**：nRF52840 外部 Flash 默认不休眠，导致深睡电流偏高
- **解决方案**：深睡前发送 Deep Power Down 命令 (0xB9)

```cpp
// 进入深睡前关闭外部 Flash
#include <Adafruit_LittleFS.h>

void sleepWithFlashPowerDown() {
    LittleFS.end();  // 先卸载文件系统
    // 发送 Deep Power Down 命令
    // 需要通过 SPI 直接操作
    sd_power_system_off();
}
```

### 陷阱2：文件系统未格式化
- **问题描述**：首次使用 LittleFS 时可能挂载失败
- **解决方案**：检测挂载失败后自动格式化

```cpp
if (!LittleFS.begin()) {
    Serial.println("格式化文件系统...");
    LittleFS.format();
    LittleFS.begin();
}
```

### 陷阱3：库选择差异
- **问题描述**：`Seeed nRF52 Boards` 和 `Seeed nRF52 mbed-enabled Boards` 的文件系统 API 略有不同
- **解决方案**：建议使用 `mbed-enabled` 版本以获得更好的兼容性

### 陷阱4：写入周期限制
- **问题描述**：Flash 有写入周期限制（通常 10K-100K 次）
- **解决方案**：避免频繁写入相同位置，使用磨损均衡策略

### 陷阱5：文件句柄未关闭
- **问题描述**：文件操作后未关闭可能导致数据丢失
- **解决方案**：始终在操作完成后调用 `file.close()`

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| Seeed nRF52 Boards | InternalFS 直接可用 |
| mbed-enabled Boards | 文件系统 API 更完整，推荐使用 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 存储资源对比

| 存储位置 | 容量 | 用途 |
|---------|------|------|
| 内部 Flash | 1MB | 程序 + InternalFS |
| 外部 Flash | 2MB | LittleFS 数据存储 |
| RAM | 256KB | 运行时数据 |

## 相关资源

- Seeed nRF52 Boards：https://github.com/Seeed-Studio/Seeed_Arduino_Boards
- Adafruit nRF52 LittleFS：https://github.com/adafruit/Adafruit_nRF52_Arduino/tree/master/libraries/Adafruit_LittleFS
- Nordic Infocenter：https://infocenter.nordicsemi.com/topic/com.nordic.infocenter.nrf52840.ps/
