#include <string.h>
#include <unity.h>

#include <string>
#include <vector>

#include "r200_codec.h"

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

// Vetores do "Protocolo R200" (design).
static const uint8_t TAG_FRAME[] = {0xAA, 0x02, 0x22, 0x00, 0x11, 0xC9, 0x34, 0x00,
                                    0x30, 0x75, 0x1F, 0xEB, 0x70, 0x5C, 0x59, 0x04,
                                    0xE3, 0xD5, 0x0D, 0x70, 0x3A, 0x76, 0xEF, 0xDD};
static const uint8_t NO_TAG_FRAME[] = {0xAA, 0x01, 0xFF, 0x00, 0x01, 0x15, 0x16, 0xDD};
static const char* EPC = "30751FEB705C5904E3D50D70";

static std::vector<R200Event> feedAll(R200Parser& parser, const uint8_t* data, size_t len) {
    std::vector<R200Event> events;
    R200Event event;
    for (size_t i = 0; i < len; ++i) {
        if (parser.feed(data[i], &event)) events.push_back(event);
    }
    return events;
}

static void assertOneTag(const std::vector<R200Event>& events) {
    TEST_ASSERT_EQUAL_UINT(1, events.size());
    TEST_ASSERT_EQUAL_INT(R200Event::TagRead, events[0].type);
    TEST_ASSERT_EQUAL_STRING(EPC, events[0].epc);
}

void test_rfid01_parser_extracts_epc_from_sliced_frame() {
    R200Parser parser;
    R200Event event;
    // byte a byte: o evento só sai no último
    for (size_t i = 0; i + 1 < sizeof(TAG_FRAME); ++i) {
        TEST_ASSERT_FALSE(parser.feed(TAG_FRAME[i], &event));
    }
    TEST_ASSERT_TRUE(parser.feed(TAG_FRAME[sizeof(TAG_FRAME) - 1], &event));
    TEST_ASSERT_EQUAL_INT(R200Event::TagRead, event.type);
    TEST_ASSERT_EQUAL_STRING(EPC, event.epc);
    // dois quadros seguidos, em dois pedaços cortados no meio
    std::vector<uint8_t> two(TAG_FRAME, TAG_FRAME + sizeof(TAG_FRAME));
    two.insert(two.end(), TAG_FRAME, TAG_FRAME + sizeof(TAG_FRAME));
    std::vector<R200Event> first = feedAll(parser, two.data(), 30);
    std::vector<R200Event> second = feedAll(parser, two.data() + 30, two.size() - 30);
    assertOneTag(first);
    assertOneTag(second);
}

void test_rfid01_bad_checksum_and_leading_garbage_are_discarded() {
    R200Parser parser;
    uint8_t bad[sizeof(TAG_FRAME)];
    memcpy(bad, TAG_FRAME, sizeof(bad));
    bad[sizeof(bad) - 2] ^= 0x01;
    TEST_ASSERT_EQUAL_UINT(0, feedAll(parser, bad, sizeof(bad)).size());

    const uint8_t garbage[] = {0x00, 0x11, 0xDD, 0x42, 0xFF};
    TEST_ASSERT_EQUAL_UINT(0, feedAll(parser, garbage, sizeof(garbage)).size());
    assertOneTag(feedAll(parser, TAG_FRAME, sizeof(TAG_FRAME)));
}

void test_rfid01_truncated_frame_does_not_swallow_the_next_one() {
    R200Parser parser;
    TEST_ASSERT_EQUAL_UINT(0, feedAll(parser, TAG_FRAME, 6).size());
    assertOneTag(feedAll(parser, TAG_FRAME, sizeof(TAG_FRAME)));
}

void test_rfid01_no_tag_response_is_error_15_and_command_response_is_ack() {
    R200Parser parser;
    std::vector<R200Event> events = feedAll(parser, NO_TAG_FRAME, sizeof(NO_TAG_FRAME));
    TEST_ASSERT_EQUAL_UINT(1, events.size());
    TEST_ASSERT_EQUAL_INT(R200Event::Error, events[0].type);
    TEST_ASSERT_EQUAL_HEX8(0x15, events[0].code);

    const uint8_t regionOk[] = {0xAA, 0x01, 0x07, 0x00, 0x01, 0x00, 0x09, 0xDD};
    events = feedAll(parser, regionOk, sizeof(regionOk));
    TEST_ASSERT_EQUAL_UINT(1, events.size());
    TEST_ASSERT_EQUAL_INT(R200Event::Ack, events[0].type);
    TEST_ASSERT_EQUAL_HEX8(0x07, events[0].cmd);
}

void test_rfid07_region_power_and_multipoll_bytes() {
    uint8_t out[R200_COMMAND_MAX_BYTES];

    const uint8_t region[] = {0xAA, 0x00, 0x07, 0x00, 0x01, 0x02, 0x0A, 0xDD};
    TEST_ASSERT_EQUAL_UINT(sizeof(region), buildSetRegionUs(out, sizeof(out)));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(region, out, sizeof(region));

    const uint8_t power[] = {0xAA, 0x00, 0xB6, 0x00, 0x02, 0x0A, 0x28, 0xEA, 0xDD};
    TEST_ASSERT_EQUAL_UINT(sizeof(power), buildSetPower(26, out, sizeof(out)));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(power, out, sizeof(power));

    const uint8_t poll[] = {0xAA, 0x00, 0x27, 0x00, 0x03, 0x22, 0xFF, 0xFF, 0x4A, 0xDD};
    TEST_ASSERT_EQUAL_UINT(sizeof(poll), buildMultiPoll(0xFFFF, out, sizeof(out)));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(poll, out, sizeof(poll));

    const uint8_t stop[] = {0xAA, 0x00, 0x28, 0x00, 0x00, 0x28, 0xDD};
    TEST_ASSERT_EQUAL_UINT(sizeof(stop), buildStopPoll(out, sizeof(out)));
    TEST_ASSERT_EQUAL_HEX8_ARRAY(stop, out, sizeof(stop));

    TEST_ASSERT_EQUAL_UINT(0, buildMultiPoll(0xFFFF, out, 9));
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_rfid01_parser_extracts_epc_from_sliced_frame);
    RUN(test_rfid01_bad_checksum_and_leading_garbage_are_discarded);
    RUN(test_rfid01_truncated_frame_does_not_swallow_the_next_one);
    RUN(test_rfid01_no_tag_response_is_error_15_and_command_response_is_ack);
    RUN(test_rfid07_region_power_and_multipoll_bytes);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
