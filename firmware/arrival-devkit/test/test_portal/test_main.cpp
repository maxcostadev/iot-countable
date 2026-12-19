#include <ArduinoJson.h>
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

static uint8_t g_seed = 0;

static void fakeRandom(void* buffer, size_t length) {
    memset(buffer, ++g_seed, length);
}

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

static PortalRequest apiRequest(const char* method, const char* path, const std::string& cookie,
                                const Form& form = Form(), uint32_t nowMs = 0) {
    return PortalRequest{method, path, form, cookie, nowMs};
}

static Form credentials(const char* user, const char* password) {
    Form form;
    form["user"] = user;
    form["password"] = password;
    return form;
}

// Faz o login e devolve o cabeçalho Cookie que o navegador mandaria.
static std::string login(Portal& portal, uint32_t nowMs = 0) {
    const PortalResponse res = portal.handle(
        apiRequest("POST", "/api/login", "", credentials("admin", "segredo-portal"), nowMs),
        status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    return res.cookie.substr(0, res.cookie.find(';'));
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

// Entra e lê uma resposta de dados.
static JsonDocument get(Portal& portal, const char* path, const PortalStatus& s) {
    const std::string cookie = login(portal);
    const PortalResponse res = portal.handle(apiRequest("GET", path, cookie), s);
    TEST_ASSERT_EQUAL_INT(200, res.status);
    return parse(res.body);
}

struct Route {
    const char* method;
    const char* path;
};
static const Route API_PROTECTED[] = {
    {"GET", "/api/status"},   {"GET", "/api/config"},  {"POST", "/api/logout"},
    {"POST", "/api/wifi"},    {"POST", "/api/params"}, {"POST", "/api/reboot"},
};

// as rotas das páginas antigas, que não existem mais
static const Route OLD_ROUTES[] = {
    {"GET", "/"}, {"POST", "/wifi"}, {"POST", "/params"}, {"POST", "/reboot"},
};

static Form anyForm() {
    Form form;
    form["ssid"] = "outra-rede";
    form["beam_debounce_ms"] = "80";
    return form;
}

void test_cfg02_every_route_requires_login() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    for (const Route& route : API_PROTECTED) {
        const PortalResponse res =
            portal.handle(apiRequest(route.method, route.path, "", anyForm()), status());
        TEST_ASSERT_EQUAL_INT_MESSAGE(401, res.status, route.path);
        TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
        assertLacks(res.body, "rede-tirolesa");
    }
    // nenhuma outra rota lê ou grava: não há caminho que escape do login
    for (const Route& route : OLD_ROUTES) {
        const PortalResponse res =
            portal.handle(apiRequest(route.method, route.path, "", anyForm()), status());
        TEST_ASSERT_EQUAL_INT_MESSAGE(404, res.status, route.path);
        TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
        TEST_ASSERT_EQUAL_STRING("{}", res.body.c_str());
    }
    TEST_ASSERT_FALSE(store.present);  // nada foi gravado
}

void test_cfg03_wrong_user_or_password_is_401_without_config() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const char* wrong[][2] = {
        {"admin", "errada"},         {"outro", "segredo-portal"}, {"admin", ""},
        {"admin", "segredo-porta"},  {"Admin", "segredo-portal"},
    };
    for (const auto& pair : wrong) {
        const PortalResponse res = portal.handle(
            apiRequest("POST", "/api/login", "", credentials(pair[0], pair[1])), status());
        TEST_ASSERT_EQUAL_INT(401, res.status);
        TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
        TEST_ASSERT_EQUAL_STRING("", res.cookie.c_str());
        // o nome da placa vai para a tela de login (UI-04); nada além dele
        const char* secrets[] = {"rede-tirolesa", "10.0.0.42", "segredo", "20000", "2026-11-05"};
        for (const char* secret : secrets) assertLacks(res.body, secret);
    }
    TEST_ASSERT_FALSE(store.present);
}

