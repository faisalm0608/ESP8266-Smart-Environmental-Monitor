/**
 * @file driver_wrappers.h
 * @brief Hardware Abstraction Layer (HAL) Wrapper Interfaces for C/C++ Interoperability
 * 
 * Declares C-compatible wrappers for Arduino C++ libraries (OLED, DHT11, Blynk, Wi-Fi)
 * so they can be called from pure C application modules.
 */

#ifndef DRIVER_WRAPPERS_H
#define DRIVER_WRAPPERS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// GPIO Modes
#define HAL_PIN_INPUT  0
#define HAL_PIN_OUTPUT 1

// GPIO Levels
#define HAL_LEVEL_LOW  0
#define HAL_LEVEL_HIGH 1

/**
 * @brief Initialize the serial port for debugging.
 * @param baud Baud rate (e.g. 115200)
 */
void hal_init_serial(uint32_t baud);

/**
 * @brief Print string to serial port with a newline.
 * @param str String to print
 */
void hal_serial_println(const char* str);

/**
 * @brief Print data logs to serial port.
 */
void hal_serial_log_data(float temp, float hum);
void hal_serial_log_status(const char* category, const char* message);

/**
 * @brief Configure GPIO pin mode.
 */
void hal_init_gpio(uint8_t pin, uint8_t mode);

/**
 * @brief Write digital state to GPIO pin.
 */
void hal_write_gpio(uint8_t pin, uint8_t state);

/**
 * @brief Initialize the SSD1306 I2C OLED Display.
 */
void hal_init_display(void);

/**
 * @brief Initialize the DHT11 sensor.
 */
void hal_init_dht(void);

/**
 * @brief Connect to Wi-Fi and initialize Blynk.
 */
void hal_init_blynk(const char* auth, const char* ssid, const char* pass);

/**
 * @brief Run the Blynk background loop (keeps socket alive).
 */
void hal_run_blynk(void);

/**
 * @brief Read temperature and humidity from the DHT11 sensor.
 * @param temp Pointer to float for temperature output
 * @param hum Pointer to float for humidity output
 * @return true if reading was successful, false if it failed (NaN)
 */
bool hal_read_dht(float* temp, float* hum);

/**
 * @brief Update the OLED display screen layout.
 * @param temp Current temperature
 * @param hum Current humidity
 * @param is_valid If true, sensor values are valid. If false, display error screen.
 * @param is_alert If true, display warning state on OLED footer.
 */
void hal_update_display(float temp, float hum, bool is_valid, bool is_alert);

/**
 * @brief Transmit telemetry metrics to Blynk virtual pins.
 */
void hal_send_to_blynk(float temp, float hum, bool is_valid, bool is_alert);

/**
 * @brief Log an event/alert notification in Blynk.
 */
void hal_log_blynk_event(const char* event_name, const char* message);

/**
 * @brief Get the system uptime in milliseconds.
 */
uint32_t hal_get_millis(void);

#ifdef __cplusplus
}
#endif

#endif // DRIVER_WRAPPERS_H
