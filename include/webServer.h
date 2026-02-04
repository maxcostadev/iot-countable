/**
 * @file webServer.h
 * @brief Web Server and Dashboard for Passenger Counter
 * @date 2026-02-04
 * 
 * Provides web interface for viewing statistics and configuring device
 */

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <Arduino.h>
#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <AsyncTCP.h>
#include "dataManager.h"

/**
 * @brief Web Server Manager Class
 * 
 * Handles web server, dashboard, and API endpoints
 */
class WebServerManager {
public:
    /**
     * @brief Construct a new Web Server Manager object
     * @param dataManager Reference to data manager
     * @param connectivity Reference to connectivity manager
     */
    WebServerManager(DataManager& dataManager, ConnectivityManager& connectivity);

    /**
     * @brief Destroy the Web Server Manager object
     */
    ~WebServerManager();

    /**
     * @brief Initialize WiFi and web server
     * @return true if initialization successful
     */
    bool begin();

    /**
     * @brief Check if WiFi is connected
     * @return true if connected
     */
    bool isConnected();

    /**
     * @brief Get WiFi IP address
     * @return IP address string
     */
    String getIPAddress();

    /**
     * @brief Handle periodic tasks
     */
    void loop();

private:
    DataManager& dataManagerRef;
    ConnectivityManager& connectivityRef;
    AsyncWebServer* server;
    bool wifiConnected;
    unsigned long lastReconnectAttempt;

    /**
     * @brief Connect to WiFi network
     * @return true if successful
     */
    bool connectWiFi();

    /**
     * @brief Setup web server routes
     */
    void setupRoutes();

    /**
     * @brief Serve main dashboard page
     */
    String getIndexHTML();

    /**
     * @brief Get CSS styles
     */
    String getCSS();

    /**
     * @brief Get JavaScript code
     */
    String getJavaScript();

    /**
     * @brief API: Get current statistics
     */
    String getStatsJSON();

    /**
     * @brief API: Get counts by period
     * @param period "day", "week", "month", "year"
     * @param date Date string (YYYY-MM-DD)
     */
    String getCountsByPeriod(const String& period, const String& date);

    /**
     * @brief Calculate counts for a specific day
     * @param year Year
     * @param month Month (1-12)
     * @param day Day (1-31)
     */
    int getCountsForDay(int year, int month, int day);
};

#endif // WEB_SERVER_H
