# ESP32 OTA 固件升级

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C5 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库（内置 Update / HTTPUpdate / ArduinoOTA 库）

## 核心 API 速查表

### ArduinoOTA 库（本地网络 OTA）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `ArduinoOTA.begin()` | 无 | `void` | 启动 OTA 服务 |
| `ArduinoOTA.handle()` | 无 | `void` | 处理 OTA 请求（需在 loop 中调用） |
| `ArduinoOTA.onStart(callback)` | 回调函数 | `void` | 设置开始回调 |
| `ArduinoOTA.onEnd(callback)` | 回调函数 | `void` | 设置结束回调 |
| `ArduinoOTA.onProgress(callback)` | 回调函数 | `void` | 设置进度回调 |
| `ArduinoOTA.onError(callback)` | 回调函数 | `void` | 设置错误回调 |
| `ArduinoOTA.setHostname(name)` | 主机名 | `void` | 设置主机名 |
| `ArduinoOTA.setPassword(pwd)` | 密码 | `void` | 设置密码 |

### HTTPUpdate 库（HTTP OTA）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `httpUpdate.update(client, url)` | WiFiClient, URL | `t_httpUpdate_return` | 从 URL 更新 |
| `httpUpdate.update(client, host, port, url)` | WiFiClient, 主机, 端口, 路径 | `t_httpUpdate_return` | 从指定服务器更新 |
| `httpUpdate.setLedPin(pin, level)` | 引脚, 电平 | `void` | 设置进度 LED |
| `httpUpdate.rebootOnUpdate(reboot)` | 是否重启 | `void` | 设置是否自动重启 |

### HTTPUpdate 返回值

| 值 | 说明 |
|----|------|
| `HTTP_UPDATE_FAILED` | 更新失败 |
| `HTTP_UPDATE_NO_UPDATES` | 无可用更新 |
| `HTTP_UPDATE_OK` | 更新成功 |

### Update 库（底层 API）

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `Update.begin(size)` | 更新大小 | `bool` | 开始更新 |
| `Update.write(data, len)` | 数据, 长度 | `size_t` | 写入数据 |
| `Update.end()` | 无 | `bool` | 完成更新 |
| `Update.hasError()` | 无 | `bool` | 检查是否有错误 |
| `Update.getError()` | 无 | `uint8_t` | 获取错误码 |
| `Update.progress()` | 无 | `size_t` | 获取进度 |

## 最小示例代码

### ArduinoOTA（本地网络 OTA）

```cpp
/*
 * ESP32 ArduinoOTA 最小示例
 * 硬件: XIAO ESP32S3
 * 功能: 通过 Arduino IDE 进行无线 OTA 更新
 */

#include <WiFi.h>
#include <ArduinoOTA.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

void setup() {
    Serial.begin(115200);

    // 连接 WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    Serial.println("WiFi connected");
    Serial.println("IP: " + WiFi.localIP().toString());

    // 配置 ArduinoOTA
    ArduinoOTA.setHostname("XIAO-ESP32S3");
    // ArduinoOTA.setPassword("admin");  // 可选密码

    ArduinoOTA.onStart([]() {
        String type;
        if (ArduinoOTA.getCommand() == U_FLASH) {
            type = "sketch";
        } else {  // U_SPIFFS
            type = "filesystem";
        }
        Serial.println("Start updating " + type);
    });

    ArduinoOTA.onEnd([]() {
        Serial.println("\nEnd");
    });

    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
    });

    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("Error[%u]: ", error);
        if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
        else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
        else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
        else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
        else if (error == OTA_END_ERROR) Serial.println("End Failed");
    });

    ArduinoOTA.begin();

    Serial.println("OTA ready");
    Serial.println("Use Arduino IDE: Tools > Port > Network Ports");
}

void loop() {
    ArduinoOTA.handle();
    delay(10);
}
```

### HTTPUpdate（HTTP 服务器 OTA）

