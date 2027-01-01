/**
 * @file CFlaggedKindCursor.cpp
 * @brief CFlaggedKindCursor (CFlaggedKindCursor.hpp): the walk 0x46C6B0 (NextFlagged).
 */
#include "msvc6.h"
#include "game/ai/CFlaggedKindCursor.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/KindHeadTable.hpp"

namespace game::ai {

namespace {

/* the object of an id in the shared object table (0 when none) */
game::simulation::ObjectBase *ObjectOf(uint32_t id)
{
    return game::simulation::CObjectList::Instance()[id];
}

/* the next id of an object's chain: the word at +0x2A (MovingEntity::nextListId; the same word as CKindHeadCursor's chain) */
uint32_t ChainNext(const game::simulation::ObjectBase *object)
{
    return static_cast<const game::simulation::MovingEntity *>(object)->nextListId;
}

/* the flag test of the walk: any bit of 0x3000000 (UnderConstruction 0x1000000 or Bit25 0x2000000) */
bool HasWalkFlag(const game::simulation::ObjectBase *object)
{
    return object->HasFlag(game::simulation::ObjectFlags::UnderConstruction) || object->HasFlag(game::simulation::ObjectFlags::Bit25);
}

} /* namespace */

/* 0x46C6B0 (thiscall, no arguments; ret 0): see the header. The head is the word of the table 0x732058 at kind + 6 * player. */
game::simulation::ObjectBase *CFlaggedKindCursor::NextFlagged()
{
    const uint32_t head = game::simulation::KindHeadTable::Head(kind, player);
    current = ObjectOf(head);
    if (current == nullptr)
        return nullptr;
    if (HasWalkFlag(current))
        return current;
    for (;;) {
        current = ObjectOf(ChainNext(current));
        if (current == nullptr)
            return nullptr;
        if (HasWalkFlag(current))
            return current;
    }
}

} /* namespace game::ai */

game::simulation::ObjectBase *CC_THISCALL S4R_CFlaggedKindCursor_NextFlagged(game::ai::CFlaggedKindCursor *self)
{
    game::simulation::ObjectBase *const result = self->NextFlagged();
    S4R_NO_TAIL_JUMP();
    return result;
}