void test_login_uses_the_config_in_use_until_next_boot() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form form;
    form["portal_password"] = "senha-novinha";
    TEST_ASSERT_EQUAL_INT(
        200, portal.handle(apiRequest("POST", "/api/params", cookie, form), status()).status);

    login(portal);  // a senha em uso continua valendo
    const PortalResponse withNew = portal.handle(
        apiRequest("POST", "/api/login", "", credentials("admin", "senha-novinha")), status());
    TEST_ASSERT_EQUAL_INT(401, withNew.status);
}

void test_cfg04_saving_wifi_stores_and_connects() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form form;
    form["ssid"] = "rede-nova";
    form["password"] = "senha-da-nova";
    const PortalResponse res =
        portal.handle(apiRequest("POST", "/api/wifi", cookie, form), status());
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
    const PortalResponse again =
        portal.handle(apiRequest("POST", "/api/wifi", cookie, form), status());
    TEST_ASSERT_EQUAL_STRING("senha-da-nova", again.wifiPassword.c_str());
}

void test_params_save_keeps_what_was_saved_before() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form wifi;
    wifi["ssid"] = "rede-nova";
    portal.handle(apiRequest("POST", "/api/wifi", cookie, wifi), status());

    Form params;
    params["beam_debounce_ms"] = "80";
    const PortalResponse res =
        portal.handle(apiRequest("POST", "/api/params", cookie, params), status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
    TEST_ASSERT_EQUAL_UINT32(80, store.stored.beamDebounceMs);
    TEST_ASSERT_EQUAL_STRING("rede-nova", store.stored.ssid);

    // o formulário volta com o valor gravado, não com o que está em uso
    const JsonDocument config =
        parse(portal.handle(apiRequest("GET", "/api/config", cookie), status()).body);
    assertText("80", config["values"]["beam_debounce_ms"]);
    assertText("rede-nova", config["values"]["ssid"]);
}

void test_rejected_save_shows_field_and_stores_nothing() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form form;
    form["device_id"] = "partida-02";
    form["group_window_ms"] = "1";
    PortalResponse res =
        portal.handle(apiRequest("POST", "/api/params", cookie, form), status());
    TEST_ASSERT_EQUAL_INT(400, res.status);
    assertText("group_window_ms", parse(res.body)["field"]);
    TEST_ASSERT_FALSE(store.present);

    Form wifi;
    wifi["ssid"] = "rede";
    wifi["password"] = "curta";
    res = portal.handle(apiRequest("POST", "/api/wifi", cookie, wifi), status());
    TEST_ASSERT_EQUAL_INT(400, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
    assertText("password", parse(res.body)["field"]);
    TEST_ASSERT_FALSE(store.present);
}

void test_store_failure_is_500_without_effect() {
    MemConfigStore store;
    store.failSave = true;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form form;
    form["ssid"] = "rede";
    const PortalResponse res =
        portal.handle(apiRequest("POST", "/api/wifi", cookie, form), status());
    TEST_ASSERT_EQUAL_INT(500, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
    TEST_ASSERT_EQUAL_INT(
        500, portal.handle(apiRequest("POST", "/api/params", cookie, form), status()).status);
}

void test_reboot_and_unknown_routes() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    const PortalResponse res =
        portal.handle(apiRequest("POST", "/api/reboot", cookie), status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::Reboot);

    const Route unknown[] = {{"GET", "/api/reboot"}, {"GET", "/naoexiste"}, {"POST", "/"}};
    for (const Route& route : unknown) {
        const PortalResponse r =
            portal.handle(apiRequest(route.method, route.path, cookie), status());
        TEST_ASSERT_EQUAL_INT(404, r.status);
        TEST_ASSERT_TRUE(r.effect == PortalEffect::None);
    }
}

