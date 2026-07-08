# Hardware Architecture & Circuit Diagram

This document contains the block diagram, pin connection mappings, circuit schematic (ASCII), and electrical specifications for the ESP8266-Based Smart Environmental Monitoring System.

---

## 1. Block Diagram

The block diagram illustrates the flow of power, signals, and data between the core microcontroller, peripheral sensors, local visual output, and cloud communication.

```mermaid
flowchart TD
    subgraph Local Hardware
        ESP8266[ESP8266 NodeMCU]
        DHT11[DHT11 Sensor]
        OLED[SSD1306 OLED 128x64]
        LED[Alert LED]
        R1[Current Limiting Resistor 220Ω]
    end

    subgraph Cloud Dashboard
        Blynk[Blynk Cloud Server]
        App[Blynk Mobile App / Web Dashboard]
    end

    %% Power distribution
    USB[5V USB Power Source] -->|5V USB Input| ESP8266
    ESP8266 -->|3.3V VCC| DHT11
    ESP8266 -->|3.3V VCC| OLED
    
    %% Signal connections
    DHT11 -->|1-Wire Digital Data| ESP8266
    ESP8266 -->|I2C SDA & SCL| OLED
    ESP8266 -->|GPIO12 Control| R1 --> LED --> GND[GND]
    
    %% Wireless transmission
    ESP8266 <-->|Wi-Fi 802.11 b/g/n| Blynk
    Blynk <-->|TCP/IP HTTPS/WebSockets| App
```

---

## 2. Pin Connection Table

To ensure reliable connections and avoid GPIO conflicts during boot (as some ESP8266 pins have specific pull-up/pull-down requirements), the following pin mapping is implemented:

| Peripheral | Component Pin | NodeMCU Pin Label | ESP8266 GPIO | Connection Type | Electrical Description / Notes |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **DHT11 Sensor** | VCC | 3V3 | - | Power | 3.3V positive power rail |
| | Data | D5 | **GPIO14** | Digital Input | Requires a 4.7kΩ to 10kΩ pull-up resistor to 3.3V |
| | GND | GND | - | Ground | Common system ground |
| **SSD1306 OLED**| VCC | 3V3 | - | Power | 3.3V positive power rail |
| | GND | GND | - | Ground | Common system ground |
| | SDA | D2 | **GPIO4** | I2C Data | Serial Data. Internal/external pull-up required. |
| | SCL | D1 | **GPIO5** | I2C Clock | Serial Clock. Internal/external pull-up required. |
| **Alert LED** | Anode (+) | - | **GPIO12** | Digital Output | Configured via D6. Outputs 3.3V when triggered. |
| | Cathode (-) | GND | - | Ground | Connected to common ground via 220Ω resistor. |

---

## 3. Circuit Schematic (ASCII Diagram)

```
                       +-----------------------------------+
                       |        USB Power (5V Input)       |
                       +-----------------+-----------------+
                                         |
                                         V
                              +--------------------+
                              |  ESP8266 NodeMCU   |
                              +--------------------+
                              | 3V3            GND |
                              | D1(GPIO5)  (GPIO4)D2|
                              | D5(GPIO14) (GPIO12)D6|
                              +--+--+---+---+--+---+
                                 |  |   |   |  |
         +-----------------------+  |   |   |  +--------------------+
         |       +------------------+   |   +----------+            |
         |       |                      |              |            |
         V       V                      V              V            |
     +---+-------+---+              +---+---+      +---+---+        |
     |   SCL   SDA   |              | Data  |      | Anode |        |
     |               |              |       |      |       |        |
     | SSD1306 OLED  |              | DHT11 |      | ALERT |        |
     |  (128x64 I2C) |              |Sensor |      |  LED  |        |
     |               |              |       |      |       |        |
     |   VCC   GND   |              |VCC GND|      |Cathode|        |
     +----+-----+----+              +-+-+---+      +---+---+        |
          |     |                     | |              |            |
          |     +--------+            | |              v            |
          |              |            | |           [220 Ohm]       |
          |              |            | |        Resistor (R_lim)   |
          |              |            | |              |            |
          |              +------------+-+--------------+            |
          |                           |                             |
          |                           v                             |
          +--------------------> [Common GND]                       |
                                                                    |
                                                                    |
    [3.3V Rail] <---------------------------------------------------+
```

---

## 4. Electrical and Interface Design Decisions

### A. Current-Limiting Resistor for the Alert LED
*   **Formula**: $R = \frac{V_{OH} - V_F}{I_F}$
*   **Where**:
    *   $V_{OH}$ (ESP8266 GPIO output High voltage) $\approx 3.3\text{ V}$
    *   $V_F$ (Forward voltage drop of a standard red LED) $\approx 2.0\text{ V}$
    *   $I_F$ (Desired target LED operating current) $\approx 6\text{ mA}$ (keeps current draw low to protect the ESP8266 GPIO which has a max recommended current of $12\text{ mA}$).
*   **Calculation**: $R = \frac{3.3\text{ V} - 2.0\text{ V}}{0.006\text{ A}} = 216.6\text{ }\Omega$
*   **Selected Standard Value**: **$220\text{ }\Omega$**

### B. Pull-up Resistors for I2C Bus (SDA / SCL)
*   The I2C protocol relies on an **open-drain** architecture. This means the microcontrollers and slave devices can only pull the communication lines low (`GND`); they cannot drive them high.
*   To pull the lines high to `3.3V` when the bus is idle, pull-up resistors are required.
*   Most standard NodeMCU boards and SSD1306 breakout modules have built-in **$4.7\text{k}\Omega$ or $10\text{k}\Omega$ pull-up resistors** on the SDA and SCL lines. Thus, no external pull-ups are strictly necessary in this prototype. However, in production layouts, dedicating external $4.7\text{k}\Omega$ resistors ensures signal integrity at higher bus frequencies (400 kHz).

### C. DHT11 Pull-up Resistor
*   The DHT11 uses a proprietary single-wire (1-Wire-like) bi-directional protocol.
*   It requires a **$5\text{k}\Omega$ to $10\text{k}\Omega$ pull-up resistor** on the Data pin to VCC. Without it, the communication line remains floating, preventing the ESP8266 from detecting start and response signals from the sensor.
*   Most pre-assembled DHT11 modules (mounted on a 3-pin PCB) already integrate this pull-up resistor on-board. If using a bare 4-pin sensor component, a $10\text{k}\Omega$ resistor must be manually wired between the Data pin and 3.3V.