```cpp
/*
 * ESP32 HTTPUpdate 示例
 * 硬件: XIAO ESP32S3
 * 功能: 从 HTTP 服务器下载并更新固件
 */

#include <WiFi.h>
#include <HTTPUpdate.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// 固件 URL
#define FIRMWARE_URL "http://your-server.com/firmware.bin"

void setup() {
    Serial.begin(115200);

    // 连接 WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    Serial.println("WiFi connected");

    Serial.println("Starting OTA update...");

    WiFiClient client;

    // 配置进度 LED
    httpUpdate.setLedPin(LED_BUILTIN, LOW);

    // 设置回调
    httpUpdate.onStart([]() {
        Serial.println("HTTP Update started");
    });

    httpUpdate.onProgress([](int current, int total) {
        Serial.printf("Progress: %d / %d (%d%%)\n", current, total, (current * 100) / total);
    });

    httpUpdate.onEnd([]() {
        Serial.println("HTTP Update finished");
    });

    httpUpdate.onError([](int error) {
        Serial.printf("HTTP Update error: %d\n", error);
    });

    // 执行更新
    t_httpUpdate_return ret = httpUpdate.update(client, FIRMWARE_URL);

    switch (ret) {
        case HTTP_UPDATE_FAILED:
            Serial.printf("HTTP_UPDATE_FAILED Error (%d): %s\n",
                         httpUpdate.getLastError(),
                         httpUpdate.getLastErrorString().c_str());
            break;
        case HTTP_UPDATE_NO_UPDATES:
            Serial.println("HTTP_UPDATE_NO_UPDATES");
            break;
        case HTTP_UPDATE_OK:
            Serial.println("HTTP_UPDATE_OK");
            break;
    }
}

void loop() {
    // 更新后程序
    delay(1000);
}
```

## 典型应用场景

### 场景1：带版本检查的 OTA

**需求描述**：在更新前检查服务器上的固件版本

**代码示例**：
```cpp
/*
 * 带版本检查的 OTA
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

#define VERSION_URL "http://your-server.com/version.json"
#define FIRMWARE_URL "http://your-server.com/firmware.bin"

// 当前固件版本
const int FIRMWARE_VERSION = 1;

bool checkForUpdate() {
    HTTPClient http;
    http.begin(VERSION_URL);
    int httpCode = http.GET();

    if (httpCode == HTTP_CODE_OK) {
        String payload = http.getString();
        // 解析 JSON（简化示例）
        int serverVersion = payload.substring(
            payload.indexOf("\"version\":") + 11,
            payload.indexOf("}")
        ).toInt();

        Serial.printf("Current: v%d, Server: v%d\n", FIRMWARE_VERSION, serverVersion);

        if (serverVersion > FIRMWARE_VERSION) {
            Serial.println("New version available!");
            return true;
        }
    }
    http.end();
    return false;
}

void performOTA() {
    WiFiClient client;

    Serial.println("Starting OTA update...");

    t_httpUpdate_return ret = httpUpdate.update(client, FIRMWARE_URL);

    if (ret == HTTP_UPDATE_OK) {
        Serial.println("Update successful! Rebooting...");
    } else {
        Serial.println("Update failed!");
    }
}

void setup() {
    Serial.begin(115200);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected");

    // 检查更新
    if (checkForUpdate()) {
        performOTA();
    } else {
        Serial.println("No update available");
    }
}

void loop() {
    // 定期检查更新（每 24 小时）
    static unsigned long lastCheck = 0;
    if (millis() - lastCheck > 86400000) {  // 24 小时
        if (checkForUpdate()) {
            performOTA();
        }
        lastCheck = millis();
    }
    delay(1000);
}
```

### 场景2：HTTPS OTA（安全更新）

**需求描述**：使用 HTTPS 进行安全的 OTA 更新

