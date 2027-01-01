/**
 * @file CStdCargoCounter.cpp
 * @brief CStdCargoCounter (reset 0x46AC80)
 */

#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "util/CStdCargoCounter.hpp"
#include "game/roles/SettlerTables.hpp"

/* 0x46AC80 (thiscall, no arguments; ret): the pointer at +4 is passed to 0x5AFEF6 (cdecl, one argument), then +4, +8 and +0xC are
   zeroed. */
void CStdCargoCounter::Reset()
{
    msvc6::OperatorDelete(buffer);
    buffer = nullptr;
    count8 = 0;
    countC = 0;
}

/* 0x46ABD0 (thiscall, no arguments; ret 0): the ten dwords from +4 to +0x28 are zeroed; eax is 0 at the ret. */
uint32_t CStdCargoCounter::ClearAll()
{
    buffer = nullptr;
    count8 = 0;
    countC = 0;
    count10 = 0;
    count14 = 0;
    count18 = 0;
    count1C = 0;
    count20 = 0;
    count24 = 0;
    count28 = 0;
    return 0;
}

/* 0x46ABF0 (virtual slot 0): the +4 field is raised by 1 on every call (the original does this too, and Reset later frees the same field, so
 * after a counted call Reset passes a small integer to 0x5AFEF6; kept as found, see docs/open-points.md, section 3.6). */
void CStdCargoCounter::Count(uint32_t kind, uint32_t index)
{
    buffer = (void *)((uintptr_t)buffer + 1);
    if (kind == 1) {
        count8++;
        uint32_t t = game::roles::SettlerTables::Instance().classBytes[index];
        if (t == 0) {
            count14++;
            return;
        }
        count10++;
        switch (t - 1) {
        case 0: count18++; break;
        case 1: count1C++; break;
        case 2: count20++; break;
        case 3: count24++; break;
        default: break;
        }
        return;
    }
    if (kind == 4) {
        countC++;
        if (index == 5)
            count28++;
    }
}

void CC_THISCALL S4R_CStdCargoCounter_Reset(CStdCargoCounter *self)
{
    self->Reset();
    S4R_NO_TAIL_JUMP();
}

/* 0x46ABD0 (thiscall; ret 0): the hook of CStdCargoCounter::ClearAll */
uint32_t CC_THISCALL S4R_CStdCargoCounter_ClearAll(CStdCargoCounter *self)
{
    const uint32_t r = self->ClearAll();
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_THISCALL S4R_CStdCargoCounter_Count(CStdCargoCounter *self, uint32_t kind, uint32_t index)
{
    self->CStdCargoCounter::Count(kind, index);
    S4R_NO_TAIL_JUMP();
}
