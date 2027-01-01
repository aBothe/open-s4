/**
 * @file CBuilding_TypeGroupB.cpp
 * @brief CBuilding::IsTypeGroupB (0x426340), cdecl, one argument, ret 0; namespace game::simulation.
 */
#include "msvc6.h"
#include "game/objects/CBuilding.hpp"

namespace game::simulation {

/* 0x426340 (cdecl, one argument (the building type); ret 0): true when the type is 0x3A to 0x3F or 0x4C to 0x4D. The listing
   compares with signed jl/jg; the first range is tested first, then the second. The meaning of the group is not known. */
bool CBuilding::IsTypeGroupB(unsigned typeIndex)
{
    const int32_t type = static_cast<int32_t>(typeIndex);
    return (type >= 0x3A && type <= 0x3F) || (type >= 0x4C && type <= 0x4D);
}

} /* namespace game::simulation */

bool CC_CDECL S4R_CBuilding_IsTypeGroupB(unsigned typeIndex)
{
    const bool result = game::simulation::CBuilding::IsTypeGroupB(typeIndex);
    S4R_NO_TAIL_JUMP();
    return result;
}
