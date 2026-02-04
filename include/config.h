/**
 * @file config.h
 * @brief Configuration file for IoT Zipline Passenger Counter
 * @date 2026-02-04
 * 
 * This file contains all configuration parameters for the system.
 * Modify these values according to your hardware setup and requirements.
 */

#ifndef CONFIG_H
#define CONFIG_H

// ==================== HARDWARE PIN CONFIGURATION ====================

// IR Sensor Configuration
#define IR_SENSOR_PIN 34            // GPIO pin for IR sensor (input)
#define IR_SENSOR_ACTIVE_LOW true   // true if sensor is active low, false if active high

// SIM800L 4G Module Configuration
#define MODEM_TX_PIN 17             // ESP32 TX -> SIM800L RX
#define MODEM_RX_PIN 16             // ESP32 RX -> SIM800L TX
#define MODEM_POWER_PIN 4           // Power control pin for SIM7600SA
#define MODEM_RESET_PIN 5           // Reset pin for SIM7600SA
#define MODEM_BAUD_RATE 115200      // SIM7600SA baud rate

// LED Indicators (Optional)
#define LED_STATUS_PIN 2            // Built-in LED for status indication
#define LED_NETWORK_PIN 15          // Network connection indicator
#define LED_COUNT_PIN 13            // Count event indicator

// ==================== SENSOR CONFIGURATION ====================

// Debounce settings to prevent false counts
#define DEBOUNCE_TIME_MS 300        // Minimum time between counts (milliseconds)
#define SENSOR_STABLE_TIME_MS 50    // Time sensor must be stable before count

// ==================== NETWORK CONFIGURATION ====================

// APN Settings for your carrier
#define APN_NAME "your-apn"         // Replace with your carrier's APN
#define APN_USER ""                 // APN username (leave empty if not required)
#define APN_PASS ""                 // APN password (leave empty if not required)

// Network timeout settings
#define NETWORK_CONNECT_TIMEOUT 60000   // 60 seconds to connect to network
#define NETWORK_RETRY_INTERVAL 30000    // 30 seconds between retry attempts
#define MAX_NETWORK_RETRIES 5           // Maximum connection retry attempts

// WiFi Configuration (for Web Dashboard)
#define ENABLE_WIFI true                // Enable WiFi for web dashboard
#define WIFI_SSID "YourWiFiSSID"        // WiFi network name
#define WIFI_PASSWORD "YourPassword"    // WiFi password
#define WIFI_HOSTNAME "zipline-counter" // mDNS hostname (access via http://zipline-counter.local)
#define WEBSERVER_PORT 80               // Web server port

// ==================== API CONFIGURATION ====================

// REST API Endpoint Configuration
#define API_ENDPOINT "https://your-api.com/api/count"  // Replace with your endpoint
#define API_METHOD "POST"                              // HTTP method (POST/PUT)
#define API_TIMEOUT 10000                              // 10 seconds API timeout
#define API_BEARER_TOKEN ""                            // Optional: Bearer token for auth

// API Retry Configuration
#define API_MAX_RETRIES 3              // Maximum retry attempts for failed API calls
#define API_RETRY_DELAY 5000           // 5 seconds between retries
#define API_BACKOFF_MULTIPLIER 2       // Exponential backoff multiplier

// ==================== DATA MANAGEMENT ====================

// Cache Configuration
#define MAX_CACHED_COUNTS 1000         // Maximum counts to cache before forcing sync
#define CACHE_FILE_PATH "/counts.json" // SPIFFS file path for cached data
#define SYNC_INTERVAL_MS 60000         // Sync interval when online (60 seconds)
#define FORCE_SYNC_THRESHOLD 100       // Force sync after this many cached counts

// Data Persistence
#define ENABLE_SPIFFS true             // Enable SPIFFS for data persistence
#define SPIFFS_FORMAT_ON_FAIL true     // Format SPIFFS if mount fails

// ==================== SYSTEM CONFIGURATION ====================

// Device Identification
#define DEVICE_ID "ZIPLINE_001"        // Unique device identifier
#define DEVICE_NAME "Zipline Counter"  // Human-readable device name
#define FIRMWARE_VERSION "1.0.0"       // Firmware version

// Logging Configuration
#define ENABLE_SERIAL_DEBUG true       // Enable debug output to serial
#define SERIAL_BAUD_RATE 115200        // Serial monitor baud rate

// Watchdog Timer
#define ENABLE_WATCHDOG true           // Enable watchdog timer
#define WATCHDOG_TIMEOUT_SEC 30        // Watchdog timeout in seconds

// Power Management (Optional)
#define ENABLE_DEEP_SLEEP false        // Enable deep sleep mode
#define DEEP_SLEEP_DURATION 60         // Deep sleep duration in seconds

// ==================== DEBUGGING & TESTING ====================

#ifdef DEBUG_MODE
    #define DEBUG_PRINT(x) Serial.println(x)
    #define DEBUG_PRINTF(x, ...) Serial.printf(x, __VA_ARGS__)
#else
    #define DEBUG_PRINT(x)
    #define DEBUG_PRINTF(x, ...)
#endif

// Test mode - simulates sensor triggers for testing
#define TEST_MODE false                // Enable test mode
#define TEST_INTERVAL_MS 5000          // Simulate count every 5 seconds in test mode

#endif // CONFIG_H
