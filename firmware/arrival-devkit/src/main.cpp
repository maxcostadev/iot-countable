// Chegada (ESP32 DevKit): fotocélula e LoRa no superloop; o portal roda na própria task.
// A chegada não chama a API (CFG-13).
#include <Arduino.h>
#include <Preferences.h>
#include <esp_system.h>

#include "arrival_machine.h"
#include "measurements.h"
#include "beam_input.h"
#include "config.h"
#include "lora_radio.h"
#include "nvs_config.h"
#include "portal_server.h"
#include "reliable_sender.h"

namespace {

NvsConfigStore store;
BeamInput beamInput;
LoraRadio radio;
ReliableSender sender;
SharedLog* logger;
BeamFilter* filter;
ArrivalMachine* machine;
uint16_t networkId;
bool awaitingAck = false;

// Medições para a página: o loop publica, a portalTask copia. O mutex só cobre a cópia da
// struct (SYNC-10, CFG-10).
const uint32_t MEASURE_PERIOD_MS = 200;  // no máximo 5 por segundo
SemaphoreHandle_t measureMutex;
Measurements published;
uint32_t lastPublishMs = 0;

void publishMeasurements(uint32_t nowMs) {
    if (nowMs - lastPublishMs < MEASURE_PERIOD_MS) return;
    lastPublishMs = nowMs;
    Measurements m;
    for (const BeamCut& cut : filter->lastCuts()) {
        m.cuts.push_back(MeasuredCut{cut.durationMs, cut.counted});
    }
    m.hasSignal = radio.hasSignal();
    m.signalDbm = radio.lastRssiDbm();
    m.signalMs = radio.lastSignalMs();
    xSemaphoreTake(measureMutex, portMAX_DELAY);
    published = m;
    xSemaphoreGive(measureMutex);
}

// Roda na portalTask.
void fillStatus(PortalStatus* status) {
    xSemaphoreTake(measureMutex, portMAX_DELAY);
    status->measurements = published;
    xSemaphoreGive(measureMutex);
    status->measurements.nowMs = millis();
}

DeviceConfig defaultConfig() {
    DeviceConfig d = DeviceConfig();
    strlcpy(d.deviceId, DEVICE_ID, sizeof(d.deviceId));
    d.networkId = NETWORK_ID;
    d.tripTimeoutMs = TRIP_TIMEOUT_MS;
    d.groupWindowMs = GROUP_WINDOW_MS;
    d.beamDebounceMs = BEAM_DEBOUNCE_MS;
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

// Conta os boots no namespace `ids`, que o BOOT de 10 s não apaga (PWR-03, CFG-08).
uint32_t nextBootId() {
    Preferences prefs;
    if (!prefs.begin("ids", false)) return 0;  // 0 = NVS indisponível
    const uint32_t bootId = prefs.getUInt("boot", 0) + 1;
    prefs.putUInt("boot", bootId);
    prefs.end();
    return bootId;
}

void handleBeam(uint32_t cutAtMs) {
    logger->log("beam");
    const ArrivalAction action = machine->onBeam(cutAtMs);
    if (action.type == ArrivalActionType::SendArrived) {
        sender.send(action.frame, millis());
        awaitingAck = true;
    }
}

void handleFrame(const Frame& frame) {
    if (frame.type == FRAME_DEPART) {
        logger->log("lora rx DEPART");
        radio.transmit(machine->onDepart(frame.seq, millis()).frame);
    } else if (frame.type == FRAME_ACK) {
        sender.onAck(frame.seq);
    }
}

}  // namespace

void setup() {
    Serial.begin(115200);
    logger = new SharedLog();
    measureMutex = xSemaphoreCreateMutex();
    char line[48];
    snprintf(line, sizeof(line), "boot: reason=%s", resetReason());
    logger->log(line);
    snprintf(line, sizeof(line), "boot: bootId=%lu", static_cast<unsigned long>(nextBootId()));
    logger->log(line);

    const DeviceConfig defaults = defaultConfig();
    const DeviceConfig config = loadConfig(store, defaults);
    networkId = config.networkId;
    filter = new BeamFilter(config.beamDebounceMs);
    machine = new ArrivalMachine(config.networkId, config.tripTimeoutMs, config.groupWindowMs,
                                 *logger);

    beamInput.begin(PIN_BEAM);
    radio.begin({PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_NSS, PIN_LORA_RST,
                 PIN_LORA_DIO0},
                *logger);
    portalServerStart(
        {config, defaults, false, PIN_BOOT_BUTTON, &store, logger, fillStatus});
}

void loop() {
    uint32_t cutAtMs;
    while (beamInput.poll(*filter, &cutAtMs)) handleBeam(cutAtMs);

    Frame frame;
    if (radio.poll(networkId, &frame)) handleFrame(frame);

    machine->tick(millis());
    publishMeasurements(millis());

    if (sender.poll(millis(), &frame)) {
        logger->log("lora tx ARRIVED");
        machine->stampDelay(&frame, millis());  // cada envio leva o atraso até agora
        radio.transmit(frame);
    } else if (awaitingAck && sender.gaveUp()) {
        awaitingAck = false;
        logger->log("lora: no ack");
    }
    delay(1);
}
