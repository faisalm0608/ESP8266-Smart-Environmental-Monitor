# Technical Reference Manual: Components & Protocols

This technical reference provides an in-depth analysis of the system architecture, hardware components, communication protocols, and firmware scheduling design.

---

## 1. Core Component Analysis

### A. ESP8266 NodeMCU Microcontroller
*   **Processor Core**: Tensilica L106 32-bit RISC microprocessor, running at an 80 MHz clock speed (configurable up to 160 MHz).
*   **Memory Structure**:
    *   **Instruction RAM**: 64 KB (used for caching code instructions).
    *   **Data RAM**: 96 KB (used for variable and dynamic heap allocations).
    *   **External Flash**: 4 MB (connected via SPI, stores firmware binaries, file systems, and configuration data).
*   **On-Chip Wi-Fi**: Integrates a complete 802.11 b/g/n transceiver, front-end, and TCP/IP stack (LwIP).
*   **Hardware Peripherals**: Supports GPIO, I2C, SPI, UART, and a 10-bit ADC.
*   **Role in Project**: Acts as the central processing unit, running the firmware scheduler, reading inputs, managing the local I2C display, and transmitting data over Wi-Fi sockets to the Blynk cloud.

### B. DHT11 Temperature and Humidity Sensor
*   **Sensor Principles**:
    *   **Humidity**: Uses a resistive humidity-sensing component composed of a moisture-retentive substrate sandwiched between two electrodes. Conductivity changes proportionally to relative humidity.
    *   **Temperature**: Utilizes a negative temperature coefficient (NTC) thermistor. Resistance decreases as temperature increases.
*   **Resolution and Accuracy**:
    *   **Temperature Range**: 0°C to 50°C (accuracy of $\pm 2.0\text{°C}$, resolution of $1.0\text{°C}$).
    *   **Humidity Range**: 20% to 90% RH (accuracy of $\pm 5.0\%\text{ RH}$, resolution of $1.0\%$).
*   **Interfacing**: Custom single-wire bidirectional digital protocol (detailed in Section 2).

### C. SSD1306 OLED Display (128x64 pixels)
*   **Display Controller**: SSD1306 CMOS OLED driver chip.
*   **Resolution & Pixels**: 128 horizontal pixels by 64 vertical pixels. Each pixel is an individual organic LED.
*   **Built-in RAM**: Contains a 1 KB Graphic Display Data RAM (GDDRAM) arranged in 8 pages (each page is 8 bits high and 128 bits wide).
*   **Communication Interface**: I2C (SDA and SCL) operating in fast mode (up to 400 kHz).
*   **Address Selection**: The standard address is `0x3C`, but can be changed to `0x3D` by moving an onboard jumper resistor (SA0 pin control).

---

## 2. Communication Protocols Deep-Dive

### A. I2C (Inter-Integrated Circuit) Protocol
The SSD1306 display interfaces with the ESP8266 using the I2C protocol, a synchronous, multi-master, multi-slave, packet-switched, single-ended serial communication bus.

```
       Start                                                            Stop
       Condition  [7-Bit Address]  R/W  ACK   [8-Bit Data Byte]   ACK   Condition
  SDA   \___      [ A6 A5 A4 A3 A2 A1 A0 ] _    [ D7 D6 D5 D4 D3 D2 D1 D0 ] _    /---
            \___________________________/ \____________________________/ \___/
  SCL   ---\___   _   _   _   _   _   _   _  \__   _   _   _   _   _   _   _  \______
                \/ \/ \/ \/ \/ \/ \/ \/ \/      \/ \/ \/ \/ \/ \/ \/ \/ \/
                1  2  3  4  5  6  7  8  9       1  2  3  4  5  6  7  8  9
```

