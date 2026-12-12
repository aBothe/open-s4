/* game/movement/WalkKinds.cpp - the walker kinds table (WalkKinds.hpp) */
#include "game/movement/WalkKinds.hpp"
#include "game/movement/CWalking.hpp"
#include "game/movement/CWalkingNormal.hpp"
#include "game/movement/CWalkingWorker.hpp"
#include "game/movement/CWalkingCatapult.hpp"

namespace game {
namespace movement {

WalkConstructor WalkKinds::sConstructors[WalkKinds::KIND_COUNT];
WalkEndHandler WalkKinds::sWalkEnd[WalkKinds::KIND_COUNT];

/* the parent's constructors in the table's form (the catapult takes no argument) */
static CWalking *ConstructNormal(CWalking *self, int arg) { return CWalkingNormal::Construct(self, arg); }
static CWalking *ConstructWorker(CWalking *self, int arg) { return CWalkingWorker::Construct(self, arg); }
static CWalking *ConstructCatapult(CWalking *self, int arg)
{
    (void)arg;
    return CWalkingCatapult::Construct(self);
}

void WalkKinds::RegisterBuiltin()
{
    Register(0, ConstructNormal, 0);
    Register(1, ConstructWorker, 0);
    Register(3, ConstructCatapult, 0);
}

void WalkKinds::Register(int kind, WalkConstructor construct, WalkEndHandler walkEnd)
{
    if (kind < 0 || kind >= KIND_COUNT)
        return;
    sConstructors[kind] = construct;
    sWalkEnd[kind] = walkEnd;
}

WalkConstructor WalkKinds::Constructor(int kind)
{
    if (kind < 0 || kind >= KIND_COUNT)
        return 0;
    return sConstructors[kind];
}

WalkEndHandler WalkKinds::WalkEnd(int kind)
{
    if (kind < 0 || kind >= KIND_COUNT)
        return 0;
    return sWalkEnd[kind];
}

}
}