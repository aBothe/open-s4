/* game/ObjectTaskDispatch.cpp - the kind dispatchers 0x43C630 and 0x43C670 (see the header). The handlers are the original
   functions at their addresses (not rebuilt here). The handlers are thiscall with one argument (ret 4) and read ecx as
   their object, so each call passes the dispatcher's own ecx through. */
#include "s4.h"
#include "game/ObjectTaskDispatch.hpp"

namespace {

using Handler = void(CC_THISCALL *)(void *, unsigned);

void CallHandler(uintptr_t address, void *self, unsigned id)
{
    reinterpret_cast<Handler>(address)(self, id);
}

}

namespace game::simulation {

/* 0x43C630 (thiscall, the id and the kind; ret 8) */
void DispatchTaskKindA(void *self, unsigned id, unsigned kind)
{
    if (kind == 1)
        CallHandler(0x0043FEE0, self, id);
    else if (kind == 2)
        CallHandler(0x00440850, self, id);
    else if (kind == 3)
        CallHandler(0x004410C0, self, id);
}

/* 0x43C670 (thiscall, the id and the kind; ret 8) */
void DispatchTaskKindB(void *self, unsigned id, unsigned kind)
{
    if (kind == 1)
        CallHandler(0x0043FF70, self, id);
    else if (kind == 2)
        CallHandler(0x004408E0, self, id);
    else if (kind == 3)
        CallHandler(0x00441130, self, id);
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
