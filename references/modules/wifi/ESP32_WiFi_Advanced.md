# ESP32 WiFi 高级功能

## 适用范围

- **支持板型**：XIAO ESP32S3 / S3 Sense / S3 Plus / ESP32C3 / ESP32C5 / ESP32C6
- **框架版本**：Arduino ESP32 2.0.x / 3.0.x
- **库依赖**：无需额外库（内置 WiFi 库）

## 核心 API 速查表

### 连接管理

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `WiFi.begin(ssid, password)` | SSID, 密码 | `void` | 连接到 AP |
| `WiFi.begin(ssid, password, channel, bssid)` | SSID, 密码, 信道, BSSID | `void` | 指定信道连接 |
| `WiFi.disconnect()` | 无 | `void` | 断开连接 |
| `WiFi.reconnect()` | 无 | `bool` | 重新连接 |
| `WiFi.isConnected()` | 无 | `bool` | 检查是否已连接 |
| `WiFi.status()` | 无 | `wl_status_t` | 获取连接状态 |
| `WiFi.setAutoReconnect(autoReconnect)` | `bool` | `void` | 设置自动重连 |

### 网络信息

| API | 返回值 | 说明 |
|-----|--------|------|
| `WiFi.localIP()` | `IPAddress` | 本地 IP |
| `WiFi.subnetMask()` | `IPAddress` | 子网掩码 |
| `WiFi.gatewayIP()` | `IPAddress` | 网关 IP |
| `WiFi.dnsIP(index)` | `IPAddress` | DNS 服务器 |
| `WiFi.macAddress()` | `String` | MAC 地址 |
| `WiFi.RSSI()` | `int32_t` | 信号强度 |
| `WiFi.SSID()` | `String` | 当前连接的 SSID |
| `WiFi.BSSID()` | `uint8_t*` | AP 的 BSSID |
| `WiFi.channel()` | `int32_t` | 当前信道 |

### AP 模式

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `WiFi.softAP(ssid, password, channel, hidden, max_connection)` | SSID, 密码, 信道, 隐藏, 最大连接数 | `bool` | 启动软 AP |
| `WiFi.softAPConfig(local_ip, gateway, subnet)` | IP, 网关, 子网 | `bool` | 配置 AP 网络 |
| `WiFi.softAPdisconnect(wifioff)` | `bool` | `bool` | 关闭 AP |
| `WiFi.softAPIP()` | 无 | `IPAddress` | AP 的 IP 地址 |
| `WiFi.softAPmacAddress()` | 无 | `String` | AP 的 MAC 地址 |

### 扫描

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `WiFi.scanNetworks(async, show_hidden, passive, max_ch_time)` | 异步, 隐藏, 被动, 最大信道时间 | `int16_t` | 扫描网络 |
| `WiFi.scanComplete()` | 无 | `int16_t` | 获取扫描结果数 |
| `WiFi.SSID(index)` | 索引 | `String` | 获取 SSID |
| `WiFi.RSSI(index)` | 索引 | `int32_t` | 获取信号强度 |
| `WiFi.encryptionType(index)` | 索引 | `wifi_auth_mode_t` | 获取加密类型 |
| `WiFi.scanDelete()` | 无 | `void` | 删除扫描结果 |

### 低功耗

| API | 参数 | 返回值 | 说明 |
|-----|------|--------|------|
| `WiFi.setSleep(enable)` | `bool` | `void` | 启用/禁用 Modem Sleep |
| `WiFi.setSleep(wifi_sleep_type_t)` | 睡眠类型 | `void` | 设置睡眠类型 |

### 事件回调

| API | 参数 | 说明 |
|-----|------|------|
| `WiFi.onEvent(callback)` | 函数指针 | 注册事件回调 |
| `WiFi.onEvent(callback, event)` | 函数指针, 事件类型 | 注册特定事件回调 |
| `WiFi.removeEvent(callback)` | 函数指针 | 移除事件回调 |

## 最小示例代码

