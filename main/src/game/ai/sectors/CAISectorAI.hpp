/* game/ai/CAISectorAI.hpp - CAISectorAI (vtable 0x5F7060): the AI of one sector. Its vtable has seven code slots: 0 (0x510410,
   the deleting helper), 1 (a pure-virtual stub at 0x5B037A), 2 (0x5104C0), 3 (0x5104E0), 4 (the deleting destructor 0x5101B0),
   5 (Load, 0x5101D0) and 6 (Save, 0x510270). The other slots are pure-virtual stubs. Rebuilt: Load (slot 5) and Save (slot 6),
   both stdcall with the object and the stream (ret 8). Slot 2 (0x5104C0, writes the pair 0, 0x20 to its last argument) and
   slot 3 (0x5104E0, returns 0) are rebuilt as thiscall functions. The object holds an embedded sub-object at +0x08, fifteen item pointers
   at +0x20, an embedded sub-object at +0x5C and a 0x20-byte block at +0xE8. The sub-objects' own code and the items' code stay
   original. The field names are guesses from the code.
   This is the object that the agents keep as their owner (+0x24): the constructors of the two derived classes (0x512650,
   0x511040) set it on each agent through 0x513260 and 0x511850. The base constructor is 0x510130. Namespace game::ai. */
#ifndef S4R_CAISECTORAI_HPP
#define S4R_CAISECTORAI_HPP

#include "msvc6.h"
#include "game/ai/CAIEventQueue.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceGroup.hpp"
#include "game/map/CTiling.hpp"

namespace io::stream {
class CMemStream;
}

namespace game::ai::entities {
class CAIEntityInfoEx;
}