#### The I2C Data Frame Breakdown:
1.  **Idle State**: Both the Serial Data line (SDA) and Serial Clock line (SCL) are held High by pull-up resistors.
2.  **Start Condition**: The master initiates communication by pulling SDA Low while SCL remains High. This signals all slave devices to prepare for incoming packets.
3.  **Address Frame**: A 7-bit unique slave address (e.g., `0x3C` for the SSD1306) is transmitted MSB-first.
4.  **Read/Write Bit**: An 8th bit following the address. A value of `0` denotes a Write transaction (ESP8266 sending data to OLED), while `1` indicates a Read. For this project, it is always `0` (Write).
5.  **Acknowledge (ACK/NACK)**: During the 9th clock cycle, the master releases the SDA line. If the slave has matched the address, it pulls SDA Low (ACK). If it fails to do so, SDA remains High (NACK), indicating an error.
6.  **Data Byte**: The master transmits 8 bits of data (commands or graphic pixels) to the slave.
7.  **Data ACK**: The slave pulls SDA Low again during the next clock cycle to acknowledge successful data reception.
8.  **Stop Condition**: The master releases the SDA line from Low to High while SCL is High, restoring the bus to its idle state.

---

### B. DHT11 Custom 1-Wire Protocol
The DHT11 uses a single-wire digital interface. It is not standard Dallas 1-Wire, but a custom timing-dependent protocol:

```
  MCU Output:     ___             /-------------\
  (Start Signal)     \___________/               \
                       (18-20ms)      (20-40us)   \  DHT11 Response:
  -------------------------------------------------+---\_____/---------\_____/---
                                                       (80us)   (80us)  (40-bit data packet)
```

#### Protocol Stages:
1.  **Start Signal**: The ESP8266 pulls the GPIO line Low for at least 18 milliseconds, then pulls it High for 20-40 microseconds, allowing the line to float. This alerts the DHT11 to prepare sensor readings.
2.  **Response Signal**: The DHT11 pulls the line Low for 80 microseconds, and then pulls it High for 80 microseconds to acknowledge.
3.  **Data Transmission**: The DHT11 begins sending 40 bits of serial data, representing:
    *   `Byte 1`: Integral Humidity Data (8-bit)
    *   `Byte 2`: Decimal Humidity Data (8-bit)
    *   `Byte 3`: Integral Temperature Data (8-bit)
    *   `Byte 4`: Decimal Temperature Data (8-bit)
    *   `Byte 5`: Checksum byte (8-bit)
4.  **Bit Encoding**:
    *   Every bit begins with a 50-microsecond Low level.
    *   The duration of the following High level determines the bit value:
        *   **Bit `0`**: 26 to 28 microseconds High.
        *   **Bit `1`**: 70 microseconds High.
5.  **Checksum Verification**: The checksum must equal the lower 8 bits of the sum of Bytes 1, 2, 3, and 4:
    $$\text{Checksum} = (\text{Byte 1} + \text{Byte 2} + \text{Byte 3} + \text{Byte 4}) \pmod{256}$$

---

### C. Wi-Fi and Blynk IoT Communication Stack
The ESP8266 leverages standard TCP/IP networking to communicate with Blynk:
*   **Station Mode (STA)**: The ESP8266 configures its internal Wi-Fi radio to act as a client station, connecting to a local wireless Access Point (AP).
*   **LwIP Stack**: A lightweight TCP/IP protocol stack running on the ESP8266 that processes packets.
*   **Blynk Protocol over Socket**:
    *   Once connected, the ESP8266 establishes a persistent raw TCP socket connection to the Blynk Cloud Server (typically on port `80` or `8080`, or secure port `443`).
    *   Heartbeat ping frames are sent every few seconds to maintain the socket connection.
    *   Data updates are wrapped in Blynk protocol packets containing the template Auth Token, Virtual Pin IDs (V1, V2, V3), and the telemetry values (strings/integers).

---

## 3. Software Architecture & Flow

### A. C/C++ Hybrid Compilation Architecture
To conform to industrial embedded programming practices:
1. **Application Logic in C**: The entire system state representation, threshold logic, and time-based task scheduling are implemented in pure C (`env_monitor.c` and `env_monitor.h`). This ensures strict C compliance and hardware-vendor independence.
2. **C++ Driver Wrappers**: The sensor, OLED, and cloud platform libraries are written as C++ classes. To link these to our C application layer, we design a C-linkage Hardware Abstraction Layer (HAL) using `extern "C"` wrappers (`driver_wrappers.h` and `driver_wrappers.cpp`).
3. **Linkage Directives**: The `extern "C"` linkage block prevents C++ name-mangling, allowing the C linker to successfully bind our application functions to the hardware driver wrapper implementation.

