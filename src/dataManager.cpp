/**
 * @file dataManager.cpp
 * @brief Implementation of Data Management and Caching System
 * @date 2026-02-04
 * 
 * Handles persistent storage, caching, and data synchronization
 */

#include "dataManager.h"
#include "config.h"

// ==================== CONSTRUCTOR / DESTRUCTOR ====================

DataManager::DataManager() 
    : totalCount(0),
      lastSyncedCount(0),
      lastSyncTime(0) {
}

DataManager::~DataManager() {
    preferences.end();
    SPIFFS.end();
}

// ==================== PUBLIC METHODS ====================

bool DataManager::begin() {
    DEBUG_PRINT("Initializing storage systems...");
    
    // Initialize SPIFFS
    #if ENABLE_SPIFFS
    if (!SPIFFS.begin(SPIFFS_FORMAT_ON_FAIL)) {
        DEBUG_PRINT("✗ SPIFFS mount failed");
        return false;
    }
    
    size_t totalBytes = SPIFFS.totalBytes();
    size_t usedBytes = SPIFFS.usedBytes();
    DEBUG_PRINTF("  SPIFFS: %d / %d bytes used (%.1f%%)\n", 
                usedBytes, totalBytes, (usedBytes * 100.0) / totalBytes);
    #endif
    
    // Initialize Preferences (NVS)
    if (!preferences.begin("zipline", false)) {
        DEBUG_PRINT("✗ Preferences initialization failed");
        return false;
    }
    
    DEBUG_PRINT("✓ Storage systems initialized");
    
    // Load existing state
    if (!loadState()) {
        DEBUG_PRINT("No existing state found - starting fresh");
        totalCount = 0;
        lastSyncedCount = 0;
        lastSyncTime = 0;
        saveState();
    }
    
    // Load cache from file
    loadCacheFromFile();
    
    return true;
}

bool DataManager::addCount(unsigned long timestamp, unsigned long unixTimestamp) {
    // Increment total count
    totalCount++;
    
    // Create count data
    CountData data;
    data.count = totalCount;
    data.timestamp = timestamp;
    data.unixTimestamp = unixTimestamp;
    data.synced = false;
    
    // Add to cache
    countCache.push_back(data);
    
    DEBUG_PRINTF("Count added to cache: #%u (cache size: %d)\n", 
                totalCount, countCache.size());
    
    // Check if cache is getting too large
    if (countCache.size() > MAX_CACHED_COUNTS) {
        DEBUG_PRINT("⚠ Cache full - cleaning up synced entries");
        cleanupCache();
    }
    
    return true;
}

uint32_t DataManager::getTotalCount() {
    return totalCount;
}

uint32_t DataManager::getUnsyncedCount() {
    uint32_t count = 0;
    for (const auto& data : countCache) {
        if (!data.synced) {
            count++;
        }
    }
    return count;
}

bool DataManager::markAsSynced(uint32_t index) {
    // Find the count in cache
    for (auto& data : countCache) {
        if (data.count == index + 1) {
            data.synced = true;
            lastSyncedCount = data.count;
            lastSyncTime = millis();
            return true;
        }
    }
    return false;
}

bool DataManager::markBatchAsSynced(uint32_t count) {
    uint32_t markedCount = 0;
    
    for (auto& data : countCache) {
        if (!data.synced) {
            data.synced = true;
            lastSyncedCount = data.count;
            markedCount++;
            
            if (markedCount >= count) {
                break;
            }
        }
    }
    
    lastSyncTime = millis();
    
    DEBUG_PRINTF("Marked %u counts as synced\n", markedCount);
    
    // Cleanup old synced entries
    cleanupCache();
    
    return markedCount == count;
}

size_t DataManager::getUnsyncedData(uint32_t* counts, unsigned long* timestamps, size_t maxSize) {
    size_t retrieved = 0;
    
    for (const auto& data : countCache) {
        if (!data.synced && retrieved < maxSize) {
            counts[retrieved] = data.count;
            timestamps[retrieved] = data.timestamp;
            retrieved++;
        }
    }
    
    return retrieved;
}

bool DataManager::saveState() {
    // Save counters to NVS
    preferences.putUInt("totalCount", totalCount);
    preferences.putUInt("lastSynced", lastSyncedCount);
    preferences.putULong("lastSyncTime", lastSyncTime);
    
    // Save cache to SPIFFS
    return saveCacheToFile();
}

