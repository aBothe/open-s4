/**
 * @file UnownedBuildingInfoStatics_Sweep1.cpp
 * @brief game::unnamed functions around the static BuildingInfoOnce object at 0x68CFAC and the NameValueMapHolder read (UnownedBuildingInfoStatics_Sweep1.hpp).
 */
#include "s4.h"
#include "game/unnamed/UnownedBuildingInfoStatics_Sweep1.hpp"
#include "game/names/NameValueMapHolder.hpp"

namespace game::unnamed {

/* 0x420970 is ResetBuildingInfoRows (hooked; thiscall, no argument) */
typedef void(CC_THISCALL *ResetBuildingInfoRowsFn)(void *self);

/* 0x420B10 is BuildingInfoOnce::Load (hooked; thiscall, one byte argument; ret 4) */
typedef void(CC_THISCALL *BuildingInfoOnceLoadFn)(void *self, bool argument);

namespace {

/* the static BuildingInfoOnce object (see the file header) */
inline void *BuildingInfoOnceObject() { return reinterpret_cast<void *>(0x0068CFACu); }
/* the flag byte cleared by 0x420960 (its meaning is not known) */
inline uint8_t &FlagByteAt6E4F74() { return *reinterpret_cast<uint8_t *>(0x006E4F74u); }

}

/* 0x420950 (thiscall; ret 0; eax = self) */
void *ResetBuildingInfoRowsThenReturnSelf(void *self)
{
    reinterpret_cast<ResetBuildingInfoRowsFn>(0x00420970u)(self);
    return self;
}

/* 0x420960 (ret 0): the flag byte is cleared; eax is left as it was on entry */
void ClearFlagByteAt6E4F74()
{
    FlagByteAt6E4F74() = 0;
}

/* 0x425D40 (ret 0): static object 0x68CFAC, argument false */
void LoadStaticBuildingInfoOnceWithFalse()
{
    reinterpret_cast<BuildingInfoOnceLoadFn>(0x00420B10u)(BuildingInfoOnceObject(), false);
}

/* 0x423900 (ret 0): nothing */
void EmptyStaticBuildingInfoOnceDestructor()
{
}

/* 0x423860 (ret 0; eax = the map pointer): the holder's dword at +4 */
void *ReadNameValueMapHolderMapPointer()
{
    game::names::NameValueMapHolder *const holder = S4R_NameValueMapHolder_Instance();
    return *reinterpret_cast<void *const *>(reinterpret_cast<const uint8_t *>(holder) + 4);
}

} /* namespace game::unnamed */

void *CC_THISCALL S4R_ResetBuildingInfoRowsThenReturnSelf_420950(void *self)
{
    void *result = game::unnamed::ResetBuildingInfoRowsThenReturnSelf(self);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_ClearFlagByteAt6E4F74_420960()
{
    game::unnamed::ClearFlagByteAt6E4F74();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_LoadStaticBuildingInfoOnceWithFalse_425D40()
{
    game::unnamed::LoadStaticBuildingInfoOnceWithFalse();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_EmptyStaticBuildingInfoOnceDestructor_423900()
{
    game::unnamed::EmptyStaticBuildingInfoOnceDestructor();
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_ReadNameValueMapHolderMapPointer_423860()
{
    void *result = game::unnamed::ReadNameValueMapHolderMapPointer();
    S4R_NO_TAIL_JUMP();
    return result;
}
