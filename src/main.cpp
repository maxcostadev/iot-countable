/**
 * @file main.cpp
 * @brief Main application for IoT Zipline Passenger Counter
 * @date 2026-02-04
 * 
 * ESP32-based passenger counting system with 4G connectivity
 * Counts passengers using IR sensor and sends data to REST API
 */

#include <Arduino.h>
#include "config.h"
#include "connectivity.h"
#include "dataManager.h"
#include "webServer.h"

// ==================== GLOBAL OBJECTS ====================

ConnectivityManager connectivity;
DataManager dataManager;
WebServerManager* webServer = nullptr;

// ==================== STATE VARIABLES ====================

volatile bool countTriggered = false;
volatile unsigned long lastTriggerTime = 0;
unsigned long lastSyncAttempt = 0;
unsigned long lastStatusUpdate = 0;

enum SystemState {
    STATE_INIT,
    STATE_CONNECTING,
    STATE_READY,
    STATE_ERROR
};

SystemState currentState = STATE_INIT;

// ==================== INTERRUPT HANDLER ====================

/**
 * @brief Interrupt Service Routine for IR sensor
 * 
 * Triggered when IR sensor detects a passenger
 * Implements debouncing to prevent false counts
 */
void IRAM_ATTR onSensorTriggered() {
    unsigned long currentTime = millis();
    
    // Debounce check
    if (currentTime - lastTriggerTime > DEBOUNCE_TIME_MS) {
        countTriggered = true;
        lastTriggerTime = currentTime;
        
        #ifdef LED_COUNT_PIN
        digitalWrite(LED_COUNT_PIN, HIGH);
        #endif
    }
}

// ==================== SETUP ====================

/**
 * @brief Arduino setup function
 * 
 * Initializes all hardware and software components
 */
void setup() {
    // Initialize serial communication
    #if ENABLE_SERIAL_DEBUG
    Serial.begin(SERIAL_BAUD_RATE);
    while (!Serial && millis() < 3000); // Wait up to 3 seconds for serial
    Serial.println("\n\n========================================");
    Serial.println("IoT Zipline Passenger Counter");
    Serial.println("Firmware Version: " + String(FIRMWARE_VERSION));
    Serial.println("Device ID: " + String(DEVICE_ID));
    Serial.println("========================================\n");
    #endif

    // Initialize LED pins
    #ifdef LED_STATUS_PIN
    pinMode(LED_STATUS_PIN, OUTPUT);
    digitalWrite(LED_STATUS_PIN, LOW);
    #endif
    
    #ifdef LED_NETWORK_PIN
    pinMode(LED_NETWORK_PIN, OUTPUT);
    digitalWrite(LED_NETWORK_PIN, LOW);
    #endif
    
    #ifdef LED_COUNT_PIN
    pinMode(LED_COUNT_PIN, OUTPUT);
    digitalWrite(LED_COUNT_PIN, LOW);
    #endif

    // Initialize IR sensor pin
    pinMode(IR_SENSOR_PIN, INPUT_PULLUP);
    DEBUG_PRINT("IR Sensor initialized on pin " + String(IR_SENSOR_PIN));

    // Attach interrupt for sensor
    attachInterrupt(digitalPinToInterrupt(IR_SENSOR_PIN), 
                    onSensorTriggered, 
                    IR_SENSOR_ACTIVE_LOW ? FALLING : RISING);
    DEBUG_PRINT("Interrupt attached to IR sensor");

    // Initialize Data Manager
    DEBUG_PRINT("\nInitializing Data Manager...");
    if (dataManager.begin()) {
        DEBUG_PRINT("✓ Data Manager initialized");
        DEBUG_PRINTF("  Total counts: %u\n", dataManager.getTotalCount());
        DEBUG_PRINTF("  Unsynced counts: %u\n", dataManager.getUnsyncedCount());
        currentState = STATE_CONNECTING;
    } else {
        DEBUG_PRINT("✗ Data Manager initialization failed!");
        currentState = STATE_ERROR;
        return;
    }

    // Initialize Connectivity Manager
    DEBUG_PRINT("\nInitializing 4G Connectivity...");
    DEBUG_PRINT("This may take up to 60 seconds...");
    
    #ifdef LED_NETWORK_PIN
    digitalWrite(LED_NETWORK_PIN, HIGH); // Blink to show connecting
    #endif
    
    if (connectivity.begin()) {
        DEBUG_PRINT("✓ 4G Connectivity established");
        DEBUG_PRINT("  Operator: " + connectivity.getOperatorName());
        DEBUG_PRINTF("  Signal: %d dBm\n", connectivity.getSignalStrength());
        
        #ifdef LED_NETWORK_PIN
        digitalWrite(LED_NETWORK_PIN, HIGH);
        #endif
        
        currentState = STATE_READY;
    } else {
        DEBUG_PRINT("✗ 4G Connectivity failed - running in offline mode");
        
        #ifdef LED_NETWORK_PIN
        digitalWrite(LED_NETWORK_PIN, LOW);
        #endif
        
        // Continue in offline mode - will retry connection later
        currentState = STATE_READY;
    }

    #ifdef LED_STATUS_PIN
    digitalWrite(LED_STATUS_PIN, HIGH); // System ready
    #endif

    // Enable GPS on modem
    if (connectivity.isConnected()) {
        connectivity.enableGPS();
    }

    // Initialize Web Server (optional)
    #if ENABLE_WIFI
    DEBUG_PRINT("\nInitializing Web Dashboard...");
    webServer = new WebServerManager(dataManager, connectivity);
    if (webServer->begin()) {
        DEBUG_PRINT("✓ Web Dashboard available at:");
        DEBUG_PRINT("  http://" + webServer->getIPAddress());
        DEBUG_PRINT("  http://" + String(WIFI_HOSTNAME) + ".local");
    } else {
        DEBUG_PRINT("✗ Web Dashboard initialization failed");
        delete webServer;
        webServer = nullptr;
    }
    #endif

    DEBUG_PRINT("\n========================================");
    DEBUG_PRINT("System Ready - Monitoring for passengers");
    DEBUG_PRINT("========================================\n");

    #if TEST_MODE
    DEBUG_PRINT("⚠ TEST MODE ENABLED - Will simulate counts");
    #endif
}

