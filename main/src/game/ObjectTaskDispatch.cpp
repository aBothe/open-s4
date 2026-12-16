/* game/ObjectTaskDispatch.cpp - the kind dispatchers 0x43C630 and 0x43C670 (see the header). The handlers are rebuilt. The handlers are thiscall with one argument (ret 4) and read ecx as
   their object, so each call passes the dispatcher's own ecx through. */
#include "s4.h"
#include "game/ObjectTaskDispatch.hpp"
#include "game/ObjectTaskArm.hpp"
#include "game/ObjectTaskNoOp.hpp"

namespace game::simulation {

/* 0x43C630 (thiscall, the id and the kind; ret 8) */
void DispatchTaskKindA(void *self, unsigned id, unsigned kind)
{
    if (kind == 1)
        S4R_ObjectTaskHandler_KindOne(self, id);
    else if (kind == 2)
        S4R_ObjectTaskHandler_KindTwo(self, id);
    else if (kind == 3)
        S4R_ObjectTaskHandler_KindThree(self, id);
}

/* 0x43C670 (thiscall, the id and the kind; ret 8) */
void DispatchTaskKindB(void *self, unsigned id, unsigned kind)
{
    if (kind == 1)
        S4R_ObjectTaskNoOp_KindOneB(self, id);
    else if (kind == 2)
        S4R_ObjectTaskNoOp_KindTwoB(self, id);
    else if (kind == 3)
        S4R_ObjectTaskNoOp_KindThreeB(self, id);
}

}

CC_THISCALL void S4R_DispatchTaskKindA(void *self, unsigned id, unsigned kind)
{
    game::simulation::DispatchTaskKindA(self, id, kind);
}

CC_THISCALL void S4R_DispatchTaskKindB(void *self, unsigned id, unsigned kind)
{
    game::simulation::DispatchTaskKindB(self, id, kind);
}
