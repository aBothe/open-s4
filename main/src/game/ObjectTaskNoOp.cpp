/* game/ObjectTaskNoOp.cpp - the no-op handlers of dispatcher B (see the header). Each original is a bare `ret 4`, so the rebuilt
   bodies are empty; the argument is unused. */
#include "s4.h"
#include "game/ObjectTaskNoOp.hpp"

namespace game::simulation {

/* 0x43FF70 (thiscall, the id; ret 4) */
void TaskKindOneB(void *self, unsigned id)
{
    (void)self;
    (void)id;
}

/* 0x4408E0 (thiscall, the id; ret 4) */
void TaskKindTwoB(void *self, unsigned id)
{
    (void)self;
    (void)id;
}

/* 0x441130 (thiscall, the id; ret 4) */
void TaskKindThreeB(void *self, unsigned id)
{
    (void)self;
    (void)id;
}

}

CC_THISCALL void S4R_ObjectTaskNoOp_KindOneB(void *self, unsigned id)
{
    game::simulation::TaskKindOneB(self, id);
}

CC_THISCALL void S4R_ObjectTaskNoOp_KindTwoB(void *self, unsigned id)
{
    game::simulation::TaskKindTwoB(self, id);
}

CC_THISCALL void S4R_ObjectTaskNoOp_KindThreeB(void *self, unsigned id)
{
    game::simulation::TaskKindThreeB(self, id);
}
