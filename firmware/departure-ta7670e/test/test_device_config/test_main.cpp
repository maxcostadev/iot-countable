#include <string.h>
#include <unity.h>

#include <string>

#include "device_config.h"
#include "mem_config_store.h"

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
    strcpy(c.portalPassword, "senha-do-portal");
    strcpy(c.apPassword, "senha-da-rede");
    return c;
}

static Form one(const char* name, const std::string& value) {
    Form form;
    form[name] = value;
    return form;
}

static void assertAccepted(const char* name, const std::string& value) {
    const ApplyResult r = applyParams(one(name, value), defaults(), true);
    TEST_ASSERT_TRUE_MESSAGE(r.ok, (std::string(name) + "=" + value).c_str());
}

static void assertRejected(const char* name, const std::string& value) {
    const ApplyResult r = applyParams(one(name, value), defaults(), true);
    TEST_ASSERT_FALSE_MESSAGE(r.ok, (std::string(name) + "=" + value).c_str());
    TEST_ASSERT_EQUAL_STRING(name, r.field);
}

void test_cfg05_saved_params_apply_on_next_load() {
    MemConfigStore store;
    const DeviceConfig inUse = loadConfig(store, defaults());
    TEST_ASSERT_EQUAL_STRING("partida-01", inUse.deviceId);
    TEST_ASSERT_EQUAL_UINT32(50, inUse.beamDebounceMs);

    Form form;
    form["device_id"] = "partida-02";
    form["network_id"] = "7";
    form["trip_timeout_ms"] = "30000";
    form["group_window_ms"] = "4000";
    form["beam_debounce_ms"] = "80";
    form["rfid_tx_power_dbm"] = "20";
    const ApplyResult r = applyParams(form, loadConfig(store, defaults()), true);
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_TRUE(store.save(r.next));

    // a configuração em uso não muda
    TEST_ASSERT_EQUAL_STRING("partida-01", inUse.deviceId);
    TEST_ASSERT_EQUAL_UINT32(50, inUse.beamDebounceMs);

    const DeviceConfig next = loadConfig(store, defaults());
    TEST_ASSERT_EQUAL_STRING("partida-02", next.deviceId);
    TEST_ASSERT_EQUAL_UINT16(7, next.networkId);
    TEST_ASSERT_EQUAL_UINT32(30000, next.tripTimeoutMs);
    TEST_ASSERT_EQUAL_UINT32(4000, next.groupWindowMs);
    TEST_ASSERT_EQUAL_UINT32(80, next.beamDebounceMs);
    TEST_ASSERT_EQUAL_UINT8(20, next.rfidTxPowerDbm);
}

void test_cfg06_out_of_range_rejects_whole_save_and_names_field() {
    Form form;
    form["device_id"] = "partida-02";     // válido
    form["beam_debounce_ms"] = "501";     // fora da faixa
    form["trip_timeout_ms"] = "30000";    // válido
    const ApplyResult r = applyParams(form, defaults(), true);
    TEST_ASSERT_FALSE(r.ok);
    TEST_ASSERT_EQUAL_STRING("beam_debounce_ms", r.field);
    // nada do formulário é aproveitado
    TEST_ASSERT_EQUAL_STRING("partida-01", r.next.deviceId);
    TEST_ASSERT_EQUAL_UINT32(20000, r.next.tripTimeoutMs);
    TEST_ASSERT_EQUAL_UINT32(50, r.next.beamDebounceMs);
}

void test_numeric_ranges_at_both_limits() {
    struct Range {
        const char* name;
        const char* min;
        const char* max;
        const char* below;
        const char* above;
    };
    const Range ranges[] = {
        {"beam_debounce_ms", "5", "500", "4", "501"},
        {"trip_timeout_ms", "5000", "600000", "4999", "600001"},
        {"group_window_ms", "500", "10000", "499", "10001"},
        {"network_id", "1", "65535", "0", "65536"},
        {"rfid_tx_power_dbm", "15", "26", "14", "27"},
    };
    for (const Range& range : ranges) {
        assertAccepted(range.name, range.min);
        assertAccepted(range.name, range.max);
        assertRejected(range.name, range.below);
        assertRejected(range.name, range.above);
    }
}

void test_non_numeric_values_are_rejected() {
    const char* bad[] = {"", "abc", "50ms", "-50", " 50", "5.5", "4294967346"};
    for (const char* value : bad) assertRejected("beam_debounce_ms", value);
}

