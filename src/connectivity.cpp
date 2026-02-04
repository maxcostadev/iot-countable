/**
 * @file connectivity.cpp
 * @brief Implementation of 4G Connectivity Manager
 * @date 2026-02-04
 * 
 * Handles SIM800L modem operations and REST API communication
 */

#include "connectivity.h"
#include "config.h"

// Define TinyGSM modem
#define TINY_GSM_MODEM_SIM7600
#include <TinyGsmClient.h>

// Create modem instance
TinyGsm* modemPtr = nullptr;

// ==================== CONSTRUCTOR / DESTRUCTOR ====================

ConnectivityManager::ConnectivityManager() 
    : modemSerial(1), // Use Serial1
      lastConnectAttempt(0),
      retryCount(0),
      isInitialized(false),
      gpsEnabled(false),
      modem(nullptr),
      client(nullptr) {
}

ConnectivityManager::~ConnectivityManager() {
    if (client) delete client;
    if (modem) delete modem;
}

// ==================== PUBLIC METHODS ====================

bool ConnectivityManager::begin() {
    DEBUG_PRINT("Initializing modem...");
    
    if (!initModem()) {
        DEBUG_PRINT("✗ Modem initialization failed");
        return false;
    }
    
    DEBUG_PRINT("✓ Modem initialized");
    DEBUG_PRINT(getModemInfo());
    
    if (!connectGPRS()) {
        DEBUG_PRINT("✗ GPRS connection failed");
        return false;
    }
    
    DEBUG_PRINT("✓ GPRS connected");
    isInitialized = true;
    return true;
}

bool ConnectivityManager::isConnected() {
    if (!modem || !isInitialized) return false;
    return modem->isNetworkConnected() && modem->isGprsConnected();
}

bool ConnectivityManager::reconnect() {
    if (!modem || !isInitialized) return false;
    
    unsigned long currentTime = millis();
    
    // Prevent too frequent reconnection attempts
    if (currentTime - lastConnectAttempt < NETWORK_RETRY_INTERVAL) {
        return false;
    }
    
    lastConnectAttempt = currentTime;
    retryCount++;
    
    if (retryCount > MAX_NETWORK_RETRIES) {
        DEBUG_PRINT("Max reconnection attempts reached - power cycling modem");
        powerCycle();
        retryCount = 0;
        return initModem() && connectGPRS();
    }
    
    DEBUG_PRINTF("Reconnection attempt %d/%d\n", retryCount, MAX_NETWORK_RETRIES);
    
    // Try to reconnect GPRS
    if (!modem->isGprsConnected()) {
        return connectGPRS();
    }
    
    return isConnected();
}

bool ConnectivityManager::sendCountToAPI(uint32_t count, unsigned long timestamp, bool isCached) {
    if (!isConnected()) {
        DEBUG_PRINT("API call failed: Not connected");
        return false;
    }
    
    String payload = buildCountPayload(count, timestamp, isCached);
    int responseCode = 0;
    
    // Retry logic with exponential backoff
    for (int attempt = 0; attempt < API_MAX_RETRIES; attempt++) {
        if (attempt > 0) {
            unsigned long delayTime = API_RETRY_DELAY * pow(API_BACKOFF_MULTIPLIER, attempt - 1);
            DEBUG_PRINTF("Retrying API call in %lu ms (attempt %d/%d)\n", 
                        delayTime, attempt + 1, API_MAX_RETRIES);
            delay(delayTime);
        }
        
        String response = httpPost(API_ENDPOINT, payload, responseCode);
        
        if (responseCode >= 200 && responseCode < 300) {
            DEBUG_PRINTF("✓ API Success: HTTP %d\n", responseCode);
            if (response.length() > 0) {
                DEBUG_PRINT("  Response: " + response);
            }
            return true;
        } else {
            DEBUG_PRINTF("✗ API Error: HTTP %d\n", responseCode);
            if (response.length() > 0) {
                DEBUG_PRINT("  Error: " + response);
            }
        }
    }
    
    return false;
}

bool ConnectivityManager::sendBatchToAPI(uint32_t* counts, unsigned long* timestamps, size_t size) {
    if (!isConnected() || size == 0) {
        return false;
    }
    
    String payload = buildBatchPayload(counts, timestamps, size);
    int responseCode = 0;
    
    String response = httpPost(API_ENDPOINT, payload, responseCode);
    
    if (responseCode >= 200 && responseCode < 300) {
        DEBUG_PRINTF("✓ Batch API Success: HTTP %d (%d items)\n", responseCode, size);
        return true;
    } else {
        DEBUG_PRINTF("✗ Batch API Error: HTTP %d\n", responseCode);
        return false;
    }
}

