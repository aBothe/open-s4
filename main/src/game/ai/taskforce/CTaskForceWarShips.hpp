/* game/ai/taskforce/CTaskForceWarShips.hpp - CTaskForceWarShips (RTTI name; vtable 0x5F76D4): the war ship task force.
   It derives from CAITaskForceEx. Its vtable slot 9 (0x5179A0, IsAddEntityOk) is its own; slot 10 is the Ex base's RunSubState
   (0x516260), slot 2 the base's scalar deleting destructor. Namespace game::ai::taskforce. */
#ifndef S4R_CTASKFORCEWARSHIPS_HPP
#define S4R_CTASKFORCEWARSHIPS_HPP

#include "msvc6.h"
#include "game/ai/taskforce/CAITaskForceEx.hpp"

namespace game::ai::taskforce {

/* the object kind (the nibble from AIObjectTable) that a war ship task force takes */
#define AI_TF_WAR_SHIP_KIND     0x0A

class CTaskForceWarShips : public CAITaskForceEx {
public:
    CTaskForceWarShips() {}

    /* slot 9 (0x5179A0, thiscall, one stack argument (the entity id), ret 4): true when the entity's kind is a war ship (0x0A);
       otherwise it logs "CTaskForceWarShips::IsAddEntityOk(): Entity %i is not a war ship!" (0x508FA0) and returns false. */
    bool IsAddEntityOk(uint32_t entity) override;
    /* the test without the object: the stdcall hook of 0x5179A0 calls it */
    static bool EntityIsWarShip(uint32_t entity);
};

static_assert(sizeof(CTaskForceWarShips) == 0x60, "CTaskForceWarShips size");

} /* namespace game::ai::taskforce */

/* hook entry point (CTaskForceWarShips.cpp) */
bool CC_STDCALL S4R_CTaskForceWarShips_IsAddEntityOk_5179A0(uint32_t entity); /* 0x5179A0 (stdcall, ret 4) */

#endif
