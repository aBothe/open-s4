/* game/CMapObjectMgr.hpp - CMapObjectMgr (no RTTI; the name is in the game's trace lines): the object manager whose object is
   the pointer at 0xA32A2C. It schedules the logic updates of the entities and kills objects. */
#ifndef S4R_CMAPOBJECTMGR_HPP
#define S4R_CMAPOBJECTMGR_HPP

#include "msvc6.h"
#include "msvc6_deque.h"

namespace game::simulation {

class CMapObjectMgr {
public:
    uint32_t pad00;                              /* +0x00: not read by the rebuilt code */
    /* +0x04: the logic update lists, 0x20 deque records of 0x30 bytes (uint16 object ids), one per tick of a 32 tick ring.
       0x476470 (original) runs the list of the tick. */
    msvc6::DequeRecord<uint16_t> *updateLists;
    uint8_t  pad08[0x10 - 0x08];
    int32_t  currentSlot;                        /* +0x10: the list of the current tick */
    uint8_t  pad14[0x18 - 0x14];
    msvc6::DequeRecord<uint16_t> *killedLists;   /* +0x18: 0x20 more lists: Kill puts the id on the one before currentSlot */

    /* the object: the pointer stored at 0xA32A2C */
    static CMapObjectMgr *Current() { return *reinterpret_cast<CMapObjectMgr **>(0x00A32A2C); }

    /* 0x4767E0 (thiscall, two stack arguments: the delta in ticks and the id; ret 8): the object is put on the update list
       delta ticks after currentSlot (delta clamped to 1..31), after leaving the list it was on unless that is the current
       one; its flag 0x20000000 (+0x14) is set. Returns the slot, which the caller keeps at the object's +0x30. */
    int RegisterForLogicUpdate(int delta, int id);

    /* 0x476940 (thiscall, two stack arguments: the slot and the id; ret 8): when the update list of the slot (0..0x1F) has
       the id, it is erased and the object's flag 0x20000000 (+0x14) is cleared. Other slots and ids: nothing. */
    void UnregisterFromLogicUpdate(int slot, int id);

    /* 0x476070 (thiscall, two stack arguments: the id and the attacker; ret 8): marks the object as killed and records it
       (the trace line, the statistics when the attacker is set, the owned members released, killedLists).
       CMapObjectMgr_Kill.cpp */
    void Kill(uint32_t id, int attacker);

    /* 0x455550 (thiscall, one stack argument: the id; ret 4; the caller's ecx is not used): Kill(id, 0) on the manager */
    static void ReleaseId(int id);
};

}

static_assert(offsetof(game::simulation::CMapObjectMgr, updateLists) == 0x04, "CMapObjectMgr::updateLists");
static_assert(offsetof(game::simulation::CMapObjectMgr, currentSlot) == 0x10, "CMapObjectMgr::currentSlot");
static_assert(offsetof(game::simulation::CMapObjectMgr, killedLists) == 0x18, "CMapObjectMgr::killedLists");

/* the hook entry for 0x4767E0 (thiscall; ret 8) */
int CC_THISCALL S4R_CMapObjectMgr_RegisterForLogicUpdate(game::simulation::CMapObjectMgr *self, int delta, int id);

/* the hook entry for 0x455550 (thiscall: the caller's ecx comes first and is not used; the id is the stack argument) */
void CC_THISCALL S4R_CMapObjectMgr_ReleaseId(void *unusedEcx, int id);

/* the hook entry for 0x476940 (thiscall: the manager in ecx; the slot and the id are the stack arguments) */
void CC_THISCALL S4R_CMapObjectMgr_UnregisterFromLogicUpdate(game::simulation::CMapObjectMgr *self, int slot, int id);

/* the hook entry for 0x476070 (thiscall; ret 8) */
void CC_THISCALL S4R_CMapObjectMgr_Kill(game::simulation::CMapObjectMgr *self, uint32_t id, int attacker);

#endif
