#include <ArduinoJson.h>
#include <string.h>
#include <unity.h>

#include <string>

#include "portal_json.h"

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

static PortalStatus fullStatus() {
    PortalStatus s;
    s.network = "rede-tirolesa";
    s.ip = "10.0.0.42";
    strcpy(s.config.deviceId, "partida-01");
    s.events = {"boot: reason=power on", "wifi: ap on", "beam"};  // ordem do EventLog
    s.time = "2026-11-05T14:00:00-03:00";
    s.queueSize = 37;
    s.tripsWithTag = 12;
    s.tripsWithoutTag = 3;
    Measurements& m = s.measurements;
    m.nowMs = 100000;
    m.hasTripDuration = true;
    m.tripDurationMs = 31400;
    m.cuts = {MeasuredCut{420, true}, MeasuredCut{12, false}};
    m.tags = {MeasuredTag{"E280689400004012345678", 97000},
              MeasuredTag{"E280689400004099999999", 80000}};
    m.readerResponding = true;
    m.hasSignal = true;
    m.signalDbm = -87;
    m.signalMs = 94000;
    s.absences = {
        PortalAbsence{"2026-12-18 10:00:00", "em andamento", "1 h 2 min 5 s", "API respondeu 503"},
        PortalAbsence{"2026-12-17 08:00:00", "2026-12-17 08:10:00", "10 min 0 s", "sem Wi-Fi"},
    };
    return s;
}

static JsonDocument parse(const std::string& text) {
    JsonDocument doc;
    TEST_ASSERT_TRUE_MESSAGE(deserializeJson(doc, text) == DeserializationError::Ok, text.c_str());
    return doc;
}

static void assertText(const char* expected, JsonVariantConst value) {
    TEST_ASSERT_TRUE_MESSAGE(value.is<const char*>(), expected);
    TEST_ASSERT_EQUAL_STRING(expected, value.as<const char*>());
}

static void assertNumber(long expected, JsonVariantConst value) {
    TEST_ASSERT_TRUE(value.is<long>());
    TEST_ASSERT_EQUAL_INT32(expected, value.as<long>());
}

static void assertBool(bool expected, JsonVariantConst value) {
    TEST_ASSERT_TRUE(value.is<bool>());
    TEST_ASSERT_TRUE(expected == value.as<bool>());
}

static const char* const DEPARTURE_ONLY[] = {"time",       "queue",  "tagged", "untagged",
                                             "lastTripMs", "reader", "tags",   "absences"};

void test_ui09_departure_status_has_every_field() {
    const JsonDocument doc = parse(statusJson(fullStatus(), true));
    assertText("partida-01", doc["device"]);
    assertBool(true, doc["departure"]);
    assertText("rede-tirolesa", doc["network"]);
    assertText("10.0.0.42", doc["ip"]);
    assertText("partida-01-setup", doc["apName"]);
    assertBool(false, doc["restartNeeded"]);
    assertText("2026-11-05T14:00:00-03:00", doc["time"]);
    assertNumber(37, doc["queue"]);
    assertNumber(12, doc["tagged"]);
    assertNumber(3, doc["untagged"]);
    assertNumber(31400, doc["lastTripMs"]);
    assertBool(true, doc["reader"]);
    assertNumber(-87, doc["signal"]["dbm"]);
    assertNumber(6, doc["signal"]["ageS"]);
}

