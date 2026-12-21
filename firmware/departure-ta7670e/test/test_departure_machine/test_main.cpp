#include <stdio.h>
#include <string.h>
#include <unity.h>

#include "departure_machine.h"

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
static const uint32_t GROUP = 3000;
static const uint32_t BOOT = 7;
static const uint32_t T0 = 100000;
static const int64_t EPOCH = 1793898000;

struct FakeIds : IdSource {
    uint32_t seq = 40;
    int uuids = 0;
    void newUuid(char out[37]) override {
        snprintf(out, 37, "3f2b8c1a-9d4e-4f6a-8b2c-1a2b3c4d5e%02d", ++uuids);
    }
    uint32_t nextSeq() override { return ++seq; }
    uint32_t bootId() override { return BOOT; }
};

struct FakeStorage : IStorageGauge {
    bool isFull = false;
    bool full() override { return isFull; }
};

struct Rig {
    FakeIds ids;
    FakeStorage storage;
    EventLog log;
    TagWindow window{log};
    TripClock clock{log, BOOT};
    DepartureMachine machine{NET, TIMEOUT, GROUP, ids, storage, log};

    Action tick(uint32_t now) { return machine.tick(now, window, clock); }
    bool logged(const char* message) {
        for (const std::string& event : log.snapshot()) {
            if (event == message) return true;
        }
        return false;
    }
};

static void assertType(ActionType expected, const Action& action) {
    TEST_ASSERT_EQUAL_INT(static_cast<int>(expected), static_cast<int>(action.type));
}

static void assertFrame(const Frame& frame, uint8_t type, uint16_t seq) {
    TEST_ASSERT_EQUAL_HEX16(NET, frame.networkId);
    TEST_ASSERT_EQUAL_UINT8(type, frame.type);
    TEST_ASSERT_EQUAL_UINT16(seq, frame.seq);
}

void test_dep01_beam_opens_trip_with_uuid_v4_and_start() {
    Rig rig;
    assertType(ActionType::OpenTrip, rig.machine.onBeam(T0));
    rig.machine.onArrived(41, 0, T0 + 5000);
    Action done = rig.tick(T0 + 5000);
    assertType(ActionType::Complete, done);
    const char* id = done.record.id;
    TEST_ASSERT_EQUAL_UINT(36, strlen(id));
    TEST_ASSERT_EQUAL_CHAR('4', id[14]);
    TEST_ASSERT_NOT_NULL(strchr("89ab", id[19]));
    TEST_ASSERT_EQUAL_UINT32(T0, done.record.startMs);
    TEST_ASSERT_EQUAL_UINT32(41, done.record.seq);
    TEST_ASSERT_EQUAL_UINT32(BOOT, done.record.bootId);
}

void test_dep02_beam_within_3000ms_is_grouped() {
    Rig rig;
    rig.machine.onBeam(T0);
    assertType(ActionType::Grouped, rig.machine.onBeam(T0 + 2999));
    TEST_ASSERT_EQUAL_INT(1, rig.ids.uuids);
    TEST_ASSERT_EQUAL_UINT(0, rig.log.snapshot().size());
    assertType(ActionType::IgnoredTripOpen, rig.machine.onBeam(T0 + 3000));
}

void test_dep02_beam_within_window_is_grouped_even_after_trip_completed() {
    Rig rig;
    rig.machine.onBeam(T0);
    rig.machine.onArrived(41, 0, T0 + 500);
    assertType(ActionType::Complete, rig.tick(T0 + 2000));
    assertType(ActionType::Grouped, rig.machine.onBeam(T0 + 2500));
    assertType(ActionType::OpenTrip, rig.machine.onBeam(T0 + 3000));
}

void test_dep03_beam_after_window_with_open_trip_is_ignored() {
    Rig rig;
    rig.machine.onBeam(T0);
    assertType(ActionType::IgnoredTripOpen, rig.machine.onBeam(T0 + 3001));
    TEST_ASSERT_TRUE(rig.logged("departure ignored: trip open"));
    TEST_ASSERT_EQUAL_INT(1, rig.ids.uuids);
    // a viagem aberta segue a mesma
    rig.machine.onArrived(41, 0, T0 + 8000);
    Action done = rig.tick(T0 + 8000);
    TEST_ASSERT_EQUAL_UINT32(T0, done.record.startMs);
}

