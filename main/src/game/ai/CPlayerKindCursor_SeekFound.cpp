/**
 * @file CPlayerKindCursor_SeekFound.cpp
 * @brief S4R_CPlayerKindCursor_SeekFound (0x50C1D0), the entry that the NextBuilding wrapper and the setup call.
 */
#include "msvc6.h"
#include "game/ai/CPlayerKindCursor.hpp"

/* 0x50C1D0 (thiscall, no arguments; ret 0): when found is 0 or counts (0x3000000 in its dword at +0x14) the value is found
   itself; otherwise the original jumps to SeekCounted (0x50C1A0), which walks the chain from found. Both paths therefore
   return SeekCounted's result, and found is stored with it. */
uint32_t CC_THISCALL S4R_CPlayerKindCursor_SeekFound(game::ai::CPlayerKindCursor *self)
{
    const uint32_t result = self->SeekCounted();
    S4R_NO_TAIL_JUMP();
    return result;
}
