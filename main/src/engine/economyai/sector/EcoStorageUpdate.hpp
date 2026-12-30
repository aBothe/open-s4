/*
 * EcoStorageUpdate.hpp - two functions of the EcoSectorStorage of EconomyAI.dll that the record scan (0x1980B6C0) runs:
 * 0x1980FD10 reads the manager's events and updates the records, and 0x1980F950 (called by it) hands goods amounts to a
 * unit. Both are thiscall with the storage as this; they are static members here, apart from EcoSectorStorage. The class
 * name and the function names are guesses.
 */
#ifndef S4R_ENGINE_ECONOMYAI_ECOSTORAGEUPDATE_HPP
#define S4R_ENGINE_ECONOMYAI_ECOSTORAGEUPDATE_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::economyai {

class EcoSectorStorage;

class EcoStorageUpdate {
public:
    /* one event of the manager's queue (the queue's slot 2 writes it) */
    struct ManagerEvent {
        int32_t type;
        int32_t first;
        int32_t second;
        int32_t third;
    };

    /* 0x1980F950 (thiscall, two arguments: two packed pairs of 16-bit amounts; ret 8; al 0) */
    static bool GiveAmountsToUnit(EcoSectorStorage &storage, int32_t firstAmounts, int32_t secondAmounts);

    /* 0x1980FD10 (thiscall, no arguments; ret 0; returns al): true when at least one event was taken into account */
    static bool ProcessManagerEvents(EcoSectorStorage &storage);
};

/* hook thunks: the original calling convention and ret N */
bool CC_THISCALL S4R_EcoStorageUpdate_GiveAmountsToUnit(EcoSectorStorage *self, int32_t firstAmounts, int32_t secondAmounts);
bool CC_THISCALL S4R_EcoStorageUpdate_ProcessManagerEvents(EcoSectorStorage *self);

} /* namespace engine::economyai */

#endif
