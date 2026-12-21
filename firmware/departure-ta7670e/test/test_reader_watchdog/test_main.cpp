#include <string.h>
#include <unity.h>

#include "event_log.h"
#include "reader_watchdog.h"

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

// Configura em `start`: os quatro comandos saem em start, +100, +200 e +300.
static void configure(ReaderWatchdog& dog, uint32_t start) {
    dog.start(start);
    TEST_ASSERT_TRUE(ReaderCommand::SetRegion == dog.poll(start));
    TEST_ASSERT_TRUE(ReaderCommand::SetChannels == dog.poll(start + 100));
    TEST_ASSERT_TRUE(ReaderCommand::SetPower == dog.poll(start + 200));
    TEST_ASSERT_TRUE(ReaderCommand::MultiPoll == dog.poll(start + 300));
}

void test_rfid07_boot_sends_region_power_then_multipoll_spaced() {
    EventLog log;
    ReaderWatchdog dog(log);
    dog.start(1000);
    TEST_ASSERT_TRUE(ReaderCommand::SetRegion == dog.poll(1000));
    TEST_ASSERT_TRUE(ReaderCommand::None == dog.poll(1099));
    TEST_ASSERT_TRUE(ReaderCommand::SetChannels == dog.poll(1100));
    TEST_ASSERT_TRUE(ReaderCommand::None == dog.poll(1199));
    TEST_ASSERT_TRUE(ReaderCommand::SetPower == dog.poll(1200));
    TEST_ASSERT_TRUE(ReaderCommand::None == dog.poll(1299));
    TEST_ASSERT_TRUE(ReaderCommand::MultiPoll == dog.poll(1300));
    TEST_ASSERT_TRUE(ReaderCommand::None == dog.poll(1400));
}

// Roda o loop a cada 10 ms até a primeira leitura contínua e confere a ordem até ela.
static void assertChannelsBeforeInventory(ReaderWatchdog& dog, uint32_t fromMs) {
    bool region = false;
    bool channels = false;
    for (uint32_t now = fromMs; now < fromMs + 1000; now += 10) {
        const ReaderCommand command = dog.poll(now);
        if (command == ReaderCommand::SetRegion) region = true;
        if (command == ReaderCommand::SetChannels) {
            TEST_ASSERT_TRUE(region);  // trocar a região depois poderia refazer a lista
            channels = true;
        }
        if (command == ReaderCommand::MultiPoll) {
            TEST_ASSERT_TRUE(channels);
            return;
        }
    }
    TEST_FAIL_MESSAGE("sem leitura continua");
}

void test_rfid11_channels_are_set_before_every_inventory() {
    EventLog log;
    ReaderWatchdog dog(log);
    dog.start(0);
    assertChannelsBeforeInventory(dog, 0);
    // leitor mudo por 5 s: pode ter reiniciado e perdido a lista
    assertChannelsBeforeInventory(dog, 5000);
    TEST_ASSERT_EQUAL_UINT(1, log.snapshot().size());
    TEST_ASSERT_EQUAL_STRING("rfid: reader silent", log.snapshot()[0].c_str());
}

void test_rfid01_restarts_poll_when_the_inventory_ends() {
    EventLog log;
    ReaderWatchdog dog(log);
    configure(dog, 0);
    dog.onFrame(1000);
    TEST_ASSERT_TRUE(ReaderCommand::None == dog.poll(1499));
    TEST_ASSERT_TRUE(ReaderCommand::MultiPoll == dog.poll(1500));
    TEST_ASSERT_TRUE(ReaderCommand::None == dog.poll(1999));  // espera a resposta
    TEST_ASSERT_TRUE(ReaderCommand::MultiPoll == dog.poll(2000));
    TEST_ASSERT_EQUAL_UINT(0, log.snapshot().size());
}

void test_rfid_reader_silent_for_5s_logs_and_reconfigures() {
    EventLog log;
    ReaderWatchdog dog(log);
    configure(dog, 0);
    dog.onFrame(1000);
    TEST_ASSERT_TRUE(ReaderCommand::MultiPoll == dog.poll(5999));
    TEST_ASSERT_EQUAL_UINT(0, log.snapshot().size());
    TEST_ASSERT_TRUE(ReaderCommand::SetRegion == dog.poll(6000));
    TEST_ASSERT_EQUAL_UINT(1, log.snapshot().size());
    TEST_ASSERT_EQUAL_STRING("rfid: reader silent", log.snapshot()[0].c_str());
    TEST_ASSERT_TRUE(ReaderCommand::SetChannels == dog.poll(6100));
    TEST_ASSERT_TRUE(ReaderCommand::SetPower == dog.poll(6200));
    TEST_ASSERT_TRUE(ReaderCommand::MultiPoll == dog.poll(6300));
    // continua mudo: nova tentativa 5 s depois
    TEST_ASSERT_TRUE(ReaderCommand::SetRegion == dog.poll(11000));
    TEST_ASSERT_EQUAL_UINT(2, log.snapshot().size());
}

void test_edge02_watchdog_across_millis_rollover() {
    EventLog log;
    ReaderWatchdog dog(log);
    const uint32_t start = 0xFFFFFF00u;
    configure(dog, start);
    dog.onFrame(start + 300);
    TEST_ASSERT_TRUE(ReaderCommand::None == dog.poll(start + 799u));
    TEST_ASSERT_TRUE(ReaderCommand::MultiPoll == dog.poll(start + 800u));
    TEST_ASSERT_TRUE(ReaderCommand::SetRegion == dog.poll(start + 5300u));
}

void test_cal04_responding_within_5s_of_last_frame() {
    EventLog log;
    ReaderWatchdog dog(log);
    configure(dog, 0);
    TEST_ASSERT_FALSE(dog.responding(0));       // nenhum quadro desde o boot
    TEST_ASSERT_FALSE(dog.responding(100000));
    dog.onFrame(10000);
    TEST_ASSERT_TRUE(dog.responding(10000));
    TEST_ASSERT_TRUE(dog.responding(14999));
    TEST_ASSERT_FALSE(dog.responding(15000));
    // a reconfiguração depois do silêncio não faz o leitor parecer vivo
    dog.poll(15000);
    TEST_ASSERT_FALSE(dog.responding(15001));
}

void test_cal04_responding_across_millis_rollover() {
    EventLog log;
    ReaderWatchdog dog(log);
    dog.onFrame(0xFFFFFFFFu - 1000);
    TEST_ASSERT_TRUE(dog.responding(3000));    // 4001 ms depois, já depois da volta
    TEST_ASSERT_FALSE(dog.responding(4000));   // 5001 ms depois
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_rfid07_boot_sends_region_power_then_multipoll_spaced);
    RUN(test_rfid11_channels_are_set_before_every_inventory);
    RUN(test_rfid01_restarts_poll_when_the_inventory_ends);
    RUN(test_rfid_reader_silent_for_5s_logs_and_reconfigures);
    RUN(test_edge02_watchdog_across_millis_rollover);
    RUN(test_cal04_responding_within_5s_of_last_frame);
    RUN(test_cal04_responding_across_millis_rollover);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
