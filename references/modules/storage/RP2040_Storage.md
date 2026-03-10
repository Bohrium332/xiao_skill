# RP2040 存储管理

## 适用范围

- **支持板型**：XIAO RP2040 / RP2350
- **框架版本**：arduino-pico (Earle Philhower)
- **库依赖**：无需额外库（LittleFS、FlashFS 为内置库）

## 核心 API 速查表

### LittleFS（内部 Flash）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `LittleFS.begin()` | 无 | `bool` | 挂载 LittleFS |
| `LittleFS.begin(lfs_size)` | `size` | `bool` | 指定文件系统大小 |
| `LittleFS.format()` | 无 | `bool` | 格式化文件系统 |
| `LittleFS.open()` | `path, mode` | `File` | 打开文件 |
| `LittleFS.exists()` | `path` | `bool` | 检查文件是否存在 |
| `LittleFS.remove()` | `path` | `bool` | 删除文件 |
| `LittleFS.rename()` | `from, to` | `bool` | 重命名文件 |
| `LittleFS.mkdir()` | `path` | `bool` | 创建目录 |
| `LittleFS.rmdir()` | `path` | `bool` | 删除目录 |
| `LittleFS.totalBytes()` | 无 | `size_t` | 总容量 |
| `LittleFS.usedBytes()` | 无 | `size_t` | 已用空间 |

### File 对象操作

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `file.read()` | `buf, len` | `size_t` | 读取数据到缓冲区 |
| `file.write()` | `buf, len` | `size_t` | 写入数据 |
| `file.print()` | `str` | `size_t` | 写入字符串 |
| `file.println()` | `str` | `size_t` | 写入一行 |
| `file.available()` | 无 | `int` | 可读取字节数 |
| `file.seek()` | `pos` | `bool` | 移动文件指针 |
| `file.position()` | 无 | `size_t` | 当前位置 |
| `file.size()` | 无 | `size_t` | 文件大小 |
| `file.close()` | 无 | `void` | 关闭文件 |
| `file.isDirectory()` | 无 | `bool` | 是否为目录 |
| `file.openNextFile()` | 无 | `File` | 打开下一个文件 |

### EEPROM 模拟

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `EEPROM.begin()` | `size` | `void` | 初始化 EEPROM |
| `EEPROM.write()` | `addr, val` | `void` | 写入字节 |
| `EEPROM.read()` | `addr` | `uint8_t` | 读取字节 |
| `EEPROM.put()` | `addr, val` | `void` | 写入任意类型 |
| `EEPROM.get()` | `addr, val` | `void` | 读取任意类型 |
| `EEPROM.commit()` | 无 | `bool` | 提交更改 |
| `EEPROM.end()` | 无 | `void` | 结束并提交 |

## 最小示例代码

### LittleFS 基本操作

```cpp
/*
 * LittleFS 文件系统示例
 * 硬件: XIAO RP2040
 * 功能: 演示文件读写和目录操作
 */

#include <LittleFS.h>

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 挂载 LittleFS（分配 64KB 空间）
    if (!LittleFS.begin(64 * 1024)) {
        Serial.println("LittleFS 挂载失败，正在格式化...");
        LittleFS.format();
        if (!LittleFS.begin(64 * 1024)) {
            Serial.println("格式化失败！");
            return;
        }
    }

    Serial.println("LittleFS 挂载成功");

    // 写入文件
    File file = LittleFS.open("/hello.txt", "w");
    if (file) {
        file.println("Hello XIAO RP2040!");
        file.println("LittleFS 测试成功");
        file.close();
        Serial.println("文件写入成功");
    } else {
        Serial.println("文件打开失败");
    }

    // 读取文件
    file = LittleFS.open("/hello.txt", "r");
    if (file) {
        Serial.println("\n文件内容:");
        while (file.available()) {
            Serial.write(file.read());
        }
        file.close();
    }

    // 显示存储信息
    Serial.printf("\n总容量: %d bytes\n", LittleFS.totalBytes());
    Serial.printf("已用空间: %d bytes\n", LittleFS.usedBytes());
}

void loop() {
}
```

