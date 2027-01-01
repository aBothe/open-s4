/**
 * @file AssignPicker.cpp
 * @brief AssignPicker (0x50B7B0 Init, 0x50B850 AddList, 0x50B8F0 Pick, 0x50B7F0 Push): the picker of CAISectorAI::AssignToNode.
 * @details
 *   All four are thiscall on the picker. Init (ret 4) returns the picker in eax. AddList (ret 4) walks the child list of the
 *   reservoir (childHead at +0x10, the member's id word at +0, the next member at +0x10) and gives each member's packed position
 *   (ObjectPackedPosition, 0x5082E0) and id to Push. Push (ret 8) takes the map distance (0x5080A0) of the position from (x, y)
 *   as the row: below 0x138 it is distance / 8 (an arithmetic shift), else row 0x26; the id goes to the end of a row with fewer
 *   than 40 entries. Pick (ret 0) returns the entry at (row, counter) after moving on, or -1 when the rows run out.
 *   AddKindMembers (0x50B890, thiscall, ret 8) is the same walk with a kind mask: it calls Push for the members whose kind bit is set.
 *   The original's frame has no EH.
 */

#include "msvc6.h"
#include "game/ai/sectors/AssignPicker.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

namespace game::ai::sectors {

/* 0x50B7B0 (thiscall, one stack argument: the packed position; ret 4; eax is this). The x is the low word, the y the high word
   (arithmetic shift). The count array is zeroed (0x50 dwords) and entry[79][0] (+0x32A8) is set to -1. */
AssignPicker *AssignPicker::Init(uint32_t pos)
{
    x = static_cast<int32_t>(pos & 0xFFFFu);
    y = static_cast<int32_t>(pos) >> 16;
    for (uint32_t i = 0; i < 0x50; ++i)
        count[i] = 0;
    entry[79][0] = -1;
    return this;
}

/* 0x50B850 (thiscall, one stack argument: the reservoir; ret 4). Each member of the child list is pushed with its packed
   position; an empty list does nothing. */
void AssignPicker::AddList(const taskforce::CAITaskForce *list)
{
    for (const taskforce::CAITaskForceMember *member = list->childHead; member != nullptr; member = member->next) {
        const uint32_t id = member->id;
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(ObjectPackedPosition(id)));
        Push(pos, id);
    }
}

/* 0x50B890 (thiscall, two stack arguments: the list's owner, the kind mask; ret 8). The walk of AddList, but Push is called only
   for a member whose kind bit (1 << ObjectKindNibble(id)) is in the mask. Both lookups are pure reads. */
void AssignPicker::AddKindMembers(const taskforce::CAITaskForce *list, uint32_t kindMask)
{
    for (const taskforce::CAITaskForceMember *member = list->childHead; member != nullptr; member = member->next) {
        const uint32_t id = member->id;
        const uint32_t pos = static_cast<uint32_t>(static_cast<int>(ObjectPackedPosition(id)));
        const uint32_t bit = 1u << ObjectKindNibble(id);
        if ((kindMask & bit) != 0)
            Push(pos, id);
    }
}

/* 0x50B7F0 (thiscall, two stack arguments: the packed position, the id; ret 8). See the file comment. */
void AssignPicker::Push(uint32_t pos, uint32_t id)
{
    const int32_t px = static_cast<int32_t>(pos & 0xFFFFu);
    const int32_t py = static_cast<int32_t>(pos) >> 16;
    const int32_t distance = MapCellDistance(x - px, y - py);
    const int32_t bucket = (distance < 0x138) ? (distance >> 3) : 0x26;

    const int32_t n = count[bucket];
    if (n < 0x28) {
        count[bucket] = n + 1;
        entry[bucket][n] = static_cast<int32_t>(id);
    }
}

/* 0x50B8F0 (thiscall, no arguments; ret 0; eax is the entry or -1). The counter moves on first. When the current row has no
   entry left, the next row with an entry is taken (its counter is 0); row 79 ends the search with -1. */
int32_t AssignPicker::Pick()
{
    ++counter;
    if (counter < count[row])
        return entry[row][counter];

    int32_t next = row + 1;
    counter = 0;
    row = next;
    if (next >= 0x4F)
        return -1;
    for (;;) {
        if (count[next] > 0)
            return entry[next][0];
        ++next;
        row = next;
        if (next >= 0x4F)
            return -1;
    }
}

int32_t AssignPicker::Entry() const
{
    return reinterpret_cast<const int32_t *>(entry)[row * 40 + counter];
}

} /* namespace game::ai::sectors */

/* 0x50B7B0: thunk to AssignPicker::Init (thiscall, one stack argument, ret 4; returns the picker) */
game::ai::sectors::AssignPicker *CC_THISCALL S4R_AssignPicker_Init(game::ai::sectors::AssignPicker *self, uint32_t pos)
{
    game::ai::sectors::AssignPicker *const result = self->Init(pos);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50B850: thunk to AssignPicker::AddList (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_AssignPicker_AddList(game::ai::sectors::AssignPicker *self, const game::ai::taskforce::CAITaskForce *list)
{
    self->AddList(list);
    S4R_NO_TAIL_JUMP();
}

/* 0x50B8F0: thunk to AssignPicker::Pick (thiscall, no arguments, ret 0; eax is the result) */
int32_t CC_THISCALL S4R_AssignPicker_Pick(game::ai::sectors::AssignPicker *self)
{
    const int32_t result = self->Pick();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x50B890: thunk to AssignPicker::AddKindMembers (thiscall, two stack arguments, ret 8) */
void CC_THISCALL S4R_AssignPicker_AddKindMembers(game::ai::sectors::AssignPicker *self, const game::ai::taskforce::CAITaskForce *list, uint32_t kindMask)
{
    self->AddKindMembers(list, kindMask);
    S4R_NO_TAIL_JUMP();
}

/* 0x50B7F0: thunk to AssignPicker::Push (thiscall, two stack arguments, ret 8) */
void CC_THISCALL S4R_AssignPicker_Push(game::ai::sectors::AssignPicker *self, uint32_t pos, uint32_t id)
{
    self->Push(pos, id);
    S4R_NO_TAIL_JUMP();
}
