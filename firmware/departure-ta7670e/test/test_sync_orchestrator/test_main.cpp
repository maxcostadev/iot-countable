#include <stdio.h>
#include <string.h>
#include <unity.h>

#include <deque>

#include "mem_file_store.h"
#include "sync_orchestrator.h"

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

#define BASE "https://api.example.com"
#define KEY "segredo-123"
#define PLACEHOLDER "TROQUE-PELO-TOKEN"
static const char* HEARTBEAT = "/tirolesa/devices/heartbeat";
static const char* TRIPS = "/tirolesa/trips";
static const int NO_ANSWER = -1;  // rede ou timeout

static uint32_t g_millis = 0;
static uint32_t fakeMillis() { return g_millis; }

struct Request {
    std::string path;
    HttpHeaders headers;
    std::string body;
};

// Responde na ordem do roteiro; acabado o roteiro, 200.
struct FakeHttpsClient : IHttpsClient {
    std::deque<int> script;
    std::vector<Request> requests;
    uint32_t takesMs = 0;
    bool isOnline = true;

    bool online() override { return isOnline; }
    bool post(const char* path, const HttpHeaders& headers, const char* body,
              int* status) override {
        requests.push_back({path, headers, body});
        g_millis += takesMs;
        int answer = 200;
        if (!script.empty()) {
            answer = script.front();
            script.pop_front();
        }
        if (answer == NO_ANSWER) return false;
        *status = answer;
        return true;
    }
};

static TripRecord record(uint32_t seq) {
    TripRecord r = {};
    snprintf(r.id, sizeof(r.id), "3f2b8c1a-9d4e-4f6a-8b2c-%012lu", static_cast<unsigned long>(seq));
    r.seq = seq;
    r.bootId = 7;
    r.startEpoch = 1793898000;
    r.endEpoch = 1793898030;
    return r;
}

struct Rig {
    MemFileStore store;
    EventLog log;
    TripQueue queue{store, log, 100};
    TripClock clock{log, 7};
    FakeHttpsClient http;
    SyncOrchestrator sync;

    explicit Rig(const char* base = BASE, const char* key = KEY)
        : sync(http, queue, clock, log, base, key, PLACEHOLDER, fakeMillis) {
        g_millis = 0;
        queue.begin();
    }
    void push(uint32_t first, uint32_t last) {
        for (uint32_t seq = first; seq <= last; ++seq) queue.push(record(seq));
    }
    RoundResult round(uint32_t now) {
        g_millis = now;
        return sync.runRound(now);
    }
    bool logged(const char* message) {
        for (const std::string& event : log.snapshot()) {
            if (event == message) return true;
        }
        return false;
    }
    size_t deadletters() {
        std::vector<std::string> names;
        store.list("/dl", &names);
        return names.size();
    }
};

static void assertResult(RoundResult expected, RoundResult got) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(expected), static_cast<int>(got));
}

static std::string header(const Request& request, const char* name) {
    for (const auto& h : request.headers) {
        if (h.first == name) return h.second;
    }
    return "";
}

static bool isTrip(const Request& request, uint32_t seq) {
    return request.path == TRIPS && request.body.find(record(seq).id) != std::string::npos;
}

static Rig* g_rig = nullptr;
static int g_waits = 0;
static size_t g_requestsAtWait = 0;
static void timeArrives() {
    ++g_waits;
    g_requestsAtWait = g_rig->http.requests.size();
    g_rig->clock.fromNtp(1793898100, 100000);
}

void test_sto05_waits_for_time_after_heartbeat_before_sending_trips() {
    Rig rig;
    g_rig = &rig;
    g_waits = 0;
    TripRecord unstamped = record(1);
    unstamped.startEpoch = unstamped.endEpoch = 0;
    unstamped.startMs = 40000;
    unstamped.endMs = 70000;
    rig.queue.push(unstamped);
    rig.sync.setTimeHook(timeArrives);
    rig.round(100000);
    TEST_ASSERT_EQUAL_INT(1, g_waits);
    TEST_ASSERT_EQUAL_UINT(1, g_requestsAtWait);  // só o heartbeat tinha saído
    TEST_ASSERT_EQUAL_UINT(2, rig.http.requests.size());
    TEST_ASSERT_TRUE(rig.http.requests[1].body.find("1970-01-01") == std::string::npos);
}