void test_ui48_unknown_path_is_404() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    const std::string cookies[] = {"", cookie};
    const char* paths[] = {"/naoexiste", "/index.html", "/favicon.ico", "/api", "/api/"};
    for (const std::string& c : cookies) {
        for (const char* path : paths) {
            const PortalResponse res = portal.handle(apiRequest("GET", path, c), status());
            TEST_ASSERT_EQUAL_INT_MESSAGE(404, res.status, path);
            TEST_ASSERT_EQUAL_STRING("{}", res.body.c_str());
            TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
        }
    }
}

void test_cfg11_api_key_and_url_never_shown_or_accepted() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    store.save(defaults());
    const std::string cookie = login(portal);
    Form form;
    form["api_device_key"] = "token-injetado";
    form["API_DEVICE_KEY"] = "token-injetado";
    form["api_base_url"] = "https://invasor.invalid";
    form["API_BASE_URL"] = "https://invasor.invalid";
    const PortalResponse posted =
        portal.handle(apiRequest("POST", "/api/params", cookie, form), status());
    TEST_ASSERT_EQUAL_STRING("partida-01", store.stored.deviceId);
    TEST_ASSERT_EQUAL_UINT16(1, store.stored.networkId);
    TEST_ASSERT_EQUAL_UINT32(20000, store.stored.tripTimeoutMs);
    TEST_ASSERT_EQUAL_STRING("segredo-da-ap", store.stored.apPassword);
    TEST_ASSERT_EQUAL_STRING("segredo-wifi", store.stored.wifiPassword);
    TEST_ASSERT_EQUAL_STRING("segredo-portal", store.stored.portalPassword);
    TEST_ASSERT_EQUAL_UINT32(50, store.stored.beamDebounceMs);

    const std::string answers[] = {
        posted.body,
        portal.handle(apiRequest("GET", "/api/status", cookie), status()).body,
        portal.handle(apiRequest("GET", "/api/config", cookie), status()).body,
    };
    const char* forbidden[] = {"api_device_key", "api_base_url", "API_DEVICE_KEY",
                               "API_BASE_URL",   "token-injetado", "invasor"};
    for (const char* text : forbidden) {
        for (const std::string& body : answers) assertLacks(body, text);
    }
}

void test_cfg09_status_page_shows_network_ip_events_time_and_queue() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    PortalStatus s = status();
    s.events.push_back("boot: reason=1");
    s.events.push_back("orphan arrival");
    const JsonDocument doc = get(portal, "/api/status", s);
    assertText("rede-tirolesa", doc["network"]);
    assertText("10.0.0.42", doc["ip"]);
    TEST_ASSERT_EQUAL_INT(2, doc["events"].size());
    assertText("orphan arrival", doc["events"][0]);
    assertText("boot: reason=1", doc["events"][1]);
    assertText("2026-11-05T14:00:00-03:00", doc["time"]);
    assertNumber(37, doc["queue"]);
}

void test_arrival_page_has_no_time_queue_or_reader_power() {
    MemConfigStore store;
    Portal portal(store, defaults(), false, fakeRandom);
    const JsonDocument doc = get(portal, "/api/status", status());
    assertBool(false, doc["departure"]);
    TEST_ASSERT_TRUE(doc["time"].isNull());
    TEST_ASSERT_TRUE(doc["queue"].isNull());
    const JsonDocument config = get(portal, "/api/config", status());
    TEST_ASSERT_TRUE(config["values"]["rfid_tx_power_dbm"].isNull());
}

