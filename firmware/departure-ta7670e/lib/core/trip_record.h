// Uma viagem completa: o que vai para a fila e depois para a API.
#pragma once

#include <stdint.h>

#include "tag_window.h"

struct TripRecord {
    char id[37];                  // UUID v4
    uint32_t seq, bootId;
    uint32_t startMs, endMs;      // millis() do boot bootId
    int64_t startEpoch, endEpoch; // 0 = gravado sem hora (STO-04/05); != 0 = hora real (STO-06)
    TagList tags;                 // tags.count = passengers
};