void test_edge01_rounds_start_on_connect_or_after_30s_without_it() {
    TEST_ASSERT_FALSE(SyncOrchestrator::mayStart(false, 29999));
    TEST_ASSERT_TRUE(SyncOrchestrator::mayStart(false, 30000));
    TEST_ASSERT_TRUE(SyncOrchestrator::mayStart(true, 1000));
}

void test_sync01_enqueue_triggers_round() {
    Rig rig;
    rig.round(1000);
    TEST_ASSERT_FALSE(rig.sync.due(2000, false));
    rig.push(1, 1);
    TEST_ASSERT_TRUE(rig.sync.due(2000, true));
}

void test_sync02_round_every_5min_while_queue_not_empty() {
    Rig rig;
    rig.push(1, 1);
    rig.http.script = {200, 503, 200, 503};
    rig.round(1000);
    TEST_ASSERT_EQUAL_UINT(1, rig.queue.size());
    TEST_ASSERT_FALSE(rig.sync.due(1000 + 299999, false));
    TEST_ASSERT_TRUE(rig.sync.due(1000 + 300000, false));
    rig.round(1000 + 300000);
    TEST_ASSERT_FALSE(rig.sync.due(1000 + 599999, false));
    TEST_ASSERT_TRUE(rig.sync.due(1000 + 600000, false));
}

void test_sync03_round_starts_with_heartbeat_and_key() {
    Rig rig;
    rig.push(1, 1);
    rig.round(1000);
    rig.round(400000);  // também com a fila vazia
    TEST_ASSERT_EQUAL_UINT(3, rig.http.requests.size());
    TEST_ASSERT_EQUAL_STRING(HEARTBEAT, rig.http.requests[0].path.c_str());
    TEST_ASSERT_EQUAL_STRING(KEY, header(rig.http.requests[0], "X-Device-Key").c_str());
    TEST_ASSERT_EQUAL_STRING(HEARTBEAT, rig.http.requests[2].path.c_str());
}

void test_sync04_failed_heartbeat_sends_no_trip() {
    const int failures[] = {NO_ANSWER, 500, 401, 302, 409};
    for (int failure : failures) {
        Rig rig;
        rig.push(1, 2);
        rig.http.script = {failure};
        assertResult(RoundResult::HeartbeatFailed, rig.round(1000));
        TEST_ASSERT_EQUAL_UINT(1, rig.http.requests.size());
        TEST_ASSERT_EQUAL_UINT(2, rig.queue.size());
    }
}

void test_sync05_sends_oldest_first_with_headers() {
    Rig rig;
    rig.push(9, 11);
    assertResult(RoundResult::Done, rig.round(1000));
    TEST_ASSERT_EQUAL_UINT(4, rig.http.requests.size());
    for (uint32_t i = 1; i <= 3; ++i) {
        const Request& request = rig.http.requests[i];
        TEST_ASSERT_TRUE(isTrip(request, 8 + i));
        TEST_ASSERT_EQUAL_STRING(KEY, header(request, "X-Device-Key").c_str());
        TEST_ASSERT_EQUAL_STRING("application/json", header(request, "Content-Type").c_str());
    }
    TEST_ASSERT_NOT_NULL(strstr(rig.http.requests[1].body.c_str(),
                                "\"start\":\"2026-11-05T14:00:00-03:00\""));
}

void test_sync06_2xx_and_409_remove_from_queue() {
    Rig rig;
    rig.push(1, 3);
    rig.http.script = {200, 201, 409, 204};
    assertResult(RoundResult::Done, rig.round(1000));
    TEST_ASSERT_EQUAL_UINT(0, rig.queue.size());
    TEST_ASSERT_EQUAL_UINT(0, rig.deadletters());
}

void test_sync07_400_422_move_to_deadletter_and_continue() {
    Rig rig;
    rig.push(1, 3);
    rig.http.script = {200, 400, 422, 200};
    assertResult(RoundResult::Done, rig.round(1000));
    TEST_ASSERT_EQUAL_UINT(4, rig.http.requests.size());
    TEST_ASSERT_TRUE(isTrip(rig.http.requests[3], 3));
    TEST_ASSERT_EQUAL_UINT(0, rig.queue.size());
    TEST_ASSERT_EQUAL_UINT(2, rig.deadletters());
    TEST_ASSERT_TRUE(rig.logged("sync: trip rejected, moved to deadletter"));
}

