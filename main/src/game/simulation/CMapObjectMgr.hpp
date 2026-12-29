/* game/simulation/CMapObjectMgr.hpp - CMapObjectMgr (no RTTI; the name is in the game's trace lines): the object manager whose object is
   the pointer at 0xA32A2C. It schedules the logic updates of the entities and kills objects. */
#ifndef S4R_CMAPOBJECTMGR_HPP
#define S4R_CMAPOBJECTMGR_HPP

#include "msvc6.h"
#include "msvc6_deque.h"
#include "game/ecosector/EcoVector.hpp"

namespace io { class CMapFile; }

namespace game::simulation {

/* the trace line of a logic update; RegisterForLogicUpdate compares the pointer, so both sides use this one object */
inline constexpr char kLogicUpdateTraceFormat[] = "LogicUpdate(): id %u, type %u / %u";

class CMapObjectMgr {
public:
    uint32_t pad00;                              /* +0x00: not read by the rebuilt code */
    /* +0x04: the logic update lists, 0x20 deque records of 0x30 bytes (uint16 object ids), one per tick of a 32 tick ring.
       LogicUpdate (0x476470) runs the list of the tick. */
    msvc6::DequeRecord<uint16_t> *updateLists;
    msvc6::DequeRecord<uint16_t> *updateListsEnd;       /* +0x08 */
    msvc6::DequeRecord<uint16_t> *updateListsCapacity;  /* +0x0C */
    int32_t  currentSlot;                        /* +0x10: the list of the current tick */
    uint8_t  pad14[0x18 - 0x14];
    msvc6::DequeRecord<uint16_t> *killedLists;   /* +0x18: 0x20 more lists: Kill puts the id on the one before currentSlot */
    msvc6::DequeRecord<uint16_t> *killedListsEnd;       /* +0x1C */
    msvc6::DequeRecord<uint16_t> *killedListsCapacity;  /* +0x20 */

    /* the two list vectors as EcoVector (the same layout: tag byte, begin, end, storage end). The list vectors are at +0x00
       and +0x14, so the tag bytes sit in pad00 and pad14. */
    game::ecosector::EcoVector &UpdateVector() { return *reinterpret_cast<game::ecosector::EcoVector *>(&pad00); }
    game::ecosector::EcoVector &KilledVector() { return *reinterpret_cast<game::ecosector::EcoVector *>(&pad14); }

    /* 0x475150 (thiscall, no arguments; ret 0; returns this in eax): the constructor. Both list vectors start empty and get 32
       empty records; the object table is cleared, the id counters start (SearchStart 1, NextSerial 1), the logic checksum is 1.
       Six settlers are loaded and dropped (the original keeps no pointer to them): AllocBlock(0x68), then
       ConstructForLoad(0x44, AllocId()). CMapObjectMgr_Construct.cpp */
    CMapObjectMgr *Construct();

    /* 0x4754A0 (thiscall, no arguments; ret 0): the destructor body (CMapObjectMgr_Destruct.cpp): every object of the table is
       deleted, the list vectors are emptied and freed, the id counters are reset. Its EH frame is not reproduced. */
    void Destruct();

    /* the sync checksum of the logic: the Adler-32 that LogicUpdate continues every tick (sent with event 0xFA6, saved
       with the objects) */
    static unsigned &LogicCrc() { return *reinterpret_cast<unsigned *>(0x0062C980u); }

    /* the object: the pointer stored at 0xA32A2C */
    static CMapObjectMgr * &Current() { static CMapObjectMgr *value{}; return value; } /* 0xA32A2C */

    /* 0x476470 (thiscall, no arguments; ret 0): one tick of the objects: the checksum over the tick's update list and the
       32 list sizes, each object of the list taken off the front and run through its virtual slot 25, the objects of the
       killed list of the tick deleted (CObjectList::Delete), currentSlot advanced. CMapObjectMgr_LogicUpdate.cpp */
    void LogicUpdate();

    /* 0x4767E0 (thiscall, two stack arguments: the delta in ticks and the id; ret 8): the object is put on the update list
       delta ticks after currentSlot (delta clamped to 1..31), after leaving the list it was on unless that is the current
       one; its flag 0x20000000 (+0x14) is set. Returns the slot, which the caller keeps at the object's +0x30. */
    int RegisterForLogicUpdate(int delta, int id);

