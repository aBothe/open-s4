/**
 * @file CAISectorAI_AssignToNode.cpp
 * @brief CAISectorAI::AssignToNode (0x510D90): gives a squad node up to count members of a reservoir, nearest first.
 * @details
 *   Thiscall on the sector AI, four stack arguments (the node, pos (packed), kind, count), ret 0x10, no result.
 *   Nothing happens when count is not positive or items[kind] is null. Otherwise a picker of 0x3350 bytes (AssignPicker below)
 *   is built: its constructor 0x50B7B0 (pos), its count array is zeroed, then the reservoir's members are added to it by
 *   0x50B850 (AddList, one Push per member, by distance from pos into 80 rows of 40 entries). Pick (0x50B8F0) moves to the
 *   next entry. While the entry is an id (not below 0) and fewer than count ids are taken, AddCandidate (0x514870, mode 0)
 *   gets the id on the node, then Pick. The picker's constructor, AddList and Pick are not rebuilt; they are called by address.
 *   The frame of the original is kept as a local of 0x3350 bytes (the stack probe comes from the compiler).
 */

#include "s4.h"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"

/* the picker's constructor: thiscall on the picker, one stack argument (the packed position); ret 4; not rebuilt */
#define FUN_0050B7B0_PickerCtor    ((void (CC_THISCALL *)(void *picker, uint32_t pos))0x0050B7B0)
/* AddList: thiscall on the picker, one stack argument (the reservoir); ret 4; not rebuilt */
#define FUN_0050B850_PickerAddList ((void (CC_THISCALL *)(void *picker, void *list))0x0050B850)
/* Pick: thiscall on the picker, no arguments; ret 0; not rebuilt. It moves row and counter to the next entry. */
#define FUN_0050B8F0_PickerPick    ((void (CC_THISCALL *)(void *picker))0x0050B8F0)

namespace {

/* the picker of 0x510D90 (the original's frame object, 0x3350 bytes): the constructor and the other picker calls use these
   offsets. The row and the counter are the current position of Pick; the entries of row r hold the ids of its distance. */
struct AssignPicker {
    int32_t x;              /* +0x00: the position x (the constructor) */
    int32_t y;              /* +0x04: the position y (the constructor) */
    int32_t count[80];      /* +0x08: the number of entries of each row (zeroed by the caller) */
    int32_t entry[80][40];  /* +0x148: the ids of each row; the constructor puts -1 at entry[79][0] */
    int32_t row;            /* +0x3348: the current row (0 before the first Pick) */
    int32_t counter;        /* +0x334C: the index in the current row (-1 before the first Pick) */
};
static_assert(offsetof(AssignPicker, count) == 0x08, "AssignPicker layout");
static_assert(offsetof(AssignPicker, entry) == 0x148, "AssignPicker layout");
static_assert(offsetof(AssignPicker, row) == 0x3348, "AssignPicker layout");
static_assert(offsetof(AssignPicker, counter) == 0x334C, "AssignPicker layout");
static_assert(sizeof(AssignPicker) == 0x3350, "AssignPicker size");

/* the entry the picker is at: the flat index row * 40 + counter (as the original reads it) */
int32_t PickerEntry(const AssignPicker &picker)
{
    return reinterpret_cast<const int32_t *>(picker.entry)[picker.row * 40 + picker.counter];
}

} /* namespace */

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
    FUN_0050B7B0_PickerCtor(&picker, pos);
    /* the count array is zeroed after the constructor (rep stosd of 0x50 dwords) */
    for (uint32_t i = 0; i < 0x50; ++i)
        picker.count[i] = 0;
    FUN_0050B850_PickerAddList(&picker, list);

    picker.row = 0;
    picker.counter = -1;
    FUN_0050B8F0_PickerPick(&picker);

    int32_t id = PickerEntry(picker);
    int32_t taken = 0;
    if (id >= 0 && count > 0) {
        do {
            static_cast<taskforce::CAITaskForce *>(node)->AddCandidate(static_cast<uint32_t>(id), 0);
            ++taken;
            FUN_0050B8F0_PickerPick(&picker);
            id = PickerEntry(picker);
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
