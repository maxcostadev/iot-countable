#include <string.h>
#include <unity.h>

#include "lora_protocol.h"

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

// Vetores de referência: little-endian, CRC16-CCITT (init 0xFFFF) no fim.
static const uint8_t DEPART_BYTES[] = {0x34, 0x12, 0x01, 0x02, 0x01, 0x58, 0x23};
static const uint8_t ARRIVED_BYTES[] = {0x34, 0x12, 0x02, 0x02, 0x01, 0xA0,
                                        0x86, 0x01, 0x00, 0xC2, 0xD3};
static const uint8_t ACK_BYTES[] = {0x34, 0x12, 0x03, 0xFF, 0xFF, 0x74, 0x26};

static void assertVector(const Frame& in, const uint8_t* bytes, size_t len) {
    uint8_t out[16] = {0};
    TEST_ASSERT_EQUAL_UINT(len, encode(in, out, sizeof(out)));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(bytes, out, len);

    Frame got = {0, 0, 0, 0};
    TEST_ASSERT_TRUE(decode(bytes, len, NET, &got) == DecodeResult::Ok);
    TEST_ASSERT_EQUAL_HEX16(in.networkId, got.networkId);
    TEST_ASSERT_EQUAL_UINT8(in.type, got.type);
    TEST_ASSERT_EQUAL_HEX16(in.seq, got.seq);
    TEST_ASSERT_EQUAL_UINT32(in.delayMs, got.delayMs);
}

void test_depart_matches_reference_bytes() {
    assertVector({NET, FRAME_DEPART, 0x0102, 0}, DEPART_BYTES, sizeof(DEPART_BYTES));
}

void test_arrived_matches_reference_bytes() {
    assertVector({NET, FRAME_ARRIVED, 0x0102, 100000}, ARRIVED_BYTES, sizeof(ARRIVED_BYTES));
}

void test_ack_matches_reference_bytes() {
    assertVector({NET, FRAME_ACK, 0xFFFF, 0}, ACK_BYTES, sizeof(ACK_BYTES));
}

void test_lora05_rejects_bad_crc_and_wrong_network() {
    Frame got = {0, 0, 0, 0};
    // qualquer byte alterado invalida o CRC
    for (size_t i = 0; i < sizeof(ARRIVED_BYTES); ++i) {
        uint8_t bad[sizeof(ARRIVED_BYTES)];
        memcpy(bad, ARRIVED_BYTES, sizeof(bad));
        bad[i] ^= 0x01;
        TEST_ASSERT_TRUE(decode(bad, sizeof(bad), NET, &got) == DecodeResult::BadCrc);
    }
    TEST_ASSERT_TRUE(decode(DEPART_BYTES, sizeof(DEPART_BYTES), 0x1235, &got) ==
                     DecodeResult::WrongNetwork);
    // nada é entregue a quem chamou
    TEST_ASSERT_EQUAL_UINT8(0, got.type);
    TEST_ASSERT_EQUAL_HEX16(0, got.seq);
}

void test_wrong_length_is_malformed() {
    Frame got = {0, 0, 0, 0};
    uint8_t longer[12] = {0};
    memcpy(longer, ARRIVED_BYTES, sizeof(ARRIVED_BYTES));
    TEST_ASSERT_TRUE(decode(DEPART_BYTES, 0, NET, &got) == DecodeResult::Malformed);
    TEST_ASSERT_TRUE(decode(DEPART_BYTES, 6, NET, &got) == DecodeResult::Malformed);
    TEST_ASSERT_TRUE(decode(longer, 8, NET, &got) == DecodeResult::Malformed);
    TEST_ASSERT_TRUE(decode(longer, 12, NET, &got) == DecodeResult::Malformed);
}

void test_unknown_type_or_type_length_mismatch_is_malformed() {
    Frame got = {0, 0, 0, 0};
    const uint8_t unknown[] = {0x34, 0x12, 0x09, 0x02, 0x01, 0xF9, 0x8A};
    const uint8_t shortArrived[] = {0x34, 0x12, 0x02, 0x02, 0x01, 0x08, 0x7A};
    const uint8_t longDepart[] = {0x34, 0x12, 0x01, 0x02, 0x01, 0x05,
                                  0x00, 0x00, 0x00, 0xB8, 0xE7};
    TEST_ASSERT_TRUE(decode(unknown, sizeof(unknown), NET, &got) == DecodeResult::Malformed);
    TEST_ASSERT_TRUE(decode(shortArrived, sizeof(shortArrived), NET, &got) ==
                     DecodeResult::Malformed);
    TEST_ASSERT_TRUE(decode(longDepart, sizeof(longDepart), NET, &got) == DecodeResult::Malformed);
}

void test_encode_refuses_small_buffer_and_unknown_type() {
    uint8_t out[16] = {0};
    TEST_ASSERT_EQUAL_UINT(0, encode({NET, FRAME_DEPART, 1, 0}, out, 6));
    TEST_ASSERT_EQUAL_UINT(0, encode({NET, FRAME_ARRIVED, 1, 0}, out, 10));
    TEST_ASSERT_EQUAL_UINT(0, encode({NET, 9, 1, 0}, out, sizeof(out)));
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_depart_matches_reference_bytes);
    RUN(test_arrived_matches_reference_bytes);
    RUN(test_ack_matches_reference_bytes);
    RUN(test_lora05_rejects_bad_crc_and_wrong_network);
    RUN(test_wrong_length_is_malformed);
    RUN(test_unknown_type_or_type_length_mismatch_is_malformed);
    RUN(test_encode_refuses_small_buffer_and_unknown_type);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