```cpp
/*
 * ESP32 WiFi 基本连接示例
 * 硬件: XIAO ESP32S3
 * 功能: 连接到 WiFi 并打印网络信息
 */

#include <WiFi.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

void setup() {
    Serial.begin(115200);

    // 连接 WiFi
    WiFi.begin(ssid, password);
    Serial.print("Connecting to WiFi");

    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.println("WiFi connected!");
    Serial.print("IP address: ");
    Serial.println(WiFi.localIP());
    Serial.print("MAC address: ");
    Serial.println(WiFi.macAddress());
    Serial.print("Signal strength (RSSI): ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
}

void loop() {
    // 检查连接状态
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi disconnected, reconnecting...");
        WiFi.reconnect();
    }
    delay(5000);
}
```

## 典型应用场景

### 场景1：带事件回调的连接管理

**需求描述**：使用事件回调处理 WiFi 连接状态变化

**代码示例**：
```cpp
/*
 * WiFi 事件回调示例
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

void WiFiEvent(WiFiEvent_t event) {
    switch (event) {
        case ARDUINO_EVENT_WIFI_READY:
            Serial.println("WiFi interface ready");
            break;
        case ARDUINO_EVENT_WIFI_SCAN_DONE:
            Serial.println("Completed scan for access points");
            break;
        case ARDUINO_EVENT_WIFI_STA_START:
            Serial.println("WiFi client started");
            break;
        case ARDUINO_EVENT_WIFI_STA_STOP:
            Serial.println("WiFi clients stopped");
            break;
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            Serial.println("Connected to access point");
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            Serial.println("Disconnected from WiFi access point");
            break;
        case ARDUINO_EVENT_WIFI_STA_AUTHMODE_CHANGE:
            Serial.println("Authentication mode of access point has changed");
            break;
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            Serial.print("Obtained IP address: ");
            Serial.println(WiFi.localIP());
            break;
        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
            Serial.println("Lost IP address and IP address is reset to 0");
            break;
        case ARDUINO_EVENT_WPS_ER_SUCCESS:
            Serial.println("WiFi Protected Setup (WPS): succeeded in enrollee mode");
            break;
        case ARDUINO_EVENT_WPS_ER_FAILED:
            Serial.println("WiFi Protected Setup (WPS): failed in enrollee mode");
            break;
        default:
            break;
    }
}

void WiFiDisconnected(WiFiEvent_t event, WiFiEventInfo_t info) {
    Serial.println("Disconnected from WiFi access point");
    Serial.print("WiFi lost connection. Reason: ");
    Serial.println(info.wifi_sta_disconnected.reason);
    Serial.println("Trying to Reconnect");
    WiFi.begin(ssid, password);
}

void setup() {
    Serial.begin(115200);

    // 注册事件回调
    WiFi.onEvent(WiFiEvent);
    WiFi.onEvent(WiFiDisconnected, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);

    // 启用自动重连
    WiFi.setAutoReconnect(true);

    // 连接 WiFi
    WiFi.begin(ssid, password);

    Serial.println("Connecting to WiFi...");
}

void loop() {
    delay(1000);
}
```

### 场景2：WiFi 扫描

**需求描述**：扫描附近的 WiFi 网络

