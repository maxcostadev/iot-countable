#include <string.h>
#include <unity.h>

#include "arrival_machine.h"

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

static const uint16_t NET = 0x1234;
static const uint32_t TIMEOUT = 20000;
static const uint32_t WINDOW = 3000;

struct Rig {
    EventLog log;
    ArrivalMachine machine{NET, TIMEOUT, WINDOW, log};

    int count(const char* message) const {
        int n = 0;
        for (const std::string& event : log.snapshot()) n += event == message;
        return n;
    }
};

static void assertAck(const ArrivalAction& action, uint16_t seq) {
    TEST_ASSERT_TRUE(action.type == ArrivalActionType::Ack);
    TEST_ASSERT_EQUAL_UINT8(FRAME_ACK, action.frame.type);
    TEST_ASSERT_EQUAL_UINT16(seq, action.frame.seq);
    TEST_ASSERT_EQUAL_HEX16(NET, action.frame.networkId);
}

static void assertArrived(const ArrivalAction& action, uint16_t seq) {
    TEST_ASSERT_TRUE(action.type == ArrivalActionType::SendArrived);
    TEST_ASSERT_EQUAL_UINT8(FRAME_ARRIVED, action.frame.type);
    TEST_ASSERT_EQUAL_UINT16(seq, action.frame.seq);
    TEST_ASSERT_EQUAL_HEX16(NET, action.frame.networkId);
}

void test_lora01_valid_depart_is_acked() {
    Rig rig;
    assertAck(rig.machine.onDepart(7, 1000), 7);
}

void test_arr01_depart_arms_for_timeout() {
    Rig rig;
    rig.machine.onDepart(7, 1000);
    TEST_ASSERT_TRUE(rig.machine.tick(1000 + TIMEOUT - 1).type == ArrivalActionType::None);
    TEST_ASSERT_TRUE(rig.machine.armed());
    rig.machine.tick(1000 + TIMEOUT);
    TEST_ASSERT_FALSE(rig.machine.armed());
    TEST_ASSERT_TRUE(rig.machine.onBeam(1000 + TIMEOUT + 1).type == ArrivalActionType::Orphan);
}

void test_arr02_beam_when_armed_sends_arrived_and_disarms() {
    Rig rig;
    rig.machine.onDepart(7, 1000);
    const ArrivalAction action = rig.machine.onBeam(9000);
    assertArrived(action, 7);
    TEST_ASSERT_EQUAL_UINT32(0, action.frame.delayMs);
    TEST_ASSERT_FALSE(rig.machine.armed());
}

// STO-01: a partida faz end = recepção - delay_ms, então o atraso é o da transmissão.
void test_arr02_delay_is_measured_at_each_transmission() {
    Rig rig;
    rig.machine.onDepart(7, 1000);
    Frame frame = rig.machine.onBeam(9000).frame;
    rig.machine.stampDelay(&frame, 9060);
    TEST_ASSERT_EQUAL_UINT32(60, frame.delayMs);
    rig.machine.stampDelay(&frame, 10560);  // reenvio
    TEST_ASSERT_EQUAL_UINT32(1560, frame.delayMs);
    TEST_ASSERT_EQUAL_UINT16(7, frame.seq);
}

void test_arr03_beam_when_disarmed_is_orphan() {
    Rig rig;
    const ArrivalAction action = rig.machine.onBeam(500);
    TEST_ASSERT_TRUE(action.type == ArrivalActionType::Orphan);
    TEST_ASSERT_EQUAL_INT(1, rig.count("orphan arrival"));
}

void test_arr04_beam_within_3000ms_after_arrived_is_ignored() {
    Rig rig;
    rig.machine.onDepart(7, 1000);
    rig.machine.onBeam(9000);
    TEST_ASSERT_TRUE(rig.machine.onBeam(9000 + 2999).type == ArrivalActionType::Ignored);
    TEST_ASSERT_EQUAL_INT(0, rig.count("orphan arrival"));
    TEST_ASSERT_TRUE(rig.machine.onBeam(9000 + 3000).type == ArrivalActionType::Orphan);
}

void test_arr04_window_holds_even_if_rearmed() {
    Rig rig;
    rig.machine.onDepart(7, 1000);
    rig.machine.onBeam(9000);
    rig.machine.onDepart(8, 10000);
    TEST_ASSERT_TRUE(rig.machine.onBeam(11999).type == ArrivalActionType::Ignored);
    TEST_ASSERT_TRUE(rig.machine.armed());
    assertArrived(rig.machine.onBeam(12000), 8);
}

void test_arr05_armed_timeout_disarms_and_logs() {
    Rig rig;
    rig.machine.onDepart(7, 1000);
    TEST_ASSERT_TRUE(rig.machine.tick(1000 + TIMEOUT + 1).type == ArrivalActionType::Timeout);
    TEST_ASSERT_FALSE(rig.machine.armed());
    TEST_ASSERT_EQUAL_INT(1, rig.count("arrival timeout"));
    TEST_ASSERT_TRUE(rig.machine.tick(60000).type == ArrivalActionType::None);
    TEST_ASSERT_EQUAL_INT(1, rig.count("arrival timeout"));
}

void test_lora04_duplicate_depart_acks_without_rearming() {
    Rig rig;
    rig.machine.onDepart(7, 1000);
    assertAck(rig.machine.onDepart(7, 15000), 7);
    TEST_ASSERT_TRUE(rig.machine.tick(1000 + TIMEOUT).type == ArrivalActionType::Timeout);

    // depois de desarmada, o mesmo seq continua sem armar
    assertAck(rig.machine.onDepart(7, 30000), 7);
    TEST_ASSERT_FALSE(rig.machine.armed());
}

void test_edge02_timeout_and_window_across_millis_rollover() {
    Rig rig;
    rig.machine.onDepart(7, 0xFFFFF000u);
    TEST_ASSERT_TRUE(rig.machine.tick(0xFFFFF000u + TIMEOUT - 1).type == ArrivalActionType::None);
    assertArrived(rig.machine.onBeam(0xFFFFFF00u), 7);
    TEST_ASSERT_TRUE(rig.machine.onBeam(0xFFFFFF00u + 2999).type == ArrivalActionType::Ignored);
    rig.machine.onDepart(8, 0xFFFFFF00u + 4000);
    TEST_ASSERT_TRUE(rig.machine.tick(0xFFFFFF00u + 4000 + TIMEOUT).type ==
                     ArrivalActionType::Timeout);
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_lora01_valid_depart_is_acked);
    RUN(test_arr01_depart_arms_for_timeout);
    RUN(test_arr02_beam_when_armed_sends_arrived_and_disarms);
    RUN(test_arr02_delay_is_measured_at_each_transmission);
    RUN(test_arr03_beam_when_disarmed_is_orphan);
    RUN(test_arr04_beam_within_3000ms_after_arrived_is_ignored);
    RUN(test_arr04_window_holds_even_if_rearmed);
    RUN(test_arr05_armed_timeout_disarms_and_logs);
    RUN(test_lora04_duplicate_depart_acks_without_rearming);
    RUN(test_edge02_timeout_and_window_across_millis_rollover);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
