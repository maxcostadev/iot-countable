#include <string.h>
#include <unity.h>

#include "wifi_supervisor.h"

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

static void assertCommand(WifiSupervisor& wifi, uint32_t nowMs, bool connected,
                          WifiCommand expected) {
    TEST_ASSERT_EQUAL_INT_MESSAGE(static_cast<int>(expected),
                                  static_cast<int>(wifi.tick(nowMs, connected)), "comando");
}

void test_cfg12_gives_up_after_30s_and_retries_every_5min() {
    WifiSupervisor wifi;
    wifi.setCredentials("rede", "senha-da-rede", 1000);
    assertCommand(wifi, 1000, false, WifiCommand::Connect);
    assertCommand(wifi, 30999, false, WifiCommand::None);
    assertCommand(wifi, 31000, false, WifiCommand::Disconnect);  // 30 s sem conexão
    TEST_ASSERT_TRUE(wifi.apEnabled());
    assertCommand(wifi, 330999, false, WifiCommand::None);
    assertCommand(wifi, 331000, false, WifiCommand::Connect);  // 5 min depois
    assertCommand(wifi, 361000, false, WifiCommand::Disconnect);
    assertCommand(wifi, 661000, false, WifiCommand::Connect);
    TEST_ASSERT_TRUE(wifi.apEnabled());
}

void test_cfg01_access_point_stays_on_while_connected() {
    WifiSupervisor wifi;
    TEST_ASSERT_TRUE(wifi.apEnabled());
    wifi.setCredentials("rede", "senha-da-rede", 0);
    assertCommand(wifi, 0, false, WifiCommand::Connect);
    TEST_ASSERT_TRUE(wifi.apEnabled());
    assertCommand(wifi, 2000, true, WifiCommand::None);
    TEST_ASSERT_TRUE(wifi.apEnabled());
    assertCommand(wifi, 3600000, true, WifiCommand::None);
    TEST_ASSERT_TRUE(wifi.apEnabled());
}

void test_without_network_configured_nothing_happens() {
    WifiSupervisor wifi;
    assertCommand(wifi, 0, false, WifiCommand::None);
    wifi.setCredentials("", "", 10);
    assertCommand(wifi, 400000, false, WifiCommand::None);
    TEST_ASSERT_TRUE(wifi.apEnabled());
}

void test_cfg04_new_credentials_connect_at_once() {
    WifiSupervisor wifi;
    wifi.setCredentials("rede", "senha-da-rede", 0);
    assertCommand(wifi, 0, false, WifiCommand::Connect);
    assertCommand(wifi, 30000, false, WifiCommand::Disconnect);
    wifi.setCredentials("rede-nova", "outra-senha", 40000);  // no meio da espera
    TEST_ASSERT_EQUAL_STRING("rede-nova", wifi.ssid());
    TEST_ASSERT_EQUAL_STRING("outra-senha", wifi.password());
    assertCommand(wifi, 40000, false, WifiCommand::Connect);
    assertCommand(wifi, 41000, true, WifiCommand::None);
    wifi.setCredentials("terceira", "", 50000);  // já conectado
    assertCommand(wifi, 50000, true, WifiCommand::Connect);
}

void test_lost_connection_reconnects_at_once() {
    WifiSupervisor wifi;
    wifi.setCredentials("rede", "senha-da-rede", 0);
    assertCommand(wifi, 0, false, WifiCommand::Connect);
    assertCommand(wifi, 1000, true, WifiCommand::None);
    assertCommand(wifi, 900000, false, WifiCommand::Connect);
    assertCommand(wifi, 929999, false, WifiCommand::None);
    assertCommand(wifi, 930000, false, WifiCommand::Disconnect);
}

void test_connection_during_the_wait_is_kept() {
    WifiSupervisor wifi;
    wifi.setCredentials("rede", "senha-da-rede", 0);
    assertCommand(wifi, 0, false, WifiCommand::Connect);
    assertCommand(wifi, 30000, false, WifiCommand::Disconnect);
    assertCommand(wifi, 40000, true, WifiCommand::None);
    assertCommand(wifi, 330000, true, WifiCommand::None);
}

void test_edge01_requested_reset_is_followed_by_connect() {
    WifiSupervisor wifi;
    wifi.setCredentials("rede", "senha-da-rede", 0);
    assertCommand(wifi, 0, false, WifiCommand::Connect);
    assertCommand(wifi, 1000, true, WifiCommand::None);
    wifi.requestReset();
    assertCommand(wifi, 2000, true, WifiCommand::Reset);
    assertCommand(wifi, 2100, false, WifiCommand::Connect);
    assertCommand(wifi, 3000, true, WifiCommand::None);
    assertCommand(wifi, 4000, true, WifiCommand::None);  // o pedido vale uma vez
}

void test_edge02_attempt_and_retry_across_millis_rollover() {
    WifiSupervisor wifi;
    const uint32_t start = 0xFFFFF000u;
    wifi.setCredentials("rede", "senha-da-rede", start);
    assertCommand(wifi, start, false, WifiCommand::Connect);
    assertCommand(wifi, start + 29999u, false, WifiCommand::None);
    assertCommand(wifi, start + 30000u, false, WifiCommand::Disconnect);
    assertCommand(wifi, start + 329999u, false, WifiCommand::None);
    assertCommand(wifi, start + 330000u, false, WifiCommand::Connect);
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_cfg12_gives_up_after_30s_and_retries_every_5min);
    RUN(test_cfg01_access_point_stays_on_while_connected);
    RUN(test_without_network_configured_nothing_happens);
    RUN(test_cfg04_new_credentials_connect_at_once);
    RUN(test_lost_connection_reconnects_at_once);
    RUN(test_connection_during_the_wait_is_kept);
    RUN(test_edge01_requested_reset_is_followed_by_connect);
    RUN(test_edge02_attempt_and_retry_across_millis_rollover);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