**代码示例**：
```cpp
/*
 * WiFi 扫描示例
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>

void setup() {
    Serial.begin(115200);

    // 设置为 Station 模式
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);

    Serial.println("Scan start");

    // 同步扫描
    int n = WiFi.scanNetworks();
    Serial.println("Scan done");

    if (n == 0) {
        Serial.println("no networks found");
    } else {
        Serial.print(n);
        Serial.println(" networks found");
        Serial.println("Nr | SSID                             | RSSI | CH | Encryption");
        for (int i = 0; i < n; ++i) {
            // 打印每个网络的信息
            Serial.printf("%2d", i + 1);
            Serial.print(" | ");
            Serial.printf("%-32s", WiFi.SSID(i).c_str());
            Serial.print(" | ");
            Serial.printf("%4ld", WiFi.RSSI(i));
            Serial.print(" | ");
            Serial.printf("%2ld", WiFi.channel(i));
            Serial.print(" | ");

            switch (WiFi.encryptionType(i)) {
                case WIFI_AUTH_OPEN:
                    Serial.print("open");
                    break;
                case WIFI_AUTH_WEP:
                    Serial.print("WEP");
                    break;
                case WIFI_AUTH_WPA_PSK:
                    Serial.print("WPA");
                    break;
                case WIFI_AUTH_WPA2_PSK:
                    Serial.print("WPA2");
                    break;
                case WIFI_AUTH_WPA_WPA2_PSK:
                    Serial.print("WPA+WPA2");
                    break;
                case WIFI_AUTH_WPA3_PSK:
                    Serial.print("WPA3");
                    break;
                default:
                    Serial.print("unknown");
            }
            Serial.println();
            delay(10);
        }
    }

    Serial.println("");
    // 删除扫描结果以释放内存
    WiFi.scanDelete();
}

void loop() {
    // 每 30 秒扫描一次
    delay(30000);
    Serial.println("\n\nStarting new scan...");
    int n = WiFi.scanNetworks(true);  // 异步扫描
}
```

### 场景3：TCP 服务器

**需求描述**：创建 TCP 服务器，接收客户端连接

**代码示例**：
```cpp
/*
 * TCP 服务器示例
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

WiFiServer server(8080);

void setup() {
    Serial.begin(115200);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    Serial.println("WiFi connected.");
    Serial.println("IP address: ");
    Serial.println(WiFi.localIP());

    server.begin();
    Serial.println("Server started on port 8080");
}

void loop() {
    WiFiClient client = server.available();

    if (client) {
        Serial.println("New Client.");
        String currentLine = "";

        while (client.connected()) {
            if (client.available()) {
                char c = client.read();
                Serial.write(c);

                if (c == '\n') {
                    if (currentLine.length() == 0) {
                        // 发送响应
                        client.println("HTTP/1.1 200 OK");
                        client.println("Content-type:text/html");
                        client.println();
                        client.println("<!DOCTYPE html>");
                        client.println("<html>");
                        client.println("<body>");
                        client.println("<h1>Hello from XIAO ESP32S3!</h1>");
                        client.println("<p>Current time: " + String(millis()) + "ms</p>");
                        client.println("</body>");
                        client.println("</html>");
                        client.println();
                        break;
                    } else {
                        currentLine = "";
                    }
                } else if (c != '\r') {
                    currentLine += c;
                }
            }
        }

        client.stop();
        Serial.println("Client Disconnected.");
    }
}
```

### 场景4：TCP 客户端

**需求描述**：作为 TCP 客户端连接到远程服务器

**代码示例**：
```cpp
/*
 * TCP 客户端示例
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>

const char* ssid = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

const char* serverHost = "httpbin.org";
const int serverPort = 80;

WiFiClient client;

void setup() {
    Serial.begin(115200);

    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    Serial.println("WiFi connected");
}

void loop() {
    Serial.print("Connecting to ");
    Serial.println(serverHost);

    if (client.connect(serverHost, serverPort)) {
        Serial.println("Connected to server");

        // 发送 HTTP 请求
        client.println("GET /get HTTP/1.1");
        client.println("Host: httpbin.org");
        client.println("Connection: close");
        client.println();

        // 读取响应
        while (client.connected() || client.available()) {
            if (client.available()) {
                String line = client.readStringUntil('\n');
                Serial.println(line);
            }
        }

        client.stop();
        Serial.println("Disconnected from server");
    } else {
        Serial.println("Connection failed");
    }

    delay(10000);  // 10 秒后重试
}
```

### 场景5：WiFi 软 AP 模式

**需求描述**：创建 WiFi 热点，允许其他设备连接