    /* 0x476940 (thiscall, two stack arguments: the slot and the id; ret 8): when the update list of the slot (0..0x1F) has
       the id, it is erased and the object's flag 0x20000000 (+0x14) is cleared. Returns the eax the original leaves:
       found -> the object pointer CObjectList[id] (its flag is cleared); not found -> the end cursor of the slot's update
       list (end.cur of the slot's list); slot outside 0..0x1F -> the entry eax, which the port returns as the slot (exact for
       CAnimal::CallObjectUpdateAndGetFlags, the only reader, which loads its slot into eax before the call; other callers'
       entry eax may differ). That caller returns this value through virtual slot 4. */
    uint32_t UnregisterFromLogicUpdate(int slot, int id);

    /* 0x476070 (thiscall, two stack arguments: the id and the attacker; ret 8): marks the object as killed and records it
       (the trace line, the statistics when the attacker is set, the owned members released, killedLists). Returns the eax the
       original leaves: an object already killed (serial bit 0x20000000) -> its serial word (+0x04); otherwise the new cursor
       of the killed list after the push (begin.cur, 0 when none). CMapObjectMgr_Kill.cpp */
    uint32_t Kill(uint32_t id, int attacker);

    /* the list vectors (+0x00 and +0x14) resized to 32 records, each new record a copy of value (the original's inline code in
       0x475150 and 0x475A50: count below 32 inserts at the end, above 32 erases from index 32). Count48 is the signed count. */
    static void ResizeListsTo32(game::ecosector::EcoVector &lists, const msvc6::DequeRecord<uint16_t> &value);

    /* 0x475A50 (thiscall, one stack argument: the chunk file; ret 4): loads the map objects of a save (chunk 0xAA): the trace
       "CMapObjectMgr load", the text of the chunk in an istringstream, the version (1), the id counters, the logic checksum and
       the current slot, then the update lists and the killed lists (CMapObjectMgr_Load.cpp). */
    void Load(io::CMapFile &file);

    /* 0x455550 (thiscall, one stack argument: the id; ret 4; the caller's ecx is not used): Kill(id, 0) on the manager */
    static void ReleaseId(int id);

    /* 0x476A90 (thiscall, one stack argument: detail; ret 4): the debug dump of the object owners, from the two lists of the
       manager (+0x04 and +0x18) and the object table. CMapObjectMgr_DumpOwners.cpp */
    void DumpObjectOwners(int32_t detail);
};

}

static_assert(offsetof(game::simulation::CMapObjectMgr, updateLists) == 0x04, "CMapObjectMgr::updateLists");
static_assert(offsetof(game::simulation::CMapObjectMgr, currentSlot) == 0x10, "CMapObjectMgr::currentSlot");
static_assert(offsetof(game::simulation::CMapObjectMgr, killedLists) == 0x18, "CMapObjectMgr::killedLists");

/* the hook entry for 0x475150 (thiscall, no arguments; ret 0; returns this in eax) */
game::simulation::CMapObjectMgr *CC_THISCALL S4R_CMapObjectMgr_Construct(game::simulation::CMapObjectMgr *self);

/* the hook entry for 0x4754A0 (thiscall; ret 0) */
void CC_THISCALL S4R_CMapObjectMgr_Destruct(game::simulation::CMapObjectMgr *self);

/* the hook entry for 0x476470 (thiscall; ret 0) */
void CC_THISCALL S4R_CMapObjectMgr_LogicUpdate(game::simulation::CMapObjectMgr *self);

/* the hook entry for 0x4767E0 (thiscall; ret 8) */
int CC_THISCALL S4R_CMapObjectMgr_RegisterForLogicUpdate(game::simulation::CMapObjectMgr *self, int delta, int id);

/* the hook entry for 0x455550 (thiscall: the caller's ecx comes first and is not used; the id is the stack argument) */
void CC_THISCALL S4R_CMapObjectMgr_ReleaseId(void *unusedEcx, int id);

/* the hook entry for 0x476940 (thiscall: the manager in ecx; the slot and the id are the stack arguments) */
uint32_t CC_THISCALL S4R_CMapObjectMgr_UnregisterFromLogicUpdate(game::simulation::CMapObjectMgr *self, int slot, int id);

/* the hook entry for 0x475A50 (thiscall; one stack argument; ret 4) */
void CC_THISCALL S4R_CMapObjectMgr_Load(game::simulation::CMapObjectMgr *self, io::CMapFile *file);

/* the hook entry for 0x476A90 (thiscall; one stack argument; ret 4) */
void CC_THISCALL S4R_CMapObjectMgr_DumpObjectOwners(game::simulation::CMapObjectMgr *self, int32_t detail);

/* the hook entry for 0x476070 (thiscall; ret 8) */
uint32_t CC_THISCALL S4R_CMapObjectMgr_Kill(game::simulation::CMapObjectMgr *self, uint32_t id, int attacker);

#endif
