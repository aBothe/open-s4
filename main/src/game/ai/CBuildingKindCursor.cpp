/**
 * @file CBuildingKindCursor.cpp
 * @brief CBuildingKindCursor (CBuildingKindCursor.hpp): the start of the building-kind cursor.
 */
#include "game/objects/CBuilding.hpp"
#include "game/CObjectList.hpp"
#include "s4.h"
#include "game/ai/CBuildingKindCursor.hpp"
#include "game/CBuildingLists.hpp"

using game::simulation::ObjectFlags;

namespace game::ai {


/* 0x50C330 (thiscall, no arguments; ret 0): Begin. The base Start (0x50BB70) runs first; its leftover eax, which the original
   tests, is the start index, so a start of 0 leaves the value and the found object at 0. */
uint32_t CBuildingKindCursor::Begin()
{
    Start();
    if (start == 0) {
        value = 0;
        found = 0;
        return 0;
    }
    value = kind;
    found = static_cast<uint32_t>(reinterpret_cast<game::simulation::CBuildingLists *>(0x006E4F80)->FirstObject(index, static_cast<int>(kind)));
    if (found != 0)
        return found;
    return Next();
}

/* 0x50C370 (thiscall, no arguments; ret 0): Next. The loop follows the chain of the found object while the object's flag bit
   0x4000000 is set; when the chain has no object, the kind value rises (FirstObject per kind), and past kindLimit the player
   cursor advances; the first object with the bit clear is returned, and 0 when the cursor is done. */
uint32_t CBuildingKindCursor::Next()
{
    auto objectAt = [](uint32_t id) { return static_cast<const game::simulation::CBuilding *>(game::simulation::CObjectList::Instance()[id]); };
    auto chainNext = [&objectAt](uint32_t id) {
        return static_cast<uint32_t>(objectAt(id)->nextInList);
    };
    for (;;) {
        if (found != 0)
            found = chainNext(found);
        if (found == 0) {
            for (;;) {
                ++value;
                if (value > kindLimit) {
                    if (Advance() == 0)
                        return 0;
                    value = kind;
                }
                found = static_cast<uint32_t>(reinterpret_cast<game::simulation::CBuildingLists *>(0x006E4F80)
                                                  ->FirstObject(static_cast<int>(index), static_cast<int>(value)));
                if (found != 0)
                    break;
            }
        }
        if (found == 0)
            return 0;
        if (objectAt(found)->HasNoFlag(ObjectFlags::OutOfAction))
            return found;
    }
}

} /* namespace game::ai */

uint32_t CC_THISCALL S4R_CBuildingKindCursor_Begin(game::ai::CBuildingKindCursor *self)
{
    const uint32_t result = self->Begin();
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CBuildingKindCursor_Next(game::ai::CBuildingKindCursor *self)
{
    const uint32_t result = self->Next();
    S4R_NO_TAIL_JUMP();
    return result;
}
