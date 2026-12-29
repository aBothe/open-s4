/*
 * EventSendTables.cpp - SendTableEvent (0x4B4D50): two row tables (0x5D78B0 and 0x5D78C4, one row pointer per a) are read at
 * b + 2; when the first value is in 1..0x55 or 0x65..0x73, the effects of CLogic get seven arguments (PlaceResourceEntry, slot 4).
 */
#include "config/MagicConfigTables.hpp"
#include "msvc6.h"
#include "game/simulation/CLogic.hpp"
#include "game/CEffects.hpp"
#include "game/simulation/EventSendTables.hpp"

/* 0x4B4D50 (cdecl, four stack arguments; ret 0). The original reads the two row values at b + 2 (the eight-byte header of
   each row is skipped), keeps the second value only when it is in 1..0x6C (else 0), and calls slot 4 (PlaceResourceEntry) of the effects
   with (first, second, c, d, 0, 0, 0). No checks on a or on the sender, as the original. */
void CC_CDECL S4R_EventSendTables_4B4D50(int a, int b, int c, int d)
{
    using namespace game::simulation;
    const int32_t first = ::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellEffects)[a][b + 2];
    int32_t second = ::config::MagicConfigTables::Rows(::config::MagicConfigTables::SpellSoundEffects)[a][b + 2];

    const bool inRange = (first > 0 && first < 0x56) || (first > 0x64 && first < 0x74);
    if (!inRange)
        return;

    if (second <= 0 || second >= 0x6D)
        second = 0;

    CLogic::Current()->effects->PlaceResourceEntry(first, second, c, d, 0, 0, 0);
}
