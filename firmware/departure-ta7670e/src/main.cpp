// Partida (LilyGO T-A7670E, só Wi-Fi). Três tasks:
//  - tripTask (core 1): fotocélula, R200, LoRa, máquina da viagem e gravação na fila;
//  - netTask (core 0): NTP, DS3231 e envio à API;
//  - portalTask (core 0, em portal_server): portal e Wi-Fi.
// Nenhuma operação de rede segura a tripTask (SYNC-10): cada task de rede e de viagem tem o
// próprio TripClock, a hora NTP passa por uma fila e o mutex da TripQueue só cobre arquivos.
#include <Arduino.h>
#include <WiFi.h>
#include <esp_system.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#include <atomic>

#include "beam_input.h"
#include "config.h"
#include "departure_machine.h"
#include "heartbeat_log.h"
#include "littlefs_store.h"
#include "lora_radio.h"
#include "measurements.h"
#include "net_client.h"
#include "nvs_config.h"
#include "nvs_ids.h"
#include "portal_server.h"
#include "r200_uart.h"
#include "reliable_sender.h"
#include "rtc_ds3231.h"
#include "sync_orchestrator.h"
#include "tag_window.h"
#include "trip_clock.h"
#include "trip_queue.h"

namespace {

class QueueLock : public ILock {
public:
    QueueLock() : mutex_(xSemaphoreCreateMutex()) {}
    void lock() override { xSemaphoreTake(mutex_, portMAX_DELAY); }
    void unlock() override { xSemaphoreGive(mutex_); }

private:
    SemaphoreHandle_t mutex_;
};

struct NtpSample {
    int64_t epochUtc;
    uint32_t atMillis;
};

NvsConfigStore store;
NvsIds ids;
LittleFsStore files;
RtcDs3231 rtc;
BeamInput beamInput;
LoraRadio radio;
ReliableSender sender;

// Criados no setup, depois do log; vivem até o reinício.
SharedLog* logger;
QueueLock* queueLock;
TripQueue* tripQueue;
TripClock* tripClock;  // da tripTask
TripClock* netClock;   // da netTask
TagWindow* window;
R200Uart* reader;
BeamFilter* filter;
DepartureMachine* machine;
HttpsClient* https;
SyncOrchestrator* syncer;
HeartbeatLog* heartbeats;  // o mutex dele também cobre o netClock, que a portalTask lê via rows()
QueueLock* heartbeatLock;  // só da netTask e da portalTask: a tripTask nunca o usa (SYNC-10)

// Medições para a página: a tripTask publica, a portalTask copia. O mutex só cobre a cópia da
// struct (SYNC-10, CFG-10).
const uint32_t MEASURE_PERIOD_MS = 200;  // no máximo 5 por segundo
SemaphoreHandle_t measureMutex;
Measurements published;
std::atomic<uint32_t> publishedTagged(0);
std::atomic<uint32_t> publishedUntagged(0);
bool hasLastTrip = false;  // só da tripTask
uint32_t lastTripMs = 0;
uint32_t lastPublishMs = 0;

uint16_t networkId;
bool awaitingAck = false;
QueueHandle_t ntpSamples;
std::atomic<bool> justEnqueued(false);
std::atomic<uint32_t> statusEpoch(0);  // hora para a página de status; 0 = sem hora

DeviceConfig defaultConfig() {
    DeviceConfig d = DeviceConfig();
    strlcpy(d.deviceId, DEVICE_ID, sizeof(d.deviceId));
    d.networkId = NETWORK_ID;
    d.tripTimeoutMs = TRIP_TIMEOUT_MS;
    d.groupWindowMs = GROUP_WINDOW_MS;
    d.beamDebounceMs = BEAM_DEBOUNCE_MS;
    d.rfidTxPowerDbm = RFID_TX_POWER_DBM;
    d.rfidWindowMs = RFID_WINDOW_MS;
    strlcpy(d.portalUser, PORTAL_USER, sizeof(d.portalUser));
    strlcpy(d.portalPassword, PORTAL_PASSWORD, sizeof(d.portalPassword));
    strlcpy(d.apPassword, AP_PASSWORD, sizeof(d.apPassword));
    return d;
}

const char* resetReason() {
    switch (esp_reset_reason()) {
        case ESP_RST_POWERON: return "power on";
        case ESP_RST_EXT: return "external pin";
        case ESP_RST_SW: return "software";
        case ESP_RST_PANIC: return "panic";
        case ESP_RST_INT_WDT:
        case ESP_RST_TASK_WDT:
        case ESP_RST_WDT: return "watchdog";
        case ESP_RST_BROWNOUT: return "brownout";
        case ESP_RST_DEEPSLEEP: return "deep sleep";
        default: return "unknown";
    }
}

uint32_t millisNow() { return millis(); }

// Portal task.
void fillStatus(PortalStatus* status) {
    status->queueSize = tripQueue->size();
    status->tripsWithTag = publishedTagged;
    status->tripsWithoutTag = publishedUntagged;
    for (const AbsenceRow& row : heartbeats->rows(millis())) {
        status->absences.push_back(PortalAbsence{row.start, row.end, row.duration, row.reason});
    }
    xSemaphoreTake(measureMutex, portMAX_DELAY);
    status->measurements = published;
    xSemaphoreGive(measureMutex);
    status->measurements.nowMs = millis();
    const uint32_t epoch = statusEpoch;
    if (epoch == 0) return;
    char iso[26];
    TripClock::formatIso(epoch, iso);
    status->time = iso;
}

// tripTask: copia o que a página mostra e troca a struct sob o mutex.
void publishMeasurements(uint32_t nowMs) {
    if (nowMs - lastPublishMs < MEASURE_PERIOD_MS) return;
    lastPublishMs = nowMs;
    Measurements m;
    m.nowMs = nowMs;
    m.hasTripDuration = hasLastTrip;
    m.tripDurationMs = lastTripMs;
    for (const BeamCut& cut : filter->lastCuts()) {
        m.cuts.push_back(MeasuredCut{cut.durationMs, cut.counted});
    }
    for (const TagSeen& tag : window->lastTags()) {
        m.tags.push_back(MeasuredTag{tag.epc, tag.lastMs});
    }
    m.readerResponding = reader->responding(nowMs);
    m.hasSignal = radio.hasSignal();
    m.signalDbm = radio.lastRssiDbm();
    m.signalMs = radio.lastSignalMs();
    publishedTagged = machine->tripsWithTag();
    publishedUntagged = machine->tripsWithoutTag();
    xSemaphoreTake(measureMutex, portMAX_DELAY);
    published = m;
    xSemaphoreGive(measureMutex);
}

void handleAction(const Action& action) {
    switch (action.type) {
        case ActionType::OpenTrip:
            sender.send(action.frame, millis());
            awaitingAck = true;
            break;
        case ActionType::Pending:
        case ActionType::DuplicateAck:
        case ActionType::Unknown:
            radio.transmit(action.frame);  // ACK (LORA-01, LORA-03)
            break;
        case ActionType::Complete:
            hasLastTrip = true;
            lastTripMs = action.record.endMs - action.record.startMs;
            // a falha já sai no log da TripQueue
            if (tripQueue->push(action.record)) {
                logger->log("trip stored");
                justEnqueued = true;
            }
            break;
        default:
            break;
    }
}

void transmitDue() {
    Frame frame;
    if (sender.poll(millis(), &frame)) {
        logger->log("lora tx DEPART");  // antes de transmitir, que bloqueia
        radio.transmit(frame);
    } else if (awaitingAck && sender.gaveUp()) {
        awaitingAck = false;
        logger->log("lora: no ack");
    }
}

void handleFrame(const Frame& frame) {
    if (frame.type == FRAME_ARRIVED) {
        logger->log("lora rx ARRIVED");
        handleAction(machine->onArrived(frame.seq, frame.delayMs, millis()));
    } else if (frame.type == FRAME_ACK) {
        sender.onAck(frame.seq);
    }
}

void tripTask(void*) {
    for (;;) {
        NtpSample sample;
        if (xQueueReceive(ntpSamples, &sample, 0) == pdTRUE) {
            tripClock->fromNtp(sample.epochUtc, sample.atMillis);
        }

        uint32_t cutAtMs;
        while (beamInput.poll(*filter, &cutAtMs)) {
            logger->log("beam");
            handleAction(machine->onBeam(cutAtMs));
            transmitDue();  // o DEPART sai antes do resto da volta
        }

        Frame frame;
        if (radio.poll(networkId, &frame)) handleFrame(frame);

        reader->poll(millis(), *window);
        handleAction(machine->tick(millis(), *window, *tripClock));
        window->prune(millis());  // sempre depois do tick
        transmitDue();
        publishMeasurements(millis());

        tripQueue->persistEpochs(*tripClock);  // STO-04
        statusEpoch = static_cast<uint32_t>(tripClock->toEpoch(millis(), ids.bootId()));
        vTaskDelay(1);
    }
}

bool ntpStarted = false;  // só da netTask

// false enquanto o NTP não respondeu.
bool readNtp() {
    NtpSample sample;
    if (!ntpStarted || !ntpRead(&sample.epochUtc, &sample.atMillis)) return false;
    heartbeatLock->lock();  // a portalTask lê o netClock em rows()
    netClock->fromNtp(sample.epochUtc, sample.atMillis);
    heartbeatLock->unlock();
    xQueueOverwrite(ntpSamples, &sample);
    if (netClock->rtcWriteDue(millis())) rtc.write(netClock->toEpoch(millis(), ids.bootId()));
    return true;
}

void startNtp() {
    if (ntpStarted || WiFi.status() != WL_CONNECTED) return;
    ntpBegin();
    ntpStarted = true;
}

// Na netTask, entre o heartbeat e as viagens: até 10 s pela primeira hora (STO-05).
void awaitNtp() {
    startNtp();
    const uint32_t since = millis();
    while (!readNtp() && millis() - since < 10000) vTaskDelay(pdMS_TO_TICKS(100));
}

void netTask(void*) {
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(100));
        startNtp();
        if (!SyncOrchestrator::mayStart(ntpStarted, millis())) continue;
        readNtp();
        heartbeats->tick(millis());

