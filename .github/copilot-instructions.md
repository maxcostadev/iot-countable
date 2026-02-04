# Copilot Instructions - IoT Zipline Passenger Counter

## 📋 Documentation Standards

**IMPORTANT: Where to Document**

This project follows strict documentation placement rules:

### For Agent/Developer Reference (Internal Documentation):
**Location:** `.github/copilot-instructions.md` or `.github/AGENTS.md`

**What goes here:**
- ✅ Business rules and constraints
- ✅ Code standards and conventions
- ✅ API endpoints reference with examples
- ✅ Testing protocols and procedures
- ✅ Development workflows
- ✅ Deployment procedures
- ✅ Simulators and virtual environment guides
- ✅ Internal technical decisions
- ✅ Agent-specific guidelines

**Files:**
- `copilot-instructions.md` → Business rules, code standards, API reference
- `AGENTS.md` → Workflows, testing, deployment, simulators

### For User Reference (External Documentation):
**Location:** `README.md`

**What goes here:**
- ✅ Project overview and features
- ✅ Hardware setup and wiring
- ✅ Installation instructions
- ✅ Configuration guide
- ✅ How to use (dashboard, API)
- ✅ Troubleshooting (user-facing issues)
- ✅ Quick start guide
- ✅ User-facing resources

**Rule of Thumb:**
- If **you (agent)** need to know → `.github/` files
- If **user** needs to know → `README.md`

---

## Project Overview

This is an ESP32-based IoT passenger counting system for ziplines using:
- **Hardware**: ESP32 + SIM800L 4G Module + IR Sensor
- **Purpose**: Count passengers automatically and sync data to cloud via REST API
- **Stack**: C++ with Arduino framework, PlatformIO, TinyGSM, ArduinoJson

## Business Rules & Constraints

### 1. Passenger Counting Rules

- **Debounce Time**: Minimum 300ms between counts to prevent false positives
  - Can be adjusted based on zipline speed (200-500ms range)
  - Must filter electrical noise and sensor bouncing
  
- **Count Persistence**: Every count must be saved even if network fails
  - Priority: Local storage first, then API sync
  - No count should ever be lost due to connectivity issues

- **Timestamp Accuracy**: Use `millis()` for relative timestamps
  - System does not require RTC (no absolute time needed)
  - Timestamps represent milliseconds since boot
  - Server should handle conversion to absolute time if needed

### 2. Network & Connectivity Rules

- **Connection Priority**: System works offline-first
  - Must function without network connectivity
  - Network is for synchronization only, not critical operation
  
- **API Communication**:
  - **Real-time attempts**: Try to send each count immediately if online
  - **Cached mode**: Store locally if offline or API fails
  - **Batch sync**: Send cached data in batches (max 50 per request)
  - **Retry logic**: Max 3 retries with exponential backoff (5s, 10s, 20s)
  
- **Network Timeouts**:
  - GPRS connection: 60 seconds max
  - API HTTP request: 10 seconds max
  - Between retries: Use exponential backoff

- **Modem Power Management**:
  - Power cycle modem after 5 failed connection attempts
  - Always disconnect GPRS before reconnecting

### 3. Data Storage Rules

- **Cache Limits**:
  - Maximum 1000 counts in cache (configurable via `MAX_CACHED_COUNTS`)
  - Force sync when 100 unsynced counts accumulated
  - Cleanup synced entries keeping minimum 100 recent entries

- **Storage Strategy**:
  - **NVS (Preferences)**: Store total count, last synced count, timestamps
  - **SPIFFS**: Store detailed cache with all count data
  - **Persistence**: All data survives power loss and reboots

- **Data Cleanup**:
  - Only remove synced entries after successful API confirmation
  - Keep at least 100 most recent entries even if synced
  - Prevent cache overflow by cleaning old synced data

### 4. API Contract

- **Endpoint Requirements**:
  - Must accept POST requests with JSON payload
  - Should respond with HTTP 2xx for success
  - May use Bearer token authentication (optional)

- **Payload Format** (Single Count):
```json
{
  "device_id": "string",
  "device_name": "string", 
  "count": number,
  "timestamp": number,
  "is_cached": boolean,
  "firmware_version": "string"
}
```

- **Payload Format** (Batch):
```json
{
  "device_id": "string",
  "device_name": "string",
  "batch_size": number,
  "firmware_version": "string",
  "counts": [
    {"count": number, "timestamp": number},
    ...
  ]
}
```

- **Response Handling**:
  - HTTP 200-299: Mark as synced, remove from cache queue
  - HTTP 400-499: Client error, retry with backoff
  - HTTP 500-599: Server error, retry with backoff
  - Timeout/Network error: Keep in cache, retry later

