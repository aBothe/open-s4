/**
 * @file CBuildingKindCursor.cpp
 * @brief CBuildingKindCursor (CBuildingKindCursor.hpp): the start of the building-kind cursor.
 */
#include "game/objects/CBuilding.hpp"
#include "game/simulation/CObjectList.hpp"
#include "msvc6.h"
#include "game/ai/CBuildingKindCursor.hpp"
#include "game/buildings/CBuildingLists.hpp"

using game::simulation::ObjectFlags;

namespace game::ai {


/* 0x50C2F0 (thiscall, three stack arguments; ret 0xC): Setup. See the header. */
bool CBuildingKindCursor::Setup(uint32_t mask, uint32_t kindArg, uint32_t kindLimitArg)
{
    value = 0;
    found = 0;
    if (!CBitCursor::Init(mask)) {
        kind = 0;
        kindLimit = 0;
        return false;
    }
    kind = kindArg;
    kindLimit = kindLimitArg != 0 ? kindLimitArg : kindArg;
    return true;
}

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
    found = static_cast<uint32_t>(game::buildings::CBuildingLists::Instance().FirstObject(index, static_cast<int>(kind)));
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
                found = static_cast<uint32_t>(game::buildings::CBuildingLists::Instance()
                                                  .FirstObject(static_cast<int>(index), static_cast<int>(value)));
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

bool CC_THISCALL S4R_CBuildingKindCursor_Setup(game::ai::CBuildingKindCursor *self, uint32_t mask, uint32_t kindArg, uint32_t kindLimitArg)
{
    const bool result = self->Setup(mask, kindArg, kindLimitArg);
    S4R_NO_TAIL_JUMP();
    return result;
}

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
