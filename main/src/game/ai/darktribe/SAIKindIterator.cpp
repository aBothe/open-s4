/* game/ai/darktribe/SAIKindIterator.cpp - SAIKindIterator (SAIKindIterator.hpp), the squad manager's object iterator. Rebuilt:
   Init (0x50BBC0), Next (0x50BC00) and First (0x50BBE0). */
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "game/ai/darktribe/SAIKindIterator.hpp"
#include "game/simulation/CSettlers.hpp"

using game::simulation::ObjectFlags;

namespace game::ai::darktribe {

/* 0x50BBC0 (thiscall, two stack arguments: the player, then the kind; ret 8). See the header. */
void SAIKindIterator::Init(uint32_t p, uint32_t k)
{
    kind = k;
    current = 0;
    player = p;
}

/* 0x50BBE0 (thiscall, ret 0). current becomes CSettlers::Lookup(player, kind) (the settler manager at 0x72C450, its grid at
   67 * player + kind); then KeepOrNext runs on this and its result (eax) is returned. */
void *SAIKindIterator::First()
{
    current = game::simulation::CSettlers::Instance().Lookup(player, kind);
    return KeepOrNext();
}

/* 0x50BC00 (thiscall, ret 0). The objects are chained by id: the next id of an object is the word at +0x2A, and an object
   counts when the dword at +0x14 has 0x3000000 set. The objects are read from CObjectList; id 0 ends the chains. The chain is walked from the current id to the next counting object,
   which becomes the current one; 0 at the end. Returns that id. */
void *SAIKindIterator::Next()
{
    uint32_t id = current;
    for (;;) {
        const auto *obj = static_cast<const game::simulation::MovingEntity *>(game::simulation::CObjectList::Instance()[id]);
        id = obj->nextListId;
        if (id == 0)
            break;
        const game::simulation::ObjectBase *candidate = game::simulation::CObjectList::Instance()[id];
        if (candidate->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25))
            break;
    }
    current = id;
    return reinterpret_cast<void *>(static_cast<uintptr_t>(id));
}

/* 0x50BC30 (thiscall, ret 0). The listing: current is read; 0 returns 0 at once. Otherwise the object of current is tested with
   the flags 24 and 25 (0x3000000): when one of them is set, current is returned. Else the original jumps to Next (0x50BC00). */
void *SAIKindIterator::KeepOrNext()
{
    if (current != 0) {
        const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[current];
        if (!object->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25))
            return Next();
    }
    return reinterpret_cast<void *>(static_cast<uintptr_t>(current));
}

}

/* 0x50BBC0 */
void CC_THISCALL S4R_SAIKindIterator_Init(game::ai::darktribe::SAIKindIterator *self, uint32_t player, uint32_t kind)
{
    self->Init(player, kind);
    S4R_NO_TAIL_JUMP();
}

/* 0x50BC00 */
void *CC_THISCALL S4R_SAIKindIterator_Next(game::ai::darktribe::SAIKindIterator *self)
{
    void *found = self->Next();
    S4R_NO_TAIL_JUMP();
    return found;
}

/* 0x50BBE0 */
void *CC_THISCALL S4R_SAIKindIterator_First(game::ai::darktribe::SAIKindIterator *self)
{
    void *found = self->First();
    S4R_NO_TAIL_JUMP();
    return found;
}

/* 0x50BC30 */
void *CC_THISCALL S4R_SAIKindIterator_KeepOrNext(game::ai::darktribe::SAIKindIterator *self)
{
    void *found = self->KeepOrNext();
    S4R_NO_TAIL_JUMP();
    return found;
}