int ConnectivityManager::getSignalStrength() {
    if (!modem) return 0;
    return modem->getSignalQuality();
}

String ConnectivityManager::getOperatorName() {
    if (!modem) return "Unknown";
    return modem->getOperator();
}

String ConnectivityManager::getModemInfo() {
    if (!modem) return "No modem";
    String info = "Modem: " + modem->getModemName();
    info += " | IMEI: " + modem->getIMEI();
    return info;
}

String ConnectivityManager::getIPAddress() {
    if (!modem || !isConnected()) return "";
    
    // Get local IP address from GPRS connection
    String ip = modem->getLocalIP();
    
    if (ip.length() > 0 && ip != "0.0.0.0") {
        return ip;
    }
    
    // Alternative method for SIM7600
    modem->sendAT("+CGPADDR=1");
    String response = "";
    
    if (modem->waitResponse(1000L, response) == 1) {
        // Parse response: +CGPADDR: 1,"100.64.0.1"
        int startIdx = response.indexOf("\"") + 1;
        int endIdx = response.indexOf("\"", startIdx);
        
        if (startIdx > 0 && endIdx > startIdx) {
            return response.substring(startIdx, endIdx);
        }
    }
    
    return "Unknown";
}

void ConnectivityManager::loop() {
    // Periodic keep-alive or maintenance tasks
    static unsigned long lastCheck = 0;
    
    if (millis() - lastCheck > 30000) { // Check every 30 seconds
        lastCheck = millis();
        
        if (modem && !isConnected()) {
            DEBUG_PRINT("Connection lost during loop check");
        }
    }
}

void ConnectivityManager::powerCycle() {
    DEBUG_PRINT("Power cycling modem...");
    
    #ifdef MODEM_POWER_PIN
    digitalWrite(MODEM_POWER_PIN, HIGH);
    delay(1000);
    digitalWrite(MODEM_POWER_PIN, LOW);
    delay(3000);
    digitalWrite(MODEM_POWER_PIN, HIGH);
    delay(5000);
    #else
    // Software reset if no power pin
    if (modem) {
        modem->restart();
        delay(10000);
    }
    #endif
    
    DEBUG_PRINT("Power cycle complete");
}

// ==================== PRIVATE METHODS ====================

bool ConnectivityManager::initModem() {
    // Initialize serial communication with modem
    modemSerial.begin(MODEM_BAUD_RATE, SERIAL_8N1, MODEM_RX_PIN, MODEM_TX_PIN);
    delay(3000);
    
    // Configure power and reset pins
    #ifdef MODEM_POWER_PIN
    pinMode(MODEM_POWER_PIN, OUTPUT);
    digitalWrite(MODEM_POWER_PIN, HIGH);
    #endif
    
    #ifdef MODEM_RESET_PIN
    pinMode(MODEM_RESET_PIN, OUTPUT);
    digitalWrite(MODEM_RESET_PIN, HIGH);
    delay(100);
    digitalWrite(MODEM_RESET_PIN, LOW);
    delay(100);
    digitalWrite(MODEM_RESET_PIN, HIGH);
    delay(3000);
    #endif
    
    // Create modem instance
    modem = new TinyGsm(modemSerial);
    modemPtr = modem;
    
    // Initialize modem
    DEBUG_PRINT("Testing modem response...");
    if (!modem->testAT()) {
        DEBUG_PRINT("Modem not responding, trying restart...");
        modem->restart();
        delay(10000);
        
        if (!modem->testAT()) {
            return false;
        }
    }
    
    // Wait for network registration
    DEBUG_PRINT("Waiting for network...");
    if (!waitForNetwork(NETWORK_CONNECT_TIMEOUT)) {
        return false;
    }
    
    // Create client
    client = new TinyGsmClient(*modem);
    
    return true;
}

bool ConnectivityManager::connectGPRS() {
    if (!modem) return false;
    
    DEBUG_PRINT("Connecting to GPRS...");
    DEBUG_PRINT("  APN: " + String(APN_NAME));
    
    // Disconnect if already connected
    if (modem->isGprsConnected()) {
        modem->gprsDisconnect();
        delay(1000);
    }
    
    // Connect to GPRS
    if (!modem->gprsConnect(APN_NAME, APN_USER, APN_PASS)) {
        DEBUG_PRINT("GPRS connection failed");
        return false;
    }
    
    // Verify connection
    if (!modem->isGprsConnected()) {
        DEBUG_PRINT("GPRS not connected after gprsConnect");
        return false;
    }
    
    DEBUG_PRINT("✓ GPRS connected");
    return true;
}

