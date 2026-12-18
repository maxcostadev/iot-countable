#include <string.h>
#include <unity.h>

#include <string>

#include "event_log.h"
#include "mem_config_store.h"
#include "portal.h"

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

static DeviceConfig defaults() {
    DeviceConfig c = DeviceConfig();
    strcpy(c.deviceId, "partida-01");
    c.networkId = 1;
    c.tripTimeoutMs = 20000;
    c.groupWindowMs = 3000;
    c.beamDebounceMs = 50;
    c.rfidTxPowerDbm = 26;
    c.rfidWindowMs = 2000;
    strcpy(c.portalUser, "admin");
    strcpy(c.portalPassword, "segredo-portal");
    strcpy(c.apPassword, "segredo-da-ap");
    strcpy(c.wifiPassword, "segredo-wifi");
    return c;
}

static PortalStatus status() {
    PortalStatus s;
    s.network = "rede-tirolesa";
    s.ip = "10.0.0.42";
    s.config = defaults();
    s.time = "2026-11-05T14:00:00-03:00";
    s.queueSize = 37;
    return s;
}

static PortalRequest request(const char* method, const char* path, const Form& form = Form()) {
    return PortalRequest{method, path, "admin", "segredo-portal", form};
}

static bool has(const std::string& body, const char* text) {
    return body.find(text) != std::string::npos;
}

static void assertHas(const std::string& body, const char* text) {
    TEST_ASSERT_TRUE_MESSAGE(has(body, text), text);
}

static void assertLacks(const std::string& body, const char* text) {
    TEST_ASSERT_FALSE_MESSAGE(has(body, text), text);
}

struct Route {
    const char* method;
    const char* path;
};
static const Route ROUTES[] = {
    {"GET", "/"},          {"POST", "/wifi"},   {"POST", "/params"},
    {"POST", "/reboot"},   {"GET", "/naoexiste"},
};

static Form anyForm() {
    Form form;
    form["ssid"] = "outra-rede";
    form["beam_debounce_ms"] = "80";
    return form;
}

void test_cfg02_every_route_requires_login() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    for (const Route& route : ROUTES) {
        PortalRequest req = request(route.method, route.path, anyForm());
        req.user = "";
        req.password = "";
        const PortalResponse res = portal.handle(req, status());
        TEST_ASSERT_EQUAL_INT_MESSAGE(401, res.status, route.path);
        TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
        assertLacks(res.body, "<form");
        assertLacks(res.body, "rede-tirolesa");
    }
    TEST_ASSERT_FALSE(store.present);  // nada foi gravado
}

void test_cfg03_wrong_user_or_password_is_401_without_config() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    const char* wrong[][2] = {
        {"admin", "errada"},         {"outro", "segredo-portal"}, {"admin", ""},
        {"admin", "segredo-porta"},  {"Admin", "segredo-portal"},
    };
    for (const auto& login : wrong) {
        for (const Route& route : ROUTES) {
            PortalRequest req = request(route.method, route.path, anyForm());
            req.user = login[0];
            req.password = login[1];
            const PortalResponse res = portal.handle(req, status());
            TEST_ASSERT_EQUAL_INT(401, res.status);
            TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
            const char* secrets[] = {"partida-01",    "rede-tirolesa", "10.0.0.42",
                                     "segredo",       "20000",         "2026-11-05"};
            for (const char* secret : secrets) assertLacks(res.body, secret);
        }
    }
    TEST_ASSERT_FALSE(store.present);
}

void test_login_uses_the_config_in_use_until_next_boot() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    Form form;
    form["portal_password"] = "senha-novinha";
    TEST_ASSERT_EQUAL_INT(200, portal.handle(request("POST", "/params", form), status()).status);

    TEST_ASSERT_EQUAL_INT(200, portal.handle(request("GET", "/"), status()).status);
    PortalRequest withNew = request("GET", "/");
    withNew.password = "senha-novinha";
    TEST_ASSERT_EQUAL_INT(401, portal.handle(withNew, status()).status);
}

void test_cfg04_saving_wifi_stores_and_connects() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    Form form;
    form["ssid"] = "rede-nova";
    form["password"] = "senha-da-nova";
    const PortalResponse res = portal.handle(request("POST", "/wifi", form), status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::ConnectWifi);
    TEST_ASSERT_EQUAL_STRING("rede-nova", res.ssid.c_str());
    TEST_ASSERT_EQUAL_STRING("senha-da-nova", res.wifiPassword.c_str());
    TEST_ASSERT_TRUE(store.present);
    TEST_ASSERT_EQUAL_STRING("rede-nova", store.stored.ssid);
    TEST_ASSERT_EQUAL_STRING("senha-da-nova", store.stored.wifiPassword);
    assertLacks(res.body, "senha-da-nova");

    // senha em branco: conecta com a senha gravada
    form["password"] = "";
    const PortalResponse again = portal.handle(request("POST", "/wifi", form), status());
    TEST_ASSERT_EQUAL_STRING("senha-da-nova", again.wifiPassword.c_str());
}

