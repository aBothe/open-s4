/* game/CGameSettings_RandomizeEntries.cpp - RandomizeEntries (0x4D0E10) of the game settings */
#include "msvc6.h"
#include "game/CGameSettings.hpp"

namespace {
constexpr int kEntryCount = 7;      /* the entries at m_2d4 that are filled (the loop ends at 7) */
constexpr int kEntryValues = 0x2B;  /* a new entry is rand() % 43 */

/* the values that an entry must not keep (the listing's cmp chain, 0x4D0E2A..0x4D0E6E): 0, 1, 2, 5, 6, 0x0D, 0x11, 0x13,
 * 0x17, 0x1A, 0x1E, 0x23, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A */
bool IsExcludedEntry(uint8_t value)
{
    switch (value) {
    case 0: case 1: case 2: case 5: case 6: case 0x0D: case 0x11: case 0x13: case 0x17:
    case 0x1A: case 0x1E: case 0x23: case 0x25: case 0x26: case 0x27: case 0x28: case 0x29: case 0x2A:
        return true;
    default:
        return false;
    }
}
}

namespace game {

/* 0x4d0e10 (thiscall in the listing, but the object in ecx is not read: the bytes are the current settings' (0x7B65C0)
 * m_2d4 array; ret 0). Each of the seven entries is kept when it is not excluded and does not repeat an earlier entry
 * (ByteRepeatsBefore). Otherwise it is replaced by rand() % 43, and the same index is checked again. The name is a guess. */
void CGameSettings::RandomizeEntries()
{
    uint8_t *entries = reinterpret_cast<uint8_t *>(&Current()->m_2d4);
    int i = 0;
    while (i < kEntryCount) {
        if (IsExcludedEntry(entries[i]) || ByteRepeatsBefore(i)) {
            entries[i] = static_cast<uint8_t>(crt_rand() % kEntryValues);
            continue;
        }
        ++i;
    }
}

}

/* hook entry point for 0x4D0E10: thiscall, no arguments, no result (the object is not used) */
void CC_THISCALL S4R_CGameSettings_RandomizeEntries(game::CGameSettings *self)
{
    (void)self;
    game::CGameSettings::RandomizeEntries();
    S4R_NO_TAIL_JUMP();
}