String ConnectivityManager::httpPost(const char* url, const String& jsonPayload, int& responseCode) {
    if (!client || !modem) {
        responseCode = -1;
        return "";
    }
    
    DEBUG_PRINT("HTTP POST to: " + String(url));
    DEBUG_PRINT("Payload: " + jsonPayload);
    
    // Parse URL
    String urlStr = String(url);
    String protocol = urlStr.substring(0, urlStr.indexOf("://"));
    String domain = urlStr.substring(urlStr.indexOf("://") + 3);
    String path = "/";
    
    int pathStart = domain.indexOf('/');
    if (pathStart > 0) {
        path = domain.substring(pathStart);
        domain = domain.substring(0, pathStart);
    }
    
    int port = (protocol == "https") ? 443 : 80;
    
    // Extract port if specified
    int portStart = domain.indexOf(':');
    if (portStart > 0) {
        port = domain.substring(portStart + 1).toInt();
        domain = domain.substring(0, portStart);
    }
    
    DEBUG_PRINTF("  Connecting to %s:%d\n", domain.c_str(), port);
    
    // Stop any existing connection
    client->stop();
    
    // Connect to server
    if (!client->connect(domain.c_str(), port)) {
        DEBUG_PRINT("Connection to server failed");
        responseCode = -2;
        return "";
    }
    
    // Send HTTP POST request
    client->print(String("POST ") + path + " HTTP/1.1\r\n");
    client->print(String("Host: ") + domain + "\r\n");
    client->print("Content-Type: application/json\r\n");
    
    // Add authorization if bearer token is set
    if (strlen(API_BEARER_TOKEN) > 0) {
        client->print(String("Authorization: Bearer ") + API_BEARER_TOKEN + "\r\n");
    }
    
    client->print("User-Agent: ESP32-ZiplineCounter/" + String(FIRMWARE_VERSION) + "\r\n");
    client->print(String("Content-Length: ") + jsonPayload.length() + "\r\n");
    client->print("Connection: close\r\n\r\n");
    client->print(jsonPayload);
    
    // Wait for response
    unsigned long timeout = millis() + API_TIMEOUT;
    while (client->connected() && millis() < timeout) {
        if (client->available()) break;
        delay(10);
    }
    
    if (!client->available()) {
        DEBUG_PRINT("Response timeout");
        client->stop();
        responseCode = -3;
        return "";
    }
    
    // Read response status
    String responseLine = client->readStringUntil('\n');
    responseCode = 0;
    
    if (responseLine.indexOf("HTTP/1.") >= 0) {
        int codeStart = responseLine.indexOf(' ') + 1;
        responseCode = responseLine.substring(codeStart, codeStart + 3).toInt();
    }
    
    // Read headers
    while (client->connected()) {
        String line = client->readStringUntil('\n');
        if (line == "\r" || line.length() == 0) break;
    }
    
    // Read body
    String responseBody = "";
    while (client->available()) {
        responseBody += (char)client->read();
    }
    
    client->stop();
    
    return responseBody;
}

String ConnectivityManager::buildCountPayload(uint32_t count, unsigned long timestamp, bool isCached) {
    StaticJsonDocument<256> doc;
    
    doc["device_id"] = DEVICE_ID;
    doc["device_name"] = DEVICE_NAME;
    doc["count"] = count;
    doc["timestamp"] = timestamp;
    doc["is_cached"] = isCached;
    doc["firmware_version"] = FIRMWARE_VERSION;
    
    String payload;
    serializeJson(doc, payload);
    
    return payload;
}

String ConnectivityManager::buildBatchPayload(uint32_t* counts, unsigned long* timestamps, size_t size) {
    DynamicJsonDocument doc(2048);
    
    doc["device_id"] = DEVICE_ID;
    doc["device_name"] = DEVICE_NAME;
    doc["batch_size"] = size;
    doc["firmware_version"] = FIRMWARE_VERSION;
    
    JsonArray countsArray = doc.createNestedArray("counts");
    
    for (size_t i = 0; i < size; i++) {
        JsonObject item = countsArray.createNestedObject();
        item["count"] = counts[i];
        item["timestamp"] = timestamps[i];
    }
    
    String payload;
    serializeJson(doc, payload);
    
    return payload;
}

bool ConnectivityManager::waitForNetwork(unsigned long timeout) {
    unsigned long startTime = millis();
    
    while (millis() - startTime < timeout) {
        if (modem->waitForNetwork(5000)) {
            DEBUG_PRINT("✓ Registered on network");
            return true;
        }
        
        DEBUG_PRINT("  Waiting for network...");
        delay(1000);
    }
    
    DEBUG_PRINT("Network registration timeout");
    return false;
}

