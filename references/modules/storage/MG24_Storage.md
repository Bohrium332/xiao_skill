# MG24 存储管理

## 适用范围

- **支持板型**：XIAO MG24 / MG24 Sense
- **框架版本**：Silicon Labs Arduino 2.2.x / 2.3.x
- **库依赖**：无需额外库（NVM3、LittleFS 为内置）

## 核心 API 速查表

### NVM3（非易失性存储）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `nvm3_init()` | `handle, cache` | `Ecode_t` | 初始化 NVM3 |
| `nvm3_writeData()` | `handle, key, data, len` | `Ecode_t` | 写入数据 |
| `nvm3_readData()` | `handle, key, data, len` | `Ecode_t` | 读取数据 |
| `nvm3_deleteObject()` | `handle, key` | `Ecode_t` | 删除对象 |
| `nvm3_countObjects()` | `handle` | `Ecode_t` | 统计对象数 |
| `nvm3_getSize()` | `handle, key` | `size_t` | 获取对象大小 |

### EEPROM 模拟（Arduino 兼容）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `EEPROM.begin()` | `size` | `void` | 初始化 EEPROM |
| `EEPROM.write()` | `addr, val` | `void` | 写入字节 |
| `EEPROM.read()` | `addr` | `uint8_t` | 读取字节 |
| `EEPROM.put()` | `addr, val` | `void` | 写入任意类型 |
| `EEPROM.get()` | `addr, val` | `void` | 读取任意类型 |
| `EEPROM.commit()` | 无 | `bool` | 提交更改 |
| `EEPROM.length()` | 无 | `size_t` | 获取总大小 |

### Flash 文件系统

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `LittleFS.begin()` | 无 | `bool` | 挂载文件系统 |
| `LittleFS.format()` | 无 | `bool` | 格式化 |
| `LittleFS.open()` | `path, mode` | `File` | 打开文件 |
| `LittleFS.exists()` | `path` | `bool` | 检查文件存在 |
| `LittleFS.remove()` | `path` | `bool` | 删除文件 |

## 最小示例代码

### EEPROM 配置存储

```cpp
/*
 * EEPROM 配置存储示例
 * 硬件: XIAO MG24
 * 功能: 使用 EEPROM 存储设备配置
 */

#include <EEPROM.h>

#define EEPROM_SIZE 256
#define CONFIG_MAGIC 0xCAFE

struct DeviceConfig {
    uint16_t magic;
    char deviceName[32];
    uint32_t sampleInterval;
    uint8_t logLevel;
    float calibrationFactor;
};

DeviceConfig config;

void saveConfig() {
    EEPROM.put(0, config);
    EEPROM.commit();
    Serial.println("配置已保存");
}

bool loadConfig() {
    EEPROM.get(0, config);

    if (config.magic == CONFIG_MAGIC) {
        return true;
    }

    // 初始化默认配置
    config.magic = CONFIG_MAGIC;
    strcpy(config.deviceName, "XIAO-MG24");
    config.sampleInterval = 1000;
    config.logLevel = 2;
    config.calibrationFactor = 1.0;
    saveConfig();
    return false;
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    EEPROM.begin(EEPROM_SIZE);

    if (loadConfig()) {
        Serial.println("加载已保存配置");
    } else {
        Serial.println("初始化默认配置");
    }

    Serial.printf("设备名: %s\n", config.deviceName);
    Serial.printf("采样间隔: %lu ms\n", config.sampleInterval);
    Serial.printf("日志级别: %d\n", config.logLevel);
    Serial.printf("校准系数: %.3f\n", config.calibrationFactor);
}

void loop() {
}
```

### LittleFS 文件操作

