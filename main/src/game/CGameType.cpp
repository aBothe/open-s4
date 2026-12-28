/**
 * @file CGameType.cpp
 * @brief CGameType: the hook entry points of CGameType (CGameType.hpp)
 * @details
 *   The entry points of CGameType at 0x5839F0, 0x583A00 and 0x583A10. The game settings object itself is in
 *   CGameSettings.cpp.
 */

/* CGameType.cpp - the hook entry points of CGameType (CGameType.hpp) */
#include "s4.h"
#include "game/CGameType.hpp"
using game::CGameType;

static_assert(offsetof(CGameType, type) == 0x3C, "CGameType layout");
static_assert(offsetof(CGameType, isLadderGame) == 0x67, "CGameType layout");

bool CC_THISCALL S4R_CGameType_IsType4(CGameType *self) { return self->IsType4(); }
bool CC_THISCALL S4R_CGameType_IsType3(CGameType *self) { return self->IsType3(); }
bool CC_THISCALL S4R_CGameType_Flag67(CGameType *self) { return self->Flag67(); }

/* 0x4C50F0 and 0x4C4FB0: the original inlines std::string's copy constructor, so the library's one is used */
msvc6::MsvcString *CGameType::CopyTypeName(msvc6::MsvcString *result) const
{
    msvcp_string_copy_ctor(result, &typeName);
    return result;
}

msvc6::MsvcString *CGameType::CopyModeName(msvc6::MsvcString *result) const
{
    msvcp_string_copy_ctor(result, &modeName);
    return result;
}

/* 0x4C5250: the names in reverse order */
void CGameType::Destruct()
{
    modeName.ReleaseShared();
    typeName.ReleaseShared();
}

msvc6::MsvcString *CC_THISCALL S4R_CGameType_CopyTypeName(const CGameType *self, msvc6::MsvcString *result)
{
    msvc6::MsvcString *const copy = self->CopyTypeName(result);
    S4R_NO_TAIL_JUMP();
    return copy;
}

msvc6::MsvcString *CC_THISCALL S4R_CGameType_CopyModeName(const CGameType *self, msvc6::MsvcString *result)
{
    msvc6::MsvcString *const copy = self->CopyModeName(result);
    S4R_NO_TAIL_JUMP();
    return copy;
}

void CC_THISCALL S4R_CGameType_Destruct(CGameType *self)
{
    self->Destruct();
    S4R_NO_TAIL_JUMP();
}