void test_dep04_open_trip_emits_depart_with_seq() {
    Rig rig;
    Action open = rig.machine.onBeam(T0);
    assertType(ActionType::OpenTrip, open);
    assertFrame(open.frame, FRAME_DEPART, 41);
    // agrupado ou ignorado não gera outro DEPART
    TEST_ASSERT_EQUAL_UINT8(0, rig.machine.onBeam(T0 + 100).frame.type);
    TEST_ASSERT_EQUAL_UINT8(0, rig.machine.onBeam(T0 + 4000).frame.type);
}

void test_dep05_timeout_closes_incomplete_without_enqueue() {
    Rig rig;
    rig.machine.onBeam(T0);
    assertType(ActionType::None, rig.tick(T0 + TIMEOUT - 1));
    assertType(ActionType::TimedOut, rig.tick(T0 + TIMEOUT));
    TEST_ASSERT_TRUE(rig.logged("departure incomplete: trip timeout"));
    // ARRIVED atrasado: recebe ACK e não completa nada
    Action late = rig.machine.onArrived(41, 0, T0 + TIMEOUT + 100);
    assertType(ActionType::Unknown, late);
    assertFrame(late.frame, FRAME_ACK, 41);
    assertType(ActionType::None, rig.tick(T0 + TIMEOUT + 100));
    assertType(ActionType::OpenTrip, rig.machine.onBeam(T0 + TIMEOUT + 200));
}

void test_dep06_storage_full_ignores_departure() {
    Rig rig;
    rig.storage.isFull = true;
    Action action = rig.machine.onBeam(T0);
    assertType(ActionType::IgnoredStorageFull, action);
    TEST_ASSERT_EQUAL_UINT8(0, action.frame.type);
    TEST_ASSERT_TRUE(rig.logged("storage full"));
    TEST_ASSERT_EQUAL_INT(0, rig.ids.uuids);
    assertType(ActionType::None, rig.tick(T0 + TIMEOUT));

    rig.storage.isFull = false;
    assertType(ActionType::OpenTrip, rig.machine.onBeam(T0 + TIMEOUT + 1));
}

void test_lora01_valid_arrived_is_acked() {
    Rig rig;
    rig.machine.onBeam(T0);
    Action action = rig.machine.onArrived(41, 100, T0 + 9000);
    assertType(ActionType::Pending, action);
    assertFrame(action.frame, FRAME_ACK, 41);
}

void test_lora03_duplicate_arrived_acks_without_second_trip() {
    Rig rig;
    rig.machine.onBeam(T0);
    rig.machine.onArrived(41, 100, T0 + 9000);
    Action again = rig.machine.onArrived(41, 100, T0 + 9001);  // antes de completar
    assertType(ActionType::DuplicateAck, again);
    assertFrame(again.frame, FRAME_ACK, 41);

    Action done = rig.tick(T0 + 9002);
    assertType(ActionType::Complete, done);
    TEST_ASSERT_EQUAL_UINT32(T0 + 8900, done.record.endMs);

    again = rig.machine.onArrived(41, 100, T0 + 10500);
    assertType(ActionType::DuplicateAck, again);
    assertFrame(again.frame, FRAME_ACK, 41);
    assertType(ActionType::None, rig.tick(T0 + 10500));
}

void test_arrived_with_other_seq_does_not_complete_the_open_trip() {
    Rig rig;
    rig.machine.onBeam(T0);
    assertType(ActionType::Unknown, rig.machine.onArrived(40, 0, T0 + 5000));
    assertType(ActionType::None, rig.tick(T0 + 5000));
}

void test_rfid06_arrived_before_window_end_waits_for_window() {
    Rig rig;
    rig.machine.onBeam(T0);
    rig.machine.onArrived(41, 0, T0 + 500);
    assertType(ActionType::None, rig.tick(T0 + 500));
    rig.window.add("AA01", T0 + 1900);  // lida depois do ARRIVED, dentro da janela
    assertType(ActionType::None, rig.tick(T0 + 1999));
    Action done = rig.tick(T0 + 2000);
    assertType(ActionType::Complete, done);
    TEST_ASSERT_EQUAL_UINT8(1, done.record.tags.count);
    TEST_ASSERT_EQUAL_STRING("AA01", done.record.tags.tags[0]);
}

