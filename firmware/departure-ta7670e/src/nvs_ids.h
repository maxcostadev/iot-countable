// IdSource no NVS, namespace `ids` (separado do `portal`: o BOOT não apaga o seq nem o bootId).
// DEP-01, STO-04. Use de uma só task depois do begin().
#pragma once

#include "departure_machine.h"

class NvsIds : public IdSource {
public:
    // Uma vez no boot: incrementa o bootId e lê o último seq. false se o NVS não gravou.
    bool begin();
    void newUuid(char out[37]) override;
    uint32_t nextSeq() override;
    uint32_t bootId() override { return bootId_; }

private:
    uint32_t seq_ = 0;
    uint32_t bootId_ = 0;
};
