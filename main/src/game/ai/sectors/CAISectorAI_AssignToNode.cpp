/**
 * @file CAISectorAI_AssignToNode.cpp
 * @brief CAISectorAI::AssignToNode (0x510D90): gives a squad node up to count members of a reservoir, nearest first.
 * @details
 *   Thiscall on the sector AI, four stack arguments (the node, pos (packed), kind, count), ret 0x10, no result.
 *   Nothing happens when count is not positive or items[kind] is null. Otherwise a picker of 0x3350 bytes (AssignPicker.hpp)
 *   is built: Init (0x50B7B0, pos), its count array is zeroed, then the reservoir's members are added to it by AddList
 *   (0x50B850, one Push per member, by distance from pos into 80 rows of 40 entries). Pick (0x50B8F0) moves to the
 *   next entry. While the entry is an id (not below 0) and fewer than count ids are taken, AddCandidate (0x514870, mode 0)
 *   gets the id on the node, then Pick.
 *   The frame of the original is kept as a local of 0x3350 bytes (the stack probe comes from the compiler).
 */

#include "msvc6.h"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/sectors/AssignPicker.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::sectors {

/* 0x510D90 (thiscall, four stack arguments: node, pos, kind, count; ret 0x10). See the file comment. */
void CAISectorAI::AssignToNode(void *node, uint32_t pos, uint32_t kind, int32_t count)
{
    if (count <= 0)
        return;
    taskforce::CAITaskForce *list = items[kind];
    if (list == nullptr)
        return;

    AssignPicker picker;
    picker.Init(pos);
    /* the count array is zeroed after the constructor (rep stosd of 0x50 dwords) */
    for (uint32_t i = 0; i < 0x50; ++i)
        picker.count[i] = 0;
    picker.AddList(list);

    picker.row = 0;
    picker.counter = -1;
    picker.Pick();

    int32_t id = picker.Entry();
    int32_t taken = 0;
    if (id >= 0 && count > 0) {
        do {
            static_cast<taskforce::CAITaskForce *>(node)->AddCandidate(static_cast<uint32_t>(id), 0);
            ++taken;
            picker.Pick();
            id = picker.Entry();
        } while (id >= 0 && taken < count);
    }
}

} /* namespace game::ai::sectors */

/* 0x510D90: thunk to CAISectorAI::AssignToNode (thiscall, four stack arguments, ret 0x10) */
void CC_THISCALL S4R_CAISectorAI_AssignToNode(game::ai::sectors::CAISectorAI *self, void *node, uint32_t pos, uint32_t kind, int32_t count)
{
    self->AssignToNode(node, pos, kind, count);
    S4R_NO_TAIL_JUMP();
}