// Quem escapa o texto agora é a interface (UI-46); a placa o entrega intacto.
void test_user_text_is_html_escaped_and_passwords_are_never_shown() {
    MemConfigStore store;
    DeviceConfig saved = defaults();
    strcpy(saved.ssid, "<b>\"rede\"&'");
    strcpy(saved.portalUser, "a<d>min");
    store.save(saved);
    Portal portal(store, defaults(), true, fakeRandom);
    PortalStatus s = status();
    s.network = "<b>\"rede\"&'";
    s.events.push_back("<script>");
    strcpy(s.config.deviceId, "<i>");
    const JsonDocument doc = get(portal, "/api/status", s);
    assertText("<b>\"rede\"&'", doc["network"]);
    assertText("<script>", doc["events"][0]);
    assertText("<i>", doc["device"]);
    const JsonDocument config = get(portal, "/api/config", s);
    assertText("<b>\"rede\"&'", config["values"]["ssid"]);
    assertText("a<d>min", config["values"]["portal_user"]);

    const std::string cookie = login(portal);
    assertLacks(portal.handle(apiRequest("GET", "/api/status", cookie), s).body, "segredo");
    assertLacks(portal.handle(apiRequest("GET", "/api/config", cookie), s).body, "segredo");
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
    Portal portal(store, defaults(), true, fakeRandom);
    PortalStatus s = status();
    s.tripsWithTag = 12;
    s.tripsWithoutTag = 3;
    const JsonDocument doc = get(portal, "/api/status", s);
    assertNumber(12, doc["tagged"]);
    assertNumber(3, doc["untagged"]);
    Portal arrival(store, defaults(), false, fakeRandom);
    const JsonDocument other = get(arrival, "/api/status", s);
    TEST_ASSERT_TRUE(other["tagged"].isNull());
    TEST_ASSERT_TRUE(other["untagged"].isNull());
}

void test_hb04_page_lists_absences_newest_first() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    PortalStatus s = status();
    s.absences.push_back(absence("2026-12-18 10:00:00", "em andamento", "1 h 2 min 5 s",
                                 "API respondeu 503"));
    s.absences.push_back(absence("2026-12-17 08:00:00", "2026-12-17 08:10:00", "10 min 0 s",
                                 "sem Wi-Fi"));
    s.absences.push_back(absence("sem hora", "sem hora", "45 s", "sem resposta da API"));
    const JsonDocument doc = get(portal, "/api/status", s);
    const char* expected[][4] = {
        {"2026-12-18 10:00:00", "em andamento", "1 h 2 min 5 s", "API respondeu 503"},
        {"2026-12-17 08:00:00", "2026-12-17 08:10:00", "10 min 0 s", "sem Wi-Fi"},
        {"sem hora", "sem hora", "45 s", "sem resposta da API"},
    };
    TEST_ASSERT_EQUAL_INT(3, doc["absences"].size());
    for (int i = 0; i < 3; ++i) {
        const JsonVariantConst row = doc["absences"][i];
        assertText(expected[i][0], row["start"]);
        assertText(expected[i][1], row["end"]);
        assertText(expected[i][2], row["duration"]);
        assertText(expected[i][3], row["reason"]);
        assertBool(i == 0, row["open"]);
    }
}

// A frase `Nenhuma ausência registrada` é da interface, para a lista vazia (UI-36).
void test_hb06_empty_list_message_only_on_departure() {
    MemConfigStore store;
    Portal departure(store, defaults(), true, fakeRandom);
    const JsonDocument doc = get(departure, "/api/status", status());
    TEST_ASSERT_TRUE(doc["absences"].is<JsonArrayConst>());
    TEST_ASSERT_EQUAL_INT(0, doc["absences"].size());
    Portal arrival(store, defaults(), false, fakeRandom);
    TEST_ASSERT_TRUE(get(arrival, "/api/status", status())["absences"].isNull());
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
    Portal portal(store, defaults(), true, fakeRandom);
    PortalStatus s = status();
    s.measurements = fullMeasurements();
    const JsonDocument doc = get(portal, "/api/status", s);
    assertNumber(31400, doc["lastTripMs"]);
    TEST_ASSERT_EQUAL_INT(2, doc["cuts"].size());
    assertNumber(420, doc["cuts"][0]["ms"]);
    assertBool(true, doc["cuts"][0]["counted"]);
    assertNumber(12, doc["cuts"][1]["ms"]);
    assertBool(false, doc["cuts"][1]["counted"]);
    TEST_ASSERT_EQUAL_INT(2, doc["tags"].size());
    assertText("E280689400004012345678", doc["tags"][0]["epc"]);
    assertNumber(3, doc["tags"][0]["ageS"]);
    assertText("E280689400004099999999", doc["tags"][1]["epc"]);
    assertNumber(20, doc["tags"][1]["ageS"]);
    assertBool(true, doc["reader"]);
    assertNumber(-87, doc["signal"]["dbm"]);
    assertNumber(6, doc["signal"]["ageS"]);
    s.measurements.readerResponding = false;
    assertBool(false, get(portal, "/api/status", s)["reader"]);
}