### B. Cooperative Multitasking Scheduler
Embedded devices must remain responsive to network packets (Blynk requirements) while executing sensor routines and updating graphics. Traditional blocking programming (`delay()`) halts execution and will cause Wi-Fi disconnections. 

This firmware implements a **Non-blocking Cooperative Multitasking Scheduler** using the `millis()` function:
*   `millis()` returns the number of milliseconds elapsed since the ESP8266 began running the current program.
*   Task execution schedules are calculated using delta time checks:
    $$\text{Current Time} - \text{Last Run Time} \ge \text{Target Interval}$$
*   **Safety against Rollover**: The `millis()` output is a 32-bit unsigned integer which overflows (rolls back to `0`) after approximately 49.7 days. By subtracting unsigned integers:
    $$\text{currentTime} - \text{lastRunTime}$$
    The subtraction correctly handles rollover underflow in two's complement binary math, making the system run indefinitely without crashing.

### B. Architecture Flowchart

```mermaid
flowchart TD
    Start([Power On / Reset]) --> InitSerial[Init Hardware UART 115200]
    InitSerial --> InitIO[Configure GPIO Pins / LED Output]
    InitIO --> InitI2C[Initialize I2C Wire Bus & SSD1306 OLED]
    InitI2C --> InitDHT[Initialize DHT11 Sensor]
    InitDHT --> ConnBlynk[Establish Wi-Fi & Blynk Cloud Connection]
    
    ConnBlynk --> Loop[Main loop Started]
    
    Loop --> BlynkRun[Blynk.run - Process incoming/outgoing socket frames]
    BlynkRun --> TaskCheck{Check millis timers}
    
    TaskCheck -->|Interval >= 2s| Task1[Read Temperature and Humidity from DHT11]
    Task1 --> CheckLimit{Temp >= 35°C?}
    CheckLimit -->|Yes| LedOn[Turn ON Alert LED & Send Blynk Notification]
    CheckLimit -->|No| LedOff[Turn OFF Alert LED & Clear Alert Status]
    LedOn --> Task2Check
    LedOff --> Task2Check
    
    TaskCheck -->|Interval >= 1s| Task2[Update local SSD1306 OLED Dashboard]
    Task2 --> Task3Check
    
    TaskCheck -->|Interval >= 5s| Task3[Transmit sensor telemetry to Blynk Virtual Pins V1-V3]
    Task3 --> ReturnLoop[Return to loop start]
    
    Task2Check --> ReturnLoop
    Task3Check --> ReturnLoop
```

---

## 4. Engineering Trade-Offs & Future Improvements

### A. Power Consumption and Deep Sleep
*   **Current State**: The ESP8266 is in active run mode constantly, drawing approximately 80-120 mA depending on transceiver activity.
*   **Proposed Production Design**: For battery-powered applications, the ESP8266 should sleep to conserve power:
    *   Connect pin **RST** to **GPIO16 (D0)**.
    *   Instruct the ESP8266 to read the sensor, update the display, write to the cloud, and enter **Deep Sleep** for a specified interval:
        ```cpp
        ESP.deepSleep(5 * 60 * 1000000); // Sleep for 5 minutes (microseconds)
        ```
    *   This drops power consumption from ~100 mA to under **20 µA** during sleep phases, enabling multi-month battery life.

### B. Hardware Watchdog Timer (WDT)
*   An embedded system must be self-healing in case of software exceptions or network deadlocks.
*   The ESP8266 has a hardware watchdog timer enabled by default. If the execution loop is blocked for more than 1.6 to 3.2 seconds without feeding the watchdog, the chip will hardware reset.
*   Avoiding long blocking loops (like connecting to Wi-Fi synchronously) ensures the WDT is fed and prevents loop lockups.

### C. Over-The-Air (OTA) Firmware Updates
*   For remote deployments, physical access via USB is impractical.
*   Implementing the `ArduinoOTA` library allows the trainee engineer to upload compiled binaries wirelessly over the local network, facilitating firmware maintenance.