void test_params_save_keeps_what_was_saved_before() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    Form wifi;
    wifi["ssid"] = "rede-nova";
    portal.handle(request("POST", "/wifi", wifi), status());

    Form params;
    params["beam_debounce_ms"] = "80";
    const PortalResponse res = portal.handle(request("POST", "/params", params), status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
    TEST_ASSERT_EQUAL_UINT32(80, store.stored.beamDebounceMs);
    TEST_ASSERT_EQUAL_STRING("rede-nova", store.stored.ssid);

    // o formulário volta com o valor gravado, não com o que está em uso
    const PortalResponse page = portal.handle(request("GET", "/"), status());
    assertHas(page.body, "name=\"beam_debounce_ms\" value=\"80\"");
    assertHas(page.body, "name=\"ssid\" value=\"rede-nova\"");
}

void test_rejected_save_shows_field_and_stores_nothing() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    Form form;
    form["device_id"] = "partida-02";
    form["group_window_ms"] = "1";
    PortalResponse res = portal.handle(request("POST", "/params", form), status());
    TEST_ASSERT_EQUAL_INT(400, res.status);
    assertHas(res.body, "group_window_ms");
    TEST_ASSERT_FALSE(store.present);

    Form wifi;
    wifi["ssid"] = "rede";
    wifi["password"] = "curta";
    res = portal.handle(request("POST", "/wifi", wifi), status());
    TEST_ASSERT_EQUAL_INT(400, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
    assertHas(res.body, "password");
    TEST_ASSERT_FALSE(store.present);
}

void test_store_failure_is_500_without_effect() {
    MemConfigStore store;
    store.failSave = true;
    Portal portal(store, defaults(), true);
    Form form;
    form["ssid"] = "rede";
    const PortalResponse res = portal.handle(request("POST", "/wifi", form), status());
    TEST_ASSERT_EQUAL_INT(500, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
    TEST_ASSERT_EQUAL_INT(500,
                          portal.handle(request("POST", "/params", form), status()).status);
}

void test_reboot_and_unknown_routes() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    const PortalResponse res = portal.handle(request("POST", "/reboot"), status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::Reboot);

    const Route unknown[] = {{"GET", "/reboot"}, {"GET", "/naoexiste"}, {"POST", "/"}};
    for (const Route& route : unknown) {
        const PortalResponse r = portal.handle(request(route.method, route.path), status());
        TEST_ASSERT_EQUAL_INT(404, r.status);
        TEST_ASSERT_TRUE(r.effect == PortalEffect::None);
    }
}

void test_cfg11_api_key_and_url_never_shown_or_accepted() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    store.save(defaults());
    Form form;
    form["api_device_key"] = "token-injetado";
    form["API_DEVICE_KEY"] = "token-injetado";
    form["api_base_url"] = "https://invasor.invalid";
    form["API_BASE_URL"] = "https://invasor.invalid";
    const PortalResponse posted = portal.handle(request("POST", "/params", form), status());
    TEST_ASSERT_EQUAL_STRING("partida-01", store.stored.deviceId);
    TEST_ASSERT_EQUAL_UINT16(1, store.stored.networkId);
    TEST_ASSERT_EQUAL_UINT32(20000, store.stored.tripTimeoutMs);
    TEST_ASSERT_EQUAL_STRING("segredo-da-ap", store.stored.apPassword);
    TEST_ASSERT_EQUAL_STRING("segredo-wifi", store.stored.wifiPassword);
    TEST_ASSERT_EQUAL_STRING("segredo-portal", store.stored.portalPassword);
    TEST_ASSERT_EQUAL_UINT32(50, store.stored.beamDebounceMs);

    const PortalResponse page = portal.handle(request("GET", "/"), status());
    const char* forbidden[] = {"api_device_key", "api_base_url", "API_DEVICE_KEY",
                               "API_BASE_URL",   "token-injetado", "invasor"};
    for (const char* text : forbidden) {
        assertLacks(page.body, text);
        assertLacks(posted.body, text);
    }
}

