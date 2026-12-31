/**
 * @file PackedCodeTable_Destruct.cpp
 * @brief io::PackedCodeTable::Destruct (0x5A01A0): frees the code table and the symbol counts of the packed codec
 */

#include "io/PackedEncoder.hpp"
#include "util/GameHeap.hpp"
#include "UnwindGuard.hpp"

namespace io {

/* 0x5A01A0 (thiscall, no arguments; ret 0). Order: the table (+8) is freed first, then the counts (+0). The original's exception
 * scope (unwind action 0x5C05F0: it frees the counts) covers the table's free; it is armed until the counts are freed. */
void PackedCodeTable::Destruct()
{
    msvc6::UnwindGuard freeCounts([this] { util::Free(counts); });
    util::Free(table);
    freeCounts.Dismiss();
    util::Free(counts);
}

} // namespace io

namespace io {

void CC_THISCALL S4R_PackedCodeTable_Destruct(io::PackedCodeTable *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}

} // namespace io