namespace game::ai::sectors {
class CAISectorAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x5101D0 (slot 5), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x510270 (slot 6), ret 8 */
    void Slot2(uint32_t unusedArg1, uint32_t unusedArg2, uint32_t unusedArg3, uint32_t unusedArg4, uint32_t *out); /* 0x5104C0 (slot 2, ret 0x14) */
    uint32_t Slot3(uint32_t a, uint32_t b, uint32_t c);                  /* 0x5104E0 (slot 3, ret 0xC) */
    bool Slot10(uint32_t a);                                             /* 0x5104B0 (slot 10, ret 4): the stub, returns false */
    /* 0x510460 (thiscall, two stack arguments; ret 8): the owner's notify of an item: when id is not 0 and items[id] is set,
     * items[id]->AddCandidate(value, 0). The index is not checked against the fifteen items (as the original). */
    void NotifyItem(uint32_t id, uint32_t value);
    /* 0x510440 (thiscall, one stack argument; ret 4): NotifyItem(id, the kind nibble of the object id). */
    void NotifyItemOfKind(uint32_t id);
    /* 0x510C90 (thiscall, one stack argument, the head node of an item chain; ret 4): NotifyChain. For each node of the chain (the
       object id word at +0, the next node at +0x10) it calls NotifyItem(id, KindNibble(id)). Returns 0. */
    uint32_t NotifyChain(const void *head);
    /* 0x510480 (thiscall, no arguments; ret 0): drains the event queue. Each item popped from events (0x509DD0, not rebuilt, called with
     * one stack argument 1) is passed to vtable slot 10 of this (thiscall, one argument), until the pop gives null. */
    void DrainEvents();
    /* 0x510710 (thiscall, one stack argument: the list index; ret 4): walks the list group.lists[index] (+0xC4 of the sector) through
     * the link at +0x24 (read before the call). A task force with no child members (childCount at +0xC equal to 0) is deleted through
     * vtable slot 3 (the deleting destructor, one flag). */
    void ReleaseEmptyTaskForces(uint32_t listIndex);
    /* 0x510740 (thiscall, no arguments; ret 0): the sector's cell. sectorNumber (the record low word of cell) is stored first; when it
     * is not 0 the function ends. Else the start cell (startY * stride + startX, stride at 0x7D8948) is taken when its flag bit 0 is clear
     * (posX and posY become the start, cell and sectorNumber follow); when the flag is set, posX and posY are set to the start, then
     * 0x509370 moves them to the nearest unflagged cell, and cell and sectorNumber follow from that. Also reached through 0x510430,
     * a jmp to 0x510740 that stays original. */
    void ResolvePosition();
    static void Slot0(void *p);                                        /* 0x510410 (slot 0, ret 4): deleting helper, calls p->vtable[4](1) when p is not null */
    CAISectorAI *ScalarDtor(uint32_t flags);                            /* 0x5101B0 (slot 4, ret 4) */
    /* 0x5104F0 (thiscall, no arguments; ret 0): the base body of the destructors. Stores the vtable 0x5F7060, runs the group's
     * destructor body (CAITaskForceGroup::DtorBody, 0x514CC0) on +0x5C, frees the event queue's block (+0x14, the items' first
     * pointer) and clears the queue's first, last and end pointers (+0x14, +0x18, +0x1C). The original's exception frame is not
     * reproduced: the body only destroys members. */
    void DtorBody();
    /* 0x510550 (thiscall, no arguments; ret 0): ChooseNearestKindPosition (CAISectorAI_ChooseNearestKindPosition.cpp). The name is a
     * guess. Three nearest-object searches (0x508BB0) for the kinds 0x2E, 0x2F and 0x30 from the sector's position; the nearest one
     * sets posX, posY, cell, sectorNumber (through 0x5080F0) and keyObjectId. */
    void ChooseNearestKindPosition();
    /* 0x510CD0 (thiscall, four stack arguments: the node, value (a packed position), the list kind, the limit; ret 0x10): TakeNode.
     * Picks the nearest member of items[kind] for the squad node (CAISectorAI_TakeNode.cpp). Returns the id taken, or 0. */
    uint32_t TakeNode(void *node, uint32_t value, uint32_t kind, int32_t limit);
    /* 0x510D90 (thiscall, four stack arguments: the node, pos (packed), the list kind, the count; ret 0x10): AssignToNode. Gives the
     * node up to count members of items[kind], nearest first (CAISectorAI_AssignToNode.cpp). */
    void AssignToNode(void *node, uint32_t pos, uint32_t kind, int32_t count);
    /* 0x511B50 (thiscall, four stack arguments: the x and y pointers, preferredMinDistance, maxBaseDistance; ret 0x10; returns bool): FindAssignPosition. Finds the
     * best building position of kind 0x31 near the start (*x, *y) and writes its packed position back (CAISectorAI_FindAssignPosition.cpp). */
    bool FindAssignPosition(uint32_t *x, uint32_t *y, uint32_t preferredMinDistance, uint32_t maxBaseDistance);
    /* 0x510800 (thiscall, two stack arguments: the object id and the out pointer (ten dwords); ret 8; returns eax = the info of the
     * object's record): FillDefenceRecord (CAISectorAI_DefenceRecord.cpp). Calls 0x5090F0 (not rebuilt) with the sector's player, the
     * packed position of the object and out; takes RangeTally::Count of the position (radius 0x20) and stores its values 3 and 5 at
     * out[8] and out[9]; then the object's record gets the game tick as its stamp and its info (kind 0) gets the same two values
     * and the third one. */
    game::ai::entities::CAIEntityInfoEx *FillDefenceRecord(uint32_t id, uint32_t *out);
    /* 0x510130 (thiscall, one stack argument: the secondary base pointer, kept as player; ret 4; returns this): the base constructor.
       The vptr 0x5F7090, then the player, the event queue (0x509C10), the task force group with the player's index at +0xC (0x514C90),
       the vptr 0x5F7060, the fifteen items and the 0x20-byte block at +0xE8 zeroed. The original's exception frame is not kept. */
    CAISectorAI *Construct(uint8_t *secondary);
    /* 0x5090F0 (cdecl, four stack arguments: player, x, y, out; plain ret; defined in CAISectorAI_DefenceRecord.cpp): TallyBlocks.
       Fills out[0..7] from the block of (x, y) (16 cells square) and its two rings of blocks: out[0..3] for the player's bit,
       out[4..7] for the enemies' mask. Returns out[4] * 16 + out[5] (no caller reads it). The name is a guess. */
    static uint32_t TallyBlocks(uint32_t player, int32_t x, int32_t y, uint32_t *out);
    /* the block table at 0x832828: two bytes per block of 16 by 16 cells, 64 blocks a row; the first byte is a mask of players.
       cell is (block y << 6) + block x */
    static uint8_t BlockMaskAt(uint32_t cell) { return game::map::CTiling::BlockOwnerByte(2 * cell); }

    uint32_t vptr;          /* +0x00: the vtable 0x5F7060 */
    uint8_t *player;        /* +0x04: the constructor's argument, an object with the player index at +0xC (no class yet) */
    CAIEventQueue events;   /* +0x08: the sector's event queue, built by 0x509C10 */
    taskforce::CAITaskForce *items[0xF];     /* +0x20: fifteen task forces, made by the factory 0x515060 (the reservoirs) */
    taskforce::CAITaskForceGroup group;      /* +0x5C: the sector's task forces, built by 0x514C90 */
    /* +0xE8..+0x107: Load and Save read and write these 0x20 bytes as one block */
    uint32_t word0E8;       /* +0xE8: 0 from the normal constructor */
    uint32_t startX;        /* +0xEC: the low word of the normal constructor's packed position */
    uint32_t startY;        /* +0xF0: its high word */
    /* +0xF4: the object id the sector's search picked (ChooseNearestKindPosition takes it from the found entry, the Dark Tribe
       sets it to its id); read as an object id by the Dark Tribe agents. The name is a guess from those uses. */
    uint32_t keyObjectId;
    uint32_t posX;          /* +0xF8: the sector's position x, from 0x509370 */
    uint32_t posY;          /* +0xFC: the sector's position y */
    uint32_t cell;          /* +0x100: posX + posY * the grid stride */
    uint32_t sectorNumber;  /* +0x104: 0x5080F0 of the cell */

    /* the index of the sector's player (player +0xC) */
    uint32_t PlayerIndex() const { return *reinterpret_cast<const uint32_t *>(player + 0xC); }
};
}

