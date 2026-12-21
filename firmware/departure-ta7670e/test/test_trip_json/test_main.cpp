#include <stdio.h>
#include <string.h>
#include <unity.h>

#include "r200_codec.h"
#include "trip_json.h"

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

static const int64_t EPOCH = 1793898000;  // 2026-11-05T14:00:00-03:00
static const uint32_t BOOT = 7;
#define ID "3f2b8c1a-9d4e-4f6a-8b2c-1a2b3c4d5e6f"
#define UNKNOWN "1970-01-01T00:00:00-03:00"

static TripRecord record(uint32_t bootId, int64_t startEpoch, int64_t endEpoch) {
    TripRecord r = {};
    strcpy(r.id, ID);
    r.seq = 41;
    r.bootId = bootId;
    r.startMs = 100000;
    r.endMs = 130000;
    r.startEpoch = startEpoch;
    r.endEpoch = endEpoch;
    return r;
}

static std::string body(const TripRecord& r, const TripClock& clock) {
    char out[TRIP_JSON_MAX];
    const size_t n = toBody(r, clock, out, sizeof(out));
    TEST_ASSERT_EQUAL_UINT(strlen(out), n);
    return out;
}

void test_rfid04_body_has_passengers_and_record_keeps_uppercase_tags() {
    // EPCs do quadro do leitor, passando pelo parser e pela janela
    static const uint8_t FRAME[] = {0xAA, 0x02, 0x22, 0x00, 0x11, 0xC9, 0x34, 0x00,
                                    0x30, 0x75, 0x1F, 0xEB, 0x70, 0x5C, 0x59, 0x04,
                                    0xE3, 0xD5, 0x0D, 0x70, 0x3A, 0x76, 0xEF, 0xDD};
    EventLog log;
    TagWindow window(log);
    R200Parser parser;
    R200Event event;
    for (int read = 0; read < 3; ++read) {
        for (uint8_t b : FRAME) {
            if (parser.feed(b, &event)) window.add(event.epc, 100000 + read);
        }
    }
    window.add("E2801170200012345678ABCD", 100500);

    TripRecord r = record(BOOT, EPOCH, EPOCH + 30);
    window.collect(r.startMs, &r.tags);
    TEST_ASSERT_EQUAL_STRING("30751FEB705C5904E3D50D70", r.tags.tags[0]);
    TEST_ASSERT_EQUAL_STRING("E2801170200012345678ABCD", r.tags.tags[1]);
    TripClock clock(log, BOOT);
    TEST_ASSERT_EQUAL_STRING(
        "{\"id\":\"" ID "\",\"start\":\"2026-11-05T14:00:00-03:00\","
        "\"end\":\"2026-11-05T14:00:30-03:00\",\"passengers\":2,\"identified\":true}",
        body(r, clock).c_str());
}

void test_rfid05_no_tags_gives_one_passenger() {
    EventLog log;
    TripClock clock(log, BOOT);
    const std::string out = body(record(BOOT, EPOCH, EPOCH + 30), clock);
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"passengers\":1,"));
    TEST_ASSERT_NULL(strstr(out.c_str(), "tags"));
}

void test_rfid09_identified_tells_trips_with_and_without_tag() {
    EventLog log;
    TripClock clock(log, BOOT);
    TripRecord with = record(BOOT, EPOCH, EPOCH + 30);
    with.tags.count = 1;
    strcpy(with.tags.tags[0], "E2801170200012345678ABCD");
    const std::string a = body(with, clock);
    TEST_ASSERT_NOT_NULL(strstr(a.c_str(), "\"passengers\":1,\"identified\":true}"));
    const std::string b = body(record(BOOT, EPOCH, EPOCH + 30), clock);
    TEST_ASSERT_NOT_NULL(strstr(b.c_str(), "\"passengers\":1,\"identified\":false}"));
}

void test_sto05_unknown_time_is_1970_plus_duration() {
    EventLog log;
    TripClock clock(log, BOOT);
    TripRecord r = record(BOOT - 1, 0, 0);  // outro boot, sem hora gravada
    r.startMs = 10000;
    r.endMs = 100000;  // 90 s
    TEST_ASSERT_EQUAL_STRING(
        "{\"id\":\"" ID "\",\"start\":\"" UNKNOWN "\","
        "\"end\":\"1970-01-01T00:01:30-03:00\",\"passengers\":1,\"identified\":false}",
        body(r, clock).c_str());
}

void test_sto04_converts_millis_after_time_same_boot() {
    EventLog log;
    TripClock clock(log, BOOT);
    const TripRecord r = record(BOOT, 0, 0);  // gravado sem hora
    clock.fromNtp(EPOCH, 160000);             // hora obtida 60 s depois do start
    const std::string out = body(r, clock);
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"start\":\"2026-11-05T13:59:00-03:00\""));
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"end\":\"2026-11-05T13:59:30-03:00\""));
}

