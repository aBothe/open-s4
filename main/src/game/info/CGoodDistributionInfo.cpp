/* game/info/CGoodDistributionInfo.cpp - the constructor and the slot 1 size function of CGoodDistributionInfo (RTTI); the vtable and the object are in the header. */
#include "game/info/CGoodDistributionInfo.hpp"

namespace game::info {

/* 0x004a9260 (constructor, thiscall, ret 0): clears the first data dword at +4 and stores the vtable 0x005d748c at +0. */
void CGoodDistributionInfo::Construct() {
    value40 = 0xFFFFFFFF;  /* +0x40: mov [0x7943D8], -1 */
    field04 = 0;           /* +0x04: mov [0x79439C], eax (eax = 0) */
    flag38 = 0;            /* +0x38: mov [0x7943D0], al (al = 0) */
    vtable = reinterpret_cast<const void *>(static_cast<uintptr_t>(kVtable));
}

} /* namespace game::info */

/* 0x004a9290 (virtual slot 1 of CGoodDistributionInfo, thiscall, ret 0): mov eax, 0x44; ret. */
uint32_t CC_THISCALL S4R_CGoodDistributionInfo_GetSize(game::info::CGoodDistributionInfo *self) {
    (void)self;
    return game::info::CGoodDistributionInfo::kSize;
}

void CC_THISCALL S4R_CGoodDistributionInfo_Construct(game::info::CGoodDistributionInfo *self) { self->Construct(); }
