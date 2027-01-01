/**
 * @file ObjectTaskDispatch.cpp
 * @brief The kind dispatchers of the object tasks: DispatchTaskKindA (0x43C630), DispatchTaskKindB (0x43C670)
 * @details
 *   The two kind dispatchers; their owner is not named yet (addresses only). DispatchTaskKindA (0x43C630, thiscall,
 *   the id and the kind; ret 8; ecx passed through) calls 0x43FEE0, 0x440850 or 0x4410C0 for kinds 1, 2, 3.
 *   DispatchTaskKindB (0x43C670) calls 0x43FF70, 0x4408E0 or 0x441130.
 *   The handlers are rebuilt. They are thiscall with one argument (ret 4) and read ecx as their object, so each call
 *   passes the dispatcher's own ecx on unchanged. An earlier commit (48d67c6) had these as stdcall, which was wrong; fixed
 *   in the next commit.
 *   Verification: checkrets 0 mismatches; romans1 identical; random-map runs through. Verified by reading plus the gates.
 */
#include "msvc6.h"
#include "game/tasks/ObjectTaskDispatch.hpp"
#include "game/tasks/ObjectTaskArm.hpp"
#include "game/tasks/ObjectTaskNoOp.hpp"

namespace game::tasks {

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
    game::tasks::DispatchTaskKindA(self, id, kind);
}

CC_THISCALL void S4R_DispatchTaskKindB(void *self, unsigned id, unsigned kind)
{
    game::tasks::DispatchTaskKindB(self, id, kind);
}
