/* game/BuildingInfoOnce.cpp - 0x420B10, thiscall, one stack argument (byte), ret 4.
 * Listing: mov al,[esp+4]; push esi; test al,al; mov esi,ecx; je +; call 0x420970 (ecx still this);
 * mov al,[0x6E4F74]; test al,al; jne end; mov ecx,esi; call 0x420B50; mov byte [0x6E4F74],1; end: pop esi; ret 4.
 * 0x420970 starts by clearing the flag at 0x6E4F74 itself, so the flag is read again after that call, as the original does. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/BuildingInfoOnce.hpp"

namespace {

const uintptr_t kFlagAddress = EXE_ADDRESS(0x006E4F74u);     /* byte: 0 until 0x420B50 has run */
const uintptr_t kInitCallee = EXE_ADDRESS(0x00420970u);      /* thiscall, ret 0 */
const uintptr_t kLoadCallee = EXE_ADDRESS(0x00420B50u);      /* thiscall, ret 0: loads GameData\BuildingInfo.xml */

void CallThiscallNoArgs(void *self, uintptr_t target)
{
    ((void(CC_THISCALL *)(void *))target)(self);
}

} /* namespace */

uint8_t &BuildingInfoLoadedFlag()
{
    return GAME_VAR(uint8_t, kFlagAddress);
}

void CC_THISCALL S4R_LoadBuildingInfoOnce_420B10(void *self, uint8_t flag)
{
    if (flag != 0) {
        CallThiscallNoArgs(self, kInitCallee);
    }
    if (BuildingInfoLoadedFlag() == 0) {
        CallThiscallNoArgs(self, kLoadCallee);
        BuildingInfoLoadedFlag() = 1;
    }
}
