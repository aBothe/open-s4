/* game/BuildingInfoOnce.hpp - 0x420B10 (BuildingInfoOnce.cpp): thiscall with one stack argument (a byte flag), ret 4.
 * Owner class: unknown (guess: the building info loader; the this pointer is passed on unchanged). With a non-zero flag it
 * calls 0x420970 (thiscall, ret 0); then, while the once-flag at 0x6E4F74 is clear, it calls 0x420B50 (thiscall, ret 0,
 * loads GameData\BuildingInfo.xml) and sets the flag. */
#ifndef S4R_GAME_BUILDINGINFOONCE_HPP
#define S4R_GAME_BUILDINGINFOONCE_HPP

#include "s4.h"

void CC_THISCALL S4R_LoadBuildingInfoOnce_420B10(void *self, uint8_t flag); /* 0x420B10; ret 4 */

/* the byte at 0x6E4F74: 0 until the building info is loaded, then 1 (the once-flag; the name is a guess from its use) */
uint8_t &BuildingInfoLoadedFlag();

#endif
