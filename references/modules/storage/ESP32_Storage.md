# ESP32 存储管理

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C5 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库（Preferences、SPIFFS、LittleFS 为内置库）

## 核心 API 速查表

### Preferences（键值对存储）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Preferences.begin()` | `name, readOnly` | `bool` | 打开命名空间，readOnly 默认 false |
| `Preferences.end()` | 无 | `void` | 关闭命名空间 |
| `putInt()` | `key, value` | `size_t` | 存储 int 类型值 |
| `getInt()` | `key, defaultValue` | `int32_t` | 读取 int 类型值 |
| `putString()` | `key, value` | `size_t` | 存储 String 类型值 |
| `getString()` | `key, defaultValue` | `String` | 读取 String 类型值 |
| `putBytes()` | `key, data, len` | `size_t` | 存储二进制数据 |
| `getBytes()` | `key, buf, len` | `size_t` | 读取二进制数据 |
| `remove()` | `key` | `bool` | 删除指定键 |
| `clear()` | 无 | `bool` | 清空当前命名空间 |
| `isKey()` | `key` | `bool` | 检查键是否存在 |

### SPIFFS/LittleFS（文件系统）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `SPIFFS.begin()` | `formatOnFail` | `bool` | 挂载 SPIFFS |
| `SPIFFS.format()` | 无 | `bool` | 格式化 SPIFFS |
| `SPIFFS.open()` | `path, mode` | `File` | 打开文件 |
| `SPIFFS.exists()` | `path` | `bool` | 检查文件是否存在 |
| `SPIFFS.remove()` | `path` | `bool` | 删除文件 |
| `SPIFFS.totalBytes()` | 无 | `size_t` | 获取总容量 |
| `SPIFFS.usedBytes()` | 无 | `size_t` | 获取已用空间 |

### SD 卡（XIAO ESP32S3 Sense）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `SD.begin()` | `csPin` | `bool` | 初始化 SD 卡，Sense 默认 CS 为 21 |
| `SD.cardType()` | 无 | `uint8_t` | 获取卡类型 |
| `SD.cardSize()` | 无 | `uint64_t` | 获取卡容量 |
| `SD.open()` | `path, mode` | `File` | 打开文件 |
| `SD.exists()` | `path` | `bool` | 检查文件是否存在 |

## 最小示例代码

### Preferences 键值存储

```cpp
/*
 * Preferences 键值存储示例
 * 硬件: XIAO ESP32S3
 * 功能: 演示配置数据的持久化存储
 */

#include <Preferences.h>

Preferences preferences;

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 打开命名空间（可读写模式）
    preferences.begin("my-app", false);

    // 读取配置（首次运行返回默认值）
    int bootCount = preferences.getInt("bootCount", 0);
    bootCount++;
    Serial.printf("启动次数: %d\n", bootCount);

    // 保存配置
    preferences.putInt("bootCount", bootCount);

    // 存储字符串
    preferences.putString("deviceName", "XIAO-S3");
    Serial.printf("设备名: %s\n", preferences.getString("deviceName", "未设置").c_str());

    // 关闭命名空间
    preferences.end();
}

void loop() {
    // 主循环
}
```

### SPIFFS 文件操作

```cpp
/*
 * SPIFFS 文件系统示例
 * 硬件: XIAO ESP32S3
 * 功能: 演示文件读写操作
 */

#include <SPIFFS.h>
#include <FS.h>

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 挂载 SPIFFS
    if (!SPIFFS.begin(true)) {
        Serial.println("SPIFFS 挂载失败");
        return;
    }

    // 写入文件
    File file = SPIFFS.open("/test.txt", FILE_WRITE);
    if (file) {
        file.println("Hello XIAO ESP32S3!");
        file.close();
        Serial.println("文件写入成功");
    }

    // 读取文件
    file = SPIFFS.open("/test.txt", FILE_READ);
    if (file) {
        Serial.println("文件内容:");
        while (file.available()) {
            Serial.write(file.read());
        }
        file.close();
    }

    // 打印存储信息
    Serial.printf("总容量: %u bytes\n", SPIFFS.totalBytes());
    Serial.printf("已用空间: %u bytes\n", SPIFFS.usedBytes());
}

void loop() {
}
```