// `sem medição` é da interface, para o que chega nulo ou vazio (UI-20).
void test_cal06_missing_measurements_and_arrival_page() {
    MemConfigStore store;
    Portal departure(store, defaults(), true, fakeRandom);
    const JsonDocument empty = get(departure, "/api/status", status());
    TEST_ASSERT_TRUE(empty["lastTripMs"].isNull());
    TEST_ASSERT_TRUE(empty["cuts"].is<JsonArrayConst>());
    TEST_ASSERT_EQUAL_INT(0, empty["cuts"].size());
    TEST_ASSERT_TRUE(empty["tags"].is<JsonArrayConst>());
    TEST_ASSERT_EQUAL_INT(0, empty["tags"].size());
    TEST_ASSERT_TRUE(empty["signal"].isNull());

    Portal arrival(store, defaults(), false, fakeRandom);
    PortalStatus s = status();
    s.measurements = fullMeasurements();
    const std::string cookie = login(arrival);
    const std::string body = arrival.handle(apiRequest("GET", "/api/status", cookie), s).body;
    const JsonDocument doc = parse(body);
    assertNumber(420, doc["cuts"][0]["ms"]);
    assertNumber(-87, doc["signal"]["dbm"]);
    assertNumber(6, doc["signal"]["ageS"]);
    assertLacks(body, "lastTripMs");
    assertLacks(body, "tags");
    assertLacks(body, "E280689400004012345678");
    assertLacks(body, "reader");
    const JsonDocument none = get(arrival, "/api/status", status());
    TEST_ASSERT_EQUAL_INT(0, none["cuts"].size());
    TEST_ASSERT_TRUE(none["signal"].isNull());
}

void test_cfg15_tag_window_field_only_on_departure() {
    MemConfigStore store;
    DeviceConfig saved = defaults();
    saved.rfidWindowMs = 3500;
    store.save(saved);
    Portal departure(store, defaults(), true, fakeRandom);
    assertText("3500", get(departure, "/api/config", status())["values"]["rfid_window_ms"]);
    Portal arrival(store, defaults(), false, fakeRandom);
    TEST_ASSERT_TRUE(get(arrival, "/api/config", status())["values"]["rfid_window_ms"].isNull());
}

void test_ui02_login_opens_a_session() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    g_seed = 0xaa;
    const PortalResponse res = portal.handle(
        apiRequest("POST", "/api/login", "", credentials("admin", "segredo-portal")), status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    TEST_ASSERT_EQUAL_STRING(
        "session=abababababababababababababababab; Path=/; HttpOnly; SameSite=Strict",
        res.cookie.c_str());
    const std::string cookie = "tema=escuro; session=abababababababababababababababab; x=1";
    TEST_ASSERT_EQUAL_INT(
        200, portal.handle(apiRequest("GET", "/api/status", cookie), status()).status);
    TEST_ASSERT_EQUAL_INT(
        200, portal.handle(apiRequest("GET", "/api/config", cookie), status()).status);
    // um cookie de outro nome não vale
    TEST_ASSERT_EQUAL_INT(
        401, portal
                 .handle(apiRequest("GET", "/api/status",
                                    "xsession=abababababababababababababababab"),
                         status())
                 .status);
}