void test_sync08_5xx_or_timeout_stops_round_keeps_payload() {
    // 401 não está na spec: como não é 2xx/409/400/422, a viagem fica
    const int failures[] = {500, 503, NO_ANSWER, 401};
    for (int failure : failures) {
        Rig rig;
        rig.push(1, 2);
        rig.http.script = {200, failure};
        assertResult(RoundResult::Aborted, rig.round(1000));
        TEST_ASSERT_EQUAL_UINT(2, rig.http.requests.size());
        TEST_ASSERT_EQUAL_UINT(2, rig.queue.size());
        TEST_ASSERT_EQUAL_UINT(0, rig.deadletters());
    }
}

void test_sync09_rejects_non_https_base_url() {
    const char* bases[] = {"http://api.example.com", "api.example.com", ""};
    for (const char* base : bases) {
        Rig rig(base);
        rig.push(1, 1);
        assertResult(RoundResult::ConfigRejected, rig.round(1000));
        TEST_ASSERT_EQUAL_UINT(0, rig.http.requests.size());
        TEST_ASSERT_EQUAL_UINT(1, rig.queue.size());
        TEST_ASSERT_TRUE(rig.logged("config: API_BASE_URL must be https"));
    }
}

void test_sync11_key_in_header_never_in_body_or_log() {
    Rig rig;
    rig.push(1, 4);
    rig.http.script = {200, 200, 400, 500, NO_ANSWER};
    rig.round(1000);
    rig.round(400000);
    TEST_ASSERT_EQUAL_UINT(5, rig.http.requests.size());
    for (const Request& request : rig.http.requests) {
        TEST_ASSERT_EQUAL_STRING(KEY, header(request, "X-Device-Key").c_str());
        TEST_ASSERT_NULL(strstr(request.body.c_str(), KEY));
    }
    TEST_ASSERT_TRUE(rig.log.snapshot().size() > 0);
    for (const std::string& event : rig.log.snapshot()) {
        TEST_ASSERT_NULL(strstr(event.c_str(), KEY));
    }
}

void test_sync12_heartbeat_every_5min_even_empty_and_after_failure() {
    Rig rig;
    TEST_ASSERT_TRUE(rig.sync.due(0, false));  // no boot
    rig.http.script = {NO_ANSWER};
    rig.round(1000);
    TEST_ASSERT_FALSE(rig.sync.due(300999, false));
    TEST_ASSERT_TRUE(rig.sync.due(301000, false));
    rig.round(301000);
    TEST_ASSERT_EQUAL_UINT(2, rig.http.requests.size());
    TEST_ASSERT_EQUAL_STRING(HEARTBEAT, rig.http.requests[1].path.c_str());
    TEST_ASSERT_FALSE(rig.sync.due(600999, false));
    TEST_ASSERT_TRUE(rig.sync.due(601000, false));
}

void test_sync12_long_round_keeps_sending_heartbeat() {
    Rig rig;
    rig.push(1, 4);
    rig.http.takesMs = 100000;
    assertResult(RoundResult::Done, rig.round(0));
    TEST_ASSERT_EQUAL_UINT(6, rig.http.requests.size());
    TEST_ASSERT_EQUAL_STRING(HEARTBEAT, rig.http.requests[0].path.c_str());
    TEST_ASSERT_TRUE(isTrip(rig.http.requests[2], 2));
    TEST_ASSERT_EQUAL_STRING(HEARTBEAT, rig.http.requests[3].path.c_str());  // aos 300 s
    TEST_ASSERT_TRUE(isTrip(rig.http.requests[4], 3));
}

void test_sync13_missing_key_sends_nothing_and_logs() {
    const char* keys[] = {"", PLACEHOLDER};
    for (const char* key : keys) {
        Rig rig(BASE, key);
        rig.push(1, 1);
        assertResult(RoundResult::ConfigRejected, rig.round(1000));
        TEST_ASSERT_FALSE(rig.sync.due(2000, false));
        rig.round(301000);
        TEST_ASSERT_EQUAL_UINT(0, rig.http.requests.size());
        TEST_ASSERT_EQUAL_UINT(1, rig.queue.size());
        TEST_ASSERT_EQUAL_UINT(2, rig.log.snapshot().size());  // uma por rodada
        TEST_ASSERT_EQUAL_STRING("config: API_DEVICE_KEY missing", rig.log.snapshot()[1].c_str());
    }
}

void test_edge01_five_failed_rounds_request_wifi_reset() {
    Rig rig;
    uint32_t now = 0;
    for (int round = 1; round <= 10; ++round) {
        rig.http.script = {NO_ANSWER};
        rig.round(now += 300000);
        TEST_ASSERT_EQUAL_INT(round == 5 || round == 10, rig.sync.shouldResetWifi());
    }
}