### SD 卡操作（XIAO ESP32S3 Sense）

```cpp
/*
 * SD 卡文件系统示例
 * 硬件: XIAO ESP32S3 Sense
 * 功能: 演示 SD 卡读写操作
 * 注意: Sense 扩展板 SD 卡 CS 引脚为 GPIO21
 */

#include <SD.h>
#include <FS.h>

void listDir(fs::FS &fs, const char *dirname, uint8_t levels) {
    Serial.printf("列出目录: %s\n", dirname);
    File root = fs.open(dirname);
    if (!root.isDirectory()) {
        Serial.println("不是目录");
        return;
    }
    File file = root.openNextFile();
    while (file) {
        if (file.isDirectory()) {
            Serial.print("  DIR : ");
            Serial.println(file.name());
            if (levels) listDir(fs, file.path(), levels - 1);
        } else {
            Serial.print("  FILE: ");
            Serial.print(file.name());
            Serial.print("  SIZE: ");
            Serial.println(file.size());
        }
        file = root.openNextFile();
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 初始化 SD 卡（Sense 板 CS 为 21）
    if (!SD.begin(21)) {
        Serial.println("SD 卡挂载失败");
        return;
    }

    uint8_t cardType = SD.cardType();
    if (cardType == CARD_NONE) {
        Serial.println("未检测到 SD 卡");
        return;
    }

    // 打印卡信息
    Serial.print("SD 卡类型: ");
    switch (cardType) {
        case CARD_MMC: Serial.println("MMC"); break;
        case CARD_SD: Serial.println("SD"); break;
        case CARD_SDHC: Serial.println("SDHC"); break;
        default: Serial.println("未知"); break;
    }

    Serial.printf("卡容量: %llu MB\n", SD.cardSize() / (1024 * 1024));

    // 列出根目录
    listDir(SD, "/", 0);

    // 写入测试文件
    File file = SD.open("/test.txt", FILE_WRITE);
    if (file) {
        file.println("XIAO ESP32S3 Sense SD 测试");
        file.close();
        Serial.println("测试文件写入成功");
    }
}

void loop() {
}
```

## 典型应用场景

### 场景1：WiFi 配置持久化

**需求描述**：保存 WiFi 凭据，设备重启后自动连接

**代码示例**：
```cpp
#include <Preferences.h>
#include <WiFi.h>

Preferences preferences;

void saveWiFiConfig(const char* ssid, const char* password) {
    preferences.begin("wifi-config", false);
    preferences.putString("ssid", ssid);
    preferences.putString("password", password);
    preferences.end();
    Serial.println("WiFi 配置已保存");
}

bool loadWiFiConfig(String &ssid, String &password) {
    preferences.begin("wifi-config", true);  // 只读模式
    ssid = preferences.getString("ssid", "");
    password = preferences.getString("password", "");
    preferences.end();
    return (ssid.length() > 0);
}

void clearWiFiConfig() {
    preferences.begin("wifi-config", false);
    preferences.clear();
    preferences.end();
    Serial.println("WiFi 配置已清除");
}

void setup() {
    Serial.begin(115200);

    String ssid, password;
    if (loadWiFiConfig(ssid, password)) {
        Serial.printf("连接到: %s\n", ssid.c_str());
        WiFi.begin(ssid.c_str(), password.c_str());
        // 等待连接...
    }
}
```

### 场景2：数据日志记录

**需求描述**：将传感器数据记录到 SD 卡

