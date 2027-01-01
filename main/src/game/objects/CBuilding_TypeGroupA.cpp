/**
 * @file CBuilding_TypeGroupA.cpp
 * @brief CBuilding::IsTypeGroupA (0x426310), cdecl, one argument, ret 0; namespace game::simulation.
 */
#include "msvc6.h"
#include "game/objects/CBuilding.hpp"

namespace game::simulation {

/* 0x426310 (cdecl, one argument (the building type); ret 0): true when the type is 0x34 to 0x39 or 0x4E to 0x4F. The meaning of
   the group is not known. */
bool CBuilding::IsTypeGroupA(unsigned typeIndex)
{
    const int32_t type = static_cast<int32_t>(typeIndex);
    return (type >= 0x34 && type <= 0x39) || (type >= 0x4E && type <= 0x4F);
}

} /* namespace game::simulation */

bool CC_CDECL S4R_CBuilding_IsTypeGroupA(unsigned typeIndex)
{
    const bool result = game::simulation::CBuilding::IsTypeGroupA(typeIndex);
    S4R_NO_TAIL_JUMP();
    return result;
}
