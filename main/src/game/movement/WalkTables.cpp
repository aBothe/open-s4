/**
 * @file WalkTables.cpp
 * @brief WalkTables (game::movement, the global tables of the walkers; WalkTables.hpp)
 * @details
 *   0x525D80 ReleaseCellReset (cdecl, no arguments; plain ret): when the pending dword at 0x9F8CAC is nonzero, the cell
 *   influence flag is cleared (CWalkingCells::ClearResetFlag, 0x51BDF0) and the pending dword is set to 0.
 *   0x525CE0 Initialize (cdecl, no arguments; plain ret): the table setup. The order of the original is kept: the release
 *   first, then the zeroed tables, the id table set to -1, the two pair lists, CWalkingCells::Reset (0x51BDD0) and the
 *   pending dword set to 1. Table layout checked on the listing: 0x9A4190 + 0x5280 * 4 = 0x9B8B90 (the type table),
 *   0x9B8CAC + 0x10000 * 4 = 0x9F8CAC (the pending dword). Both owners are unknown; the names are by use.
 *   Called from 0x4E57FC and 0x4E63FB; whether a test run reaches it was not measured. The tables are read by the walkers.
 */

/* WalkTables.cpp - WalkTables (WalkTables.hpp): 0x525CE0 and 0x525D80 */
#include "msvc6.h"
#include "game/movement/WalkTables.hpp"
#include "game/movement/CWalkingCells.hpp"

namespace game {
namespace movement {

namespace {

/* the unnamed table of 0x5280 dwords, zeroed by Initialize (ends where the type table 0x9B8B90 starts) */
const uintptr_t kUnnamedTable = EXE_ADDRESS(0x009A4190u);
/* the count of dwords in that table */
constexpr uint32_t kUnnamedTableCount = 0x5280u;
/* the type table of 0x46 dwords, indexed by the word at +0x0C (WalkTables::TypeValueB, 0x9B8B90) */
constexpr uint32_t kTypeValueBCount = 0x46u;
/* the id table of 0x10000 dwords (0x9B8CAC), -1 when an id is not registered */
const uintptr_t kIdTable = EXE_ADDRESS(0x009B8CACu);
constexpr uint32_t kIdTableCount = 0x10000u;
/* the type table of 6 dwords (0x9A4174) */
const uintptr_t kTypeValueATable = EXE_ADDRESS(0x009A4174u);
constexpr uint32_t kTypeValueACount = 6u;
/* the pair lists: records of (key, value) dwords; a negative key ends the list */
const uintptr_t kPairListB = EXE_ADDRESS(0x005F95D0u);
const uintptr_t kPairListA = EXE_ADDRESS(0x005F96C0u);

int32_t *DwordTable(uintptr_t address)
{
    return reinterpret_cast<int32_t *>(address);
}

/* the records of a pair list fill a dword table: table[key] = value, while key >= 0 */
void FillFromPairs(int32_t *table, uintptr_t list)
{
    const int32_t *record = reinterpret_cast<const int32_t *>(list);
    for (; record[0] >= 0; record += 2)
        table[record[0]] = record[1];
}

} /* namespace */

/* 0x525D80 */
void WalkTables::ReleaseCellReset()
{
    if (CellResetPending() != 0) {
        CWalkingCells::ClearResetFlag();
        CellResetPending() = 0;
    }
}

/* 0x525CE0 */
void WalkTables::Initialize()
{
    ReleaseCellReset();

    int32_t *const unnamed = DwordTable(kUnnamedTable);
    for (uint32_t i = 0; i < kUnnamedTableCount; ++i)
        unnamed[i] = 0;

    int32_t *const typeB = WalkTables::TypeValueB();
    for (uint32_t i = 0; i < kTypeValueBCount; ++i)
        typeB[i] = 0;

    int32_t *const ids = DwordTable(kIdTable);
    for (uint32_t i = 0; i < kIdTableCount; ++i)
        ids[i] = -1;

    int32_t *const typeA = DwordTable(kTypeValueATable);
    for (uint32_t i = 0; i < kTypeValueACount; ++i)
        typeA[i] = 0;

    FillFromPairs(typeB, kPairListB);
    FillFromPairs(typeA, kPairListA);

    CWalkingCells::Reset();
    CellResetPending() = 1;
}

} /* namespace movement */
} /* namespace game */

void CC_CDECL S4R_WalkTables_ReleaseCellReset()
{
    game::movement::WalkTables::ReleaseCellReset();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_WalkTables_Initialize()
{
    game::movement::WalkTables::Initialize();
    S4R_NO_TAIL_JUMP();
}
