/**
 * @file CAIFreeObjectChain.cpp
 * @brief CAIFreeObjectChain (namespace game::ai::players): the object chain walks of AddFreeObjectsToSlotList.
 * @details
 *   0x508E50 (cdecl, plain ret): FirstOfPlayerValue, the head is the word at 0x732058 + 2 * (value + 6 * player).
 *   0x508F00 (cdecl, plain ret): FirstOfSettlerLookup, the head is CSettlers::Lookup(player, value) (0x455720, rebuilt).
 *   0x508EA0 and 0x508F40 (cdecl, plain ret, byte-identical code): NextAfter.
 *   The walk (FirstMatching) is the same loop in all of them. The original reads each object without a null check, and so does
 *   this code.
 */

#include "msvc6.h"
#include "game/ai/players/CAIFreeObjectChain.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/KindHeadTable.hpp"
#include "game/simulation/CSettlers.hpp"

namespace game::ai::players {

using game::simulation::CObjectList;
using game::simulation::MovingEntity;
using game::simulation::ObjectBase;
using game::simulation::ObjectFlags;

/* the free-object test (0x508E50, 0x508EA0, 0x508F00, 0x508F40 all read this): flags & (Held | Bit25) == Bit25, the original's
   and 0x2008000 and cmp 0x2000000 */
bool CAIFreeObjectChain::IsFree(const ObjectBase *obj)
{
    return (obj->flags & (ObjectFlags::Held | ObjectFlags::Bit25)) == ObjectFlags::Bit25;
}

/* the walk of the four functions: while the id is above 0 (signed compare), the object of the id is tested; the first free one gives
   its id, else the id becomes the object's next id (the word at +0x2A, zero-extended). The loop ends at 0 with eax = 0. */
int32_t CAIFreeObjectChain::FirstMatching(int32_t id)
{
    while (id > 0) {
        ObjectBase *obj = CObjectList::Instance()[static_cast<unsigned>(id)];
        if (IsFree(obj))
            return id;
        id = static_cast<int32_t>(static_cast<const MovingEntity *>(obj)->nextListId);
    }
    return 0;
}

/* 0x508E50 (cdecl, two arguments: the player (a), the value (b); plain ret): the word of the table row (value + 6 * player) at
   0x732058 is the first id, walked by FirstMatching */
uint32_t CAIFreeObjectChain::FirstOfPlayerValue(uint32_t player, uint32_t value)
{
    const uint16_t head = game::simulation::KindHeadTable::Head(value, player);
    return static_cast<uint32_t>(FirstMatching(static_cast<int32_t>(head)));
}

/* 0x508F00 (cdecl, two arguments: the player (a), the value (b); plain ret): the dword of CSettlers::Lookup(a, b) is the first id;
   the original tests it as a signed dword (jle), which FirstMatching does as well */
uint32_t CAIFreeObjectChain::FirstOfSettlerLookup(uint32_t player, uint32_t value)
{
    const int32_t head = static_cast<int32_t>(game::simulation::CSettlers::Instance().Lookup(player, value));
    return static_cast<uint32_t>(FirstMatching(head));
}

/* 0x508EA0 and 0x508F40 (cdecl, one argument: the id; plain ret; the two are identical): 0 for an id of 0; otherwise the walk starts
   at the next id of the object of the id */
uint32_t CAIFreeObjectChain::NextAfter(uint32_t id)
{
    if (id == 0)
        return 0;
    const ObjectBase *obj = CObjectList::Instance()[id];
    const int32_t next = static_cast<int32_t>(static_cast<const MovingEntity *>(obj)->nextListId);
    return static_cast<uint32_t>(FirstMatching(next));
}

} /* namespace game::ai::players */

/* 0x508E50: thunk to CAIFreeObjectChain::FirstOfPlayerValue (cdecl, plain ret) */
uint32_t CC_CDECL S4R_CAIFreeObjectChain_FirstOfPlayerValue(uint32_t player, uint32_t value)
{
    const uint32_t result = game::ai::players::CAIFreeObjectChain::FirstOfPlayerValue(player, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x508F00: thunk to CAIFreeObjectChain::FirstOfSettlerLookup (cdecl, plain ret) */
uint32_t CC_CDECL S4R_CAIFreeObjectChain_FirstOfSettlerLookup(uint32_t player, uint32_t value)
{
    const uint32_t result = game::ai::players::CAIFreeObjectChain::FirstOfSettlerLookup(player, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x508EA0 and 0x508F40: thunk to CAIFreeObjectChain::NextAfter (cdecl, plain ret) */
uint32_t CC_CDECL S4R_CAIFreeObjectChain_NextAfter(uint32_t id)
{
    const uint32_t result = game::ai::players::CAIFreeObjectChain::NextAfter(id);
    S4R_NO_TAIL_JUMP();
    return result;
}