```cpp
/*
 * LittleFS 文件系统示例
 * 硬件: XIAO MG24
 * 功能: 文件读写和目录管理
 */

#include <LittleFS.h>

void setup() {
    Serial.begin(115200);
    delay(1000);

    // 挂载 LittleFS
    if (!LittleFS.begin()) {
        Serial.println("LittleFS 挂载失败，正在格式化...");
        if (LittleFS.format()) {
            Serial.println("格式化成功");
            LittleFS.begin();
        } else {
            Serial.println("格式化失败");
            return;
        }
    }

    Serial.println("LittleFS 挂载成功");

    // 写入配置文件
    File configFile = LittleFS.open("/config.txt", "w");
    if (configFile) {
        configFile.println("device=XIAO_MG24");
        configFile.println("version=1.0.0");
        configFile.println("interval=5000");
        configFile.close();
        Serial.println("配置文件已创建");
    }

    // 创建数据目录
    LittleFS.mkdir("/data");

    // 读取配置文件
    configFile = LittleFS.open("/config.txt", "r");
    if (configFile) {
        Serial.println("\n配置文件内容:");
        while (configFile.available()) {
            Serial.write(configFile.read());
        }
        configFile.close();
    }

    // 列出文件系统
    Serial.println("\n文件列表:");
    File root = LittleFS.open("/", "r");
    File entry = root.openNextFile();
    while (entry) {
        if (entry.isDirectory()) {
            Serial.printf("  [DIR] %s\n", entry.name());
        } else {
            Serial.printf("  %s (%d bytes)\n", entry.name(), entry.size());
        }
        entry = root.openNextFile();
    }
}

void loop() {
}
```

### 传感器数据日志

```cpp
/*
 * 数据日志示例
 * 硬件: XIAO MG24 Sense
 * 功能: 记录传感器数据到文件
 */

#include <LittleFS.h>

#define LOG_FILE "/data/sensor_log.csv"
#define MAX_LOG_SIZE 100000  // 100KB 限制

void initLogger() {
    LittleFS.begin();
    if (!LittleFS.exists("/data")) {
        LittleFS.mkdir("/data");
    }

    // 检查日志文件大小，超过限制则归档
    if (LittleFS.exists(LOG_FILE)) {
        File f = LittleFS.open(LOG_FILE, "r");
        if (f && f.size() > MAX_LOG_SIZE) {
            // 归档旧日志
            char archiveName[32];
            snprintf(archiveName, sizeof(archiveName),
                     "/data/log_%lu.csv", millis());
            LittleFS.rename(LOG_FILE, archiveName);
        }
        if (f) f.close();
    }

    // 写入 CSV 头
    if (!LittleFS.exists(LOG_FILE)) {
        File f = LittleFS.open(LOG_FILE, "w");
        if (f) {
            f.println("timestamp,temperature,humidity,pressure");
            f.close();
        }
    }
}

void logSensorData(float temp, float hum, float press) {
    File logFile = LittleFS.open(LOG_FILE, "a");
    if (logFile) {
        logFile.printf("%lu,%.2f,%.2f,%.2f\n",
                       millis(), temp, hum, press);
        logFile.close();
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    initLogger();
    Serial.println("数据记录器已初始化");

    // 记录测试数据
    for (int i = 0; i < 10; i++) {
        logSensorData(25.0 + i * 0.1, 60.0 + i, 1013.25 + i * 0.01);
    }
    Serial.println("测试数据已记录");
}

void loop() {
    static unsigned long lastLog = 0;
    if (millis() - lastLog > 60000) {  // 每分钟记录
        // 读取实际传感器并记录
        // logSensorData(readTemp(), readHum(), readPress());
        lastLog = millis();
    }
}
```

## 典型应用场景

### 场景1：Matter/Thread 设备配置

**需求描述**：存储 Matter 网络配置和设备状态

**代码示例**：
```cpp
#include <EEPROM.h>

struct MatterConfig {
    uint16_t magic;
    uint8_t fabricIndex;
    uint8_t endpoint;
    uint16_t clusterId;
    uint32_t lastCommissioned;
};

MatterConfig matterConfig;

void saveMatterConfig() {
    EEPROM.put(0, matterConfig);
    EEPROM.commit();
}

void loadMatterConfig() {
    EEPROM.get(0, matterConfig);
    if (matterConfig.magic != 0xCAFE) {
        matterConfig.magic = 0xCAFE;
        matterConfig.fabricIndex = 0;
        matterConfig.endpoint = 1;
        matterConfig.clusterId = 0x0006;  // On/Off
        matterConfig.lastCommissioned = 0;
        saveMatterConfig();
    }
}
```