bool DataManager::loadState() {
    // Load counters from NVS
    totalCount = preferences.getUInt("totalCount", 0);
    lastSyncedCount = preferences.getUInt("lastSynced", 0);
    lastSyncTime = preferences.getULong("lastSyncTime", 0);
    
    if (totalCount == 0) {
        return false; // No existing state
    }
    
    DEBUG_PRINTF("State loaded: total=%u, synced=%u\n", totalCount, lastSyncedCount);
    
    return true;
}

bool DataManager::reset() {
    DEBUG_PRINT("Resetting all data...");
    
    // Clear counters
    totalCount = 0;
    lastSyncedCount = 0;
    lastSyncTime = 0;
    
    // Clear cache
    countCache.clear();
    
    // Save state
    saveState();
    
    // Delete cache file
    if (SPIFFS.exists(CACHE_FILE_PATH)) {
        SPIFFS.remove(CACHE_FILE_PATH);
    }
    
    DEBUG_PRINT("✓ All data reset");
    
    return true;
}

bool DataManager::isCacheFull() {
    return countCache.size() >= MAX_CACHED_COUNTS;
}

bool DataManager::needsSync() {
    uint32_t unsyncedCount = getUnsyncedCount();
    
    // Force sync if too many unsynced items
    if (unsyncedCount >= FORCE_SYNC_THRESHOLD) {
        return true;
    }
    
    // Force sync if cache is nearly full
    if (countCache.size() >= (MAX_CACHED_COUNTS * 0.9)) {
        return true;
    }
    
    return false;
}

void DataManager::getStats(uint32_t& totalCounts, uint32_t& syncedCounts, 
                           uint32_t& unsyncedCounts, float& cacheUsage) {
    totalCounts = totalCount;
    syncedCounts = lastSyncedCount;
    unsyncedCounts = getUnsyncedCount();
    cacheUsage = (countCache.size() * 100.0) / MAX_CACHED_COUNTS;
}

String DataManager::exportToJSON() {
    DynamicJsonDocument doc(8192);
    
    doc["device_id"] = DEVICE_ID;
    doc["total_count"] = totalCount;
    doc["last_synced_count"] = lastSyncedCount;
    doc["last_sync_time"] = lastSyncTime;
    doc["cache_size"] = countCache.size();
    
    JsonArray dataArray = doc.createNestedArray("cached_data");
    
    for (const auto& data : countCache) {
        JsonObject item = dataArray.createNestedObject();
        item["count"] = data.count;
        item["timestamp"] = data.timestamp;
        item["synced"] = data.synced;
    }
    
    String output;
    serializeJsonPretty(doc, output);
    
    return output;
}

// ==================== PRIVATE METHODS ====================

bool DataManager::saveCacheToFile() {
    #if !ENABLE_SPIFFS
    return true; // Skip if SPIFFS disabled
    #endif
    
    File file = SPIFFS.open(CACHE_FILE_PATH, "w");
    if (!file) {
        DEBUG_PRINT("✗ Failed to open cache file for writing");
        return false;
    }
    
    DynamicJsonDocument doc(16384);
    JsonArray array = doc.to<JsonArray>();
    
    for (const auto& data : countCache) {
        JsonObject item = array.createNestedObject();
        item["c"] = data.count;        // Shortened keys to save space
        item["t"] = data.timestamp;
        item["u"] = data.unixTimestamp;
        item["s"] = data.synced ? 1 : 0;
    }
    
    size_t bytesWritten = serializeJson(doc, file);
    file.close();
    
    DEBUG_PRINTF("Cache saved: %d bytes, %d entries\n", bytesWritten, countCache.size());
    
    return bytesWritten > 0;
}

bool DataManager::loadCacheFromFile() {
    #if !ENABLE_SPIFFS
    return true; // Skip if SPIFFS disabled
    #endif
    
    if (!SPIFFS.exists(CACHE_FILE_PATH)) {
        DEBUG_PRINT("No cache file found");
        return false;
    }
    
    File file = SPIFFS.open(CACHE_FILE_PATH, "r");
    if (!file) {
        DEBUG_PRINT("✗ Failed to open cache file for reading");
        return false;
    }
    
    size_t fileSize = file.size();
    DynamicJsonDocument doc(16384);
    
    DeserializationError error = deserializeJson(doc, file);
    file.close();
    
    if (error) {
        DEBUG_PRINT("✗ Failed to parse cache file: " + String(error.c_str()));
        return false;
    }
    
    JsonArray array = doc.as<JsonArray>();
    countCache.clear();
    
    for (JsonObject item : array) {
        CountData data;
        data.count = item["c"];
        data.unixTimestamp = item["u"] | 0;
        data.timestamp = item["t"];
        data.synced = item["s"] == 1;
        countCache.push_back(data);
    }
    
    DEBUG_PRINTF("Cache loaded: %d bytes, %d entries\n", fileSize, countCache.size());
    
    return true;
}