void test_ui20_measurements_newest_first_with_ages() {
    const JsonDocument doc = parse(statusJson(fullStatus(), true));
    TEST_ASSERT_EQUAL_UINT32(3, doc["events"].size());
    assertText("beam", doc["events"][0]);
    assertText("wifi: ap on", doc["events"][1]);
    assertText("boot: reason=power on", doc["events"][2]);
    TEST_ASSERT_EQUAL_UINT32(2, doc["cuts"].size());
    assertNumber(420, doc["cuts"][0]["ms"]);
    assertBool(true, doc["cuts"][0]["counted"]);
    assertNumber(12, doc["cuts"][1]["ms"]);
    assertBool(false, doc["cuts"][1]["counted"]);
    TEST_ASSERT_EQUAL_UINT32(2, doc["tags"].size());
    assertText("E280689400004012345678", doc["tags"][0]["epc"]);
    assertNumber(3, doc["tags"][0]["ageS"]);
    assertText("E280689400004099999999", doc["tags"][1]["epc"]);
    assertNumber(20, doc["tags"][1]["ageS"]);
}

void test_ui20_missing_measurements_are_null_or_empty() {
    PortalStatus s;
    strcpy(s.config.deviceId, "partida-01");
    const JsonDocument doc = parse(statusJson(s, true));
    assertText("", doc["network"]);
    assertText("", doc["time"]);
    TEST_ASSERT_TRUE(doc["signal"].isNull());
    TEST_ASSERT_TRUE(doc["lastTripMs"].isNull());
    assertBool(false, doc["reader"]);
    const char* lists[] = {"cuts", "tags", "events", "absences"};
    for (const char* list : lists) {
        TEST_ASSERT_TRUE_MESSAGE(doc[list].is<JsonArrayConst>(), list);
        TEST_ASSERT_EQUAL_UINT32(0, doc[list].size());
    }
}

void test_ui36_absences_newest_first_with_open_flag() {
    const JsonDocument doc = parse(statusJson(fullStatus(), true));
    TEST_ASSERT_EQUAL_UINT32(2, doc["absences"].size());
    assertText("2026-12-18 10:00:00", doc["absences"][0]["start"]);
    assertText("em andamento", doc["absences"][0]["end"]);
    assertText("1 h 2 min 5 s", doc["absences"][0]["duration"]);
    assertText("API respondeu 503", doc["absences"][0]["reason"]);
    assertBool(true, doc["absences"][0]["open"]);
    assertText("2026-12-17 08:00:00", doc["absences"][1]["start"]);
    assertText("2026-12-17 08:10:00", doc["absences"][1]["end"]);
    assertText("10 min 0 s", doc["absences"][1]["duration"]);
    assertText("sem Wi-Fi", doc["absences"][1]["reason"]);
    assertBool(false, doc["absences"][1]["open"]);
}

void test_ui10_arrival_status_has_no_departure_fields() {
    const JsonDocument doc = parse(statusJson(fullStatus(), false));
    assertBool(false, doc["departure"]);
    for (const char* key : DEPARTURE_ONLY) {
        TEST_ASSERT_TRUE_MESSAGE(doc[key].isUnbound(), key);
    }
    assertText("partida-01", doc["device"]);
    TEST_ASSERT_EQUAL_UINT32(2, doc["cuts"].size());
    assertNumber(-87, doc["signal"]["dbm"]);
    TEST_ASSERT_EQUAL_UINT32(3, doc["events"].size());
}

void test_ui46_special_characters_survive_the_json() {
    const char* odd = "<b>\"rede\"&'\\";
    PortalStatus s = fullStatus();
    s.network = odd;
    s.events = {odd};
    s.absences = {PortalAbsence{odd, odd, odd, odd}};
    s.measurements.tags = {MeasuredTag{odd, 0}};
    const JsonDocument doc = parse(statusJson(s, true));
    assertText(odd, doc["network"]);
    assertText(odd, doc["events"][0]);
    assertText(odd, doc["absences"][0]["reason"]);
    assertText(odd, doc["tags"][0]["epc"]);
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_ui09_departure_status_has_every_field);
    RUN(test_ui20_measurements_newest_first_with_ages);
    RUN(test_ui20_missing_measurements_are_null_or_empty);
    RUN(test_ui36_absences_newest_first_with_open_flag);
    RUN(test_ui10_arrival_status_has_no_departure_fields);
    RUN(test_ui46_special_characters_survive_the_json);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
