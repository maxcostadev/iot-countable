/**
 * @file config.example.h
 * @brief Example configuration file - Copy to config.h and customize
 * @date 2026-02-04
 * 
 * INSTRUCTIONS:
 * 1. Copy this file to include/config.h
 * 2. Update with your actual values
 * 3. Never commit config.h with real credentials
 */

#ifndef CONFIG_H
#define CONFIG_H

// ==================== HARDWARE PIN CONFIGURATION ====================

// IR Sensor Configuration
#define IR_SENSOR_PIN 34            // GPIO pin for IR sensor (input)
#define IR_SENSOR_ACTIVE_LOW true   // true if sensor is active low

// SIM800L 4G Module Configuration
#define MODEM_TX_PIN 17             // ESP32 TX -> SIM800L RX
#define MODEM_RX_PIN 16             // ESP32 RX -> SIM800L TX
#define MODEM_POWER_PIN 4           // Power control pin
#define MODEM_RESET_PIN 5           // Reset pin
#define MODEM_BAUD_RATE 9600        // SIM800L baud rate

// LED Indicators (Optional)
#define LED_STATUS_PIN 2            // Built-in LED for status
#define LED_NETWORK_PIN 15          // Network connection indicator
#define LED_COUNT_PIN 13            // Count event indicator

// ==================== SENSOR CONFIGURATION ====================

#define DEBOUNCE_TIME_MS 300        // Minimum time between counts
#define SENSOR_STABLE_TIME_MS 50    // Sensor stabilization time

// ==================== NETWORK CONFIGURATION ====================

// ⚠️ IMPORTANT: Update these with your carrier's APN
#define APN_NAME "your-apn"         // Example: "claro.com.br"
#define APN_USER ""                 // Usually empty
#define APN_PASS ""                 // Usually empty

#define NETWORK_CONNECT_TIMEOUT 60000
#define NETWORK_RETRY_INTERVAL 30000
#define MAX_NETWORK_RETRIES 5

// ==================== API CONFIGURATION ====================

// ⚠️ IMPORTANT: Update with your actual API endpoint
#define API_ENDPOINT "https://your-api.com/api/count"
#define API_METHOD "POST"
#define API_TIMEOUT 10000
#define API_BEARER_TOKEN ""         // Add if using token authentication

#define API_MAX_RETRIES 3
#define API_RETRY_DELAY 5000
#define API_BACKOFF_MULTIPLIER 2

// ==================== DATA MANAGEMENT ====================

#define MAX_CACHED_COUNTS 1000
#define CACHE_FILE_PATH "/counts.json"
#define SYNC_INTERVAL_MS 60000
#define FORCE_SYNC_THRESHOLD 100

#define ENABLE_SPIFFS true
#define SPIFFS_FORMAT_ON_FAIL true

// ==================== SYSTEM CONFIGURATION ====================

// ⚠️ IMPORTANT: Set unique ID for each device
#define DEVICE_ID "ZIPLINE_001"     // Change for each device!
#define DEVICE_NAME "Zipline Counter"
#define FIRMWARE_VERSION "1.0.0"

#define ENABLE_SERIAL_DEBUG true
#define SERIAL_BAUD_RATE 115200

#define ENABLE_WATCHDOG true
#define WATCHDOG_TIMEOUT_SEC 30

#define ENABLE_DEEP_SLEEP false
#define DEEP_SLEEP_DURATION 60

// ==================== DEBUGGING & TESTING ====================

#ifdef DEBUG_MODE
    #define DEBUG_PRINT(x) Serial.println(x)
    #define DEBUG_PRINTF(x, ...) Serial.printf(x, __VA_ARGS__)
#else
    #define DEBUG_PRINT(x)
    #define DEBUG_PRINTF(x, ...)
#endif

// ⚠️ IMPORTANT: Disable in production!
#define TEST_MODE false             // Simulates sensor triggers
#define TEST_INTERVAL_MS 5000       // Test interval if enabled

#endif // CONFIG_H