void DataManager::cleanupCache() {
    // Remove synced entries that are older than a threshold
    // Keep at least the last 100 entries even if synced
    
    const size_t MIN_KEEP = 100;
    
    if (countCache.size() <= MIN_KEEP) {
        return; // Don't cleanup if cache is small
    }
    
    // Count synced entries
    size_t syncedEntries = 0;
    for (const auto& data : countCache) {
        if (data.synced) {
            syncedEntries++;
        }
    }
    
    // Only cleanup if we have many synced entries
    if (syncedEntries < MIN_KEEP) {
        return;
    }
    
    // Remove synced entries from the beginning
    auto it = countCache.begin();
    size_t removed = 0;
    
    while (it != countCache.end() && countCache.size() > MIN_KEEP) {
        if (it->synced) {
            it = countCache.erase(it);
            removed++;
        } else {
            ++it;
        }
    }
    
    if (removed > 0) {
        DEBUG_PRINTF("Cleaned up %d synced entries from cache\n", removed);
        saveCacheToFile();
    }
}

unsigned long DataManager::getCurrentTimestamp() {
    return millis() / 1000; // Return seconds since boot
}

uint32_t DataManager::getTodayCount() {
    // Since we don't have absolute time, return unsynced counts as approximation
    // In a real implementation, you would need RTC or NTP sync
    return getUnsyncedCount();
}

uint32_t DataManager::getCountsInRange(unsigned long startTime, unsigned long endTime) {
    uint32_t count = 0;
    
    for (const auto& data : countCache) {
        if (data.timestamp >= startTime && data.timestamp <= endTime) {
            count++;
        }
    }
    
    return count;
}

size_t DataManager::getAllTimestamps(unsigned long* timestamps, size_t maxSize) {
    size_t retrieved = 0;
    
    for (const auto& data : countCache) {
        if (retrieved >= maxSize) break;
        timestamps[retrieved] = data.timestamp;
        retrieved++;
    }
    
    return retrieved;
}

uint32_t DataManager::getCountsForDay(int year, int month, int day) {
    uint32_t count = 0;
    
    // Calculate start and end Unix timestamps for the day
    unsigned long dayStart = 0, dayEnd = 0;
    
    // Convert to Unix timestamp
    int years = year - 1970;
    int days = years * 365 + (years / 4);
    
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (int m = 0; m < month - 1; m++) {
        days += daysInMonth[m];
    }
    days += day - 1;
    
    dayStart = (unsigned long)days * 86400UL;
    dayEnd = dayStart + 86400UL;
    
    // Count entries in this day
    for (const auto& data : countCache) {
        if (data.unixTimestamp >= dayStart && data.unixTimestamp < dayEnd) {
            count++;
        }
    }
    
    return count;
}

uint32_t DataManager::getCountsForMonth(int year, int month) {
    uint32_t count = 0;
    
    for (int day = 1; day <= 31; day++) {
        count += getCountsForDay(year, month, day);
    }
    
    return count;
}

uint32_t DataManager::getCountsForYear(int year) {
    uint32_t count = 0;
    
    for (int month = 1; month <= 12; month++) {
        count += getCountsForMonth(year, month);
    }
    
    return count;
}

void DataManager::getHourlyBreakdown(int year, int month, int day, uint32_t* hourly) {
    // Initialize array
    for (int i = 0; i < 24; i++) {
        hourly[i] = 0;
    }
    
    // Calculate day start
    int years = year - 1970;
    int days = years * 365 + (years / 4);
    
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (int m = 0; m < month - 1; m++) {
        days += daysInMonth[m];
    }
    days += day - 1;
    
    unsigned long dayStart = (unsigned long)days * 86400UL;
    unsigned long dayEnd = dayStart + 86400UL;
    
    // Count entries by hour
    for (const auto& data : countCache) {
        if (data.unixTimestamp >= dayStart && data.unixTimestamp < dayEnd) {
            unsigned long secondsInDay = data.unixTimestamp - dayStart;
            int hour = secondsInDay / 3600;
            if (hour >= 0 && hour < 24) {
                hourly[hour]++;
            }
        }
    }
}