### EEPROM 模拟存储

```cpp
/*
 * EEPROM 配置存储示例
 * 硬件: XIAO RP2040
 * 功能: 使用 EEPROM 存储配置参数
 */

#include <EEPROM.h>

#define EEPROM_SIZE 256

// 配置结构（固定大小）
struct Config {
    uint32_t magic;       // 魔数，用于验证
    char deviceName[32];
    uint16_t sampleRate;
    uint8_t enabled;
    float calibration;
};

Config config;

void saveConfig() {
    EEPROM.put(0, config);
    EEPROM.commit();
    Serial.println("配置已保存");
}

bool loadConfig() {
    EEPROM.get(0, config);
    // 验证魔数
    if (config.magic == 0xDEADBEEF) {
        return true;
    }
    // 初始化默认配置
    config.magic = 0xDEADBEEF;
    strcpy(config.deviceName, "XIAO-RP2040");
    config.sampleRate = 1000;
    config.enabled = 1;
    config.calibration = 1.0;
    return false;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    EEPROM.begin(EEPROM_SIZE);

    // 加载配置
    if (loadConfig()) {
        Serial.println("加载已保存的配置");
    } else {
        Serial.println("使用默认配置");
        saveConfig();
    }

    // 显示配置
    Serial.printf("设备名: %s\n", config.deviceName);
    Serial.printf("采样率: %d ms\n", config.sampleRate);
    Serial.printf("使能状态: %s\n", config.enabled ? "开启" : "关闭");
    Serial.printf("校准系数: %.2f\n", config.calibration);

    // 修改配置示例
    config.sampleRate = 500;
    saveConfig();
}

void loop() {
}
```

### 目录遍历

```cpp
/*
 * 目录操作示例
 * 硬件: XIAO RP2040
 * 功能: 列出目录内容、创建/删除目录
 */

#include <LittleFS.h>

void listDir(const char* dirname, int depth = 0) {
    File root = LittleFS.open(dirname);
    if (!root) {
        Serial.printf("无法打开目录: %s\n", dirname);
        return;
    }

    if (!root.isDirectory()) {
        Serial.printf("不是目录: %s\n", dirname);
        return;
    }

    File file = root.openNextFile();
    while (file) {
        for (int i = 0; i < depth; i++) Serial.print("  ");

        if (file.isDirectory()) {
            Serial.printf("[%s]\n", file.name());
            listDir(file.path(), depth + 1);
        } else {
            Serial.printf("%s (%d bytes)\n", file.name(), file.size());
        }
        file = root.openNextFile();
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    LittleFS.begin(64 * 1024);

    // 创建目录结构
    LittleFS.mkdir("/data");
    LittleFS.mkdir("/data/logs");
    LittleFS.mkdir("/config");

    // 创建测试文件
    File f1 = LittleFS.open("/config/settings.txt", "w");
    if (f1) {
        f1.println("sample_rate=1000");
        f1.close();
    }

    File f2 = LittleFS.open("/data/logs/log1.txt", "w");
    if (f2) {
        f2.println("2024-01-01 System started");
        f2.close();
    }

    // 列出目录结构
    Serial.println("文件系统目录结构:");
    listDir("/");
}
```

## 典型应用场景

### 场景1：传感器数据日志

**需求描述**：定期记录传感器数据到文件

**代码示例**：
```cpp
#include <LittleFS.h>

void logSensorData(float temp, float humidity) {
    File logFile = LittleFS.open("/data/sensors.csv", "a");
    if (logFile) {
        logFile.printf("%lu,%.2f,%.2f\n", millis(), temp, humidity);
        logFile.close();
    }
}

void setup() {
    LittleFS.begin(128 * 1024);

    // 创建日志文件头
    if (!LittleFS.exists("/data/sensors.csv")) {
        LittleFS.mkdir("/data");
        File f = LittleFS.open("/data/sensors.csv", "w");
        if (f) {
            f.println("timestamp,temperature,humidity");
            f.close();
        }
    }
}

void loop() {
    static unsigned long lastLog = 0;
    if (millis() - lastLog > 60000) {  // 每分钟记录
        logSensorData(25.5, 60.0);
        lastLog = millis();
    }
}
```

