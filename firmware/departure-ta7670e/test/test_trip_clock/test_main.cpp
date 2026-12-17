#include <string.h>
#include <unity.h>

#include "trip_clock.h"

// `-a <nome>` roda um único teste; um nome inexistente faz a suíte falhar.
static const char* g_filter = nullptr;
static int g_selected = 0;
#define RUN(test)                                           \
    do {                                                    \
        if (!g_filter || strcmp(g_filter, #test) == 0) {    \
            ++g_selected;                                   \
            RUN_TEST(test);                                 \
        }                                                   \
    } while (0)

void setUp() {}
void tearDown() {}

static const int64_t EPOCH = 1793898000;  // 2026-11-05T17:00:00Z
static const uint32_t BOOT = 7;

static std::string iso(int64_t epoch) {
    char out[26];
    TripClock::formatIso(epoch, out);
    return out;
}

void test_sto02_formats_iso8601_minus_0300() {
    TEST_ASSERT_EQUAL_STRING("2026-11-05T14:00:00-03:00", iso(EPOCH).c_str());
    // 2026-11-06T01:30:00Z ainda é dia 05 no horário local
    TEST_ASSERT_EQUAL_STRING("2026-11-05T22:30:00-03:00", iso(1793928600).c_str());
    TEST_ASSERT_EQUAL_STRING("0000-00-00T00:00:00-03:00", TripClock::ZERO_ISO);
}

void test_clk02_rtc_with_osf0_gives_valid_time() {
    EventLog log;
    TripClock clock(log, BOOT);
    TEST_ASSERT_FALSE(clock.hasTime());
    clock.fromRtc({true, false, EPOCH}, 500);
    TEST_ASSERT_TRUE(clock.hasTime());
    TEST_ASSERT_TRUE(clock.toEpoch(10500, BOOT) == EPOCH + 10);
    TEST_ASSERT_EQUAL_UINT(0, log.snapshot().size());
}

void test_clk03_osf1_is_invalid_until_ntp_and_logs() {
    EventLog log;
    TripClock clock(log, BOOT);
    clock.fromRtc({true, true, EPOCH}, 500);
    TEST_ASSERT_FALSE(clock.hasTime());
    TEST_ASSERT_TRUE(clock.toEpoch(500, BOOT) == 0);
    TEST_ASSERT_EQUAL_UINT(1, log.snapshot().size());
    TEST_ASSERT_EQUAL_STRING("rtc: time invalid", log.snapshot()[0].c_str());

    clock.fromNtp(EPOCH, 60000);
    TEST_ASSERT_TRUE(clock.hasTime());
    TEST_ASSERT_TRUE(clock.toEpoch(60000, BOOT) == EPOCH);
}

void test_edge04_missing_rtc_uses_ntp_only_and_logs() {
    EventLog log;
    TripClock clock(log, BOOT);
    clock.fromRtc({false, false, 0}, 500);
    TEST_ASSERT_FALSE(clock.hasTime());
    TEST_ASSERT_EQUAL_UINT(1, log.snapshot().size());
    TEST_ASSERT_EQUAL_STRING("rtc: not found", log.snapshot()[0].c_str());

    clock.fromNtp(EPOCH, 60000);
    TEST_ASSERT_TRUE(clock.hasTime());
    TEST_ASSERT_TRUE(clock.toEpoch(63000, BOOT) == EPOCH + 3);
}

void test_clk01_rtc_write_at_most_once_per_hour() {
    EventLog log;
    TripClock clock(log, BOOT);
    clock.fromRtc({true, false, EPOCH}, 0);
    TEST_ASSERT_FALSE(clock.rtcWriteDue(100));  // a hora do DS3231 não volta para ele

    clock.fromNtp(EPOCH, 1000);
    TEST_ASSERT_TRUE(clock.rtcWriteDue(1000));
    TEST_ASSERT_FALSE(clock.rtcWriteDue(1001));
    clock.fromNtp(EPOCH + 1800, 1801000);
    TEST_ASSERT_FALSE(clock.rtcWriteDue(1000 + 3599999));
    TEST_ASSERT_TRUE(clock.rtcWriteDue(1000 + 3600000));
    TEST_ASSERT_FALSE(clock.rtcWriteDue(1000 + 3600001));
}

void test_sto04_millis_before_time_are_converted_backwards() {
    EventLog log;
    TripClock clock(log, BOOT);
    clock.fromNtp(EPOCH, 100000);
    TEST_ASSERT_TRUE(clock.toEpoch(40000, BOOT) == EPOCH - 60);
    TEST_ASSERT_TRUE(clock.toEpoch(99500, BOOT) == EPOCH - 1);
}

void test_sto05_other_boot_is_not_convertible() {
    EventLog log;
    TripClock clock(log, BOOT);
    clock.fromNtp(EPOCH, 100000);
    TEST_ASSERT_TRUE(clock.toEpoch(100000, BOOT - 1) == 0);
}

void test_edge02_conversion_across_millis_rollover() {
    EventLog log;
    TripClock clock(log, BOOT);
    clock.fromRtc({true, false, EPOCH}, 0xFFFFF000u);
    TEST_ASSERT_TRUE(clock.toEpoch(0xFFFFF000u + 20000u, BOOT) == EPOCH + 20);
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_sto02_formats_iso8601_minus_0300);
    RUN(test_clk02_rtc_with_osf0_gives_valid_time);
    RUN(test_clk03_osf1_is_invalid_until_ntp_and_logs);
    RUN(test_edge04_missing_rtc_uses_ntp_only_and_logs);
    RUN(test_clk01_rtc_write_at_most_once_per_hour);
    RUN(test_sto04_millis_before_time_are_converted_backwards);
    RUN(test_sto05_other_boot_is_not_convertible);
    RUN(test_edge02_conversion_across_millis_rollover);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
