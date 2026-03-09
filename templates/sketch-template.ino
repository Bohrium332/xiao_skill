/*
 * XIAO Board Compilation Test Template
 *
 * This minimal sketch is used for basic syntax validation
 * during the Arduino CLI compilation verification process.
 *
 * Compatible with all XIAO board variants.
 *
 * Note: XIAO ESP32C3 does not have LED_BUILTIN defined.
 * Conditional compilation is used to handle this case.
 */

void setup() {
    // Initialize serial communication
    // Note: Some boards may require different baud rates or configurations
    Serial.begin(115200);

    // Wait for serial connection (useful for boards with native USB)
    // Comment out for non-USB boards or production code
    while (!Serial) {
        ; // Wait for serial port to connect
    }

    // Initialize built-in LED (pin varies by board)
    // Note: XIAO ESP32C3 does not have LED_BUILTIN
#ifdef LED_BUILTIN
    pinMode(LED_BUILTIN, OUTPUT);
#endif

    Serial.println("XIAO Board Test - Setup Complete");
}

void loop() {
    // Basic LED blink test
    // Note: XIAO ESP32C3 does not have LED_BUILTIN
#ifdef LED_BUILTIN
    digitalWrite(LED_BUILTIN, HIGH);
    delay(500);
    digitalWrite(LED_BUILTIN, LOW);
    delay(500);
#endif

    // Serial output test
    Serial.println("XIAO Board Test - Loop Running");
    delay(1000);
}