void test_device_id_length_and_characters() {
    assertAccepted("device_id", "a");
    assertAccepted("device_id", "az09-" + std::string(19, 'x'));  // 24
    assertRejected("device_id", "");
    assertRejected("device_id", std::string(25, 'x'));
    assertRejected("device_id", "Partida");
    assertRejected("device_id", "partida 01");
    assertRejected("device_id", "partida_01");
}

void test_password_and_user_lengths() {
    const char* passwords[] = {"portal_password", "ap_password"};
    for (const char* name : passwords) {
        assertAccepted(name, std::string(8, 'p'));
        assertAccepted(name, std::string(63, 'p'));
        assertRejected(name, std::string(7, 'p'));
        assertRejected(name, std::string(64, 'p'));
    }
    assertAccepted("portal_user", "a");
    assertAccepted("portal_user", std::string(32, 'u'));
    assertRejected("portal_user", "");
    assertRejected("portal_user", std::string(33, 'u'));
    assertRejected("portal_user", std::string("ad\0min", 6));
}

void test_portal_user_with_colon_is_rejected() {
    // HTTP Basic separa usuário e senha no primeiro ':'; o login nunca passaria.
    const DeviceConfig saved = defaults();
    const ApplyResult r = applyParams(Form{{"portal_user", "ope:rador"}}, saved, true);
    TEST_ASSERT_FALSE(r.ok);
    TEST_ASSERT_EQUAL_STRING("portal_user", r.field);
    TEST_ASSERT_EQUAL_STRING("admin", r.next.portalUser);
}

void test_blank_password_keeps_the_current_one() {
    Form form;
    form["portal_password"] = "";
    form["ap_password"] = "";
    const ApplyResult r = applyParams(form, defaults(), true);
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL_STRING("senha-do-portal", r.next.portalPassword);
    TEST_ASSERT_EQUAL_STRING("senha-da-rede", r.next.apPassword);
}

void test_rfid_power_is_ignored_without_reader() {
    const ApplyResult r = applyParams(one("rfid_tx_power_dbm", "99"), defaults(), false);
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL_UINT8(26, r.next.rfidTxPowerDbm);
}

void test_cfg15_tag_window_range_only_on_departure() {
    assertAccepted("rfid_window_ms", "500");
    assertAccepted("rfid_window_ms", "5000");
    assertRejected("rfid_window_ms", "499");
    assertRejected("rfid_window_ms", "5001");
    const ApplyResult saved = applyParams(one("rfid_window_ms", "3500"), defaults(), true);
    TEST_ASSERT_TRUE(saved.ok);
    TEST_ASSERT_EQUAL_UINT32(3500, saved.next.rfidWindowMs);
    // a chegada não tem leitor: ignora o campo, mesmo fora da faixa
    const ApplyResult arrival = applyParams(one("rfid_window_ms", "99"), defaults(), false);
    TEST_ASSERT_TRUE(arrival.ok);
    TEST_ASSERT_EQUAL_UINT32(2000, arrival.next.rfidWindowMs);
}

void test_wifi_ssid_and_password_lengths() {
    Form form;
    form["ssid"] = std::string(32, 's');
    form["password"] = std::string(63, 'p');
    ApplyResult r = applyWifi(form, defaults());
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL_STRING(std::string(32, 's').c_str(), r.next.ssid);
    TEST_ASSERT_EQUAL_STRING(std::string(63, 'p').c_str(), r.next.wifiPassword);

    form["ssid"] = "s";
    form["password"] = std::string(8, 'p');
    TEST_ASSERT_TRUE(applyWifi(form, defaults()).ok);

    const std::string badSsids[] = {"", std::string(33, 's')};
    for (const std::string& ssid : badSsids) {
        form["ssid"] = ssid;
        r = applyWifi(form, defaults());
        TEST_ASSERT_FALSE(r.ok);
        TEST_ASSERT_EQUAL_STRING("ssid", r.field);
        TEST_ASSERT_EQUAL_STRING("", r.next.ssid);
    }
    r = applyWifi(Form(), defaults());
    TEST_ASSERT_FALSE(r.ok);
    TEST_ASSERT_EQUAL_STRING("ssid", r.field);

    form["ssid"] = "rede";
    const std::string badPasswords[] = {std::string(7, 'p'), std::string(64, 'p')};
    for (const std::string& password : badPasswords) {
        form["password"] = password;
        r = applyWifi(form, defaults());
        TEST_ASSERT_FALSE(r.ok);
        TEST_ASSERT_EQUAL_STRING("password", r.field);
        TEST_ASSERT_EQUAL_STRING("", r.next.ssid);
    }
}

