/* game/tasks/ObjectTaskDispatch.hpp - two kind dispatchers of the object tasks (the owner of these functions is not named yet, so
   they carry their addresses). Both are thiscall with two stack arguments (the id and the kind; ret 8). The caller's ecx is
   not changed by the original, and the handlers are thiscall (ret 4) reading ecx as their object, so the dispatchers pass
   their own ecx on unchanged. */
#pragma once

#include "msvc6.h"

namespace game::tasks {

/* 0x43C630 (thiscall, the id and the kind; ret 8): kind 1, 2 or 3 calls the handler 0x43FEE0, 0x440850 or 0x4410C0 with the id
   (ecx passed through); other kinds do nothing. */
void DispatchTaskKindA(void *self, unsigned id, unsigned kind);

/* 0x43C670 (thiscall, the id and the kind; ret 8): kind 1 calls 0x43FF70 (a bare ret 4), kind 2 calls 0x4408E0 and kind 3
   calls 0x441130, each with the id (ecx passed through); other kinds do nothing. */
void DispatchTaskKindB(void *self, unsigned id, unsigned kind);

}

CC_THISCALL void S4R_DispatchTaskKindA(void *self, unsigned id, unsigned kind);
CC_THISCALL void S4R_DispatchTaskKindB(void *self, unsigned id, unsigned kind);