void test_ui03_wrong_login_is_401_without_session() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const char* wrong[][2] = {
        {"admin", "errada"},         {"outro", "segredo-portal"}, {"admin", ""},
        {"admin", "segredo-porta"},  {"Admin", "segredo-portal"}, {"", ""},
    };
    for (const auto& pair : wrong) {
        const PortalResponse res = portal.handle(
            apiRequest("POST", "/api/login", "", credentials(pair[0], pair[1])), status());
        TEST_ASSERT_EQUAL_INT(401, res.status);
        TEST_ASSERT_EQUAL_STRING("{\"device\":\"partida-01\"}", res.body.c_str());
        TEST_ASSERT_EQUAL_STRING("", res.cookie.c_str());
    }
    TEST_ASSERT_EQUAL_INT(
        401, portal.handle(apiRequest("POST", "/api/login", ""), status()).status);
    // um login errado não derruba o acesso aberto
    const std::string cookie = login(portal);
    portal.handle(apiRequest("POST", "/api/login", "", credentials("admin", "errada")), status());
    TEST_ASSERT_EQUAL_INT(
        200, portal.handle(apiRequest("GET", "/api/status", cookie), status()).status);
}

void test_ui04_api_without_session_returns_only_the_device_name() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookies[] = {"", "session=", "session=00000000000000000000000000000000"};
    for (const std::string& cookie : cookies) {
        for (const Route& route : API_PROTECTED) {
            const PortalResponse res =
                portal.handle(apiRequest(route.method, route.path, cookie, anyForm()), status());
            TEST_ASSERT_EQUAL_INT_MESSAGE(401, res.status, route.path);
            TEST_ASSERT_EQUAL_STRING("{\"device\":\"partida-01\"}", res.body.c_str());
            TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
        }
    }
    TEST_ASSERT_FALSE(store.present);
}

void test_ui05_logout_ends_only_that_session() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string old = login(portal);
    const std::string current = login(portal);
    // Sair com um acesso que já acabou não encerra o atual
    TEST_ASSERT_EQUAL_INT(401,
                          portal.handle(apiRequest("POST", "/api/logout", old), status()).status);
    TEST_ASSERT_EQUAL_INT(
        200, portal.handle(apiRequest("GET", "/api/status", current), status()).status);
    TEST_ASSERT_EQUAL_INT(
        200, portal.handle(apiRequest("POST", "/api/logout", current), status()).status);
    TEST_ASSERT_EQUAL_INT(
        401, portal.handle(apiRequest("GET", "/api/status", current), status()).status);
}

void test_ui06_requests_renew_the_session_and_idle_ends_it() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal, 100);
    const auto at = [&](uint32_t nowMs) {
        return portal.handle(apiRequest("GET", "/api/status", cookie, Form(), nowMs), status())
            .status;
    };
    TEST_ASSERT_EQUAL_INT(200, at(100 + 1799999));
    TEST_ASSERT_EQUAL_INT(200, at(100 + 1799999 + 1799999));
    TEST_ASSERT_EQUAL_INT(401, at(100 + 1799999 + 1799999 + 1800000));

    const std::string other = login(portal, 100);
    portal.expireSessions(100 + 1800000);
    TEST_ASSERT_EQUAL_INT(
        401,
        portal.handle(apiRequest("GET", "/api/status", other, Form(), 101), status()).status);
}

void test_ui24_rejected_field_is_named_and_nothing_is_saved() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form form;
    form["device_id"] = "partida-02";
    form["group_window_ms"] = "1";
    PortalResponse res =
        portal.handle(apiRequest("POST", "/api/params", cookie, form), status());
    TEST_ASSERT_EQUAL_INT(400, res.status);
    TEST_ASSERT_EQUAL_STRING("{\"field\":\"group_window_ms\"}", res.body.c_str());

    Form wifi;
    wifi["ssid"] = "rede";
    wifi["password"] = "curta";
    res = portal.handle(apiRequest("POST", "/api/wifi", cookie, wifi), status());
    TEST_ASSERT_EQUAL_INT(400, res.status);
    TEST_ASSERT_EQUAL_STRING("{\"field\":\"password\"}", res.body.c_str());
    TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
    TEST_ASSERT_FALSE(store.present);
}

