/**
 * @file connectivity.h
 * @brief 4G Connectivity Manager for SIM800L Module
 * @date 2026-02-04
 * 
 * Manages 4G connectivity, HTTP requests, and API communication
 */

#ifndef CONNECTIVITY_H
#define CONNECTIVITY_H

#include <Arduino.h>
#include <TinyGsmClient.h>
#include <ArduinoJson.h>

// Forward declaration
class TinyGsm;
class TinyGsmClient;

/**
 * @brief Connectivity Manager Class
 * 
 * Handles all 4G modem operations, network connectivity,
 * and REST API communication
 */
class ConnectivityManager {
public:
    /**
     * @brief Construct a new Connectivity Manager object
     */
    ConnectivityManager();

    /**
     * @brief Destroy the Connectivity Manager object
     */
    ~ConnectivityManager();

    /**
     * @brief Initialize the 4G modem and establish connection
     * @return true if initialization successful
     */
    bool begin();

    /**
     * @brief Check if modem is connected to network
     * @return true if connected
     */
    bool isConnected();

    /**
     * @brief Reconnect to network if disconnected
     * @return true if reconnection successful
     */
    bool reconnect();

    /**
     * @brief Send count data to REST API endpoint
     * @param count Current total count
     * @param timestamp Timestamp of the count
     * @param isCached Whether this is cached data being synced
     * @return true if API call successful
     */
    bool sendCountToAPI(uint32_t count, unsigned long timestamp, bool isCached = false);

    /**
     * @brief Send batch of counts to API
     * @param counts Array of count values
     * @param timestamps Array of timestamps
     * @param size Number of items in arrays
     * @return true if batch send successful
     */
    bool sendBatchToAPI(uint32_t* counts, unsigned long* timestamps, size_t size);

    /**
     * @brief Get signal strength (RSSI)
     * @return Signal strength value
     */
    int getSignalStrength();

    /**
     * @brief Get network operator name
     * @return Operator name string
     */
    String getOperatorName();

    /**
     * @brief Get modem information
     * @return Modem info string
     */
    String getModemInfo();

    /**
     * @brief Get local IP address from 4G connection
     * @return IP address string or empty if not connected
     */
    String getIPAddress();

    /**
     * @brief Handle periodic tasks (keep-alive, etc.)
     */
    void loop();

    /**
     * @brief Power cycle the modem
     */
    void powerCycle();

    /**
     * @brief Get GPS/GNSS location data
     * @param lat Output latitude
     * @param lon Output longitude
     * @param altitude Output altitude in meters
     * @param speed Output speed in km/h
     * @param satellites Output number of satellites
     * @return true if GPS data is valid
     */
    bool getGPSLocation(float& lat, float& lon, float& altitude, float& speed, int& satellites);

    /**
     * @brief Enable GPS/GNSS module
     * @return true if successful
     */
    bool enableGPS();

    /**
     * @brief Disable GPS/GNSS module
     * @return true if successful
     */
    bool disableGPS();

    /**
     * @brief Get current Unix timestamp from network
     * @return Unix timestamp or 0 if failed
     */
    unsigned long getNetworkTime();

private:
    TinyGsm* modem;
    TinyGsmClient* client;
    HardwareSerial modemSerial;

    unsigned long lastConnectAttempt;
    uint8_t retryCount;
    bool isInitialized;
    bool gpsEnabled;

    /**
     * @brief Initialize modem hardware
     * @return true if successful
     */
    bool initModem();

    /**
     * @brief Connect to GPRS network
     * @return true if successful
     */
    bool connectGPRS();

    /**
     * @brief Make HTTP POST request
     * @param url API endpoint URL
     * @param jsonPayload JSON payload to send
     * @param responseCode HTTP response code (output)
     * @return Response body
     */
    String httpPost(const char* url, const String& jsonPayload, int& responseCode);

    /**
     * @brief Build JSON payload for count data
     * @param count Count value
     * @param timestamp Timestamp
     * @param isCached Is cached data
     * @return JSON string
     */
    String buildCountPayload(uint32_t count, unsigned long timestamp, bool isCached);

    /**
     * @brief Build JSON payload for batch data
     * @param counts Array of counts
     * @param timestamps Array of timestamps
     * @param size Array size
     * @return JSON string
     */
    String buildBatchPayload(uint32_t* counts, unsigned long* timestamps, size_t size);

    /**
     * @brief Wait for network registration
     * @param timeout Timeout in milliseconds
     * @return true if registered
     */
    bool waitForNetwork(unsigned long timeout);
};

#endif // CONNECTIVITY_H