**代码示例**：
```cpp
/*
 * WiFi 软 AP 示例
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>
#include <WebServer.h>

const char* ap_ssid = "XIAO_ESP32S3_AP";
const char* ap_password = "12345678";

WebServer server(80);

void handleRoot() {
    String html = "<!DOCTYPE html>"
                  "<html><head><meta charset='UTF-8'>"
                  "<title>XIAO ESP32S3</title></head>"
                  "<body><h1>XIAO ESP32S3 AP Mode</h1>"
                  "<p>Connected clients: " + String(WiFi.softAPgetStationNum()) + "</p>"
                  "<p><a href='/on'>LED ON</a></p>"
                  "<p><a href='/off'>LED OFF</a></p>"
                  "</body></html>";
    server.send(200, "text/html", html);
}

void handleOn() {
    digitalWrite(LED_BUILTIN, HIGH);
    server.send(200, "text/html", "<p>LED is ON</p><a href='/'>Back</a>");
}

void handleOff() {
    digitalWrite(LED_BUILTIN, LOW);
    server.send(200, "text/html", "<p>LED is OFF</p><a href='/'>Back</a>");
}

void setup() {
    Serial.begin(115200);
    pinMode(LED_BUILTIN, OUTPUT);

    // 配置 AP
    WiFi.softAP(ap_ssid, ap_password);

    IPAddress IP = WiFi.softAPIP();
    Serial.print("AP IP address: ");
    Serial.println(IP);

    // 设置 Web 服务器路由
    server.on("/", handleRoot);
    server.on("/on", handleOn);
    server.on("/off", handleOff);

    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    server.handleClient();
    delay(2);
}
```

### 场景6：WiFi + 低功耗 (Modem Sleep)

**需求描述**：在保持 WiFi 连接的同时降低功耗

**代码示例**：
```cpp
/*
 * WiFi + 低功耗示例
 * 硬件: XIAO ESP32S3
 */

#include <WiFi.h>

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

    // 启用 Modem Sleep
    // WiFi.setSleep(true) 允许 ESP32 在空闲时进入低功耗模式
    WiFi.setSleep(true);

    Serial.println("Modem Sleep enabled");
    Serial.println("IP: " + WiFi.localIP().toString());
}

void loop() {
    // 周期性发送数据
    Serial.println("Sending data...");
    // 这里可以添加你的网络操作

    // 数据发送后，WiFi 会自动进入睡眠模式
    delay(10000);  // 睡眠 10 秒

    // 检查连接状态
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("WiFi still connected, RSSI: " + String(WiFi.RSSI()));
    } else {
        Serial.println("WiFi disconnected");
    }
}
```

## 关键注意事项 (Gotchas)

### 陷阱1：WiFi 连接超时未处理
- **问题描述**：无限循环等待连接可能导致程序卡死
- **解决方案**：添加超时机制

```cpp
int attempts = 0;
while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
}
if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Connection timeout!");
}
```

### 陷阱2：2.4GHz 限制
- **问题描述**：ESP32 只支持 2.4GHz WiFi，无法连接 5GHz 网络
- **解决方案**：确保路由器启用了 2.4GHz 频段

### 陷阱3：密码错误导致反复重连
- **问题描述**：错误的密码会导致反复尝试连接
- **解决方案**：检查返回状态，区分密码错误和其他错误

### 陷阱4：WiFi 和蓝牙共存
- **问题描述**：同时使用 WiFi 和 BLE 可能影响性能
- **解决方案**：合理安排 WiFi 和 BLE 的使用时间

### 陷阱5：断线重连
- **问题描述**：网络不稳定时需要自动重连
- **解决方案**：使用 `WiFi.setAutoReconnect(true)` 或事件回调

### 版本差异

| 版本 | 差异说明 |
|------|----------|
| 2.0.x | 事件名称以 `SYSTEM_EVENT_` 开头 |
| 3.0.x | 事件名称以 `ARDUINO_EVENT_` 开头 |

*(⚠️ 维护注记：此版本信息基于建档时的官方文档，请核实最新版本)*

## 相关资源

- 官方文档：[Arduino ESP32 WiFi API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/wifi.html)
- GitHub 示例：[arduino-esp32 WiFi examples](https://github.com/espressif/arduino-esp32/tree/master/libraries/WiFi/examples)
- 教程：[Random Nerd Tutorials - ESP32 WiFi](https://randomnerdtutorials.com/esp32-useful-wi-fi-functions-arduino/)