void test_cfg09_status_page_shows_network_ip_events_time_and_queue() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    PortalStatus s = status();
    s.events.push_back("boot: reason=1");
    s.events.push_back("orphan arrival");
    const PortalResponse res = portal.handle(request("GET", "/"), s);
    TEST_ASSERT_EQUAL_INT(200, res.status);
    assertHas(res.body, "rede-tirolesa");
    assertHas(res.body, "10.0.0.42");
    assertHas(res.body, "boot: reason=1");
    assertHas(res.body, "orphan arrival");
    assertHas(res.body, "Hora: 2026-11-05T14:00:00-03:00");
    assertHas(res.body, "Fila: 37");
}

void test_arrival_page_has_no_time_queue_or_reader_power() {
    MemConfigStore store;
    Portal portal(store, defaults(), false);
    const PortalResponse res = portal.handle(request("GET", "/"), status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    assertLacks(res.body, "Hora:");
    assertLacks(res.body, "Fila:");
    assertLacks(res.body, "rfid_tx_power_dbm");
}

void test_user_text_is_html_escaped_and_passwords_are_never_shown() {
    MemConfigStore store;
    DeviceConfig saved = defaults();
    strcpy(saved.ssid, "<b>\"rede\"&'");
    strcpy(saved.portalUser, "a<d>min");
    store.save(saved);
    Portal portal(store, defaults(), true);
    PortalStatus s = status();
    s.network = "<b>\"rede\"&'";
    s.events.push_back("<script>");
    strcpy(s.config.deviceId, "<i>");
    const PortalResponse res = portal.handle(request("GET", "/"), s);
    assertHas(res.body, "&lt;b&gt;&quot;rede&quot;&amp;&#39;");
    assertHas(res.body, "a&lt;d&gt;min");
    assertHas(res.body, "&lt;script&gt;");
    assertHas(res.body, "&lt;i&gt;");
    assertLacks(res.body, "<b>");
    assertLacks(res.body, "<d>");
    assertLacks(res.body, "<script>");
    assertLacks(res.body, "<i>");
    assertLacks(res.body, "segredo");
}

static PortalAbsence absence(const char* start, const char* end, const char* duration,
                             const char* reason) {
    PortalAbsence a;
    a.start = start;
    a.end = end;
    a.duration = duration;
    a.reason = reason;
    return a;
}

void test_cfg14_page_shows_trip_totals_by_type() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    PortalStatus s = status();
    s.tripsWithTag = 12;
    s.tripsWithoutTag = 3;
    const PortalResponse res = portal.handle(request("GET", "/"), s);
    assertHas(res.body, "Viagens com tag: 12");
    assertHas(res.body, "Viagens sem tag: 3");
    Portal arrival(store, defaults(), false);
    const PortalResponse other = arrival.handle(request("GET", "/"), s);
    assertLacks(other.body, "Viagens com tag");
    assertLacks(other.body, "Viagens sem tag");
}

void test_hb04_page_lists_absences_newest_first() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    PortalStatus s = status();
    s.absences.push_back(absence("2026-12-18 10:00:00", "em andamento", "1 h 2 min 5 s",
                                 "API respondeu 503"));
    s.absences.push_back(absence("2026-12-17 08:00:00", "2026-12-17 08:10:00", "10 min 0 s",
                                 "sem Wi-Fi"));
    s.absences.push_back(absence("sem hora", "sem hora", "45 s", "sem resposta da API"));
    const std::string body = portal.handle(request("GET", "/"), s).body;
    assertHas(body, "Início: 2026-12-18 10:00:00");
    assertHas(body, "Fim: em andamento");
    assertHas(body, "Duração: 1 h 2 min 5 s");
    assertHas(body, "Motivo: API respondeu 503");
    assertHas(body, "Início: 2026-12-17 08:00:00");
    assertHas(body, "Fim: 2026-12-17 08:10:00");
    assertHas(body, "Duração: 10 min 0 s");
    assertHas(body, "Motivo: sem Wi-Fi");
    assertHas(body, "Início: sem hora");
    const size_t first = body.find("Início: 2026-12-18 10:00:00");
    const size_t second = body.find("Início: 2026-12-17 08:00:00");
    const size_t third = body.find("Início: sem hora");
    TEST_ASSERT_TRUE(first < second);
    TEST_ASSERT_TRUE(second < third);
}

void test_hb06_empty_list_message_only_on_departure() {
    MemConfigStore store;
    Portal departure(store, defaults(), true);
    assertHas(departure.handle(request("GET", "/"), status()).body, "Nenhuma ausência registrada");
    Portal arrival(store, defaults(), false);
    const std::string body = arrival.handle(request("GET", "/"), status()).body;
    assertLacks(body, "Nenhuma ausência registrada");
    assertLacks(body, "Ausências");
}