**代码示例**：
```cpp
#include <SD.h>
#include <SPI.h>

void logData(const char* filename, const char* data) {
    File file = SD.open(filename, FILE_APPEND);
    if (file) {
        file.println(data);
        file.close();
    } else {
        Serial.println("无法打开日志文件");
    }
}

void setup() {
    Serial.begin(115200);
    if (!SD.begin(21)) {  // Sense 板
        Serial.println("SD 卡初始化失败");
        return;
    }

    // 记录带时间戳的数据
    char logEntry[64];
    snprintf(logEntry, sizeof(logEntry), "[%lu] 温度: 25.5C, 湿度: 60%%", millis());
    logData("/sensor.log", logEntry);
}
```

### 场景3：JSON 配置文件

**需求描述**：使用 SPIFFS 存储 JSON 格式的复杂配置

**代码示例**：
```cpp
#include <SPIFFS.h>
#include <ArduinoJson.h>

struct Config {
    char deviceName[32];
    int sampleRate;
    bool enabled;
};

bool saveConfig(const Config &config) {
    File file = SPIFFS.open("/config.json", FILE_WRITE);
    if (!file) return false;

    JsonDocument doc;
    doc["deviceName"] = config.deviceName;
    doc["sampleRate"] = config.sampleRate;
    doc["enabled"] = config.enabled;

    serializeJson(doc, file);
    file.close();
    return true;
}

bool loadConfig(Config &config) {
    File file = SPIFFS.open("/config.json", FILE_READ);
    if (!file) return false;

    JsonDocument doc;
    deserializeJson(doc, file);
    file.close();

    strlcpy(config.deviceName, doc["deviceName"] | "XIAO", sizeof(config.deviceName));
    config.sampleRate = doc["sampleRate"] | 1000;
    config.enabled = doc["enabled"] | true;
    return true;
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：Preferences 命名空间冲突
- **问题描述**：不同命名空间中的相同键名不会冲突，但忘记调用 `end()` 可能导致数据未正确写入
- **解决方案**：操作完成后务必调用 `preferences.end()`

### 陷阱2：SPIFFS 容量限制
- **问题描述**：SPIFFS 分区大小有限（通常 1-3MB），不适合存储大量数据
- **解决方案**：大容量数据存储使用 SD 卡；定期清理过期文件

### 陷阱3：SD 卡 CS 引脚
- **问题描述**：XIAO ESP32S3 Sense 的 SD 卡 CS 引脚是 GPIO21，不是标准 D10
- **解决方案**：使用 `SD.begin(21)` 而非 `SD.begin()` 或 `SD.begin(SS)`

### 陷阱4：SD 卡格式要求
- **问题描述**：SD 卡必须是 FAT32 格式，容量 ≤ 32GB
- **解决方案**：使用前确保 SD 卡已格式化为 FAT32

### 陷阱5：文件路径格式
- **问题描述**：路径必须以 `/` 开头
- **解决方案**：使用 `/dir/file.txt` 而非 `dir/file.txt`

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | SPIFFS 为默认文件系统，LittleFS 需手动选择 |
| 3.0.x | 推荐使用 LittleFS，SPIFFS 标记为 deprecated |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 存储类型对比

| 存储类型 | 容量 | 速度 | 适用场景 | 掉电保留 |
|---------|------|------|----------|---------|
| Preferences | ~4KB | 快 | 配置参数、计数器 | 是 |
| SPIFFS | 1-3MB | 中 | 小文件、Web 资源 | 是 |
| SD 卡 | ≤32GB | 慢 | 数据日志、大文件 | 是 |

## 相关资源

- 官方文档：https://docs.espressif.com/projects/arduino-esp32/en/latest/api/storage.html
- Preferences 示例：https://github.com/espressif/arduino-esp32/tree/master/libraries/Preferences/examples
- SPIFFS 示例：https://github.com/espressif/arduino-esp32/tree/master/libraries/SPIFFS/examples
- SD 示例：https://github.com/espressif/arduino-esp32/tree/master/libraries/SD/examples
