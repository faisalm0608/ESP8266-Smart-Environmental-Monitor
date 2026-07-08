/**
 * @file driver_wrappers.cpp
 * @brief Implementations of Hardware Abstraction Layer (HAL) Wrappers
 * 
 * Provides C linkage interfaces to standard Arduino C++ classes (Adafruit, DHT, Blynk).
 */

// Define Blynk credentials before header inclusion
#define BLYNK_TEMPLATE_ID   "TMPLXXXXXX"
#define BLYNK_TEMPLATE_NAME "SmartEnvMonitor"
#define BLYNK_AUTH_TOKEN    "YourBlynkAuthTokenHere"

#include "driver_wrappers.h"
#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// Pins mapping configurations
constexpr uint8_t DHT_PIN = 14;      // D5 -> GPIO14
constexpr uint8_t DHT_TYPE = DHT11;
constexpr uint8_t SCREEN_WIDTH = 128;
constexpr uint8_t SCREEN_HEIGHT = 64;
constexpr uint8_t OLED_I2C_ADDR = 0x3C;
constexpr int8_t OLED_RESET = -1;

// Global C++ instances
static DHT dht(DHT_PIN, DHT_TYPE);
static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

extern "C" {

void hal_init_serial(uint32_t baud) {
    Serial.begin(baud);
}

void hal_serial_println(const char* str) {
    Serial.println(str);
}

void hal_serial_log_data(float temp, float hum) {
    Serial.print(F("[DATA] Temp: "));
    Serial.print(temp, 1);
    Serial.print(F(" C | Hum: "));
    Serial.print(hum, 1);
    Serial.println(F(" %"));
}

void hal_serial_log_status(const char* category, const char* message) {
    Serial.print(F("["));
    Serial.print(category);
    Serial.print(F("] "));
    Serial.println(message);
}

void hal_init_gpio(uint8_t pin, uint8_t mode) {
    if (mode == HAL_PIN_OUTPUT) {
        pinMode(pin, OUTPUT);
    } else {
        pinMode(pin, INPUT);
    }
}

void hal_write_gpio(uint8_t pin, uint8_t state) {
    digitalWrite(pin, state == HAL_LEVEL_HIGH ? HIGH : LOW);
}

void hal_init_display(void) {
    if(!display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
        Serial.println(F("[ERROR] SSD1306 OLED allocation failed. Check wiring!"));
        // Hardware panic: rapid flash of external LED or halt
        while(true) {
            // Blink built-in LED (GPIO2 / D4) to indicate panic state
            pinMode(2, OUTPUT);
            digitalWrite(2, LOW);
            delay(100);
            digitalWrite(2, HIGH);
            delay(100);
        }
    }
    
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    
    display.setCursor(0, 10);
    display.println(F("  SMART ENV SYSTEM  "));
    display.drawFastHLine(0, 22, 128, SSD1306_WHITE);
    
    display.setCursor(0, 32);
    display.println(F("Status: Booting..."));
    display.setCursor(0, 48);
    display.println(F("Connecting to Cloud..."));
    display.display();
    delay(1500);
}

void hal_init_dht(void) {
    dht.begin();
}

void hal_init_blynk(const char* auth, const char* ssid, const char* pass) {
    Blynk.begin(auth, ssid, pass);
}

void hal_run_blynk(void) {
    Blynk.run();
}

bool hal_read_dht(float* temp, float* hum) {
    float t = dht.readTemperature();
    float h = dht.readHumidity();
    
    if (isnan(t) || isnan(h)) {
        return false;
    }
    
    *temp = t;
    *hum = h;
    return true;
}

void hal_update_display(float temp, float hum, bool is_valid, bool is_alert) {
    display.clearDisplay();
    
    // Draw layout headers
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.println(F("  ENVIRONMENT MONITOR "));
    display.drawFastHLine(0, 10, 128, SSD1306_WHITE);
    
    if (!is_valid) {
        display.setCursor(10, 30);
        display.println(F("SENSOR READ ERROR"));
        display.setCursor(10, 45);
        display.println(F("Check Connections"));
        display.display();
        return;
    }
    
    // Render Temperature
    display.setCursor(0, 18);
    display.println(F("TEMP:"));
    display.setCursor(0, 32);
    display.setTextSize(2);
    display.print(temp, 1);
    display.setTextSize(1);
    display.print(F(" C"));
    
    // Render Humidity
    display.setCursor(75, 18);
    display.setTextSize(1);
    display.println(F("HUMID:"));
    display.setCursor(75, 32);
    display.setTextSize(2);
    display.print((int)hum);
    display.setTextSize(1);
    display.print(F(" %"));
    
    // Draw Footer Alert
    display.drawFastHLine(0, 52, 128, SSD1306_WHITE);
    display.setCursor(0, 56);
    display.setTextSize(1);
    
    if (is_alert) {
        display.print(F("ALERT: OVER-TEMP!"));
    } else {
        display.print(F("Status: SYSTEM OK"));
    }
    
    display.display();
}

void hal_send_to_blynk(float temp, float hum, bool is_valid, bool is_alert) {
    if (!is_valid) return;
    
    Blynk.virtualWrite(V1, temp);
    Blynk.virtualWrite(V2, hum);
    Blynk.virtualWrite(V3, is_alert ? 1 : 0);
}

void hal_log_blynk_event(const char* event_name, const char* message) {
    Blynk.logEvent(event_name, message);
}

uint32_t hal_get_millis(void) {
    return millis();
}

} // extern "C"
