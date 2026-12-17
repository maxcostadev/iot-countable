#include <stdio.h>
#include <string.h>
#include <unity.h>

#include "mem_file_store.h"
#include "trip_json.h"
#include "trip_queue.h"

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

static TripRecord record(uint32_t seq) {
    TripRecord r = {};
    snprintf(r.id, sizeof(r.id), "3f2b8c1a-9d4e-4f6a-8b2c-%012lu", static_cast<unsigned long>(seq));
    r.seq = seq;
    r.bootId = 7;
    r.startMs = seq * 1000;
    r.endMs = seq * 1000 + 500;
    r.startEpoch = 1793898000 + seq;
    r.endEpoch = 1793898030 + seq;
    r.tags.count = 1;
    strcpy(r.tags.tags[0], "30751FEB705C5904E3D50D70");
    return r;
}

static void assertOldest(TripQueue& queue, uint32_t seq) {
    TripRecord got = {};
    TEST_ASSERT_TRUE(queue.peekOldest(&got));
    const TripRecord want = record(seq);
    TEST_ASSERT_EQUAL_UINT32(seq, got.seq);
    TEST_ASSERT_EQUAL_STRING(want.id, got.id);
    TEST_ASSERT_TRUE(want.startEpoch == got.startEpoch);
    TEST_ASSERT_TRUE(want.endEpoch == got.endEpoch);
    TEST_ASSERT_EQUAL_STRING(want.tags.tags[0], got.tags.tags[0]);
}

void test_push_peek_remove_is_fifo() {
    MemFileStore store;
    EventLog log;
    TripQueue queue(store, log, 100);
    TEST_ASSERT_TRUE(queue.begin());
    TripRecord got;
    TEST_ASSERT_FALSE(queue.peekOldest(&got));
    TEST_ASSERT_FALSE(queue.removeOldest());

    TEST_ASSERT_TRUE(queue.push(record(9)));
    TEST_ASSERT_TRUE(queue.push(record(10)));
    TEST_ASSERT_TRUE(queue.push(record(11)));
    TEST_ASSERT_EQUAL_UINT(3, queue.size());
    TEST_ASSERT_EQUAL_UINT(1, store.files.count("/q/0000000009.json"));
    TEST_ASSERT_EQUAL_UINT(3, store.files.size());  // nenhum .tmp sobra
    assertOldest(queue, 9);
    assertOldest(queue, 9);  // peek não remove
    TEST_ASSERT_TRUE(queue.removeOldest());
    assertOldest(queue, 10);
    TEST_ASSERT_TRUE(queue.removeOldest());
    TEST_ASSERT_TRUE(queue.removeOldest());
    TEST_ASSERT_EQUAL_UINT(0, queue.size());
    TEST_ASSERT_EQUAL_UINT(0, store.files.size());
}

void test_sto03_queue_survives_restart() {
    MemFileStore store;
    EventLog log;
    {
        TripQueue queue(store, log, 100);
        queue.begin();
        queue.push(record(99));
        queue.push(record(100));
        queue.push(record(101));
    }
    TripQueue restarted(store, log, 100);
    TEST_ASSERT_TRUE(restarted.begin());
    TEST_ASSERT_EQUAL_UINT(3, restarted.size());
    for (uint32_t seq = 99; seq <= 101; ++seq) {
        assertOldest(restarted, seq);
        restarted.removeOldest();
    }
    TEST_ASSERT_EQUAL_INT(0, store.formats);
}

void test_orphan_tmp_is_ignored_on_boot() {
    MemFileStore store;
    EventLog log;
    store.files["/q/0000000001.json.tmp"] = "{\"id\":";
    TripQueue queue(store, log, 100);
    TEST_ASSERT_TRUE(queue.begin());
    TEST_ASSERT_EQUAL_UINT(0, queue.size());
    TripRecord got;
    TEST_ASSERT_FALSE(queue.peekOldest(&got));
}

void test_full_at_max_trips_or_below_64kb_free() {
    MemFileStore store;
    EventLog log;
    TripQueue queue(store, log, 2);
    queue.begin();
    queue.push(record(1));
    TEST_ASSERT_FALSE(queue.full());
    queue.push(record(2));
    TEST_ASSERT_TRUE(queue.full());
    queue.removeOldest();
    TEST_ASSERT_FALSE(queue.full());
    store.free = 64 * 1024;
    TEST_ASSERT_FALSE(queue.full());
    store.free = 64 * 1024 - 1;
    TEST_ASSERT_TRUE(queue.full());
}

void test_move_oldest_to_deadletter() {
    MemFileStore store;
    EventLog log;
    TripQueue queue(store, log, 100);
    queue.begin();
    queue.push(record(1));
    queue.push(record(2));
    const std::string content = store.files["/q/0000000001.json"];
    TEST_ASSERT_TRUE(queue.moveOldestToDeadletter());
    TEST_ASSERT_EQUAL_UINT(1, queue.size());
    TEST_ASSERT_EQUAL_STRING(content.c_str(), store.files["/dl/0000000001.json"].c_str());
    TEST_ASSERT_EQUAL_UINT(0, store.files.count("/q/0000000001.json"));
    assertOldest(queue, 2);

    TripQueue restarted(store, log, 100);
    restarted.begin();
    TEST_ASSERT_EQUAL_UINT(1, restarted.size());
}

