/* game/ai/sectors/AssignPicker.hpp - AssignPicker: the nearest-first picker of CAISectorAI::AssignToNode (0x510D90). It is a
   0x3350-byte object on the original's frame: a position, a count per row, 80 rows of 40 entries, and the current row and counter
   of Pick. The rows are the distances of the members (AddList) from the position, by 8 (below 0x138) or the last row 0x26.
   The name is a guess from its use. Namespace game::ai::sectors. */
#ifndef S4R_ASSIGNPICKER_HPP
#define S4R_ASSIGNPICKER_HPP

#include "msvc6.h"

namespace game::ai::taskforce {
class CAITaskForce;
}

namespace game::ai::sectors {

class AssignPicker {
public:
    int32_t x;              /* +0x00: the position x (the low word of the packed position Init gets) */
    int32_t y;              /* +0x04: the position y (the high word, signed) */
    int32_t count[80];      /* +0x08: the number of entries of each row (zeroed by Init and again by the caller) */
    int32_t entry[80][40];  /* +0x148: the ids of each row; Init puts -1 at entry[79][0] */
    int32_t row;            /* +0x3348: the current row (set by the caller to 0 before the first Pick) */
    int32_t counter;        /* +0x334C: the index in the current row (set by the caller to -1 before the first Pick) */

    /* 0x50B7B0 (thiscall, one stack argument: the packed position; ret 4; eax is this): the position, the counts zeroed,
       entry[79][0] set to -1. row and counter are not set. */
    AssignPicker *Init(uint32_t pos);
    /* 0x50B850 (thiscall, one stack argument: the reservoir; ret 4): Push for each member of the reservoir's child list, in
       list order, with the member's id and the packed position of the object. */
    void AddList(const taskforce::CAITaskForce *list);
    /* 0x50B890 (thiscall, two stack arguments: the child list's owner (its childHead at +0x10), the kind mask; ret 8): Push for each
       member of the list whose kind bit is set in the mask (bit 1 << ObjectKindNibble(id)), with the member's packed position. */
    void AddKindMembers(const taskforce::CAITaskForce *list, uint32_t kindMask);
    /* 0x50B8F0 (thiscall, no arguments; ret 0; eax is the entry or -1): moves row and counter to the next entry of a row with
       members. Returns the entry the picker is at, or -1 when the rows run out (row 79). */
    int32_t Pick();
    /* 0x50B7F0 (thiscall, two stack arguments: the packed position, the id; ret 8): the distance of the position from (x, y) (the
       map distance 0x5080A0) selects the row (distance below 0x138: distance / 8, else 0x26); when the row has fewer than 40 entries
       the id is added at its end. */
    void Push(uint32_t pos, uint32_t id);
    /* the entry at the flat index row * 40 + counter, which the caller reads after Pick (as the original does) */
    int32_t Entry() const;
};

static_assert(offsetof(AssignPicker, x) == 0x00, "AssignPicker layout");
static_assert(offsetof(AssignPicker, y) == 0x04, "AssignPicker layout");
static_assert(offsetof(AssignPicker, count) == 0x08, "AssignPicker layout");
static_assert(offsetof(AssignPicker, entry) == 0x148, "AssignPicker layout");
static_assert(offsetof(AssignPicker, row) == 0x3348, "AssignPicker layout");
static_assert(offsetof(AssignPicker, counter) == 0x334C, "AssignPicker layout");
static_assert(sizeof(AssignPicker) == 0x3350, "AssignPicker size");

} /* namespace game::ai::sectors */

/* hook entry points (the rebuilt code of AssignPicker.cpp; thiscall on the picker) */
game::ai::sectors::AssignPicker *CC_THISCALL S4R_AssignPicker_Init(game::ai::sectors::AssignPicker *self, uint32_t pos); /* 0x50B7B0 (ret 4) */
void CC_THISCALL S4R_AssignPicker_AddList(game::ai::sectors::AssignPicker *self, const game::ai::taskforce::CAITaskForce *list); /* 0x50B850 (ret 4) */
int32_t CC_THISCALL S4R_AssignPicker_Pick(game::ai::sectors::AssignPicker *self); /* 0x50B8F0 (ret 0) */
void CC_THISCALL S4R_AssignPicker_Push(game::ai::sectors::AssignPicker *self, uint32_t pos, uint32_t id); /* 0x50B7F0 (ret 8) */
void CC_THISCALL S4R_AssignPicker_AddKindMembers(game::ai::sectors::AssignPicker *self, const game::ai::taskforce::CAITaskForce *list, uint32_t kindMask); /* 0x50B890 (ret 8) */

#endif