// ==================== MAIN LOOP ====================

/**
 * @brief Arduino main loop
 * 
 * Handles count events, synchronization, and connectivity
 */
void loop() {
    static unsigned long lastTestCount = 0;
    
    // Handle connectivity tasks
    connectivity.loop();

    // Handle web server tasks
    if (webServer) {
        webServer->loop();
    }

    // Check for count trigger
    if (countTriggered) {
        countTriggered = false;
        handleCountEvent();
        
        #ifdef LED_COUNT_PIN
        delay(100); // Keep LED on for visibility
        digitalWrite(LED_COUNT_PIN, LOW);
        #endif
    }

    // Test mode - simulate counts
    #if TEST_MODE
    if (millis() - lastTestCount > TEST_INTERVAL_MS) {
        lastTestCount = millis();
        DEBUG_PRINT("🧪 TEST MODE: Simulating count");
        handleCountEvent();
    }
    #endif

    // Periodic synchronization
    if (millis() - lastSyncAttempt > SYNC_INTERVAL_MS) {
        lastSyncAttempt = millis();
        handleSynchronization();
    }

    // Force sync if cache is getting full
    if (dataManager.needsSync()) {
        DEBUG_PRINT("⚠ Cache threshold reached - forcing sync");
        handleSynchronization();
    }

    // Periodic status update
    if (millis() - lastStatusUpdate > 300000) { // Every 5 minutes
        lastStatusUpdate = millis();
        printStatus();
    }

    // Check network connection
    if (!connectivity.isConnected() && currentState == STATE_READY) {
        DEBUG_PRINT("⚠ Network disconnected - attempting reconnect...");
        
        #ifdef LED_NETWORK_PIN
        digitalWrite(LED_NETWORK_PIN, LOW);
        #endif
        
        if (connectivity.reconnect()) {
            DEBUG_PRINT("✓ Network reconnected");
            
            #ifdef LED_NETWORK_PIN
            digitalWrite(LED_NETWORK_PIN, HIGH);
            #endif
        }
    }

    // Small delay to prevent watchdog issues
    delay(10);
}

