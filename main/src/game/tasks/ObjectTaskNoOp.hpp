/* game/tasks/ObjectTaskNoOp.hpp - the three handlers of the object dispatcher B that do nothing (each is a bare `ret 4`): kind 1 at
   0x43FF70, kind 2 at 0x4408E0 and kind 3 at 0x441130 (see ObjectTaskDispatch.hpp). All are thiscall with one argument (the
   id) and ret 4. */
#pragma once

#include "msvc6.h"

namespace game::tasks {

/* 0x43FF70 (thiscall, the id; ret 4): does nothing */
void TaskKindOneB(void *self, unsigned id);

/* 0x4408E0 (thiscall, the id; ret 4): does nothing */
void TaskKindTwoB(void *self, unsigned id);

/* 0x441130 (thiscall, the id; ret 4): does nothing */
void TaskKindThreeB(void *self, unsigned id);

}

CC_THISCALL void S4R_ObjectTaskNoOp_KindOneB(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskNoOp_KindTwoB(void *self, unsigned id);
CC_THISCALL void S4R_ObjectTaskNoOp_KindThreeB(void *self, unsigned id);