void test_ui25_store_failure_is_500() {
    MemConfigStore store;
    store.failSave = true;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form form;
    form["ssid"] = "rede";
    form["beam_debounce_ms"] = "80";
    const char* paths[] = {"/api/wifi", "/api/params"};
    for (const char* path : paths) {
        const PortalResponse res =
            portal.handle(apiRequest("POST", path, cookie, form), status());
        TEST_ASSERT_EQUAL_INT_MESSAGE(500, res.status, path);
        TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
    }
}

void test_ui27_route_counts_reader_settings() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form params;
    params["rfid_window_ms"] = "3000";
    TEST_ASSERT_EQUAL_INT(
        200, portal.handle(apiRequest("POST", "/api/params", cookie, params), status()).status);
    assertHas(portal.handle(apiRequest("GET", "/api/status", cookie), status()).body,
              "\"restartNeeded\":true");
}

void test_form_body_is_decoded() {
    Form form = parseForm("ssid=Rede+do+Caf%C3%A9&password=a%26b%3Dc%2B%25&vazio=&solto&x=%zz%4");
    TEST_ASSERT_EQUAL_UINT32(5, form.size());
    TEST_ASSERT_EQUAL_STRING("Rede do Caf\xC3\xA9", form["ssid"].c_str());
    TEST_ASSERT_EQUAL_STRING("a&b=c+%", form["password"].c_str());
    TEST_ASSERT_EQUAL_STRING("", form["vazio"].c_str());
    TEST_ASSERT_EQUAL_STRING("", form["solto"].c_str());
    TEST_ASSERT_EQUAL_STRING("%zz%4", form["x"].c_str());
    TEST_ASSERT_EQUAL_UINT32(0, parseForm("").size());
}

void test_api_saves_and_reports_the_restart() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const std::string cookie = login(portal);
    Form wifi;
    wifi["ssid"] = "rede-nova";
    wifi["password"] = "senha-da-nova";
    const PortalResponse connected =
        portal.handle(apiRequest("POST", "/api/wifi", cookie, wifi), status());
    TEST_ASSERT_EQUAL_INT(200, connected.status);
    TEST_ASSERT_TRUE(connected.effect == PortalEffect::ConnectWifi);
    TEST_ASSERT_EQUAL_STRING("rede-nova", connected.ssid.c_str());
    TEST_ASSERT_EQUAL_STRING("senha-da-nova", connected.wifiPassword.c_str());
    TEST_ASSERT_EQUAL_STRING("rede-nova", store.stored.ssid);
    assertHas(portal.handle(apiRequest("GET", "/api/status", cookie), status()).body,
              "\"restartNeeded\":false");

    Form params;
    params["beam_debounce_ms"] = "80";
    const PortalResponse saved =
        portal.handle(apiRequest("POST", "/api/params", cookie, params), status());
    TEST_ASSERT_EQUAL_INT(200, saved.status);
    TEST_ASSERT_TRUE(saved.effect == PortalEffect::None);
    TEST_ASSERT_EQUAL_UINT32(80, store.stored.beamDebounceMs);
    TEST_ASSERT_EQUAL_STRING("rede-nova", store.stored.ssid);
    assertHas(portal.handle(apiRequest("GET", "/api/status", cookie), status()).body,
              "\"restartNeeded\":true");
    const std::string config =
        portal.handle(apiRequest("GET", "/api/config", cookie), status()).body;
    assertHas(config, "\"restartNeeded\":true");
    assertHas(config, "\"beam_debounce_ms\":\"80\"");
}

void test_ui29_reboot_route_restarts() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    TEST_ASSERT_TRUE(portal.handle(apiRequest("POST", "/api/reboot", ""), status()).effect ==
                     PortalEffect::None);
    const std::string cookie = login(portal);
    const PortalResponse res =
        portal.handle(apiRequest("POST", "/api/reboot", cookie), status());
    TEST_ASSERT_EQUAL_INT(200, res.status);
    TEST_ASSERT_TRUE(res.effect == PortalEffect::Reboot);
}

