/**
 * @file smart_env_monitor.ino
 * @brief Arduino IDE entry point wrapping the Pure C Application Layer
 * 
 * Target Board: ESP8266 NodeMCU V3 (or V2)
 * Compiler: Arduino IDE with ESP8266 Core
 * 
 * This file serves as the C++ compiler entry point required by the Arduino build system.
 * It forwards setup and loop tasks to the underlying pure C environmental monitor system.
 * 
 * @author Electronics and Communication Engineering Student
 * @date July 2026
 */

#include "env_monitor.h"

void setup() {
  // Transfer control directly to the C application layer initialization
  app_init();
}

void loop() {
  // Execute the C cooperative multitasking scheduler loop
  app_loop();
}
