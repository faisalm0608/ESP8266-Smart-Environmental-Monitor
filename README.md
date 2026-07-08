# ESP8266-Based Smart Environmental Monitoring System with OLED Dashboard

An production-grade firmware prototype and hardware reference design for an IoT-enabled environmental monitoring system. This project interfaces an **ESP8266 NodeMCU** with a **DHT11 Temperature & Humidity Sensor**, a local **SSD1306 OLED display** via I2C, and the **Blynk IoT Cloud** via Wi-Fi.

This repository is structured as a professional, interview-ready portfolio project suitable for Electronics and Communication Engineering (ECE) graduates seeking opportunities in embedded systems development (such as e-con Systems).

---

## 🚀 Key Features

*   **Modular Firmware Architecture**: Separate, reusable software modules for hardware initialization, sensor telemetry collection, display layout rendering, threshold-checking logic, and cloud syncing.
*   **Non-Blocking Event Loop**: Replaces traditional blocking calls (`delay()`) with an asynchronous multitasking scheduler using the C++ `millis()` timer system, ensuring uninterrupted Wi-Fi connections and system stability.
*   **Local Hardware Interfacing**: Displays real-time metrics on an SSD1306 OLED display ($128\times64$ pixels) over a hardware-driven I2C bus operating at standard speed ($400\text{ kHz}$).
*   **IoT Cloud Integration**: Transmits verified sensor telemetry data to the Blynk IoT Cloud platform using standard TCP/IP network sockets.
*   **Threshold Alert System**: Dynamically monitors temperature data; if values cross the $35\text{°C}$ threshold, it triggers a local GPIO Alert LED (GPIO12) and logs an alert event to the Blynk app dashboard.
*   **Robust Fault Tolerance**: Detects and logs sensor read failures (`NaN`) without system lockups, ensuring high reliability.

---

## 📂 Project Repository Structure

```
ESP8266-Smart-Environmental-Monitor/
├── firmware/
│   └── smart_env_monitor/
│       └── smart_env_monitor.ino  <-- Clean, modular Embedded C++ code
├── docs/
│   ├── circuit_diagram.md          <-- Pin mapping, schematics, and calculations
│   ├── technical_reference.md      <-- Deep-dive on I2C, Wi-Fi, and architectures
│   └── interview_preparation.md    <-- 30 Interview Q&As, Resume points, and code breakdown
└── README.md                       <-- Main landing page (This file)
```

---

## 🔌 Hardware Configuration & Pin Mappings

| Component | Pin Function | NodeMCU Label | ESP8266 GPIO |
| :--- | :--- | :--- | :--- |
| **DHT11 Temperature & Humidity** | Data | D5 | **GPIO14** |
| **SSD1306 OLED Display (I2C)** | SDA (Serial Data) | D2 | **GPIO4** |
| | SCL (Serial Clock) | D1 | **GPIO5** |
| **Alert LED Circuit** | LED Positive Anode | D6 | **GPIO12** |