void test_rfid02_tags_survive_a_late_arrived() {
    Rig rig;
    rig.window.add("AA01", T0 - 1500);
    rig.machine.onBeam(T0);
    assertType(ActionType::None, rig.tick(T0 + 2000));
    rig.window.prune(T0 + 9000);
    rig.machine.onArrived(41, 0, T0 + 9000);
    Action done = rig.tick(T0 + 9000);
    TEST_ASSERT_EQUAL_UINT8(1, done.record.tags.count);
    TEST_ASSERT_EQUAL_STRING("AA01", done.record.tags.tags[0]);
}

void test_sto01_end_is_rx_minus_delay_and_record_is_enqueued() {
    Rig rig;
    rig.machine.onBeam(T0);
    rig.machine.onArrived(41, 1200, T0 + 12000);
    Action done = rig.tick(T0 + 12000);
    assertType(ActionType::Complete, done);  // Complete entrega o registro para a fila
    TEST_ASSERT_EQUAL_UINT32(T0, done.record.startMs);
    TEST_ASSERT_EQUAL_UINT32(T0 + 10800, done.record.endMs);
    TEST_ASSERT_EQUAL_UINT(36, strlen(done.record.id));
    TEST_ASSERT_EQUAL_UINT8(0, done.record.tags.count);
    assertType(ActionType::None, rig.tick(T0 + 12001));  // uma vez só
}

void test_sto06_record_stores_epochs_when_time_valid() {
    Rig rig;
    rig.clock.fromNtp(EPOCH, T0);
    rig.machine.onBeam(T0);
    rig.machine.onArrived(41, 0, T0 + 15000);
    Action done = rig.tick(T0 + 15000);
    TEST_ASSERT_TRUE(done.record.startEpoch == EPOCH);
    TEST_ASSERT_TRUE(done.record.endEpoch == EPOCH + 15);
}

void test_sto04_record_without_time_has_zero_epochs() {
    Rig rig;
    rig.machine.onBeam(T0);
    rig.machine.onArrived(41, 0, T0 + 15000);
    Action done = rig.tick(T0 + 15000);
    TEST_ASSERT_TRUE(done.record.startEpoch == 0);
    TEST_ASSERT_TRUE(done.record.endEpoch == 0);
}

void test_edge02_window_and_timeout_across_millis_rollover() {
    const uint32_t t0 = 0xFFFFFC00u;  // 1024 ms antes da volta
    Rig rig;
    rig.machine.onBeam(t0);
    assertType(ActionType::Grouped, rig.machine.onBeam(t0 + 2999));
    assertType(ActionType::IgnoredTripOpen, rig.machine.onBeam(t0 + 3000));
    assertType(ActionType::None, rig.tick(t0 + TIMEOUT - 1));
    assertType(ActionType::TimedOut, rig.tick(t0 + TIMEOUT));

    Rig other;
    other.machine.onBeam(t0);
    other.window.add("AA01", t0 + 2000);
    other.machine.onArrived(41, 600, t0 + 1500);
    assertType(ActionType::None, other.tick(t0 + 1999));
    Action done = other.tick(t0 + 2000);
    assertType(ActionType::Complete, done);
    TEST_ASSERT_EQUAL_UINT32(t0 + 900, done.record.endMs);
    TEST_ASSERT_EQUAL_UINT8(1, done.record.tags.count);
}

// Viagem completa em T, com ou sem a tag AA01 na janela.
static Action completeTrip(Rig& rig, uint32_t t, bool withTag, uint16_t seq) {
    rig.machine.onBeam(t);
    if (withTag) rig.window.add("AA01", t + 100);
    rig.machine.onArrived(seq, 0, t + 500);
    return rig.tick(t + 2000);
}