void test_ui21_access_is_known_before_the_status_is_built() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    TEST_ASSERT_FALSE(portal.hasAccess(apiRequest("GET", "/api/status", "")));
    const std::string cookie = login(portal);
    TEST_ASSERT_FALSE(portal.hasAccess(apiRequest("GET", "/api/status", "session=outro")));
    // perguntar conta como request: o prazo recomeça, como no próprio handle
    TEST_ASSERT_TRUE(portal.hasAccess(apiRequest("GET", "/api/status", cookie, Form(), 1799999)));
    TEST_ASSERT_TRUE(portal.hasAccess(apiRequest("GET", "/api/status", cookie, Form(), 3599998)));
    TEST_ASSERT_FALSE(portal.hasAccess(apiRequest("GET", "/api/status", cookie, Form(), 5399998)));
}

void test_unknown_api_routes_are_404() {
    MemConfigStore store;
    Portal portal(store, defaults(), true, fakeRandom);
    const Route unknown[] = {{"GET", "/api/naoexiste"}, {"GET", "/api/login"},
                             {"GET", "/api/reboot"},    {"POST", "/api/status"}};
    const std::string cookie = login(portal);
    const std::string cookies[] = {"", cookie};
    for (const std::string& c : cookies) {
        for (const Route& route : unknown) {
            const PortalResponse res =
                portal.handle(apiRequest(route.method, route.path, c), status());
            TEST_ASSERT_EQUAL_INT_MESSAGE(404, res.status, route.path);
            TEST_ASSERT_TRUE(res.effect == PortalEffect::None);
        }
    }
}

void test_ui34_no_answer_has_passwords_or_api_settings() {
    MemConfigStore store;
    store.save(defaults());
    Portal portal(store, defaults(), true, fakeRandom);
    PortalStatus s = status();
    s.measurements = fullMeasurements();
    const std::string cookie = login(portal);
    Form form;
    form["ssid"] = "rede-nova";
    form["password"] = "segredo-novo";
    form["portal_password"] = "segredo-novo";
    form["ap_password"] = "segredo-novo";
    form["api_device_key"] = "segredo-token";
    form["api_base_url"] = "https://segredo.invalid";
    const Route routes[] = {
        {"POST", "/api/wifi"},   {"POST", "/api/params"}, {"GET", "/api/status"},
        {"GET", "/api/config"},  {"GET", "/api/nada"},    {"POST", "/api/reboot"},
        {"POST", "/api/logout"}, {"GET", "/api/status"},
    };
    const char* forbidden[] = {"segredo", "api_", "API_"};
    for (const Route& route : routes) {
        const PortalResponse res =
            portal.handle(apiRequest(route.method, route.path, cookie, form), s);
        for (const char* text : forbidden) {
            assertLacks(res.body, text);
            assertLacks(res.cookie, text);
        }
    }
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
    RUN(test_ui48_unknown_path_is_404);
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
    RUN(test_ui02_login_opens_a_session);
    RUN(test_ui03_wrong_login_is_401_without_session);
    RUN(test_ui04_api_without_session_returns_only_the_device_name);
    RUN(test_ui05_logout_ends_only_that_session);
    RUN(test_ui06_requests_renew_the_session_and_idle_ends_it);
    RUN(test_ui24_rejected_field_is_named_and_nothing_is_saved);
    RUN(test_ui25_store_failure_is_500);
    RUN(test_api_saves_and_reports_the_restart);
    RUN(test_ui29_reboot_route_restarts);
    RUN(test_form_body_is_decoded);
    RUN(test_ui27_route_counts_reader_settings);
    RUN(test_ui21_access_is_known_before_the_status_is_built);
    RUN(test_unknown_api_routes_are_404);
    RUN(test_ui34_no_answer_has_passwords_or_api_settings);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