// ==================== EVENT HANDLERS ====================

/**
 * @brief Handle a count event from the IR sensor
 * 
 * Adds count to cache and attempts to send to API
 */
void handleCountEvent() {
    unsigned long timestamp = millis();
    unsigned long unixTimestamp = 0;
    
    // Get current time from network if available
    if (connectivity.isConnected()) {
        unixTimestamp = connectivity.getNetworkTime();
    }
    
    // Add count to data manager
    if (dataManager.addCount(timestamp, unixTimestamp)) {
        uint32_t totalCount = dataManager.getTotalCount();
        
        DEBUG_PRINTF("✓ Count registered: #%u at %lu ms\n", totalCount, timestamp);
        
        // Try to send to API immediately if connected
        if (connectivity.isConnected()) {
            bool success = connectivity.sendCountToAPI(totalCount, timestamp, false);
            
            if (success) {
                DEBUG_PRINT("  ✓ Count sent to API");
                dataManager.markAsSynced(totalCount - 1);
            } else {
                DEBUG_PRINT("  ✗ API call failed - cached for later sync");
            }
        } else {
            DEBUG_PRINT("  ⚠ Offline - count cached for later sync");
        }
        
        // Save state periodically
        dataManager.saveState();
    } else {
        DEBUG_PRINT("✗ Failed to register count!");
    }
}

/**
 * @brief Handle synchronization of cached data
 * 
 * Sends unsynced counts to API in batches
 */
void handleSynchronization() {
    uint32_t unsyncedCount = dataManager.getUnsyncedCount();
    
    if (unsyncedCount == 0) {
        DEBUG_PRINT("Sync check: All data is synced");
        return;
    }

    if (!connectivity.isConnected()) {
        DEBUG_PRINTF("Sync skipped: %u counts pending (offline)\n", unsyncedCount);
        return;
    }

    DEBUG_PRINTF("Starting sync: %u unsynced counts\n", unsyncedCount);

    // Sync in batches of 50
    const size_t BATCH_SIZE = 50;
    uint32_t counts[BATCH_SIZE];
    unsigned long timestamps[BATCH_SIZE];

    while (dataManager.getUnsyncedCount() > 0) {
        size_t batchSize = dataManager.getUnsyncedData(counts, timestamps, BATCH_SIZE);
        
        if (batchSize == 0) break;

        DEBUG_PRINTF("  Syncing batch of %d counts...\n", batchSize);

        if (connectivity.sendBatchToAPI(counts, timestamps, batchSize)) {
            dataManager.markBatchAsSynced(batchSize);
            DEBUG_PRINTF("  ✓ Batch synced successfully\n");
        } else {
            DEBUG_PRINT("  ✗ Batch sync failed - will retry later");
            break; // Stop syncing if one batch fails
        }

        delay(1000); // Small delay between batches
    }

    dataManager.saveState();
    DEBUG_PRINTF("Sync complete: %u counts remaining\n", dataManager.getUnsyncedCount());
}

/**
 * @brief Print system status information
 */
void printStatus() {
    DEBUG_PRINT("\n======== SYSTEM STATUS ========");
    DEBUG_PRINT("Device: " + String(DEVICE_ID));
    DEBUG_PRINTF("Uptime: %lu seconds\n", millis() / 1000);
    
    uint32_t total, synced, unsynced;
    float cacheUsage;
    dataManager.getStats(total, synced, unsynced, cacheUsage);
    
    DEBUG_PRINTF("Total Counts: %u\n", total);
    DEBUG_PRINTF("Synced: %u\n", synced);
    DEBUG_PRINTF("Unsynced: %u\n", unsynced);
    DEBUG_PRINTF("Cache Usage: %.1f%%\n", cacheUsage);
    
    if (connectivity.isConnected()) {
        DEBUG_PRINT("Network: Connected");
        DEBUG_PRINT("Operator: " + connectivity.getOperatorName());
        DEBUG_PRINTF("Signal: %d dBm\n", connectivity.getSignalStrength());
    } else {
        DEBUG_PRINT("Network: Disconnected");
    }
    
    DEBUG_PRINT("===============================\n");
}
