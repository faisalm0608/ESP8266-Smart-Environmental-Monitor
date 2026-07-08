/**
 * @file env_monitor.h
 * @brief Pure C Application Layer Declaration
 * 
 * Declares the initialization and recurring execution schedules for the environmental
 * monitoring application, written in pure C for safety and microcontroller independence.
 */

#ifndef ENV_MONITOR_H
#define ENV_MONITOR_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Main application entry configuration.
 * Initializes pins, registers, peripherals, and connections.
 */
void app_init(void);

/**
 * @brief Non-blocking application routine.
 * Handles task scheduling, threshold monitoring, and state updates.
 */
void app_loop(void);

#ifdef __cplusplus
}
#endif

#endif // ENV_MONITOR_H
