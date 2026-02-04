/**
 * @file dataManager.h
 * @brief Data Management and Caching System
 * @date 2026-02-04
 * 
 * Manages local data storage, caching, and synchronization
 */

#ifndef DATA_MANAGER_H
#define DATA_MANAGER_H

#include <Arduino.h>
#include <SPIFFS.h>
#include <Preferences.h>
#include <ArduinoJson.h>

/**
 * @brief Structure to hold count data
 */
struct CountData {
    uint32_t count;
    unsigned long timestamp;      // Relative time (millis)
    unsigned long unixTimestamp;  // Absolute time (Unix timestamp)
    bool synced;
};

/**
 * @brief Data Manager Class
 * 
 * Handles data persistence, caching, and synchronization
 */
class DataManager {
public:
    /**
     * @brief Construct a new Data Manager object
     */
    DataManager();

    /**
     * @brief Destroy the Data Manager object
     */
    ~DataManager();

    /**
     * @brief Initialize data manager and storage
     * @return true if initialization successful
     */
    bool begin();

    /**
     * @brief Add a new count to the cache
     * @param timestamp Timestamp of the count (relative)
     * @param unixTimestamp Unix timestamp (absolute time)
     * @return true if successfully cached
     */
    bool addCount(unsigned long timestamp, unsigned long unixTimestamp = 0);

    /**
     * @brief Get current total count
     * @return Total count value
     */
    uint32_t getTotalCount();

    /**
     * @brief Get number of unsynced counts
     * @return Number of cached counts waiting to sync
     */
    uint32_t getUnsyncedCount();

    /**
     * @brief Mark a count as synced
     * @param index Index of the count to mark
     * @return true if successful
     */
    bool markAsSynced(uint32_t index);

    /**
     * @brief Mark multiple counts as synced
     * @param count Number of counts to mark from the beginning
     * @return true if successful
     */
    bool markBatchAsSynced(uint32_t count);

    /**
     * @brief Get unsynced count data for API upload
     * @param counts Output array for count values
     * @param timestamps Output array for timestamps
     * @param maxSize Maximum number of items to retrieve
     * @return Actual number of items retrieved
     */
    size_t getUnsyncedData(uint32_t* counts, unsigned long* timestamps, size_t maxSize);

    /**
     * @brief Save current state to persistent storage
     * @return true if successful
     */
    bool saveState();

    /**
     * @brief Load state from persistent storage
     * @return true if successful
     */
    bool loadState();

    /**
     * @brief Reset all counts and clear cache
     * @return true if successful
     */
    bool reset();

    /**
     * @brief Check if cache is full
     * @return true if cache has reached maximum capacity
     */
    bool isCacheFull();

    /**
     * @brief Check if sync is needed
     * @return true if sync should be performed
     */
    bool needsSync();

    /**
     * @brief Get storage statistics
     * @param totalCounts Output: total counts
     * @param syncedCounts Output: synced counts
     * @param unsyncedCounts Output: unsynced counts
     * @param cacheUsage Output: cache usage percentage
     */
    void getStats(uint32_t& totalCounts, uint32_t& syncedCounts, 
                  uint32_t& unsyncedCounts, float& cacheUsage);

    /**
     * @brief Export all data to JSON
     * @return JSON string with all data
     */
    String exportToJSON();

    /**
     * @brief Get counts for today
     * @return Number of counts today
     */
    uint32_t getTodayCount();

    /**
     * @brief Get counts for specific date range
     * @param startTime Start timestamp (seconds since boot)
     * @param endTime End timestamp (seconds since boot)
     * @return Number of counts in range
     */
    uint32_t getCountsInRange(unsigned long startTime, unsigned long endTime);

    /**
     * @brief Get all count timestamps
     * @param timestamps Output array for timestamps
     * @param maxSize Maximum number of timestamps to retrieve
     * @return Actual number of timestamps retrieved
     */
    size_t getAllTimestamps(unsigned long* timestamps, size_t maxSize);

    /**
     * @brief Get counts for specific day
     * @param year Year (e.g., 2026)
     * @param month Month (1-12)
     * @param day Day (1-31)
     * @return Number of counts on that day
     */
    uint32_t getCountsForDay(int year, int month, int day);

    /**
     * @brief Get counts for specific month
     * @param year Year (e.g., 2026)
     * @param month Month (1-12)
     * @return Number of counts in that month
     */
    uint32_t getCountsForMonth(int year, int month);

    /**
     * @brief Get counts for specific year
     * @param year Year (e.g., 2026)
     * @return Number of counts in that year
     */
    uint32_t getCountsForYear(int year);

    /**
     * @brief Get hourly breakdown for a specific day
     * @param year Year
     * @param month Month (1-12)
     * @param day Day (1-31)
     * @param hourly Output array of 24 elements (one per hour)
     */
    void getHourlyBreakdown(int year, int month, int day, uint32_t* hourly);

private:
    Preferences preferences;
    
    uint32_t totalCount;
    uint32_t lastSyncedCount;
    unsigned long lastSyncTime;
    
    std::vector<CountData> countCache;
    
    /**
     * @brief Save count cache to SPIFFS
     * @return true if successful
     */
    bool saveCacheToFile();

    /**
     * @brief Load count cache from SPIFFS
     * @return true if successful
     */
    bool loadCacheFromFile();

    /**
     * @brief Clean up old synced entries from cache
     */
    void cleanupCache();

    /**
     * @brief Get current timestamp (seconds since boot)
     * @return Timestamp value
     */
    unsigned long getCurrentTimestamp();
};

#endif // DATA_MANAGER_H
