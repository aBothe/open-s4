/*
 * MapCatalog_PlayerCells.cpp - the player part of MapAccess.dll's catalog (engine::mapaccess::MapCatalog): CopyPlayer (0x19C02950,
 * copies a record and the player cells of all setups from one player to another) and CheckSetupPlayerCells (0x19C02F70, the
 * consistency check of the cells of every setup). Both names are guesses; the listings show only the steps named in the comments.
 */
#include "msvc6.h"
#include "engine/mapaccess/MapCatalog.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* the setups the copy runs over (the listing's loop bound is the constant 10, not the setup count) */
const unsigned kCopiedSetupCount = 10;
/* the local array of the check: one entry per possible player value (the listing's eight dwords) */
const unsigned kPlayerMarkCount = 8;

} /* namespace */

/* 0x19C02950: thiscall, two arguments sourcePlayer, targetPlayer; ret 8 */
void MapCatalog::CopyPlayer(unsigned sourcePlayer, unsigned targetPlayer)
{
    if (sourcePlayer == targetPlayer)
        return;
    records[targetPlayer].b = RecordB(sourcePlayer);
    records[targetPlayer].c = RecordC(sourcePlayer);
    records[targetPlayer].a = RecordA(sourcePlayer);
    SetRecordName(targetPlayer, RecordName(sourcePlayer));
    for (unsigned s = 0; s < kCopiedSetupCount; ++s) {
        Flag1(targetPlayer, s) = Flag1(sourcePlayer, s);
        Flag2(targetPlayer, s) = Flag2(sourcePlayer, s);
    }
}

/* 0x19C02F70: thiscall, no arguments; ret 0; returns 1 or 0 in eax. The loop over setups and players is the listing's: the
   player index of the cell is i + 1 for the cell at +0x2B2 + 16 * s + 2 * i (Flag2(i + 1, s)). */
int MapCatalog::CheckSetupPlayerCells()
{
    const int32_t setupTotal = static_cast<int32_t>(setupCount);
    if (setupTotal <= 0)
        return 1;
    const int32_t recordTotal = static_cast<int32_t>(recordCount);
    for (unsigned s = 0; s < static_cast<unsigned>(setupTotal); ++s) {
        uint32_t counts[kPlayerMarkCount] = {0, 0, 0, 0, 0, 0, 0, 0};
        for (int32_t i = 0; i < recordTotal; ++i) {
            const uint32_t value = Flag2(static_cast<unsigned>(i + 1), s);
            if (value == 0xFF)
                continue;
            if (static_cast<int32_t>(value) >= recordTotal)
                return 0;
            /* the original writes counts[value] here without a bound check; recordCount is at most 8 for a catalog that AddRecord filled */
            counts[value] = 1;
        }
        if (counts[0] == 0)
            return 0;
        /* the marks must be a prefix: once one is zero, every later one is zero */
        bool inPrefix = true;
        for (unsigned j = 0; j < kPlayerMarkCount; ++j) {
            if (inPrefix) {
                if (counts[j] == 0)
                    inPrefix = false;
            } else if (counts[j] != 0) {
                return 0;
            }
        }
    }
    return 1;
}

/* 0x19C02950 hook entry (thiscall, two arguments sourcePlayer, targetPlayer; ret 8) */
void CC_THISCALL S4R_MapCatalog_CopyPlayer(MapCatalog *self, unsigned sourcePlayer, unsigned targetPlayer)
{
    self->CopyPlayer(sourcePlayer, targetPlayer);
}

/* 0x19C02F70 hook entry (thiscall, no arguments; ret 0) */
int CC_THISCALL S4R_MapCatalog_CheckSetupPlayerCells(MapCatalog *self) { return self->CheckSetupPlayerCells(); }

} /* namespace mapaccess */
} /* namespace engine */
