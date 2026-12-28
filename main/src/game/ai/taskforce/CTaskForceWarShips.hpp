/* game/ai/taskforce/CTaskForceWarShips.hpp - CTaskForceWarShips (RTTI name; vtable 0x5F76D4): the war ship task force.
   Its vtable slot 9 (0x5179A0, IsAddEntityOk) takes no object (no this): it is a static member. The base of this class is not
   decoded yet, so the class is declared without one. Namespace game::ai::taskforce. */
#ifndef S4R_CTASKFORCEWARSHIPS_HPP
#define S4R_CTASKFORCEWARSHIPS_HPP

#include "msvc6.h"

namespace game::ai::taskforce {

#define VTBL_CTaskForceWarShips ((const void *)EXE_ADDRESS(0x005F76D4))

/* the object kind (the nibble from AIObjectTable) that a war ship task force takes */
#define AI_TF_WAR_SHIP_KIND     0x0A

class CTaskForceWarShips {
public:
    /* 0x5179A0 (vtable slot 9, stdcall, one argument (the entity id), ret 4): true when the entity's kind is a war ship (0x0A);
       otherwise it logs "CTaskForceWarShips::IsAddEntityOk(): Entity %i is not a war ship!" (0x508FA0) and returns false. */
    static bool IsAddEntityOk(uint32_t entity);
};

} /* namespace game::ai::taskforce */

/* hook entry point (CTaskForceWarShips.cpp) */
bool CC_STDCALL S4R_CTaskForceWarShips_IsAddEntityOk_5179A0(uint32_t entity); /* 0x5179A0 (stdcall, ret 4) */

#endif
