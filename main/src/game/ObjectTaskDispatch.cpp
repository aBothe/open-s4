/* game/ObjectTaskDispatch.cpp - the kind dispatchers 0x43C630 and 0x43C670 (see the header). The handlers are the original
   functions at their addresses (not rebuilt here): each is stdcall with one stack argument, as the call sites show (no
   stack cleanup after the call; the handler's ret 4 pops it). */
#include "s4.h"
#include "game/ObjectTaskDispatch.hpp"

namespace {

using Handler = void(CC_STDCALL *)(unsigned);

Handler AsHandler(uintptr_t address)
{
    return reinterpret_cast<Handler>(address);
}

}

namespace game::simulation {

/* 0x43C630 (stdcall, the id and the kind; ret 8) */
void DispatchTaskKindA(unsigned id, unsigned kind)
{
    if (kind == 1)
        AsHandler(0x0043FEE0)(id);
    else if (kind == 2)
        AsHandler(0x00440850)(id);
    else if (kind == 3)
        AsHandler(0x004410C0)(id);
}

/* 0x43C670 (stdcall, the id and the kind; ret 8) */
void DispatchTaskKindB(unsigned id, unsigned kind)
{
    if (kind == 1)
        AsHandler(0x0043FF70)(id);
    else if (kind == 2)
        AsHandler(0x004408E0)(id);
    else if (kind == 3)
        AsHandler(0x00441130)(id);
}

}

CC_STDCALL void S4R_DispatchTaskKindA(unsigned id, unsigned kind)
{
    game::simulation::DispatchTaskKindA(id, kind);
}

CC_STDCALL void S4R_DispatchTaskKindB(unsigned id, unsigned kind)
{
    game::simulation::DispatchTaskKindB(id, kind);
}