For details on the current-limiting resistor calculations and pull-ups, read the [Circuit Diagram Reference](file:///c:/Users/Faisal%20mohamed%20M/Downloads/Embedded%20Sensor%20Monitoring%20System%20using%20ESP8266,%20I%C2%B2C%20OLED%20and%20IoT%20Dashboard/docs/circuit_diagram.md).

---

## 📊 System Flowchart

The firmware utilizes a cooperative scheduler pattern to run tasks at defined periodic rates:

```mermaid
flowchart TD
    A([Power ON]) --> B[Initialize Hardware & Drivers]
    B --> C[Establish Wi-Fi & Blynk Socket]
    C --> D[Main Loop Started]
    D --> E[Blynk.run]
    E --> F{Millis Timers expired?}
    
    F -->|Every 2s| G[Read DHT11 Sensor]
    G --> H{Temp >= 35°C?}
    H -->|Yes| I[LED HIGH / Send Blynk Alert]
    H -->|No| J[LED LOW / Status Normal]
    
    F -->|Every 1s| K[Update SSD1306 OLED Display Buffer]
    
    F -->|Every 5s| L[Transmit Telemetry to Blynk Cloud]
    
    I --> D
    J --> D
    K --> D
    L --> D
```

---

## 🛠️ Quick Start Guide

### 1. Software Pre-requisites
Download and install the **Arduino IDE** (version 2.0 or higher recommended). Add the ESP8266 Board Manager URL inside Preferences:
`http://arduino.esp8266.com/stable/package_esp8266com_index.json`

### 2. Library Installation
Open the Library Manager in the Arduino IDE (`Ctrl+Shift+I` or `Cmd+Shift+I`) and install the following packages:
1.  **Adafruit SSD1306** (OLED display controller driver).
2.  **Adafruit GFX Library** (Core graphics drawing support).
3.  **DHT Sensor Library** by Adafruit (DHT11 interfacing).
4.  **Adafruit Unified Sensor** (Dependency).
5.  **Blynk** by Volodymyr Shymanskyy (Blynk IoT connection driver).

### 3. Firmware Customization
Open [smart_env_monitor.ino](file:///c:/Users/Faisal%20mohamed%20M/Downloads/Embedded%20Sensor%20Monitoring%20System%20using%20ESP8266,%20I%C2%B2C%20OLED%20and%20IoT%20Dashboard/firmware/smart_env_monitor/smart_env_monitor.ino) and update the configuration sections with your parameters:

```cpp
#define BLYNK_TEMPLATE_ID   "YOUR_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_TEMPLATE_NAME"
#define BLYNK_AUTH_TOKEN    "YOUR_AUTH_TOKEN"

const char* wifiSsid = "YOUR_WIFI_SSID";
const char* wifiPass = "YOUR_WIFI_PASSWORD";
```

---

## 🖥️ Simulation & Output Behavior

Since this project functions as a software firmware prototype, its execution states are reflected via local peripheral behavior, cloud syncs, and serial telemetry outputs:

### 1. Boot Sequence (Console Log)
```text
=============================================
ESP8266 Smart Environmental Monitor Booting...
=============================================
[INFO] Hardware pins configured. Alert LED set to LOW.
[SUCCESS] DHT11 Sensor initialized successfully.
[INFO] Connecting to Blynk Cloud via Wi-Fi...
...
[SUCCESS] Connected to Wi-Fi and Blynk Cloud.
```
*At the same time, the OLED display shows a custom splash screen: "SMART ENV SYSTEM" and status "Connecting to Cloud...".*

### 2. Normal Operating State
*   **Sensor Logs (Serial)**:
    ```text
    [DATA] Temp: 28.5 C | Hum: 55.0 %
    [SUCCESS] Telemetry transmitted to Blynk cloud.
    ```
*   **OLED Display**: Shows the temperature formatted as `28.5 C` and relative humidity as `55 %`. The bottom footer bar displays: `Status: SYSTEM OK`.
*   **Alert LED**: Set to `LOW` (OFF).

### 3. Threshold Exceeded Alert State
*   **Sensor Logs (Serial)**:
    ```text
    [DATA] Temp: 36.2 C | Hum: 62.0 %
    [ALERT] Temperature threshold exceeded! LED Activated.
    [SUCCESS] Telemetry transmitted to Blynk cloud.
    ```
*   **OLED Display**: Renders the new values. The footer bar updates to flash: `ALERT: OVER-TEMP!`.
*   **Alert LED**: Driven to `HIGH` (ON).
*   **Blynk Integration**: Sends a digital `1` to Virtual Pin `V3` (Alert Channel) and triggers the event log notification: `"Warning: Room temperature has exceeded 35 C!"`.

---

## 💡 Engineering Deep Dives

To assist with technical preparation, the following reference manuals are hosted in this repository:
*   [Technical Reference Manual](file:///c:/Users/Faisal%20mohamed%20M/Downloads/Embedded%20Sensor%20Monitoring%20System%20using%20ESP8266,%20I%C2%B2C%20OLED%20and%20IoT%20Dashboard/docs/technical_reference.md): High-level block diagrams, software architectures, I2C frame formats, Wi-Fi TCP/IP stack description, and deep sleep battery optimization.
*   [Placement Interview Prep Guide](file:///c:/Users/Faisal%20mohamed%20M/Downloads/Embedded%20Sensor%20Monitoring%20System%20using%20ESP8266,%20I%C2%B2C%20OLED%20and%20IoT%20Dashboard/docs/interview_preparation.md): Includes 30 customized interview questions/answers and a detailed line-by-line explanation of the entire source code in simple English.