### 场景2：固件更新状态

**需求描述**：记录 OTA 更新进度和状态

**代码示例**：
```cpp
#include <LittleFS.h>

struct OTAState {
    uint32_t totalSize;
    uint32_t receivedSize;
    uint16_t chunkCount;
    uint8_t status;  // 0=空闲, 1=进行中, 2=完成, 3=失败
};

OTAState otaState;

bool saveOTAState() {
    File f = LittleFS.open("/ota_state.bin", "w");
    if (f) {
        f.write((uint8_t*)&otaState, sizeof(otaState));
        f.close();
        return true;
    }
    return false;
}

bool loadOTAState() {
    File f = LittleFS.open("/ota_state.bin", "r");
    if (f && f.size() == sizeof(otaState)) {
        f.read((uint8_t*)&otaState, sizeof(otaState));
        f.close();
        return true;
    }
    return false;
}

void clearOTAState() {
    LittleFS.remove("/ota_state.bin");
    memset(&otaState, 0, sizeof(otaState));
}
```

### 场景3：传感器校准数据

**需求描述**：存储传感器校准参数

**代码示例**：
```cpp
#include <EEPROM.h>

struct IMUCalibration {
    float accelOffset[3];
    float gyroOffset[3];
    float magOffset[3];
    uint32_t timestamp;
};

IMUCalibration imuCal;

void saveIMUCalibration() {
    EEPROM.put(64, imuCal);  // 从地址64开始
    EEPROM.commit();
}

void loadIMUCalibration() {
    EEPROM.get(64, imuCal);
}

bool hasValidCalibration() {
    return (imuCal.timestamp > 0);
}

void applyCalibration(float ax, float ay, float az,
                      float &cx, float &cy, float &cz) {
    cx = ax - imuCal.accelOffset[0];
    cy = ay - imuCal.accelOffset[1];
    cz = az - imuCal.accelOffset[2];
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：Flash Deep Power Down
- **问题描述**：外部 Flash 进入深度休眠后可能影响存储功能
- **解决方案**：深睡前正确卸载文件系统，唤醒后重新挂载

```cpp
void enterDeepSleep() {
    LittleFS.end();  // 卸载文件系统
    // 发送 0xB9 命令进入 Deep Power Down
    LowPower.deepSleep(60000);
}

void wakeUp() {
    // 唤醒后重新挂载
    LittleFS.begin();
}
```

### 陷阱2：EEPROM 提交延迟
- **问题描述**：EEPROM.write() 不会立即写入 Flash
- **解决方案**：重要数据写入后立即调用 `EEPROM.commit()`

### 陷阱3：存储空间规划
- **问题描述**：MG24 有 1536KB 内部 Flash + 4MB 外部 Flash
- **解决方案**：配置用 EEPROM，大数据用 LittleFS

### 陷阱4：Deep Sleep 后变砖风险
- **问题描述**：不当的 Flash 操作可能导致无法上传程序
- **解决方案**：
  - 复位时将 PC1 拉低可进入恢复模式
  - 避免不必要地让 Flash 进入 Deep Power Down

### 陷阱5：库版本兼容性
- **问题描述**：某些存储 API 需要较新的板包版本
- **解决方案**：确保板包版本 ≥ 2.2.0

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.2.x | 基础 EEPROM 和 LittleFS 支持 |
| 2.3.x | 增强存储功能，支持更多 Flash 操作 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 存储资源规划

| 存储类型 | 容量 | 用途 | 速度 |
|---------|------|------|------|
| 内部 Flash | 1536KB | 程序 + NVM3 | 快 |
| 外部 Flash | 4MB | LittleFS 数据存储 | 中 |
| EEPROM 模拟 | 可配置 | 配置参数 | 快 |

## 相关资源

- Silicon Labs Arduino：https://github.com/SiliconLabs/arduino
- MG24 数据手册：https://www.silabs.com/documents/public/data-sheets/mg24-datasheet.pdf
- NVM3 文档：https://docs.silabs.com/gecko-platform/latest/service/api/group-nvm3
