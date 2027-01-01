/**
 * @file CKindHeadCursor_Setup.cpp
 * @brief CKindHeadCursor::Setup (CKindHeadCursor.hpp), at 0x50BD50 and 0x50C020. Both copies run the same instructions as
 *        CBuildingKindCursor::Setup (0x50C2F0, CBuildingKindCursor.cpp).
 */
#include "msvc6.h"
#include "game/ai/CKindHeadCursor.hpp"

namespace game::ai {

/* 0x50BD50 and 0x50C020 (thiscall, three stack arguments: the mask, the kind, the kind limit; ret 0xC): Setup. value and found are
   cleared, then CBitCursor::Init(mask). When Init gives false, kind and kindLimit become 0 and the result is false (the original's al).
   Otherwise kind = the second argument and kindLimit = the third, or the kind when the third is 0; the result is true. */
bool CKindHeadCursor::Setup(uint32_t mask, uint32_t kindArg, uint32_t kindLimitArg)
{
    value = 0;
    found = 0;
    if (!Init(mask)) {
        kind = 0;
        kindLimit = 0;
        return false;
    }
    kind = kindArg;
    kindLimit = kindLimitArg != 0 ? kindLimitArg : kindArg;
    return true;
}

} /* namespace game::ai */

bool CC_THISCALL S4R_CKindHeadCursor_Setup(game::ai::CKindHeadCursor *self, uint32_t mask, uint32_t kindArg, uint32_t kindLimitArg)
{
    const bool result = self->Setup(mask, kindArg, kindLimitArg);
    S4R_NO_TAIL_JUMP();
    return result;
}