### 场景2：JSON 配置文件

**需求描述**：使用 JSON 格式存储复杂配置

**代码示例**：
```cpp
#include <LittleFS.h>
#include <ArduinoJson.h>

bool saveJsonConfig() {
    File file = LittleFS.open("/config.json", "w");
    if (!file) return false;

    JsonDocument doc;
    doc["wifi"]["ssid"] = "MyNetwork";
    doc["wifi"]["password"] = "secret";
    doc["mqtt"]["server"] = "192.168.1.100";
    doc["mqtt"]["port"] = 1883;
    doc["interval"] = 5000;

    serializeJson(doc, file);
    file.close();
    return true;
}

bool loadJsonConfig() {
    File file = LittleFS.open("/config.json", "r");
    if (!file) return false;

    JsonDocument doc;
    deserializeJson(doc, file);
    file.close();

    const char* ssid = doc["wifi"]["ssid"];
    int interval = doc["interval"] | 1000;  // 默认值

    Serial.printf("SSID: %s, Interval: %d\n", ssid, interval);
    return true;
}
```

### 场景3：固件更新包存储

**需求描述**：存储 OTA 更新包

**代码示例**：
```cpp
#include <LittleFS.h>

#define UPDATE_FILE "/update.bin"

bool writeUpdateChunk(uint8_t* data, size_t len) {
    static File updateFile;

    if (!updateFile) {
        updateFile = LittleFS.open(UPDATE_FILE, "w");
    }

    if (updateFile) {
        return updateFile.write(data, len) == len;
    }
    return false;
}

bool finalizeUpdate() {
    // 验证并应用更新
    File f = LittleFS.open(UPDATE_FILE, "r");
    if (f) {
        size_t size = f.size();
        f.close();
        // 调用更新函数...
        return true;
    }
    return false;
}

void cleanupUpdate() {
    LittleFS.remove(UPDATE_FILE);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：Flash 空间分配
- **问题描述**：LittleFS 需要从 Flash 末尾分配空间，可能与程序空间冲突
- **解决方案**：使用 `LittleFS.begin(size)` 明确指定大小，或使用 `Tools > Flash Size` 配置

### 陷阱2：文件系统未初始化
- **问题描述**：首次使用时 LittleFS 未格式化，`begin()` 会失败
- **解决方案**：检测失败后调用 `format()`

```cpp
if (!LittleFS.begin()) {
    LittleFS.format();
    LittleFS.begin();
}
```

### 陷阱3：EEPROM 需要 commit
- **问题描述**：写入 EEPROM 后必须调用 `commit()` 才会保存
- **解决方案**：修改完成后立即调用 `EEPROM.commit()`

### 陷阱4：文件句柄限制
- **问题描述**：同时打开的文件数量有限
- **解决方案**：使用完毕后立即关闭文件

### 陷阱5：写入磨损
- **问题描述**：Flash 有写入次数限制
- **解决方案**：避免频繁写入同一位置，合并小写入为批量写入

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| arduino-pico 2.x | LittleFS API 稳定，支持动态分配 |
| arduino-pico 3.x | 增强了 Flash 布局灵活性 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 存储空间规划

XIAO RP2040 有 2MB Flash，建议规划如下：

| 用途 | 大小 | 说明 |
|------|------|------|
| 程序区 | ~1.5MB | Arduino 程序 |
| LittleFS | 256KB-512KB | 文件存储 |
| EEPROM 模拟 | 4KB | 配置参数 |

## 相关资源

- arduino-pico LittleFS：https://github.com/earlephilhower/arduino-pico/tree/master/libraries/LittleFS
- RP2040 数据手册：https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf
- ArduinoJson 库：https://arduinojson.org/