**代码示例**：
```cpp
/*
 * HTTPS OTA 更新
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPUpdate.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

#define FIRMWARE_URL "https://your-server.com/firmware.bin"

// 根证书（示例）
const char* rootCACertificate = \
"-----BEGIN CERTIFICATE-----\n" \
"MIIDujCCAqKgAwIBAgILBAAAAAABD4Ym5g0wDQYJKoZIhvcNAQEFBQAwTDEgMB4G\n" \
"A1UECxMXR2xvYmFsU2lnbiBSb290IENBIC0gUjIxEzARBgNVBAoTCkdsb2JhbFNp\n" \
"Z24xEzARBgNVBAMTCkdsb2JhbFNpZ24wHhcNMDYxMjE1MDgwMDAwWhcNMjExMjE1\n" \
"MDgwMDAwWjBMMSAwHgYDVQQLExdHbG9iYWxTaWduIFJvb3QgQ0EgLSBSMjETMBEG\n" \
"A1UEChMKR2xvYmFsU2lnbjETMBEGA1UEAxMKR2xvYmFsU2lnbjCCASIwDQYJKoZI\n" \
"hvcNAQEBBQADggEPADCCAQoCggEBAKbPJA6+Lm8omUVCxKs+IVSbC9N/hHD6ErPL\n" \
"v4dfxn+G07IwXNb9rfF73OX4YJYJkhD10FPe+3t+c4isUoh7SqbKSaZeqKeMWhG8\n" \
"eoLrvozps6yWJQeXSpkqBy+0Hne/ig+1EwXX+gPQFpEP+1y+r5tGc0B9OXjE0LdA\n" \
"-----END CERTIFICATE-----\n";

void setup() {
    Serial.begin(115200);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected");

    // 配置 HTTPS 客户端
    WiFiClientSecure client;
    client.setCACert(rootCACertificate);

    Serial.println("Starting HTTPS OTA update...");

    t_httpUpdate_return ret = httpUpdate.update(client, FIRMWARE_URL);

    switch (ret) {
        case HTTP_UPDATE_FAILED:
            Serial.printf("Update failed: %s\n", httpUpdate.getLastErrorString().c_str());
            break;
        case HTTP_UPDATE_NO_UPDATES:
            Serial.println("No updates");
            break;
        case HTTP_UPDATE_OK:
            Serial.println("Update OK");
            break;
    }
}

void loop() {
    delay(1000);
}
```

### 场景3：OTA + Web 服务器

**需求描述**：通过 Web 界面触发 OTA 更新

**代码示例**：
```cpp
/*
 * Web 服务器 OTA
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>
#include <WebServer.h>
#include <HTTPUpdate.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

WebServer server(80);
bool otaInProgress = false;

const char indexHtml[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <title>XIAO ESP32S3 OTA</title>
</head>
<body>
    <h1>OTA Firmware Update</h1>
    <form action="/update" method="post" enctype="multipart/form-data">
        <input type="file" name="firmware" accept=".bin">
        <button type="submit">Upload Firmware</button>
    </form>
    <p><a href="/check">Check for Updates</a></p>
</body>
</html>
)rawliteral";

void handleRoot() {
    server.send(200, "text/html", indexHtml);
}

void handleUpdate() {
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("Update: %s\n", upload.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
            Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
        } else {
            Update.printError(Serial);
        }
    }
}

void handleUpdateEnd() {
    server.send(200, "text/plain", "Update complete, rebooting...");
    delay(1000);
    ESP.restart();
}

void setup() {
    Serial.begin(115200);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected");
    Serial.println("IP: " + WiFi.localIP().toString());

    server.on("/", handleRoot);
    server.on("/update", HTTP_POST, handleUpdateEnd, handleUpdate);

    server.begin();
    Serial.println("HTTP server started");
    Serial.println("Visit http://" + WiFi.localIP().toString() + "/ to update firmware");
}

void loop() {
    server.handleClient();
    delay(2);
}
```