### 5. Sensor Configuration

- **IR Sensor Type**: Digital obstacle detection sensor
  - Active LOW or Active HIGH (configurable)
  - Must have stable power supply (3.3V or 5V)
  
- **Interrupt-Driven**: Use hardware interrupts for efficiency
  - Attach to `FALLING` or `RISING` edge based on sensor type
  - Implement debouncing in ISR using time-based logic

- **Positioning Requirements**:
  - Must detect every passenger passing
  - Minimize false triggers from environmental factors
  - Ensure sensor beam crosses zipline path completely

### 6. Error Handling & Recovery

- **Modem Failures**:
  - Log detailed error messages
  - Attempt reconnection with backoff strategy
  - Continue offline operation if persistent failure

- **SPIFFS Failures**:
  - Attempt auto-format on mount failure if enabled
  - Fail gracefully and continue with NVS-only storage
  - Alert via serial when storage degraded

- **Memory Management**:
  - Monitor heap usage in debug mode
  - Prevent memory leaks in loops
  - Use static allocation where possible for ISR

### 7. Security & Configuration

- **Sensitive Data**:
  - Never hardcode API tokens in source code
  - Use config.h for configuration (not committed with secrets)
  - Recommend environment-based configuration for production

- **Device Identification**:
  - Each device must have unique `DEVICE_ID`
  - Format: `ZIPLINE_XXX` where XXX is sequential number
  - Used for API tracking and multi-device deployments

## Code Standards

### Architecture

- **Modular Design**: Separate concerns into distinct classes
  - `ConnectivityManager`: All network/modem operations
  - `DataManager`: All storage/cache operations
  - `main.cpp`: Orchestration and sensor handling

- **Header Files**: Use header guards, forward declarations
  - Keep headers clean with minimal includes
  - Document all public methods with Doxygen-style comments

### Naming Conventions

- **Classes**: PascalCase (e.g., `ConnectivityManager`)
- **Functions/Methods**: camelCase (e.g., `sendCountToAPI`)
- **Constants**: UPPER_SNAKE_CASE (e.g., `DEBOUNCE_TIME_MS`)
- **Variables**: camelCase (e.g., `totalCount`)
- **Private members**: camelCase with underscore suffix (optional)

### Code Quality

- **Comments**:
  - Use Doxygen format for all public APIs
  - Explain WHY, not WHAT (code should be self-documenting)
  - Include @brief, @param, @return in documentation

- **Error Handling**:
  - Always check return values from critical operations
  - Use DEBUG_PRINT for development logging
  - Provide meaningful error messages

- **Memory Safety**:
  - No raw new/delete without RAII wrappers
  - Prefer stack allocation for small objects
  - Use smart pointers where available (limited on Arduino)

### Arduino/ESP32 Specifics

- **ISR Rules**:
  - Keep ISRs short and fast
  - Use `IRAM_ATTR` for ISR functions
  - Only set flags in ISR, process in main loop
  - No Serial printing in ISR

- **Timing**:
  - Use `millis()` for timing, not `delay()` in main loop
  - Handle `millis()` rollover (happens every 49 days)
  - Use `delay()` only where blocking is acceptable

- **Serial Debugging**:
  - Wrap in `#if ENABLE_SERIAL_DEBUG`
  - Use DEBUG_PRINT and DEBUG_PRINTF macros
  - Never leave debug prints in production ISRs

## Testing Requirements

### Unit Testing

- Test debounce logic with rapid triggers
- Test cache overflow scenarios
- Test network reconnection logic
- Test SPIFFS read/write operations
- Test JSON payload generation

### Integration Testing

- Test complete flow: sensor → count → cache → API
- Test offline → online transitions
- Test modem power cycling
- Test API retry with various error codes
- Test batch synchronization

### Field Testing

- Test in actual zipline environment
- Verify count accuracy (manual count vs system)
- Test in poor network conditions
- Test power interruption recovery
- Verify weatherproofing (if applicable)

## Configuration Guidelines

### Development vs Production

**Development** (config.h):
```cpp
#define ENABLE_SERIAL_DEBUG true
#define DEBUG_MODE 1
#define TEST_MODE true  // Simulated counts
```

**Production** (config.h):
```cpp
#define ENABLE_SERIAL_DEBUG false
#define DEBUG_MODE 0
#define TEST_MODE false
```

### Deployment Checklist

Before deploying to production:

1. ✅ Set unique `DEVICE_ID` for each unit
2. ✅ Configure correct APN for carrier
3. ✅ Set production API endpoint
4. ✅ Disable TEST_MODE
5. ✅ Disable verbose debug logging
6. ✅ Test sensor positioning and detection range
7. ✅ Verify power supply stability (no brownouts)
8. ✅ Test network connectivity at deployment site
9. ✅ Verify cache persistence after power cycle
10. ✅ Document installation location and date

## Performance Targets

- **Count Latency**: < 50ms from sensor trigger to cache write
- **API Response**: < 3 seconds for successful call
- **Boot Time**: < 90 seconds from power-on to ready
- **Memory Usage**: < 150KB heap usage during operation
- **Network Reconnect**: < 60 seconds for full reconnection
- **Batch Sync**: Process 50 counts in < 30 seconds

## Maintenance & Monitoring

### Logs to Monitor

- Total counts vs synced counts (detect sync issues)
- Signal strength (predict connectivity problems)
- Cache usage percentage (prevent overflow)
- Failed API calls (API health)
- Modem restart frequency (hardware issues)

### Regular Maintenance

- Check signal strength monthly
- Verify data plan balance
- Clean sensor lens/housing
- Verify power supply voltage
- Review error logs
- Update firmware as needed

## API Endpoints Reference

### Web Dashboard Endpoints

#### GET / 
HTML dashboard interface with real-time stats and charts

#### GET /api/stats
Returns current system statistics:
```json
{
  "device_id": "ZIPLINE_XXX",
  "total_count": number,
  "today_count": number,
  "synced_count": number,
  "unsynced_count": number,
  "cache_usage": float,
  "uptime": number,
  "network_connected": boolean,
  "network_ip": "string",
  "network_operator": "string",
  "signal_strength": number
}
```

#### GET /api/gps
Returns GPS/GNSS location (SIM7600SA):
```json
{
  "success": boolean,
  "latitude": float,
  "longitude": float,
  "altitude": float,
  "speed": float,
  "satellites": number,
  "maps_link": "https://www.google.com/maps?q=lat,lon"
}
```

#### GET /api/counts/filter?year={year}&month={month}&day={day}
Returns filtered counts by date:
- **Day query**: Returns count + 24-hour breakdown array
- **Month query**: Returns total count for month
- **Year query**: Returns total count for year

### External API Integration

#### POST {API_ENDPOINT} (Single Count)
```json
{
  "device_id": "string",
  "device_name": "string",
  "count": number,
  "timestamp": number,
  "is_cached": boolean,
  "firmware_version": "string"
}
```

#### POST {API_ENDPOINT} (Batch)
```json
{
  "device_id": "string",
  "device_name": "string",
  "batch_size": number,
  "firmware_version": "string",
  "counts": [
    {"count": number, "timestamp": number},
    ...
  ]
}
```

## Quick Start (15 Minutes)

### Hardware Setup (5 min)
1. Connect SIM7600SA: TX17, RX16, PWR4, RST5, VCC(5V), GND
2. Connect IR Sensor: OUT→GPIO34, VCC→3.3V, GND→GND
3. Insert activated SIM card (PIN disabled)
4. Attach GNSS antenna to SIM7600SA

### Configuration (5 min)
1. Copy config.example.h to config.h
2. Set DEVICE_ID (unique per device)
3. Configure APN for your carrier
4. Set API_ENDPOINT URL
5. Configure WiFi credentials (WIFI_SSID, WIFI_PASSWORD)

### Upload & Test (5 min)
1. `pio run --target upload`
2. `pio device monitor`
3. Wait for "System Ready" message
4. Test sensor (wave hand to trigger)
5. Access dashboard at http://zipline-counter.local

## Future Enhancements (Planned)

- ⏳ OTA (Over-The-Air) firmware updates
- ⏳ Direction detection (dual IR sensors)
- ⏳ Battery monitoring and low-power mode
- ⏳ SMS alerts for critical errors
- ⏳ Multi-sensor support (redundancy)

## Common Issues & Solutions

See [README.md - Troubleshooting](README.md#-troubleshooting) for detailed guide.

Quick reference:
- Modem not responding → Check power supply (4.2V 2A required)
- GPRS fails → Verify APN configuration
- Duplicate counts → Increase debounce time
- API timeout → Check endpoint availability
- SPIFFS errors → Format and remount

## Version History

- **v1.0.0** (2026-02-04): Initial release
  - Basic counting functionality
  - 4G connectivity with SIM800L
  - Local caching and batch sync
  - Comprehensive error handling

---

**When developing or modifying this project, always prioritize:**
1. **Data integrity**: Never lose counts
2. **Offline capability**: System must work without network
3. **Reliability**: Handle errors gracefully
4. **Maintainability**: Keep code clean and documented