void test_blank_wifi_password_keeps_the_current_one() {
    DeviceConfig saved = defaults();
    strcpy(saved.wifiPassword, "senha-atual");
    Form form;
    form["ssid"] = "rede";
    form["password"] = "";
    const ApplyResult r = applyWifi(form, saved);
    TEST_ASSERT_TRUE(r.ok);
    TEST_ASSERT_EQUAL_STRING("senha-atual", r.next.wifiPassword);
}

void test_cfg07_new_credentials_required_from_next_load() {
    MemConfigStore store;
    const DeviceConfig inUse = loadConfig(store, defaults());
    Form form;
    form["portal_user"] = "operador";
    form["portal_password"] = "nova-senha-portal";
    form["ap_password"] = "nova-senha-rede";
    const ApplyResult r = applyParams(form, inUse, true);
    TEST_ASSERT_TRUE(r.ok);
    store.save(r.next);

    TEST_ASSERT_EQUAL_STRING("admin", inUse.portalUser);
    TEST_ASSERT_EQUAL_STRING("senha-do-portal", inUse.portalPassword);
    TEST_ASSERT_EQUAL_STRING("senha-da-rede", inUse.apPassword);

    const DeviceConfig next = loadConfig(store, defaults());
    TEST_ASSERT_EQUAL_STRING("operador", next.portalUser);
    TEST_ASSERT_EQUAL_STRING("nova-senha-portal", next.portalPassword);
    TEST_ASSERT_EQUAL_STRING("nova-senha-rede", next.apPassword);
}

void test_cleared_store_loads_the_defaults() {
    MemConfigStore store;
    store.save(applyParams(one("beam_debounce_ms", "80"), defaults(), true).next);
    store.clear();
    TEST_ASSERT_EQUAL_UINT32(50, loadConfig(store, defaults()).beamDebounceMs);
}

struct Change {
    const char* field;
    const char* value;
};

void test_ui27_restart_needed_for_every_field_but_wifi() {
    TEST_ASSERT_FALSE(restartNeeded(defaults(), defaults(), true));
    TEST_ASSERT_FALSE(restartNeeded(defaults(), defaults(), false));

    const Change changes[] = {
        {"device_id", "partida-02"},          {"network_id", "2"},
        {"trip_timeout_ms", "30000"},         {"group_window_ms", "4000"},
        {"beam_debounce_ms", "80"},           {"portal_user", "operador"},
        {"portal_password", "outra-senha"},   {"ap_password", "outra-senha"},
    };
    for (const Change& change : changes) {
        const ApplyResult r = applyParams(one(change.field, change.value), defaults(), true);
        TEST_ASSERT_TRUE_MESSAGE(r.ok, change.field);
        TEST_ASSERT_TRUE_MESSAGE(restartNeeded(r.next, defaults(), true), change.field);
        TEST_ASSERT_TRUE_MESSAGE(restartNeeded(r.next, defaults(), false), change.field);
    }
    const Change reader[] = {{"rfid_tx_power_dbm", "20"}, {"rfid_window_ms", "3000"}};
    for (const Change& change : reader) {
        const ApplyResult r = applyParams(one(change.field, change.value), defaults(), true);
        TEST_ASSERT_TRUE_MESSAGE(restartNeeded(r.next, defaults(), true), change.field);
        TEST_ASSERT_FALSE_MESSAGE(restartNeeded(r.next, defaults(), false), change.field);
    }

    DeviceConfig saved = defaults();
    strcpy(saved.ssid, "outra-rede");
    strcpy(saved.wifiPassword, "outra-senha");
    TEST_ASSERT_FALSE(restartNeeded(saved, defaults(), true));
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_cfg05_saved_params_apply_on_next_load);
    RUN(test_cfg06_out_of_range_rejects_whole_save_and_names_field);
    RUN(test_numeric_ranges_at_both_limits);
    RUN(test_non_numeric_values_are_rejected);
    RUN(test_device_id_length_and_characters);
    RUN(test_password_and_user_lengths);
    RUN(test_portal_user_with_colon_is_rejected);
    RUN(test_blank_password_keeps_the_current_one);
    RUN(test_rfid_power_is_ignored_without_reader);
    RUN(test_cfg15_tag_window_range_only_on_departure);
    RUN(test_wifi_ssid_and_password_lengths);
    RUN(test_blank_wifi_password_keeps_the_current_one);
    RUN(test_cfg07_new_credentials_required_from_next_load);
    RUN(test_cleared_store_loads_the_defaults);
    RUN(test_ui27_restart_needed_for_every_field_but_wifi);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