void test_rfid10_completed_trip_without_tag_is_logged() {
    Rig rig;
    assertType(ActionType::Complete, completeTrip(rig, T0, false, 41));
    TEST_ASSERT_TRUE(rig.logged("trip without tag"));

    Rig tagged;
    assertType(ActionType::Complete, completeTrip(tagged, T0, true, 41));
    TEST_ASSERT_FALSE(tagged.logged("trip without tag"));
}

void test_cfg14_counts_completed_trips_by_type() {
    Rig rig;
    TEST_ASSERT_EQUAL_UINT32(0, rig.machine.tripsWithTag());
    TEST_ASSERT_EQUAL_UINT32(0, rig.machine.tripsWithoutTag());
    completeTrip(rig, T0, true, 41);
    completeTrip(rig, T0 + 10000, false, 42);
    completeTrip(rig, T0 + 20000, true, 43);
    rig.machine.onBeam(T0 + 30000);  // viagem que dá timeout
    assertType(ActionType::TimedOut, rig.tick(T0 + 30000 + TIMEOUT));
    TEST_ASSERT_EQUAL_UINT32(2, rig.machine.tripsWithTag());
    TEST_ASSERT_EQUAL_UINT32(1, rig.machine.tripsWithoutTag());
}

void test_cal01_last_trip_duration() {
    Rig rig;
    TEST_ASSERT_FALSE(rig.machine.hasLastTrip());
    rig.machine.onBeam(T0);
    rig.machine.onArrived(41, 0, T0 + 31400);
    assertType(ActionType::Complete, rig.tick(T0 + 31400 + 2000));
    TEST_ASSERT_TRUE(rig.machine.hasLastTrip());
    TEST_ASSERT_EQUAL_UINT32(31400, rig.machine.lastTripMs());
    rig.machine.onBeam(T0 + 100000);  // viagem que dá timeout
    assertType(ActionType::TimedOut, rig.tick(T0 + 100000 + TIMEOUT));
    TEST_ASSERT_EQUAL_UINT32(31400, rig.machine.lastTripMs());
}

void test_cfg15_trip_waits_for_the_configured_window() {
    EventLog log;
    TagWindow window(log, 5000);
    FakeIds ids;
    FakeStorage storage;
    TripClock clock(log, BOOT);
    DepartureMachine machine(NET, TIMEOUT, GROUP, ids, storage, log);
    machine.onBeam(T0);
    machine.onArrived(41, 0, T0 + 500);
    window.add("AA01", T0 + 4500);  // dentro da janela de 5000, fora da padrão
    assertType(ActionType::None, machine.tick(T0 + 4999, window, clock));
    Action done = machine.tick(T0 + 5000, window, clock);
    assertType(ActionType::Complete, done);
    TEST_ASSERT_EQUAL_UINT8(1, done.record.tags.count);
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_dep01_beam_opens_trip_with_uuid_v4_and_start);
    RUN(test_dep02_beam_within_3000ms_is_grouped);
    RUN(test_dep02_beam_within_window_is_grouped_even_after_trip_completed);
    RUN(test_dep03_beam_after_window_with_open_trip_is_ignored);
    RUN(test_dep04_open_trip_emits_depart_with_seq);
    RUN(test_dep05_timeout_closes_incomplete_without_enqueue);
    RUN(test_dep06_storage_full_ignores_departure);
    RUN(test_lora01_valid_arrived_is_acked);
    RUN(test_lora03_duplicate_arrived_acks_without_second_trip);
    RUN(test_arrived_with_other_seq_does_not_complete_the_open_trip);
    RUN(test_rfid06_arrived_before_window_end_waits_for_window);
    RUN(test_rfid02_tags_survive_a_late_arrived);
    RUN(test_sto01_end_is_rx_minus_delay_and_record_is_enqueued);
    RUN(test_sto06_record_stores_epochs_when_time_valid);
    RUN(test_sto04_record_without_time_has_zero_epochs);
    RUN(test_edge02_window_and_timeout_across_millis_rollover);
    RUN(test_rfid10_completed_trip_without_tag_is_logged);
    RUN(test_cfg14_counts_completed_trips_by_type);
    RUN(test_cal01_last_trip_duration);
    RUN(test_cfg15_trip_waits_for_the_configured_window);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
