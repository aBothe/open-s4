/* game/ObjectTaskDispatch.hpp - two kind dispatchers of the object tasks (the owner of these functions is not named yet, so
   they carry their addresses). Both are stdcall with two stack arguments (the id and the kind; ret 8) and read no ecx. */
#pragma once

#include "msvc6.h"

namespace game::simulation {

/* 0x43C630 (stdcall, the id and the kind; ret 8): kind 1, 2 or 3 calls the handler 0x43FEE0, 0x440850 or 0x4410C0 with the id;
   other kinds do nothing. */
void DispatchTaskKindA(unsigned id, unsigned kind);

/* 0x43C670 (stdcall, the id and the kind; ret 8): kind 1 calls 0x43FF70 (a bare ret 4), kind 2 calls 0x4408E0 and kind 3
   calls 0x441130, each with the id; other kinds do nothing. */
void DispatchTaskKindB(unsigned id, unsigned kind);

}

CC_STDCALL void S4R_DispatchTaskKindA(unsigned id, unsigned kind);
CC_STDCALL void S4R_DispatchTaskKindB(unsigned id, unsigned kind);