void test_sto05_unconvertible_field_is_zeroed_other_kept() {
    EventLog log;
    TripClock clock(log, BOOT);
    clock.fromNtp(EPOCH, 160000);
    // outro boot, só o end com hora
    std::string out = body(record(BOOT - 1, 0, EPOCH), clock);
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"start\":\"" UNKNOWN "\""));
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"end\":\"2026-11-05T14:00:00-03:00\""));
    // mesmo boot, rodada sem hora válida
    TripClock noTime(log, BOOT);
    out = body(record(BOOT, EPOCH, 0), noTime);
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"start\":\"2026-11-05T14:00:00-03:00\""));
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"end\":\"2026-11-05T14:00:30-03:00\""));  // início + duração
}

void test_sto06_stored_epoch_used_in_later_boot() {
    TripRecord r = record(BOOT, EPOCH, EPOCH + 30);
    char stored[TRIP_JSON_MAX];
    TEST_ASSERT_TRUE(toStored(r, stored, sizeof(stored)) > 0);
    TripRecord loaded;
    TEST_ASSERT_TRUE(fromStored(stored, &loaded));

    EventLog log;
    TripClock nextBoot(log, BOOT + 1);  // sem hora
    const std::string out = body(loaded, nextBoot);
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"start\":\"2026-11-05T14:00:00-03:00\""));
    TEST_ASSERT_NOT_NULL(strstr(out.c_str(), "\"end\":\"2026-11-05T14:00:30-03:00\""));
}

void test_stored_record_round_trips() {
    TripRecord r = record(BOOT, EPOCH, EPOCH + 30);
    r.startMs = 0xFFFFFFF0u;
    r.tags.count = MAX_TRIP_TAGS;
    for (uint8_t i = 0; i < MAX_TRIP_TAGS; ++i) {
        memset(r.tags.tags[i], 'A' + i % 6, EPC_CHARS - 1);
    }
    char stored[TRIP_JSON_MAX];
    TEST_ASSERT_TRUE(toStored(r, stored, sizeof(stored)) > 0);
    TripRecord got = {};
    TEST_ASSERT_TRUE(fromStored(stored, &got));
    TEST_ASSERT_EQUAL_STRING(r.id, got.id);
    TEST_ASSERT_EQUAL_UINT32(r.seq, got.seq);
    TEST_ASSERT_EQUAL_UINT32(r.bootId, got.bootId);
    TEST_ASSERT_EQUAL_UINT32(r.startMs, got.startMs);
    TEST_ASSERT_EQUAL_UINT32(r.endMs, got.endMs);
    TEST_ASSERT_TRUE(r.startEpoch == got.startEpoch);
    TEST_ASSERT_TRUE(r.endEpoch == got.endEpoch);
    TEST_ASSERT_EQUAL_UINT8(r.tags.count, got.tags.count);
    for (uint8_t i = 0; i < MAX_TRIP_TAGS; ++i) {
        TEST_ASSERT_EQUAL_STRING(r.tags.tags[i], got.tags.tags[i]);
    }
}

void test_broken_stored_text_and_small_buffer_are_refused() {
    TripRecord got = {};
    TEST_ASSERT_FALSE(fromStored("", &got));
    TEST_ASSERT_FALSE(fromStored("{\"id\":\"" ID "\",\"seq\":1", &got));
    TEST_ASSERT_FALSE(fromStored("{\"id\":\"" ID "\",\"tags\":[]}", &got));
    TEST_ASSERT_EQUAL_STRING("", got.id);

    EventLog log;
    TripClock clock(log, BOOT);
    char small[40];
    TEST_ASSERT_EQUAL_UINT(0, toBody(record(BOOT, EPOCH, EPOCH), clock, small, sizeof(small)));
    TEST_ASSERT_EQUAL_UINT(0, toStored(record(BOOT, EPOCH, EPOCH), small, sizeof(small)));
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_rfid04_body_has_passengers_and_record_keeps_uppercase_tags);
    RUN(test_rfid05_no_tags_gives_one_passenger);
    RUN(test_rfid09_identified_tells_trips_with_and_without_tag);
    RUN(test_sto05_unknown_time_is_1970_plus_duration);
    RUN(test_sto04_converts_millis_after_time_same_boot);
    RUN(test_sto05_unconvertible_field_is_zeroed_other_kept);
    RUN(test_sto06_stored_epoch_used_in_later_boot);
    RUN(test_stored_record_round_trips);
    RUN(test_broken_stored_text_and_small_buffer_are_refused);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
