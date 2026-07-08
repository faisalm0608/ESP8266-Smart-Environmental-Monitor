/**
 * @file env_monitor.c
 * @brief Pure C Application Layer Implementation
 * 
 * Implements the system state machine, cooperative multitasking scheduler,
 * and business logic in standard C. Decoupled from hardware drivers using HAL interfaces.
 */

#include "env_monitor.h"
#include "driver_wrappers.h"

// Configuration constants
#define ALERT_LED_PIN          12   // GPIO12 / D6
#define TEMP_THRESHOLD         35.0f
#define SENSOR_READ_INTERVAL   2000 // Milliseconds
#define DISPLAY_UPDATE_INTERVAL 1000 // Milliseconds
#define CLOUD_SEND_INTERVAL    5000 // Milliseconds

// Application credentials placeholders
static const char* blynk_auth = "YourBlynkAuthTokenHere";
static const char* wifi_ssid  = "Your_WiFi_SSID";
static const char* wifi_pass  = "Your_WiFi_Password";

// System State definition
typedef struct {
    float temperature;
    float humidity;
    bool is_data_valid;
    bool was_alert_active;
} SystemState;

// Global system state variable
static SystemState appState;

// Scheduler timestamp variables
static uint32_t lastSensorReadTime = 0;
static uint32_t lastDisplayUpdateTime = 0;
static uint32_t lastCloudSendTime = 0;

// Local private function declarations
static void check_thresholds(void);

/**
 * @brief Main C Application setup routine.
 * Binds directly to Arduino setup() through a C wrapper.
 */
void app_init(void) {
    // 1. Initialize Serial Communication
    hal_init_serial(115200);
    hal_serial_println("\n=============================================");
    hal_serial_println("ESP8266 Pure C Application Initializing...   ");
    hal_serial_println("=============================================");

    // 2. Initialize GPIO Pins
    hal_init_gpio(ALERT_LED_PIN, HAL_PIN_OUTPUT);
    hal_write_gpio(ALERT_LED_PIN, HAL_LEVEL_LOW);
    hal_serial_log_status("INFO", "GPIO pins configured. LED set to LOW.");

    // 3. Initialize I2C OLED display
    hal_init_display();
    
    // 4. Initialize DHT11 sensor
    hal_init_dht();
    hal_serial_log_status("SUCCESS", "DHT11 sensor initialized.");

    // 5. Connect to Wi-Fi and Blynk Cloud
    hal_serial_log_status("INFO", "Connecting to Blynk Cloud via Wi-Fi...");
    hal_init_blynk(blynk_auth, wifi_ssid, wifi_pass);
    hal_serial_log_status("SUCCESS", "Connected to Wi-Fi and Blynk Cloud.");

    // Initialize application state
    appState.temperature = 0.0f;
    appState.humidity = 0.0f;
    appState.is_data_valid = false;
    appState.was_alert_active = false;
}

/**
 * @brief Asynchronous cooperative multitasking scheduler.
 * Executed continuously by Arduino loop().
 */
void app_loop(void) {
    // 1. Keep Blynk cloud socket active
    hal_run_blynk();

    // 2. Get current system tick (millis)
    uint32_t currentTime = hal_get_millis();

    // Task A: Sensor Reading (Every 2 seconds)
    if (currentTime - lastSensorReadTime >= SENSOR_READ_INTERVAL) {
        // Read values from hardware via HAL wrappers
        appState.is_data_valid = hal_read_dht(&appState.temperature, &appState.humidity);
        
        if (appState.is_data_valid) {
            hal_serial_log_data(appState.temperature, appState.humidity);
            check_thresholds(); // Check safety conditions immediately
        } else {
            hal_serial_log_status("WARNING", "Failed to read from DHT sensor!");
        }
        
        lastSensorReadTime = currentTime;
    }

    // Task B: Display Rendering (Every 1 second)
    if (currentTime - lastDisplayUpdateTime >= DISPLAY_UPDATE_INTERVAL) {
        bool is_alert = appState.is_data_valid && (appState.temperature >= TEMP_THRESHOLD);
        hal_update_display(
            appState.temperature, 
            appState.humidity, 
            appState.is_data_valid, 
            is_alert
        );
        lastDisplayUpdateTime = currentTime;
    }

    // Task C: Cloud Telemetry Upload (Every 5 seconds)
    if (currentTime - lastCloudSendTime >= CLOUD_SEND_INTERVAL) {
        bool is_alert = appState.is_data_valid && (appState.temperature >= TEMP_THRESHOLD);
        hal_send_to_blynk(
            appState.temperature, 
            appState.humidity, 
            appState.is_data_valid, 
            is_alert
        );
        lastCloudSendTime = currentTime;
    }
}

/**
 * @brief Evaluates sensor state to drive local warnings and remote notifications.
 */
static void check_thresholds(void) {
    if (!appState.is_data_valid) {
        return;
    }

    if (appState.temperature >= TEMP_THRESHOLD) {
        // Turn ON the Alert LED locally
        hal_write_gpio(ALERT_LED_PIN, HAL_LEVEL_HIGH);

        // Send alert transition event
        if (!appState.was_alert_active) {
            hal_serial_log_status("ALERT", "Temperature threshold exceeded! Alert LED turned ON.");
            
            // Push Event to Blynk App
            hal_log_blynk_event("temp_warning", "Warning: Room temperature has exceeded 35 C!");
            
            appState.was_alert_active = true;
        }
    } else {
        // Turn OFF the Alert LED locally
        hal_write_gpio(ALERT_LED_PIN, HAL_LEVEL_LOW);

        // Reset state tracker when temperature returns to normal
        if (appState.was_alert_active) {
            hal_serial_log_status("SYSTEM", "Temperature returned below threshold. Alert LED deactivated.");
            appState.was_alert_active = false;
        }
    }
}
