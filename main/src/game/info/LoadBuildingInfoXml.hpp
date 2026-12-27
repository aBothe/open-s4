/* game/info/LoadBuildingInfoXml.hpp - 0x420B50 (LoadBuildingInfoXml.cpp): thiscall, no stack arguments, ret 0. Called by 0x420B10
 * (BuildingInfoOnce.cpp) after the footprint reset. It loads GameData\BuildingInfo.xml into the footprint table at 0x68CFB0 and the
 * patch and trigger kinds of GameData\BuildingTrigger.xml into the kind table at 0x6E2E68. The first argument (this) gets the
 * BuildingXMLVersion dword of the BuildingInfo document at offset 0. */
#ifndef S4R_GAME_INFO_LOADBUILDINGINFOXML_HPP
#define S4R_GAME_INFO_LOADBUILDINGINFOXML_HPP

#include "msvc6.h"

namespace game::info {

void CC_THISCALL S4R_LoadBuildingInfoXml_420B50(void *self); /* 0x420B50; ret 0 */

} /* namespace game::info */

#endif
