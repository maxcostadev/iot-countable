#include "portal_sessions.h"

std::string PortalSessions::open(uint32_t nowMs) {
    static const char HEX_DIGITS[] = "0123456789abcdef";
    uint8_t bytes[16];
    random_(bytes, sizeof(bytes));
    token_.clear();
    for (uint8_t b : bytes) {
        token_ += HEX_DIGITS[b >> 4];
        token_ += HEX_DIGITS[b & 0x0f];
    }
    lastMs_ = nowMs;
    return token_;
}

bool PortalSessions::valid(const std::string& token, uint32_t nowMs) {
    expire(nowMs);
    if (token_.empty() || token != token_) return false;
    lastMs_ = nowMs;
    return true;
}

void PortalSessions::close(const std::string& token) {
    if (token == token_) token_.clear();
}

void PortalSessions::expire(uint32_t nowMs) {
    if (nowMs - lastMs_ >= IDLE_MS) token_.clear();
}