void test_edge01_an_answer_from_the_server_restarts_the_count() {
    Rig rig;
    rig.push(1, 1);
    uint32_t now = 0;
    for (int round = 0; round < 4; ++round) {
        rig.http.script = {NO_ANSWER};
        rig.round(now += 300000);
    }
    rig.http.script = {503};  // há rede
    rig.round(now += 300000);
    for (int round = 1; round <= 5; ++round) {
        rig.http.script = {200, NO_ANSWER};  // falha no envio da viagem também conta
        rig.round(now += 300000);
        TEST_ASSERT_EQUAL_INT(round == 5, rig.sync.shouldResetWifi());
    }
}

struct FakeMonitor : IHeartbeatMonitor {
    std::vector<std::string> events;
    void accepted(uint32_t nowMs) override {
        events.push_back("accepted@" + std::to_string(nowMs));
    }
    void failed(HbFailure reason, int status, uint32_t nowMs) override {
        events.push_back("failed:" + std::to_string(static_cast<int>(reason)) + ":" +
                         std::to_string(status) + "@" + std::to_string(nowMs));
    }
};

void test_hb03_every_round_reports_its_heartbeat_result() {
    const int NO_WIFI = static_cast<int>(HbFailure::NoWifi);
    const int NO_API = static_cast<int>(HbFailure::NoApiResponse);
    const int API_STATUS = static_cast<int>(HbFailure::ApiStatus);
    const int NOT_CONFIGURED = static_cast<int>(HbFailure::NotConfigured);
    FakeMonitor monitor;
    {
        Rig rig;  // sem conexão
        rig.sync.setHeartbeatMonitor(&monitor);
        rig.http.isOnline = false;
        rig.http.script = {NO_ANSWER};
        rig.round(1000);
    }
    {
        Rig rig;  // timeout com o Wi-Fi ligado
        rig.sync.setHeartbeatMonitor(&monitor);
        rig.http.script = {NO_ANSWER};
        rig.round(2000);
    }
    {
        Rig rig;  // 503
        rig.sync.setHeartbeatMonitor(&monitor);
        rig.http.script = {503};
        rig.round(3000);
    }
    {
        Rig rig(BASE, "");  // token vazio: nenhum request sai
        rig.sync.setHeartbeatMonitor(&monitor);
        rig.round(4000);
        TEST_ASSERT_EQUAL_UINT(0, rig.http.requests.size());
    }
    {
        Rig rig;  // 204
        rig.sync.setHeartbeatMonitor(&monitor);
        rig.http.script = {204};
        rig.round(5000);
    }
    const std::vector<std::string> want = {
        "failed:" + std::to_string(NO_WIFI) + ":0@1000",
        "failed:" + std::to_string(NO_API) + ":0@2000",
        "failed:" + std::to_string(API_STATUS) + ":503@3000",
        "failed:" + std::to_string(NOT_CONFIGURED) + ":0@4000",
        "accepted@5000",
    };
    TEST_ASSERT_EQUAL_UINT(want.size(), monitor.events.size());
    for (size_t i = 0; i < want.size(); ++i) {
        TEST_ASSERT_EQUAL_STRING(want[i].c_str(), monitor.events[i].c_str());
    }
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_sto05_waits_for_time_after_heartbeat_before_sending_trips);
    RUN(test_edge01_rounds_start_on_connect_or_after_30s_without_it);
    RUN(test_sync01_enqueue_triggers_round);
    RUN(test_sync02_round_every_5min_while_queue_not_empty);
    RUN(test_sync03_round_starts_with_heartbeat_and_key);
    RUN(test_sync04_failed_heartbeat_sends_no_trip);
    RUN(test_sync05_sends_oldest_first_with_headers);
    RUN(test_sync06_2xx_and_409_remove_from_queue);
    RUN(test_sync07_400_422_move_to_deadletter_and_continue);
    RUN(test_sync08_5xx_or_timeout_stops_round_keeps_payload);
    RUN(test_sync09_rejects_non_https_base_url);
    RUN(test_sync11_key_in_header_never_in_body_or_log);
    RUN(test_sync12_heartbeat_every_5min_even_empty_and_after_failure);
    RUN(test_sync12_long_round_keeps_sending_heartbeat);
    RUN(test_sync13_missing_key_sends_nothing_and_logs);
    RUN(test_edge01_five_failed_rounds_request_wifi_reset);
    RUN(test_edge01_an_answer_from_the_server_restarts_the_count);
    RUN(test_hb03_every_round_reports_its_heartbeat_result);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