static_assert(offsetof(game::ai::sectors::CAISectorAI, vptr) == 0x00, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, events) == 0x08, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, items) == 0x20, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, player) == 0x04, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, group) == 0x5C, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, word0E8) == 0xE8, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, keyObjectId) == 0xF4, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, posX) == 0xF8, "CAISectorAI layout");
static_assert(offsetof(game::ai::sectors::CAISectorAI, sectorNumber) == 0x104, "CAISectorAI layout");
static_assert(sizeof(game::ai::sectors::CAISectorAI) == 0x108, "CAISectorAI layout");

/* hook entry points (the rebuilt code of CAISectorAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAISectorAI_Load(game::ai::sectors::CAISectorAI *self, io::stream::CMemStream *stream); /* 0x5101D0 (slot 5) */
void CC_STDCALL S4R_CAISectorAI_Save(game::ai::sectors::CAISectorAI *self, io::stream::CMemStream *stream); /* 0x510270 (slot 6) */
void CC_THISCALL S4R_CAISectorAI_Slot2(game::ai::sectors::CAISectorAI *self, uint32_t unusedArg1, uint32_t unusedArg2, uint32_t unusedArg3, uint32_t unusedArg4, uint32_t *out); /* 0x5104C0 (slot 2, ret 0x14) */
bool CC_THISCALL S4R_CAISectorAI_Slot10(game::ai::sectors::CAISectorAI *self, uint32_t a); /* 0x5104B0 (slot 10, ret 4) */
void CC_THISCALL S4R_CAISectorAI_NotifyItem(game::ai::sectors::CAISectorAI *self, uint32_t id, uint32_t value); /* 0x510460 (ret 8) */
void CC_THISCALL S4R_CAISectorAI_NotifyItemOfKind(game::ai::sectors::CAISectorAI *self, uint32_t id); /* 0x510440 (ret 4) */
void CC_THISCALL S4R_CAISectorAI_DrainEvents(game::ai::sectors::CAISectorAI *self); /* 0x510480 (ret 0) */
void CC_THISCALL S4R_CAISectorAI_ReleaseEmptyTaskForces(game::ai::sectors::CAISectorAI *self, uint32_t listIndex); /* 0x510710 (ret 4) */
uint32_t CC_THISCALL S4R_CAISectorAI_NotifyChain(game::ai::sectors::CAISectorAI *self, const void *head); /* 0x510C90 (ret 4) */
uint32_t CC_THISCALL S4R_CAISectorAI_Slot3(game::ai::sectors::CAISectorAI *self, uint32_t a, uint32_t b, uint32_t c); /* 0x5104E0 (slot 3, ret 0xC) */
void CC_STDCALL S4R_CAISectorAI_Slot0(void *p); /* 0x510410 (slot 0, ret 4): deleting helper, calls p->vtable[4](1) when p is not null */
game::ai::sectors::CAISectorAI *CC_THISCALL S4R_CAISectorAI_ScalarDtor(game::ai::sectors::CAISectorAI *self, uint32_t flags); /* 0x5101B0 (slot 4, ret 4) */
void CC_THISCALL S4R_CAISectorAI_ResolvePosition(game::ai::sectors::CAISectorAI *self); /* 0x510740 (thiscall, ret 0) */
void CC_THISCALL S4R_CAISectorAI_DtorBody(game::ai::sectors::CAISectorAI *self); /* 0x5104F0 (thiscall, ret 0) */
void CC_THISCALL S4R_CAISectorAI_ChooseNearestKindPosition(game::ai::sectors::CAISectorAI *self); /* 0x510550 (thiscall, ret 0) */
uint32_t CC_THISCALL S4R_CAISectorAI_TakeNode(game::ai::sectors::CAISectorAI *self, void *node, uint32_t value, uint32_t kind, int32_t limit); /* 0x510CD0 (thiscall, ret 0x10) */
void CC_THISCALL S4R_CAISectorAI_AssignToNode(game::ai::sectors::CAISectorAI *self, void *node, uint32_t pos, uint32_t kind, int32_t count); /* 0x510D90 (thiscall, ret 0x10) */
bool CC_THISCALL S4R_CAISectorAI_FindAssignPosition(game::ai::sectors::CAISectorAI *self, uint32_t *x, uint32_t *y, uint32_t preferredMinDistance, uint32_t maxBaseDistance); /* 0x511B50 (thiscall, ret 0x10) */
game::ai::entities::CAIEntityInfoEx *CC_THISCALL S4R_CAISectorAI_FillDefenceRecord(game::ai::sectors::CAISectorAI *self, uint32_t id, uint32_t *out); /* 0x510800 (thiscall, ret 8) */
game::ai::sectors::CAISectorAI *CC_THISCALL S4R_CAISectorAI_Construct(game::ai::sectors::CAISectorAI *self, uint8_t *secondary); /* 0x510130 (thiscall, ret 4) */
uint32_t CC_CDECL S4R_CAISectorAI_TallyBlocks(uint32_t player, int32_t x, int32_t y, uint32_t *out); /* 0x5090F0 (cdecl) */

#endif