void test_corrupt_record_does_not_block_the_queue() {
    MemFileStore store;
    EventLog log;
    store.files["/q/0000000001.json"] = "lixo";
    TripQueue queue(store, log, 100);
    queue.begin();
    queue.push(record(2));
    assertOldest(queue, 2);
    TEST_ASSERT_EQUAL_UINT(1, store.files.count("/dl/0000000001.json"));
    TEST_ASSERT_EQUAL_STRING("storage: corrupt record moved to deadletter",
                             log.snapshot()[0].c_str());
}

void test_edge03_mount_failure_formats_once() {
    MemFileStore store;
    store.mountable = false;
    EventLog log;
    TripQueue queue(store, log, 100);
    TEST_ASSERT_TRUE(queue.begin());
    TEST_ASSERT_EQUAL_INT(1, store.formats);
    TEST_ASSERT_EQUAL_UINT(1, log.snapshot().size());
    TEST_ASSERT_EQUAL_STRING("storage formatted", log.snapshot()[0].c_str());
    TEST_ASSERT_TRUE(queue.push(record(1)));

    TripQueue restarted(store, log, 100);
    TEST_ASSERT_TRUE(restarted.begin());
    TEST_ASSERT_EQUAL_INT(1, store.formats);
    TEST_ASSERT_EQUAL_UINT(1, restarted.size());
}

// Recusa a troca de nome, como um desligamento entre gravar o .tmp e renomear.
struct NoRenameStore : MemFileStore {
    bool failRename = false;
    bool rename(const char* from, const char* to) override {
        return !failRename && MemFileStore::rename(from, to);
    }
};

static TripRecord unstamped(uint32_t seq, uint32_t bootId) {
    TripRecord r = record(seq);
    r.bootId = bootId;
    r.startMs = 100000;
    r.endMs = 130000;
    r.startEpoch = 0;
    r.endEpoch = 0;
    return r;
}

void test_sto04_persists_epochs_when_time_becomes_valid() {
    const int64_t epoch = 1793898000;
    NoRenameStore store;
    EventLog log;
    {
        TripQueue queue(store, log, 100);
        queue.begin();
        TripClock clock(log, 7);
        queue.push(unstamped(1, 7));  // viagem completa antes de haver hora
        queue.push(unstamped(2, 6));  // millis de outro boot: não há como converter

        const std::string before = store.files["/q/0000000001.json"];
        TEST_ASSERT_EQUAL_UINT(0, queue.persistEpochs(clock));
        TEST_ASSERT_EQUAL_STRING(before.c_str(), store.files["/q/0000000001.json"].c_str());

        clock.fromNtp(epoch, 160000);
        store.failRename = true;  // o registro antigo continua inteiro
        TEST_ASSERT_EQUAL_UINT(0, queue.persistEpochs(clock));
        TEST_ASSERT_EQUAL_STRING(before.c_str(), store.files["/q/0000000001.json"].c_str());
        TEST_ASSERT_EQUAL_UINT(2, store.files.size());

        store.failRename = false;
        TEST_ASSERT_EQUAL_UINT(1, queue.persistEpochs(clock));
        TEST_ASSERT_EQUAL_UINT(0, queue.persistEpochs(clock));  // uma vez só
        // montada sem hora e gravada depois: entra na chamada seguinte
        queue.push(unstamped(3, 7));
        TEST_ASSERT_EQUAL_UINT(1, queue.persistEpochs(clock));
        TEST_ASSERT_EQUAL_UINT(3, store.files.size());
        TEST_ASSERT_EQUAL_UINT(3, queue.size());
    }

    // desligada antes de enviar
    TripQueue restarted(store, log, 100);
    restarted.begin();
    const uint32_t seqs[] = {1, 2, 3};
    const int64_t starts[] = {epoch - 60, 0, epoch - 60};
    const int64_t ends[] = {epoch - 30, 0, epoch - 30};
    for (int i = 0; i < 3; ++i) {
        TripRecord got = {};
        TEST_ASSERT_TRUE(restarted.peekOldest(&got));
        TEST_ASSERT_EQUAL_UINT32(seqs[i], got.seq);
        TEST_ASSERT_TRUE(starts[i] == got.startEpoch);
        TEST_ASSERT_TRUE(ends[i] == got.endEpoch);
        TEST_ASSERT_EQUAL_STRING("30751FEB705C5904E3D50D70", got.tags.tags[0]);
        if (i == 0) {
            TripClock nextBoot(log, 8);
            char body[TRIP_JSON_MAX];
            TEST_ASSERT_TRUE(toBody(got, nextBoot, body, sizeof(body)) > 0);
            TEST_ASSERT_NOT_NULL(strstr(body, "\"start\":\"2026-11-05T13:59:00-03:00\""));
            TEST_ASSERT_NOT_NULL(strstr(body, "\"end\":\"2026-11-05T13:59:30-03:00\""));
        }
        restarted.removeOldest();
    }
}

int main(int argc, char** argv) {
    if (argc > 1) g_filter = argv[1];
    UNITY_BEGIN();
    RUN(test_push_peek_remove_is_fifo);
    RUN(test_sto03_queue_survives_restart);
    RUN(test_orphan_tmp_is_ignored_on_boot);
    RUN(test_full_at_max_trips_or_below_64kb_free);
    RUN(test_move_oldest_to_deadletter);
    RUN(test_corrupt_record_does_not_block_the_queue);
    RUN(test_edge03_mount_failure_formats_once);
    RUN(test_sto04_persists_epochs_when_time_becomes_valid);
    const int failures = UNITY_END();
    return g_selected == 0 ? 1 : failures;
}
