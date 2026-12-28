/* game/ai/CAIDarkTribePlayerAI.hpp - CAIDarkTribePlayerAI (vtable 0x5F6A90): the AI of one dark tribe player. Its Load and Save
   call the base CAIPlayerAI's (0x50D520 and 0x50D5E0, left original) on the same object, then read or write two dwords
   (+0x2A8 and +0x2AC), and a list: a count (+0x44) and object pointers from +0x48. The Load makes one list object with the
   factory 0x5103A0 (cdecl: the secondary base at this-4 and the first dword, +0x2A8) and loads it through its vtable +0x14;
   the Save writes only the first list object (through its vtable +0x18). Rebuilt: Load (slot 0, 0x50D790) and Save (slot 1,
   0x50D840), both stdcall with the object and the stream (ret 8). The base's and the list object's own code stays original.
   The inheritance is not settled (the same open question as CAINormalPlayerAI.hpp). Namespace game::ai. */
#ifndef S4R_CAIDARKTRIBEPLAYERAI_HPP
#define S4R_CAIDARKTRIBEPLAYERAI_HPP

#include "msvc6.h"

namespace io::stream {
class CMemStream;
}

namespace game::ai::players {
class CAIDarkTribePlayerAI {
public:
    /* the logic of the hook entries below (each S4R_ function is a thunk to its member) */
    void Load(io::stream::CMemStream &stream);                                             /* 0x50D790 (slot 0), ret 8 */
    void Save(io::stream::CMemStream &stream);                                             /* 0x50D840 (slot 1), ret 8 */
    /* slot 5 (0x50DA20, thiscall, ret 0): the base no-op (0x50D510), the helper 0x50D380 on this, then the value at +0x0C
     * through 0x508AF0 (cdecl, with 0x32, else 0x33). The result goes to +0x2AC and the flag to +0x2B0, and when the result
     * is not zero one object from the factory 0x5103A0 is appended to the list. The list here uses count +0x48 and items from
     * +0x4C (kSlot5Count, kSlot5Items): this differs from the count +0x44 that Load and Save use, which is still open. */
    void Slot5();
    /* slot 4 (0x50D8E0, stdcall, ret 4): when 0x5082F0 on +0x2AC holds and 0x5083A0 on +0x2AC equals +0x0C, the cell record
     * (table 0x805F50, stride 0x17C) gives a cadence test and a call to 0x5096A0; the tail calls 0x510740 on the first list
     * item, 0x50D0D0 and 0x50D470 on this, the scheduler at +0x1C (vtable +4, with the tick and 0x1FF) and the first item's
     * slot 1. Otherwise 0x50DAA0 (thiscall on +0x74, with +0x78 and +0x7C) and +0x70 = 0. The list here uses count +0x48 and
     * items from +0x4C, as slot 5 does; +0x70 to +0x7C lie in the declared items array, which is still open. */
    void Slot4();
    /* 0x50D0D0 (thiscall, no arguments; ret 0): pops the events of the queue at +0x6C, gives the objects they name to the task
       forces embedded in the object and passes each event on to the list items (vtable slot 7, four dwords) of its sector.
       The list uses count +0x48 and items from +0x4C. The name is a guess. */
    void ProcessEvents();
    /* 0x50CFB0 (thiscall, three stack arguments: x, y, flag; ret 0xC): for each node of the list at +0x134 (a task force member:
       id word at +0, next at +0x10), 5085F0(id, x, y, 1); when the flag's low byte is set, 5088A0(id); then slot 6 of the object at
       +0x124 with the node. The list's first node is read before the calls. The name is a guess from its use. */
    void NotifyCellItems(uint32_t x, uint32_t y, uint8_t flag);
    /* 0x50D050 (thiscall, no arguments; ret 0): for each node of the list at +0x1D4: 508520(id, &kind, &sector); when
       ContainsSectorNumber(sector) holds, NotifySector(id, kind, sector); otherwise slot 5 of the object at +0x23C with (node, 0).
       The next node is read before the calls. The name is a guess from its use. */
    void DispatchListNodes();
    /* 0x5103A0 (cdecl, two stack arguments: the secondary base and the value; returns eax): the list object factory. A block of
     * 0x418 bytes is allocated (operator new 0x5B0242); when the allocation succeeds the constructor 0x511040
     * (CAIDarkTribeSectorAI::Construct) runs on it and its eax is returned; otherwise nullptr. The original's
     * exception frame is cleanup-only (it frees the block when the constructor throws); this port does not reproduce it. */
    static void *CreateListObject(void *secondary, uint32_t value);
    /* 0x50D760 (thiscall, ecx = the object, one stack argument: the player; ret 4; returns the object in eax): Construct. Runs the
     * base constructor 0x50C910 with the player and flag 1, then sets the primary vptr 0x5F6A9C (+0) and the secondary vptr 0x5F6A90
     * (+4). Called by CAIPlayerAI::Create for race 3. */
    static void *Construct(void *object, int32_t player);