bool ConnectivityManager::enableGPS() {
    if (!modem) return false;
    
    DEBUG_PRINT("Enabling GPS/GNSS...");
    
    // SIM7600 GPS commands
    modem->sendAT("+CGPS=1");  // Enable GPS
    if (modem->waitResponse(10000L) == 1) {
        gpsEnabled = true;
        DEBUG_PRINT("✓ GPS enabled");
        return true;
    }
    
    DEBUG_PRINT("✗ Failed to enable GPS");
    return false;
}

bool ConnectivityManager::disableGPS() {
    if (!modem) return false;
    
    modem->sendAT("+CGPS=0");  // Disable GPS
    if (modem->waitResponse(5000L) == 1) {
        gpsEnabled = false;
        DEBUG_PRINT("GPS disabled");
        return true;
    }
    
    return false;
}

bool ConnectivityManager::getGPSLocation(float& lat, float& lon, float& altitude, float& speed, int& satellites) {
    if (!modem || !gpsEnabled) {
        // Try to enable GPS if not already enabled
        if (!gpsEnabled) {
            enableGPS();
            delay(2000); // Give GPS time to start
        }
        if (!gpsEnabled) return false;
    }
    
    // Get GPS information from SIM7600
    modem->sendAT("+CGPSINFO");
    String response = "";
    
    if (modem->waitResponse(1000L, response) == 1) {
        // Parse response: +CGPSINFO: lat,N/S,lon,E/W,date,time,alt,speed,course
        // Example: +CGPSINFO: 2234.931817,N,11357.122485,E,250809,072809.0,44.1,0.0,0
        
        int startIdx = response.indexOf(":") + 1;
        String data = response.substring(startIdx);
        data.trim();
        
        if (data.length() < 5 || data.startsWith(",")) {
            DEBUG_PRINT("GPS: No fix yet");
            return false;
        }
        
        // Parse GPS data
        int idx = 0;
        String parts[9];
        int partIdx = 0;
        
        for (int i = 0; i < data.length() && partIdx < 9; i++) {
            if (data[i] == ',') {
                partIdx++;
            } else {
                parts[partIdx] += data[i];
            }
        }
        
        if (parts[0].length() > 0) {
            // Convert latitude (DDMM.MMMM to decimal degrees)
            float latDeg = parts[0].substring(0, 2).toFloat();
            float latMin = parts[0].substring(2).toFloat();
            lat = latDeg + (latMin / 60.0);
            if (parts[1] == "S") lat = -lat;
            
            // Convert longitude (DDDMM.MMMM to decimal degrees)
            float lonDeg = parts[2].substring(0, 3).toFloat();
            float lonMin = parts[2].substring(3).toFloat();
            lon = lonDeg + (lonMin / 60.0);
            if (parts[3] == "W") lon = -lon;
            
            altitude = parts[6].toFloat();
            speed = parts[7].toFloat();
            satellites = 0; // SIM7600 doesn't report satellite count in CGPSINFO
            
            return true;
        }
    }
    
    return false;
}

unsigned long ConnectivityManager::getNetworkTime() {
    if (!modem || !isConnected()) return 0;
    
    // Get network time from cellular network
    modem->sendAT("+CCLK?");
    String response = "";
    
    if (modem->waitResponse(1000L, response) == 1) {
        // Parse response: +CCLK: "26/02/04,15:30:45+00"
        int startIdx = response.indexOf("\"") + 1;
        int endIdx = response.indexOf("\"", startIdx);
        String timeStr = response.substring(startIdx, endIdx);
        
        // Parse: YY/MM/DD,HH:MM:SS
        int year = 2000 + timeStr.substring(0, 2).toInt();
        int month = timeStr.substring(3, 5).toInt();
        int day = timeStr.substring(6, 8).toInt();
        int hour = timeStr.substring(9, 11).toInt();
        int minute = timeStr.substring(12, 14).toInt();
        int second = timeStr.substring(15, 17).toInt();
        
        // Convert to Unix timestamp (simplified - doesn't account for leap years properly)
        unsigned long timestamp = 0;
        
        // Days since epoch (1970-01-01)
        int years = year - 1970;
        int days = years * 365 + (years / 4); // Approximate leap years
        
        // Add months
        int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        for (int m = 0; m < month - 1; m++) {
            days += daysInMonth[m];
        }
        
        // Add days
        days += day - 1;
        
        // Convert to seconds
        timestamp = (unsigned long)days * 86400UL;
        timestamp += (unsigned long)hour * 3600UL;
        timestamp += (unsigned long)minute * 60UL;
        timestamp += (unsigned long)second;
        
        DEBUG_PRINTF("Network time: %04d-%02d-%02d %02d:%02d:%02d (Unix: %lu)\n", 
                    year, month, day, hour, minute, second, timestamp);
        
        return timestamp;
    }
    
    return 0;
}
