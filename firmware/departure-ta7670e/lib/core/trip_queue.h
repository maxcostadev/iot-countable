// Fila FIFO durável, um arquivo por viagem (STO-03, DEP-06, SYNC-06, SYNC-07, EDGE-03).
// /q/<seq com 10 dígitos>.json, gravado em .tmp e renomeado; os recusados vão para /dl/.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "departure_machine.h"
#include "event_log.h"
#include "file_store.h"
#include "trip_clock.h"
#include "trip_record.h"

// Mutex usado em cada operação, nunca durante a rede (SYNC-10).
class ILock {
public:
    virtual ~ILock() {}
    virtual void lock() = 0;
    virtual void unlock() = 0;
};

class TripQueue : public IStorageGauge {
public:
    static const size_t MIN_FREE_BYTES = 64 * 1024;

    TripQueue(IFileStore& store, ILog& log, size_t maxTrips, ILock* lock = nullptr)
        : store_(store), log_(log), maxTrips_(maxTrips), lock_(lock) {}

    // Uma vez no boot, antes de qualquer outra chamada. false = sem sistema de arquivos.
    bool begin();
    bool push(const TripRecord& record);
    // Regrava com epoch as viagens deste boot que entraram sem hora (STO-04), para sobreviverem
    // ao desligamento. Barata sem pendências: chamar a cada volta do loop.
    // Devolve quantas regravou; as que falham são tentadas de novo.
    size_t persistEpochs(const TripClock& clock);
    // A viagem de menor seq. Arquivo ilegível vai para /dl/ e a fila segue.
    bool peekOldest(TripRecord* out);
    bool removeOldest();
    bool moveOldestToDeadletter();
    size_t size();
    bool full() override;

private:
    class Guard {
    public:
        explicit Guard(ILock* lock) : lock_(lock) {
            if (lock_) lock_->lock();
        }
        ~Guard() {
            if (lock_) lock_->unlock();
        }

    private:
        ILock* lock_;
    };

    bool write(const TripRecord& record);
    bool deadletterOldest();

    IFileStore& store_;
    ILog& log_;
    size_t maxTrips_;
    ILock* lock_;
    std::vector<uint32_t> seqs_;  // em ordem crescente
    // Gravadas sem hora desde o boot; as de outro boot não têm como ser convertidas.
    std::vector<uint32_t> unstamped_;
};