    uint32_t vptr;         /* +0x00: the vtable 0x5F6A90 */
    uint8_t  base04[0x08];  /* +0x04: the base's fields as far as the rebuilt code does not use them */
uint32_t playerNumber;  /* +0x0C: the player of this AI (slot 5 passes it to 0x508AF0; the AI calls PlayerMana, AddToPlayerCounter and CountFor with it) */
uint8_t  base10[0x34];  /* +0x10: the base's fields as far as the rebuilt code does not use them */
    int32_t  count;         /* +0x44: the number of list objects */
    void    *items[0x20];   /* +0x48: the list objects (the Save reads only the first; the capacity is not known) */
    uint8_t  pad0C8[0x2A8 - 0xC8];
    uint32_t value2A8;      /* +0x2A8: the first dword read by Load (the factory's argument, and the list's gate on Save) */
    uint32_t firstBuildingId;   /* +0x2AC: the id of the player's first building of kind 0x32, else of kind 0x33 (CBuildingLists::FirstFor in slot 5); read and written by Load and Save */
    uint32_t firstBuildingKind; /* +0x2B0: the kind that firstBuildingId was found with: 0x32, 0x33, or 0 when none (slot 5) */
};
}

static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, vptr) == 0x00, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, count) == 0x44, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, items) == 0x48, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, value2A8) == 0x2A8, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, firstBuildingId) == 0x2AC, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, firstBuildingKind) == 0x2B0, "CAIDarkTribePlayerAI layout");
static_assert(offsetof(game::ai::players::CAIDarkTribePlayerAI, playerNumber) == 0x0C, "CAIDarkTribePlayerAI layout");

/* hook entry points (the rebuilt code of CAIDarkTribePlayerAI.cpp; stdcall with the object and the stream, ret 8) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Load(game::ai::players::CAIDarkTribePlayerAI *self, io::stream::CMemStream *stream); /* 0x50D790 (slot 0) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Save(game::ai::players::CAIDarkTribePlayerAI *self, io::stream::CMemStream *stream); /* 0x50D840 (slot 1) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_Slot5(game::ai::players::CAIDarkTribePlayerAI *self);                              /* 0x50DA20 (slot 5, ret 0) */
void CC_STDCALL S4R_CAIDarkTribePlayerAI_Slot4(game::ai::players::CAIDarkTribePlayerAI *self);                              /* 0x50D8E0 (slot 4, ret 4) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_ProcessEvents(game::ai::players::CAIDarkTribePlayerAI *self);                     /* 0x50D0D0 (thiscall, ret 0) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_NotifyCellItems(game::ai::players::CAIDarkTribePlayerAI *self, uint32_t x, uint32_t y, uint8_t flag); /* 0x50CFB0 (thiscall, ret 0xC) */
void CC_THISCALL S4R_CAIDarkTribePlayerAI_DispatchListNodes(game::ai::players::CAIDarkTribePlayerAI *self);                 /* 0x50D050 (thiscall, ret 0) */
void *CC_CDECL S4R_CAIDarkTribePlayerAI_CreateListObject(void *secondary, uint32_t value);                                  /* 0x5103A0 (cdecl) */
void *CC_THISCALL S4R_CAIDarkTribePlayerAI_Construct(void *object, int32_t player);                                        /* 0x50D760 (thiscall, ret 4; eax) */

#endif