static Measurements fullMeasurements() {
    Measurements m;
    m.nowMs = 100000;
    m.hasTripDuration = true;
    m.tripDurationMs = 31400;
    m.cuts.push_back(MeasuredCut{420, true});
    m.cuts.push_back(MeasuredCut{12, false});
    m.tags.push_back(MeasuredTag{"E280689400004012345678", 97000});
    m.tags.push_back(MeasuredTag{"E280689400004099999999", 80000});
    m.readerResponding = true;
    m.hasSignal = true;
    m.signalDbm = -87;
    m.signalMs = 94000;
    return m;
}

void test_cal_page_shows_measurements() {
    MemConfigStore store;
    Portal portal(store, defaults(), true);
    PortalStatus s = status();
    s.measurements = fullMeasurements();
    const std::string body = portal.handle(request("GET", "/"), s).body;
    assertHas(body, "Medições");
    assertHas(body, "31,4 s");
    assertHas(body, "420 ms: contou");
    assertHas(body, "12 ms: não contou");
    assertHas(body, "E280689400004012345678 (há 3 s)");
    assertHas(body, "E280689400004099999999 (há 20 s)");
    assertHas(body, "Leitor: respondendo");
    assertHas(body, "-87 dBm (há 6 s)");
    assertLacks(body, "sem medição");
    s.measurements.readerResponding = false;
    assertHas(portal.handle(request("GET", "/"), s).body, "Leitor: sem resposta");
}

void test_cal06_missing_measurements_and_arrival_page() {
    MemConfigStore store;
    Portal departure(store, defaults(), true);
    const std::string empty = departure.handle(request("GET", "/"), status()).body;
    assertHas(empty, "Última viagem: sem medição");
    assertHas(empty, "Cortes do feixe: sem medição");
    assertHas(empty, "Tags lidas: sem medição");
    assertHas(empty, "Sinal LoRa: sem medição");

    Portal arrival(store, defaults(), false);
    PortalStatus s = status();
    s.measurements = fullMeasurements();
    const std::string body = arrival.handle(request("GET", "/"), s).body;
    assertHas(body, "420 ms: contou");
    assertHas(body, "-87 dBm (há 6 s)");
    assertLacks(body, "31,4 s");
    assertLacks(body, "Última viagem");
    assertLacks(body, "Tags lidas");
    assertLacks(body, "E280689400004012345678");
    assertLacks(body, "Leitor:");
    const std::string none = arrival.handle(request("GET", "/"), status()).body;
    assertHas(none, "Cortes do feixe: sem medição");
    assertHas(none, "Sinal LoRa: sem medição");
}

void test_cfg15_tag_window_field_only_on_departure() {
    MemConfigStore store;
    DeviceConfig saved = defaults();
    saved.rfidWindowMs = 3500;
    store.save(saved);
    Portal departure(store, defaults(), true);
    const std::string body = departure.handle(request("GET", "/"), status()).body;
    assertHas(body, "name=\"rfid_window_ms\" value=\"3500\"");
    Portal arrival(store, defaults(), false);
    assertLacks(arrival.handle(request("GET", "/"), status()).body, "rfid_window_ms");
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_cfg02_every_route_requires_login);
    RUN(test_cfg03_wrong_user_or_password_is_401_without_config);
    RUN(test_login_uses_the_config_in_use_until_next_boot);
    RUN(test_cfg04_saving_wifi_stores_and_connects);
    RUN(test_params_save_keeps_what_was_saved_before);
    RUN(test_rejected_save_shows_field_and_stores_nothing);
    RUN(test_store_failure_is_500_without_effect);
    RUN(test_reboot_and_unknown_routes);
    RUN(test_cfg11_api_key_and_url_never_shown_or_accepted);
    RUN(test_cfg09_status_page_shows_network_ip_events_time_and_queue);
    RUN(test_arrival_page_has_no_time_queue_or_reader_power);
    RUN(test_user_text_is_html_escaped_and_passwords_are_never_shown);
    RUN(test_cfg14_page_shows_trip_totals_by_type);
    RUN(test_hb04_page_lists_absences_newest_first);
    RUN(test_hb06_empty_list_message_only_on_departure);
    RUN(test_cal_page_shows_measurements);
    RUN(test_cal06_missing_measurements_and_arrival_page);
    RUN(test_cfg15_tag_window_field_only_on_departure);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
