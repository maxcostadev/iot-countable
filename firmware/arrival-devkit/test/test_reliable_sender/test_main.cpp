#include <string.h>
#include <unity.h>

#include "reliable_sender.h"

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

static const Frame DEPART = {0x1234, FRAME_DEPART, 7, 0};

// Faz poll a cada 1 ms em [from, to] e devolve os instantes em que houve transmissão.
static int run(ReliableSender& sender, uint32_t from, uint32_t length, uint32_t* at, int cap) {
    int count = 0;
    for (uint32_t i = 0; i <= length; ++i) {
        Frame out = {0, 0, 0, 0};
        if (sender.poll(from + i, &out)) {
            TEST_ASSERT_EQUAL_UINT16(7, out.seq);
            TEST_ASSERT_EQUAL_UINT8(FRAME_DEPART, out.type);
            TEST_ASSERT_EQUAL_HEX16(0x1234, out.networkId);
            if (count < cap) at[count] = i;
            ++count;
        }
    }
    return count;
}

static void assertSchedule(const uint32_t* at, int count) {
    const uint32_t expected[] = {0, 1500, 3000, 4500, 6000};
    TEST_ASSERT_EQUAL_INT(5, count);
    TEST_ASSERT_EQUAL_UINT32_ARRAY(expected, at, 5);
}

void test_lora02_resends_every_1500ms_up_to_5_attempts() {
    ReliableSender sender;
    sender.send(DEPART, 1000);
    uint32_t at[8] = {0};
    const int first = run(sender, 1000, 7499, at, 8);
    assertSchedule(at, first);
    TEST_ASSERT_FALSE(sender.gaveUp());  // a 5ª tentativa ainda espera o ACK

    TEST_ASSERT_EQUAL_INT(0, run(sender, 8500, 20000, at, 8));
    TEST_ASSERT_TRUE(sender.gaveUp());
}

void test_ack_stops_resending() {
    ReliableSender sender;
    sender.send(DEPART, 0);
    Frame out = {0, 0, 0, 0};
    TEST_ASSERT_TRUE(sender.poll(0, &out));
    sender.onAck(7);
    uint32_t at[8] = {0};
    TEST_ASSERT_EQUAL_INT(0, run(sender, 1, 20000, at, 8));
    TEST_ASSERT_FALSE(sender.gaveUp());
}

void test_ack_with_other_seq_is_ignored() {
    ReliableSender sender;
    sender.send(DEPART, 0);
    Frame out = {0, 0, 0, 0};
    TEST_ASSERT_TRUE(sender.poll(0, &out));
    sender.onAck(8);
    TEST_ASSERT_TRUE(sender.poll(1500, &out));
    TEST_ASSERT_EQUAL_UINT16(7, out.seq);
}

void test_schedule_survives_millis_rollover() {
    ReliableSender sender;
    sender.send(DEPART, 0xFFFFF000u);  // volta a zero 4096 ms depois
    uint32_t at[8] = {0};
    const int count = run(sender, 0xFFFFF000u, 9000, at, 8);
    assertSchedule(at, count);
    TEST_ASSERT_TRUE(sender.gaveUp());
}

void test_new_send_restarts_attempts() {
    ReliableSender sender;
    sender.send(DEPART, 0);
    uint32_t at[8] = {0};
    run(sender, 0, 8000, at, 8);
    TEST_ASSERT_TRUE(sender.gaveUp());

    sender.send(DEPART, 10000);
    TEST_ASSERT_FALSE(sender.gaveUp());
    assertSchedule(at, run(sender, 10000, 9000, at, 8));
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_lora02_resends_every_1500ms_up_to_5_attempts);
    RUN(test_ack_stops_resending);
    RUN(test_ack_with_other_seq_is_ignored);
    RUN(test_schedule_survives_millis_rollover);
    RUN(test_new_send_restarts_attempts);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