        const bool enqueued = justEnqueued.exchange(false);
        if (syncer->due(millis(), enqueued)) {
            syncer->runRound(millis());
            if (syncer->shouldResetWifi()) portalServerRequestWifiReset();
        }
    }
}

}  // namespace

void setup() {
    pinMode(PIN_MODEM_POWER, OUTPUT);
    digitalWrite(PIN_MODEM_POWER, LOW);  // modem e SD desligados (PWR-06)

    Serial.begin(115200);
    logger = new SharedLog();
    char line[48];
    snprintf(line, sizeof(line), "boot: reason=%s", resetReason());
    logger->log(line);
    if (!ids.begin()) logger->log("boot: nvs write failed");
    snprintf(line, sizeof(line), "boot: bootId=%lu", static_cast<unsigned long>(ids.bootId()));
    logger->log(line);

    const DeviceConfig defaults = defaultConfig();
    const DeviceConfig config = loadConfig(store, defaults);
    networkId = config.networkId;

    // a hora do DS3231 antes de qualquer viagem (CLK-02)
    tripClock = new TripClock(*logger, ids.bootId());
    tripClock->fromRtc(rtc.begin(PIN_RTC_SDA, PIN_RTC_SCL), millis());
    netClock = new TripClock(*tripClock);

    queueLock = new QueueLock();
    tripQueue = new TripQueue(files, *logger, MAX_QUEUED_TRIPS, queueLock);
    if (!tripQueue->begin()) logger->log("storage: unavailable");

    filter = new BeamFilter(config.beamDebounceMs);
    window = new TagWindow(*logger, config.rfidWindowMs);
    machine = new DepartureMachine(config.networkId, config.tripTimeoutMs, config.groupWindowMs,
                                   ids, *tripQueue, *logger);
    https = new HttpsClient(API_BASE_URL, API_ROOT_CA, *logger);
    syncer = new SyncOrchestrator(*https, *tripQueue, *netClock, *logger, API_BASE_URL,
                                  API_DEVICE_KEY, API_DEVICE_KEY_PLACEHOLDER, millisNow);
    syncer->setTimeHook(awaitNtp);
    heartbeatLock = new QueueLock();
    heartbeats = new HeartbeatLog(*logger, *netClock, ids.bootId(), &files, heartbeatLock);
    heartbeats->begin();  // depois do TripQueue::begin(), que monta o LittleFS
    syncer->setHeartbeatMonitor(heartbeats);
    measureMutex = xSemaphoreCreateMutex();
    ntpSamples = xQueueCreate(1, sizeof(NtpSample));

    beamInput.begin(PIN_BEAM);
    radio.begin({PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_NSS, PIN_LORA_RST,
                 PIN_LORA_DIO0},
                *logger);
    reader = new R200Uart(*logger);
    reader->begin(PIN_R200_RX, PIN_R200_TX, config.rfidTxPowerDbm, millis());

    portalServerStart(
        {config, defaults, true, PIN_BOOT_BUTTON, &store, logger, fillStatus});
    // pilhas folgadas: a viagem (~600 B) e o JSON (1 KB) vão na pilha; a netTask leva o TLS
    xTaskCreatePinnedToCore(tripTask, "trip", 12288, nullptr, 3, nullptr, 1);
    xTaskCreatePinnedToCore(netTask, "net", 16384, nullptr, 1, nullptr, 0);
}

void loop() { vTaskDelete(nullptr); }
