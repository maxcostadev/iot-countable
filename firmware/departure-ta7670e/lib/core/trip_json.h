// Corpo do POST /tirolesa/trips e formato dos arquivos da fila
// (RFID-04, RFID-05, STO-02, STO-04..06).
#pragma once

#include <stddef.h>

#include "trip_clock.h"
#include "trip_record.h"

static const size_t TRIP_JSON_MAX = 1024;  // cabe um registro com 2 tags, nos dois formatos

// Devolvem o número de caracteres escritos (sem o '\0'), ou 0 se não cabe em `cap`.
// toBody: hora gravada no registro; senão os millis do boot em curso; senão 1970-01-01T00:00:00-03:00
// para o início e início + duração para o fim (STO-05). passengers é no mínimo 1 (RFID-05).
size_t toBody(const TripRecord& record, const TripClock& clock, char* out, size_t cap);
size_t toStored(const TripRecord& record, char* out, size_t cap);
// false se o texto não é um registro completo; `out` só muda quando devolve true.
bool fromStored(const char* json, TripRecord* out);