### 场景4：双分区 OTA（AB 切换）

**需求描述**：在两个 OTA 分区之间切换

**代码示例**：
```cpp
/*
 * 双分区 OTA 管理
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>
#include <ArduinoOTA.h>
#include <esp_partition.h>
#include <esp_ota_ops.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

void printPartitionInfo() {
    const esp_partition_t* running = esp_ota_get_running_partition();
    const esp_partition_t* next = esp_ota_get_next_update_partition(NULL);

    Serial.println("\n=== Partition Info ===");
    Serial.printf("Running partition: %s (offset: 0x%x, size: %d)\n",
                  running->label, running->address, running->size);
    Serial.printf("Next update partition: %s (offset: 0x%x, size: %d)\n",
                  next->label, next->address, next->size);
    Serial.println("======================\n");
}

void rollback() {
    Serial.println("Attempting rollback...");
    esp_err_t err = esp_ota_set_boot_partition(esp_ota_get_next_update_partition(NULL));
    if (err == ESP_OK) {
        Serial.println("Rollback successful, rebooting...");
        ESP.restart();
    } else {
        Serial.println("Rollback failed!");
    }
}

void setup() {
    Serial.begin(115200);

    Serial.println("\n\n=== Boot ===");
    Serial.println("Firmware Version: 1.0");

    // 打印分区信息
    printPartitionInfo();

    // 检查 OTA 状态
    esp_ota_img_states_t ota_state;
    const esp_partition_t* running = esp_ota_get_running_partition();
    if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK) {
        if (ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
            Serial.println("OTA update verified, marking as valid");
            esp_ota_mark_app_valid_cancel_rollback();
        }
    }

    // 连接 WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected");

    ArduinoOTA.begin();
    Serial.println("OTA ready");
}

void loop() {
    ArduinoOTA.handle();

    // 检查串口命令
    if (Serial.available()) {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();

        if (cmd == "info") {
            printPartitionInfo();
        } else if (cmd == "rollback") {
            rollback();
        } else if (cmd == "restart") {
            ESP.restart();
        }
    }

    delay(10);
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：OTA 分区大小
- **问题描述**：固件大小不能超过 OTA 分区大小
- **解决方案**：优化代码大小，或使用更大 Flash 的板型

### 陷阱2：断电保护
- **问题描述**：OTA 过程中断电可能导致设备变砖
- **解决方案**：使用双分区 OTA，支持回滚

### 陷阱3：WiFi 断开
- **问题描述**：OTA 过程中 WiFi 断开会导致更新失败
- **解决方案**：确保 WiFi 稳定，添加重连逻辑

### 陷阱4：OTA 后验证
- **问题描述**：新固件可能无法正常运行
- **解决方案**：使用 `ESP_OTA_IMG_PENDING_VERIFY` 进行验证

```cpp
// 在新固件的 setup() 中
esp_ota_img_states_t ota_state;
if (esp_ota_get_state_partition(running, &ota_state) == ESP_OK) {
    if (ota_state == ESP_OTA_IMG_PENDING_VERIFY) {
        // 验证固件正常运行
        esp_ota_mark_app_valid_cancel_rollback();
    }
}
```

### 陷阱5：密码安全
- **问题描述**：OTA 密码明文存储不安全
- **解决方案**：使用 HTTPS 和加密存储

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | 标准 OTA API |
| 3.0.x | API 基本兼容，可能有性能改进 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- 官方文档：[Arduino ESP32 OTA](https://docs.espressif.com/projects/arduino-esp32/en/latest/ota_web_update.html)
- GitHub 示例：[arduino-esp32 OTA examples](https://github.com/espressif/arduino-esp32/tree/master/libraries/ArduinoOTA/examples)
- 教程：[Random Nerd Tutorials - ESP32 OTA](https://randomnerdtutorials.com/esp32-over-the-air-ota-programming/)
