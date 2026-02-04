# Changelog

All notable changes to the IoT Zipline Passenger Counter project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Planned
- WiFi provisioning for easy configuration
- OTA (Over-The-Air) firmware updates
- NTP time synchronization
- Direction detection (dual IR sensors)
- Web dashboard for local statistics
- Battery monitoring and low-power mode

## [1.0.0] - 2026-02-04

### Added
- Initial release of IoT Zipline Passenger Counter
- ESP32 + SIM800L 4G integration
- IR sensor-based passenger counting with debouncing (300ms)
- Local data caching with SPIFFS (up to 1000 counts)
- NVS persistence for count data
- Real-time REST API synchronization
- Batch upload for cached data (50 counts per batch)
- Retry logic with exponential backoff (3 attempts)
- Offline-first operation mode
- Automatic network reconnection
- Modem power cycling after failed attempts
- LED indicators for status, network, and count events
- Comprehensive error handling and logging
- Test mode for development without hardware
- DEBUG mode with serial logging
- Doxygen-style code documentation
- Complete README with hardware setup guide
- Wiring diagrams and troubleshooting guide
- Copilot instructions for development standards
- AGENTS workflow documentation

### Configuration
- Configurable debounce time (200-500ms range)
- Configurable cache limits (default 1000 counts)
- Configurable sync intervals (default 60s)
- Configurable API endpoints and authentication
- Configurable APN settings for different carriers
- Support for both active HIGH and LOW IR sensors

### Technical Specifications
- Platform: ESP32 (Arduino framework)
- Build System: PlatformIO
- Libraries: TinyGSM v0.11.7, ArduinoJson v6.21.4
- Storage: SPIFFS + NVS (Preferences)
- Network: 4G GSM/GPRS via SIM800L
- Communication: HTTP/HTTPS REST API

### Documentation
- README.md with complete setup instructions
- Hardware connection diagrams
- API endpoint specification
- Troubleshooting guide
- Configuration examples
- Business rules and constraints
- Code standards and conventions
- Testing protocols
- Deployment procedures

### Known Issues
- No absolute timestamp (uses millis() - relative time)
- No WiFi connectivity (4G only)
- No OTA update capability yet
- Single sensor only (no direction detection)

### Notes
- Requires external power supply (5V 2A for ESP32, 4.2V 2A for SIM800L)
- Recommended to use SIM card with disabled PIN
- Tested with SIM800L module (TinyGSM compatible)
- Compatible with any digital IR obstacle sensor

---

## Version Numbering

**Major.Minor.Patch**

- **Major**: Breaking changes or major feature additions
- **Minor**: New features, backward compatible
- **Patch**: Bug fixes and minor improvements

## Upgrade Notes

### From Future Versions
(Upgrade instructions will be added here as new versions are released)

---

**For detailed business rules and development guidelines, see:**
- [.github/copilot-instructions.md](.github/copilot-instructions.md)
- [.github/AGENTS.md](.github/AGENTS.md)
