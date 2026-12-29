/**
 * @file CAINormalSectorAI.cpp
 * @brief CAINormalSectorAI (namespace game::ai): vtable 0x5F7324, derives from CAISectorAI; Load, Save and slots 1, 4, 7 to 10 rebuilt.
 * @details
 *   Load (slot 5, 0x512E80) and Save (slot 6, 0x513070), both stdcall (object, stream), ret 8. Each calls the CAISectorAI Load or Save on
 *   the same object (0x5101D0, 0x510270), then the twenty-five embedded sub-objects at +0x108 to +0xD28: Load through vtable slot 0
 *   (offsets up to +0xAA4) and slot 3 (from +0xAF4); Save through slot 1 and slot 4. Tags 0xA5922000, 0xA5920002, 0xA5922001. The
 *   inheritance is inferred.
 *   Slot 0 (0x510410) and slots 2 (0x5104C0) and 3 (0x5104E0) are inherited from CAISectorAI.
 *   Slot 1 (0x513BF0, stdcall, ret 4): the base step 0x510480, then per child either the child's vtable slot 1 or, when the sector's flag
 *   bit 0 is set, an emptied child list. The flagged path is not counted separately.
 *   Slot 4 (ScalarDtor, 0x512CD0, thiscall, ret 4): runs DtorBody (0x512CF0): the child array, 20 sub-objects through 0x5030F0 and
 *   0x514720, then the base body 0x5104F0; then frees the object when bit 0 is set. The child array destructor 0x513F40 is rebuilt as
 *   ChildArray::Destroy and hooked. The SEH frame of the original body is not kept.
 *   Slot 7 (0x5134A0, thiscall, ret 0x10): pushes a 16-byte record onto the object's own vector at +0x10 (through the vector insert 0x511D70)
 *   and onto each child's record vector at +0x18 (inline MSVC6 push_back; its storage is freed by game_delete).
 *   Slot 8 (0x513DE0, thiscall, ret 0): a debug dump of the sector line, five goal sub-objects (0x50B500 stubs), and the fifteen reservoir
 *   counts (0x508FA0 printf, cdecl variadic).
 *   Slot 9 (0x512CC0, thiscall, ret 0): returns true.
 *   OrderEntryToCell (0x513E90, thiscall, ret 4): orders an entry to the sector's cell (SetSubtype 3, slot 8 order, the timer key).
 *   ChooseMissionTarget (0x513CC0), FindChild (0x5139F0) and RemoveChild (0x513A20): the mission check of the suicide missions
 *   agent, and the child array's search and removal (the child's key at +4; the removal calls the child's slot 0).
 *   HasChild (0x513970), PruneChildren (0x513A80) and CAIEcoSectorAIEx::PairIsValid (0x507E10): the yes-or-no search, the prune loop
 *   and the child's keep test (the cdecl test 0x509790 of key04 and value08, not named yet).
 *   Slot 10 (0x5136E0, thiscall, ret 4): a dispatch on record[0] over eight cases (types 3, 13, 14, 16, 20, 27, 28, 31; others false),
 *   calling helpers by address and the vtable slots at +0x08, +0x14, +0x1C and +0x20.
 */

/*
 * CAINormalSectorAI.cpp - the normal AI of one sector (CAINormalSectorAI.hpp). Rebuilt: Load and Save. Calls kept as calls to
 * the original CAISectorAI code (0x5101D0 Load, 0x510270 Save; the hooks of CAISectorAI.cpp redirect them). The stream is
 * called through its vtable as stdcall with the stream first:
 *   vtable +0x04  check a dword with two arguments (stream, a, b); returns the value
 *   vtable +0x0C  read a tag (stream, tag)
 *   vtable +0x14  write a dword (stream, value)
 *   vtable +0x18  write a tag (stream, tag)
 * The embedded sub-objects are called through their own vtables as stdcall (the object, then the stream): Load through slot 0
 * (group 1) and slot 3 (group 2); Save through slot 1 (group 1) and slot 4 (group 2).
 */
#include "game/ai/CAIMain.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "s4.h"
#include "game/ai/sectors/CAINormalSectorAI.hpp"
#include "game/ai/sectors/CAIDarkTribeSectorAI.hpp"
#include "io/stream/CMemStream.hpp"
#include "game/ai/AILog.hpp"
#include "game/ai/AIObjectTable.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/map/CellIndex.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/map/CTiling.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/ai/agents/CAIAgent.hpp"
#include "game/ai/agents/CAIAgentAttack.hpp"
#include "game/ai/agents/CAIScheduler.hpp"
#include "game/ai/agents/CAIAgentRecruitment.hpp"
#include "game/ai/CBuildingKindCursor.hpp"
#include "game/ai/sectors/CAISectorAI.hpp"
#include "game/ai/sectors/CAIEcoSectorAIEx.hpp"
#include "game/ai/sectors/CAIKeyedRecordList.hpp"
#include "game/ai/taskforce/CAITaskForceGroup.hpp"
#include "game/ai/taskforce/CAITaskForce.hpp"
#include "game/ai/taskforce/CAITaskForceReservoir.hpp"
#include "game/ai/agents/CAIAgentEvalDefence.hpp"
#include "game/ai/agents/CAIAgentIntruderCombat.hpp"
#include "game/ai/agents/CAIAgentSquads.hpp"
#include "game/ai/agents/CAIAgentEvalOffence.hpp"
#include "game/ai/agents/CAIAgentGeologists.hpp"
#include "game/ai/agents/CAIAgentGardeners.hpp"
#include "game/ai/agents/CAIAgentMovingHome.hpp"
#include "game/ai/agents/CAIAgentNormalSector.hpp"
#include "game/ai/agents/CAIAgentSuicideMissions.hpp"
#include "game/ai/agents/CAIAgentThieves.hpp"
#include "game/ai/agents/CAIAgentTowerOccupation.hpp"

using game::ai::sectors::CAINormalSectorAI;

namespace {

/* the per-sector flag bytes: 95 dwords per sector number, so 380 bytes per sector; bit 0 selects the flagged path of Slot1 */
/* the flag byte of the sector's table entry (the first byte of its 380-byte block; bit 0 selects the flagged path) */
const uint8_t &SectorFlagByte(uint32_t sectorNumber) { return reinterpret_cast<const uint8_t &>(game::ai::CAIPlayerSlotTable::Instance().slots[sectorNumber].flagBits); }

const uint32_t kTagBegin = 0xA5922000;
const uint32_t kTagBase = 0xA5920002;
const uint32_t kTagEnd = 0xA5922001;

/* the sub-objects of the two groups, in the order of the original code */
const uint32_t kGroup1[] = {
    0x108, 0x294, 0x420, 0x5AC, 0x738, 0x8C4, 0x914, 0x964, 0x9B4, 0xA04, 0xA54, 0xAA4};
const uint32_t kGroup2[] = {
    0xAF4, 0xB44, 0xB70, 0xB98, 0xBC0, 0xBE8, 0xC14, 0xC3C, 0xC84, 0xCB0, 0xCD8, 0xD00, 0xD28};

/* the original code of the base CAISectorAI (its hooks redirect these to the rebuilt code) */

typedef void (CC_STDCALL *PartStreamFn)(void *part, io::stream::CMemStream *stream);

/* the vtable entry at byteOffset of obj (obj's first dword is its vtable pointer) */
template <typename Fn>
Fn VtableSlot(void *obj, uint32_t byteOffset)
{
    void **vtable = *reinterpret_cast<void ***>(obj);
    return reinterpret_cast<Fn>(*reinterpret_cast<void **>(reinterpret_cast<char *>(vtable) + byteOffset));
}

/* the global dword at 0x7D8950 (the counter used by record type 28) */
uint32_t &GlobalCounter7D8950()
{
    return game::ai::CAIMain::GameTick();
}

} /* namespace */

namespace game::ai::sectors {

/* 0x512650 (thiscall, two stack arguments, ret 8; returns this). The original's exception frame (it destroys the parts built
   so far when a later constructor throws) is not reproduced. 0x510130, 0x505F10, 0x5066A0, 0x50C2F0, 0x513260 and
   stay original. */
CAINormalSectorAI *CAINormalSectorAI::Construct(void *secondary, int32_t packedPos)
{
    char *const base = reinterpret_cast<char *>(this);
    CAISectorAI::Construct(static_cast<uint8_t *>(secondary));

    /* the five value lists: the vtable, then 0x50B510 */
    static const uint32_t kLists[5] = {kPart108, kPart294, kPart420, kPart5AC, kPart738};
    for (uint32_t i = 0; i < 5; ++i) {
        *reinterpret_cast<uint32_t *>(base + kLists[i]) = 0x005F73FCu;
        reinterpret_cast<CAIKeyedRecordList *>(base + kLists[i])->Reset();
    }

    /* seven task forces; the player index is read from the secondary base for each one */
    static const uint32_t kForces[7] = {kPart8C4, kPart914, kPart964, kPart9B4, kPartA04, kPartA54, kPartAA4};
    for (uint32_t i = 0; i < 7; ++i) {
        taskforce::CAITaskForce *const force = ::new (static_cast<void *>(base + kForces[i])) taskforce::CAITaskForceReservoir();
        force->Construct(
            *reinterpret_cast<const uint32_t *>(static_cast<const char *>(secondary) + 0xC), 1, 1, 0x80000000u);
    }

    /* the agents: each is built by its class's constructor (the name of the original; the owner is zeroed there) */
    ::new (static_cast<void *>(base + kPartAF4)) agents::CAIAgentAttack();
    ::new (static_cast<void *>(base + kPartB44)) agents::CAIAgentEvalDefence();
    ::new (static_cast<void *>(base + kPartB70)) agents::CAIAgentEvalOffence("offence evaluation");
    ::new (static_cast<void *>(base + kPartB98)) agents::CAIAgentGeologists("geologists");
    ::new (static_cast<void *>(base + kPartBC0)) agents::CAIAgentGardeners("gardeners");
    ::new (static_cast<void *>(base + kPartBE8)) agents::CAIAgentIntruderCombat();
    ::new (static_cast<void *>(base + kPartC14)) agents::CAIAgentMovingHome("moving home");
    agents::CAIAgentNormalSectorConstruct(reinterpret_cast<agents::CAIAgent *>(base + kPartC3C));
    S4R_CAIAgentRecruitment_Ctor(reinterpret_cast<game::ai::agents::CAIAgentRecruitment *>(base + kPartC84));
    ::new (static_cast<void *>(base + kPartCB0)) agents::CAIAgentSuicideMissions("suicide missions");
    ::new (static_cast<void *>(base + kPartCD8)) agents::CAIAgentSquads();
    ::new (static_cast<void *>(base + kPartD00)) agents::CAIAgentThieves("thieves");
    ::new (static_cast<void *>(base + kPartD28)) agents::CAIAgentTowerOccupation("tower occupation");

    *reinterpret_cast<uint32_t *>(base + kChildCount) = 0;
    for (uint32_t i = 0; i < 0x200; ++i)
        reinterpret_cast<uint32_t *>(base + kChildren)[i] = 0;
    vptr = 0x005F7324u;

    const uint32_t owner = *reinterpret_cast<const uint32_t *>(static_cast<const char *>(secondary) + 0xC);
    /* 0x50C2F0 (thiscall, three stack arguments: a player mask, 0x2E, 0x30; ret 0xC): the two cursors at +0xD50 and +0xD74 */
    S4R_CBuildingKindCursor_Setup(reinterpret_cast<game::ai::CBuildingKindCursor *>(base + kKindCursor), static_cast<uint32_t>(static_cast<int32_t>(1u << (owner & 31)) >> 1), 0x2E, 0x30);
    S4R_CBuildingKindCursor_Setup(reinterpret_cast<game::ai::CBuildingKindCursor *>(base + 0xD74), game::ai::AIMaskTables::SearchMasks()[owner], 0x2E, 0x30);

    /* 0x513260 (thiscall, four stack arguments: the agent, its number, 0x100, 8; ret 0x10), in the original's order */
    static const uint32_t kAgents[13][2] = {
        {kPartAF4, 0x64}, {kPartB44, 5}, {kPartB70, 0xA}, {kPartBC0, 0x64}, {kPartB98, 0x64}, {kPartBE8, 0x25},
        {kPartC14, 0x64}, {kPartC3C, 0x64}, {kPartC84, 0xFA}, {kPartCB0, 0x64}, {kPartCD8, 0x64}, {kPartD00, 0x64},
        {kPartD28, 0x96}};
    for (uint32_t i = 0; i < 13; ++i)
        S4R_CAINormalSectorAI_RegisterAgent(this, base + kAgents[i][0], kAgents[i][1], 0x100, 8);

    for (uint32_t i = 0; i < 0xF; ++i)
        items[i] = reinterpret_cast<taskforce::CAITaskForce *>(taskforce::CAITaskForce::CreateForPlayer(owner, 1));

    if (packedPos > 0) {
        int32_t x = packedPos & 0xFFFF;
        int32_t y = packedPos >> 16;
        startY = static_cast<uint32_t>(y);
        word0E8 = 0;
        startX = static_cast<uint32_t>(x);
        S4R_AIMapCell_FindUnflaggedOffset_509370(&x, &y);
        posX = static_cast<uint32_t>(x);
        posY = static_cast<uint32_t>(y);
        cell = static_cast<uint32_t>(x) + game::map::CellStride() * static_cast<uint32_t>(y);
        sectorNumber = game::ai::MapCellRecordLow(static_cast<game::map::CellIndex>(cell));
        AddSectorChildren();
    }
    return this;
}

/* 0x510330 (cdecl, two arguments: the secondary base of the player's AI (this-4 of CAINormalPlayerAI, the caller's list owner) and
   a flag; ret 0): the factory of a sector AI. operator new (0x5B0242) takes 0x159C bytes; a null block gives null and no
   constructor. Otherwise the constructor 0x512650 runs on the block (thiscall, ecx = the block, the two arguments in order; its
   ret 8) and its eax is the result, which is the block (the constructor ends with mov eax, esi). The original's EH frame (its
   handler 0x5BA7DB unwinds to the new-expression cleanup only when the constructor throws) is not reproduced. The name is a
   guess. */
CAINormalSectorAI *CAINormalSectorAI::Create(void *secondary, uint32_t flag)
{
    void *block = msvc6::OperatorNew(0x159C);
    if (block == nullptr)
        return nullptr;
    return static_cast<CAINormalSectorAI *>(block)->Construct(secondary, static_cast<int32_t>(flag));
}

/* 0x512E80 (ret 8): slot 5, Load. The tag, a check (1, 1; not used), the base's Load, the tag 2, the group 1 sub-objects
   (slot 0), the group 2 sub-objects (slot 3), the end tag. */
void CAINormalSectorAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    stream.ReadIndex(1, 1);
    S4R_CAISectorAI_Load(reinterpret_cast<game::ai::sectors::CAISectorAI *>(this), &stream);
    stream.ReadDwordExpect(kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kGroup1) {
        void *part = base + off;
        if (off >= kPart8C4)
            static_cast<taskforce::CAITaskForce *>(part)->Load(stream);
        else
            VtableSlot<PartStreamFn>(part, 0x00)(part, &stream);
    }
    for (uint32_t off : kGroup2) {
        void *part = base + off;
        static_cast<game::ai::agents::CAIAgent *>(part)->Load(stream);
    }

    stream.ReadDwordExpect(kTagEnd);
}

/* 0x513070 (ret 8): slot 6, Save. The tag, the dword 1, the base's Save, the tag 2, the group 1 sub-objects (slot 1), the
   group 2 sub-objects (slot 4), the end tag. */
void CAINormalSectorAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 1;
    S4R_CAISectorAI_Save(reinterpret_cast<game::ai::sectors::CAISectorAI *>(this), &stream);
    stream.WriteTag(kTagBase);

    char *base = reinterpret_cast<char *>(this);
    for (uint32_t off : kGroup1) {
        void *part = base + off;
        if (off >= kPart8C4)
            static_cast<taskforce::CAITaskForce *>(part)->Save(stream);
        else
            VtableSlot<PartStreamFn>(part, 0x04)(part, &stream);
    }
    for (uint32_t off : kGroup2) {
        void *part = base + off;
        static_cast<game::ai::agents::CAIAgent *>(part)->Save(stream);
    }

    stream.WriteTag(kTagEnd);
}

/* 0x512CC0 (slot 9): mov al, 1; ret: returns true */
bool CAINormalSectorAI::Slot9()
{
    return true;
}

/* 0x513DE0 (slot 8, ret 0): a debug dump. The sector line (the player from the sector object, the base x and y, and the
   sector number), then the five goal sub-objects (their print function 0x50B500 is a stub that returns), then the fifteen
   reservoir pointers, each with its entity count. The printf-like 0x508FA0 is cdecl and variadic. */
void CAINormalSectorAI::Slot8()
{
    char *self = reinterpret_cast<char *>(this);
    char *sector = *reinterpret_cast<char **>(self + kSectorRef);
    S4R_AILog(
        "SectorAI player %i, base ( %4i, %4i ), sector %i",
        *reinterpret_cast<uint32_t *>(sector + 0x0C),
        *reinterpret_cast<uint32_t *>(self + kBaseX),
        *reinterpret_cast<uint32_t *>(self + kBaseY),
        *reinterpret_cast<uint32_t *>(self + kSectorNumber));

    reinterpret_cast<game::ai::sectors::CAIKeyedRecordList *>(self + kPart108)->PrintStub("Defence goal 'Influ'");
    reinterpret_cast<game::ai::sectors::CAIKeyedRecordList *>(self + kPart294)->PrintStub("Defence goal 'Owner'");
    reinterpret_cast<game::ai::sectors::CAIKeyedRecordList *>(self + kPart420)->PrintStub("Offence goal 'Dist'");
    reinterpret_cast<game::ai::sectors::CAIKeyedRecordList *>(self + kPart5AC)->PrintStub("Offence goal 'Influ'");
    reinterpret_cast<game::ai::sectors::CAIKeyedRecordList *>(self + kPart738)->PrintStub("Offence goal 'Res'");

    for (uint32_t i = 0; i < kReservoirCount; ++i) {
        uint32_t *reservoir = *reinterpret_cast<uint32_t **>(self + kReservoirs + i * 4);
        if (reservoir != nullptr) {
            S4R_AILog(
                "Reservoir %i: %i entities.", i, reservoir[3]);
        }
    }
}

/* 0x5136E0 (slot 10): a record dispatch. The record's first dword is its type; the index map and the jump table of the
   original select one of the eight cases below (types 3, 13, 14, 16, 20, 27, 28, 31); the other types return false. The
   helpers are called by their addresses, with the calling conventions read from their code (thiscall callees clean the
   stack, the cdecl ones are cleaned by the caller). */
bool CAINormalSectorAI::Slot10(const uint32_t *record)
{
    char *self = reinterpret_cast<char *>(this);
    switch (record[0]) {
    case 3: { /* 0x5138F7 */
        char *sector = *reinterpret_cast<char **>(self + kSectorRef);
        if (record[3] == *reinterpret_cast<uint32_t *>(sector + 0x0C)) {
            VtableSlot<void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t)>(this, 0x1C)(
                this, 0x1F, *reinterpret_cast<uint32_t *>(sector + 0x0C), record[2], 0x0A);
        }
        return true;
    }
    case 13: /* 0x51384A */
        S4R_CAINormalSectorAI_AddChild(this, record[2], record[3]);
        return true;
    case 14: /* 0x513862 */
        S4R_CAINormalSectorAI_PruneChildren(this);
        return true;
    case 16: { /* 0x513872 */
        const int32_t high = static_cast<int32_t>(record[2]) >> 16;
        const uint32_t low = record[2] & 0xFFFFu;
        const bool ok = S4R_CEcoSectorManager_SerialMatches(static_cast<uint32_t>(high), record[3]);
        if (!ok) {
            return true;
        }
        S4R_CAINormalSectorAI_PruneChildren(this);
        const int32_t index = FindChild(low);
        if (index < 0) {
            return true;
        }
        char *child = *reinterpret_cast<char **>(self + kChildren + static_cast<uint32_t>(index) * 4);
        if (*reinterpret_cast<uint32_t *>(child + 0x0C) >= GlobalCounter7D8950()) {
            return true;
        }
        const uint32_t value = ecosector::CEcoSectorManager::SectorSerial(low);
        RemoveChild(low);
        S4R_CAINormalSectorAI_AddChild(this, low, value);
        return true;
    }
    case 20: /* 0x5138DD */
        reinterpret_cast<game::ai::taskforce::CAITaskForce *>(self + kPart9B4)->AddCandidate(record[2], 0u);
        return true;
    case 27: /* 0x513734 */
        reinterpret_cast<game::ai::agents::CAIAgentAttack *>(self + kPartAF4)->StartAttack(record[2], record[3]);
        return true;
    case 28: { /* 0x513750 */
        if (static_cast<int32_t>(*reinterpret_cast<uint32_t *>(self + kCount9C0)) <= 0) {
            return true;
        }
        const uint32_t ebp = record[2];
        const uint32_t arg = (ebp == 9 ? 1u : 0u) + 3u;
        void *obj = reinterpret_cast<game::ai::taskforce::CAITaskForceGroup *>(self + kPart5C)->CreateTaskForce(arg);
        uint32_t *node = *reinterpret_cast<uint32_t **>(self + kListHead9C4);
        while (node != nullptr) {
            uint32_t *next = reinterpret_cast<uint32_t *>(node[4]);
            const uint32_t code = *reinterpret_cast<uint16_t *>(node) & 0xFFFFu;
            const uint32_t shift = S4R_AIObjectTable_KindNibble(code);
            const uint32_t bit = 1u << (shift & 31u);
            if ((bit & 0x1Cu) != 0) {
                VtableSlot<void (CC_THISCALL *)(void *, void *, uint32_t)>(obj, 0x14)(obj, node, 0u);
            }
            node = next;
        }
        if (static_cast<int32_t>(*reinterpret_cast<uint32_t *>(static_cast<char *>(obj) + 0x0C)) > 0) {
            CollectSectorObjects();
            if (ebp == 9) {
                const int32_t idx = ChooseMissionTarget(*reinterpret_cast<taskforce::CAITaskForce *>(obj));
                if (idx > 0) {
                    VtableSlot<void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t)>(obj, 0x20)(obj, 4u, static_cast<uint32_t>(idx), 0u);
                    /* the tail: the embedded object at kPartCB0 is read through its pointer */
                    const uint32_t sum = *reinterpret_cast<uint32_t *>(self + kCB8) + GlobalCounter7D8950();
                    const uint32_t limit = *reinterpret_cast<uint32_t *>(self + kCB4);
                    char *target = *reinterpret_cast<char **>(self + kCB0Ptr);
                    if (sum < limit && target != nullptr) {
                        S4R_CAIScheduler_SetKey(reinterpret_cast<game::ai::agents::CAIScheduler *>(target), reinterpret_cast<game::ai::agents::CAIAgent *>(self + kPartCB0), sum);
                    }
                    return true;
                }
            }
            OrderEntryToCell(*reinterpret_cast<taskforce::CAITaskForce *>(obj));
            return true;
        }
        if (obj != nullptr) {
            VtableSlot<void (CC_THISCALL *)(void *, uint32_t)>(obj, 0x08)(obj, 1u);
        }
        return true;
    }
    case 31: { /* 0x513707 (falls into the record type 27 call) */
        const uint32_t ebp = S4R_AIObjectTable_ByteNibble20(record[2]);
        S4R_CAIKeyedRecordList_Insert(reinterpret_cast<game::ai::sectors::CAIKeyedRecordList *>(self + kPart5AC), record[2], 0x7FFFFFFFu);
        reinterpret_cast<game::ai::agents::CAIAgentAttack *>(self + kPartAF4)->StartAttack(ebp, 0x0Au);
        reinterpret_cast<game::ai::agents::CAIAgentAttack *>(self + kPartAF4)->StartAttack(record[2], record[3]);
        return true;
    }
    default:
        return false;
    }
}

/* 0x513BF0 (slot 1): the base step (0x510480, thiscall, no argument), then for each child in kChildren: if the sector's flag
   bit 0 is clear, the child's vtable slot 1 with the child as its one argument (stdcall, ret 4); if it is set, the child's
   record vector at +0x18 is emptied (its end is set to its begin, and the dword at +0x14 is zeroed). The original also copies
   the vector's range from its end to its end on that path, an empty range, so the copy is not written here. */
void CAINormalSectorAI::Slot1()
{
    DrainEvents();
    char *self = reinterpret_cast<char *>(this);
    /* the sector reference at kSectorRef: its sector number at +0x0C (the same field Slot10 reads) */
    const char *sector = *reinterpret_cast<const char *const *>(self + kSectorRef);
    const uint32_t sectorNumber = *reinterpret_cast<const uint32_t *>(sector + 0x0C);
    const int32_t count = *reinterpret_cast<const int32_t *>(self + kChildCount);
    if (count <= 0) {
        return;
    }
    const bool flagged = (SectorFlagByte(sectorNumber) & 1u) != 0;
    CAIEcoSectorAIEx **children = reinterpret_cast<CAIEcoSectorAIEx **>(self + kChildren);
    for (int32_t i = 0; i < count; ++i) {
        CAIEcoSectorAIEx *child = children[i];
        if (flagged) {
            child->queue.head = 0;
            child->queue.items.last = child->queue.items.first;
        } else {
            /* the original loads the child's vtable into ecx and calls [ecx+4] with the child as its one stack argument */
            void **vtable = *reinterpret_cast<void ***>(child);
            ((void (CC_THISCALL *)(void *, void *))vtable[1])(vtable, child);
        }
    }
}

/* 0x511D70-style push_back: MSVC6 vector::insert(end, 1, e) for 16-byte elements. The original's inline code is followed here:
   with spare storage the element is written at the end; otherwise the new storage is size + max(size, 1) elements, the old
   elements are copied, the element is written after them, and the old storage is freed (game_delete). */
void CAINormalSectorAI::PushBack(game::ai::CAIEventQueue::Items &v, const game::ai::CAIEventQueue::Item &e)
{
    /* the vector's first is the begin (+4), last the end (+8) and end the storage end (+0xC) */
    if (reinterpret_cast<char *>(v.end) - reinterpret_cast<char *>(v.last) >= 16) {
        *v.last = e;
        v.last += 1;
        return;
    }
    const int32_t size = v.first != nullptr ? static_cast<int32_t>(v.last - v.first) : 0;
    const int32_t grow = (v.first != nullptr && size > 1) ? size : 1;
    const int32_t newCount = size + grow;
    game::ai::CAIEventQueue::Item *buffer = reinterpret_cast<game::ai::CAIEventQueue::Item *>(msvc6::OperatorNew(static_cast<uint32_t>(newCount) * 16u));
    for (int32_t i = 0; i < size; ++i) {
        buffer[i] = v.first[i];
    }
    buffer[size] = e;
    msvc6::OperatorDelete(v.first);
    v.end = buffer + newCount;
    v.first = buffer;
    v.last = buffer + (size + 1);
}

/* 0x513F40: the child array destructor (thiscall, no argument, ret 0). The count is read again on every pass, as the original does:
   each child's vtable slot 0 is called with the vtable in ecx and the child as the one stack argument (a deleting destructor);
   the slot is then zeroed. The count is zeroed last. */
void CAINormalSectorAI::ChildArray::Destroy()
{
    for (int32_t i = 0; i < count; ++i) {
        CAIEcoSectorAIEx **slot = Items() + i;
        CAIEcoSectorAIEx *child = *slot;
        void **vtable = *reinterpret_cast<void ***>(child);
        ((void (CC_THISCALL *)(void *, void *))vtable[0])(vtable, child);
        *slot = nullptr;
    }
    count = 0;
}

/* 0x512CF0: the destructor body (thiscall, no argument, ret 0). The original's SEH frame (fs:[0] and its state bytes) is not kept,
   as in CAIPlayerAI::DtorBody. The calls are the original's, in its order: the child array (0x513F40), 13 sub-objects by 0x5030F0
   (0xD28 down to 0xAF4), 7 sub-objects by 0x514720 (0xAA4 down to 0x8C4), then the base body 0x5104F0 last. */
void CAINormalSectorAI::DtorBody()
{
    char *base = reinterpret_cast<char *>(this);
    reinterpret_cast<ChildArray *>(base + kChildCount)->Destroy();
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartD28));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartD00));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartCD8));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartCB0));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartC84));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartC3C));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartC14));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartBE8));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartBC0));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartB98));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartB70));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartB44));
    S4R_CAIAgent_DtorBody(reinterpret_cast<game::ai::agents::CAIAgent *>(base + kPartAF4));
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPartAA4)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPartA54)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPartA04)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart9B4)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart964)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart914)->DtorBody();
    reinterpret_cast<game::ai::taskforce::CAITaskForce *>(base + kPart8C4)->DtorBody();
    CAISectorAI::DtorBody();
}

/* 0x512CD0 (slot 4, ret 4): the scalar deleting destructor. Runs DtorBody, then frees the object (cdecl 0x5AFEF6) when bit 0 of
   flags is set. Returns this. */
CAINormalSectorAI *CAINormalSectorAI::ScalarDtor(uint32_t flags)
{
    DtorBody();
    if ((flags & 1u) != 0) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

/* 0x5134A0 (slot 7): the object's own vector at +0x10 gets the record (MSVC6 insert at the end, through 0x511D70), then each
   child's record vector at +0x18 gets it too, for each child in kChildren. */
void CAINormalSectorAI::Slot7(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const game::ai::CAIEventQueue::Item record = {{a, b, c, d}};
    Entries16 *own = reinterpret_cast<Entries16 *>(reinterpret_cast<char *>(this) + kEntries10);
    /* 0x511D70: the two sector classes share the record vector's insert (the same layout) */
    CAIDarkTribeSectorAI::Entries16 *const vec = reinterpret_cast<CAIDarkTribeSectorAI::Entries16 *>(own);
    vec->Insert(vec->end, 1u, reinterpret_cast<const CAIDarkTribeSectorAI::Entry16 *>(&record));
    const int32_t count = *reinterpret_cast<const int32_t *>(reinterpret_cast<char *>(this) + kChildCount);
    CAIEcoSectorAIEx **children = reinterpret_cast<CAIEcoSectorAIEx **>(reinterpret_cast<char *>(this) + kChildren);
    for (int32_t i = 0; i < count; ++i) {
        PushBack(children[i]->queue.items, record);
    }
}

/* 0x513290 (thiscall, four stack arguments: the record a, b, c, d; ret 0x10): PushRecordToChildren. Each child in kChildren gets
   the record pushed onto its record vector (+0x18) with PushBack, in child order, when the child count (kChildCount) is positive.
   Unlike Slot7 it does not touch the object's own vector at +0x10. */
void CAINormalSectorAI::PushRecordToChildren(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const game::ai::CAIEventQueue::Item record = {{a, b, c, d}};
    const int32_t count = *reinterpret_cast<const int32_t *>(reinterpret_cast<char *>(this) + kChildCount);
    CAIEcoSectorAIEx **children = reinterpret_cast<CAIEcoSectorAIEx **>(reinterpret_cast<char *>(this) + kChildren);
    for (int32_t i = 0; i < count; ++i) {
        PushBack(children[i]->queue.items, record);
    }
}

/* 0x513E90 (thiscall, one stack argument: the entry, ret 4): the entry's subtype becomes 3 (SetSubtype, 0x514760), its slot 8
   gets the order (1, the packed cell (+0xFC << 16) + +0xF8, 0). Then, when the owner's timer (+0xC1C plus the game counter) is
   below the limit at +0xC18 and the scheduler at +0xC28 exists, the scheduler's key for the agent at kPartC14 is set to the
   timer (SetKey, 0x503370). Nothing is removed from any list. The callers (CAIAgentMovingHome.cpp: "send home";
   CAIAgentSuicideMissions.cpp and CAIAgentAttack_Nodes.cpp: "drop" and "remove" in their older comments) all reach this body. */
void CAINormalSectorAI::OrderEntryToCell(taskforce::CAITaskForce &entry)
{
    entry.SetSubtype(static_cast<int32_t>(kOrderedSubtype));
    char *self = reinterpret_cast<char *>(this);
    const uint32_t cell = (*reinterpret_cast<uint32_t *>(self + kBaseY) << 16) + *reinterpret_cast<uint32_t *>(self + kBaseX);
    entry.CallSlot8(1u, cell, 0u);
    const uint32_t timer = *reinterpret_cast<uint32_t *>(self + kOwnerTimer) + GlobalCounter7D8950();
    const uint32_t limit = *reinterpret_cast<uint32_t *>(self + kOwnerTimerLimit);
    char *scheduler = *reinterpret_cast<char **>(self + kPartC14Scheduler);
    if (timer < limit && scheduler != nullptr) {
        S4R_CAIScheduler_SetKey(reinterpret_cast<agents::CAIScheduler *>(scheduler),
                                reinterpret_cast<agents::CAIAgent *>(self + kPartC14), timer);
    }
}

/* 0x513CC0 (thiscall, one stack argument: the entry, ret 4): ChooseMissionTarget, the mission check. The entry needs members
   (childCount at +0x0C) and a positive key from its slot 4 (argument 2); its first member position (x, y) is the origin.
   (a) When the entry's flags have mode 0x40 and TestFlagMode(1) holds, its object (+0x3C) is the target so far; when that
   object is of kind 0xC (ObjectKindNibbleFlagged) and its packed position is within 10 cells, the search is skipped.
   (b) Otherwise the nearest object of kind 0xC in the player's mask (game::ai::AIMaskTables::SearchMasks()[playerIndex]) within radius 0x20
   (0x51DA40) replaces the target when it is nearer than the best distance less 10 (best 0x4000 without (a)).
   (c) With no target, the sector's squad list at +0x5AC is refreshed (RefreshIfStale) and its first entry is the target when
   that list has entries. The target is kept only when it is of kind 0xC; the result is the target when it is positive, else 0. */
int32_t CAINormalSectorAI::ChooseMissionTarget(taskforce::CAITaskForce &entry)
{
    if (entry.childCount == 0)
        return 0;
    if (entry.KindCount(2u) < 1)
        return 0;

    uint32_t x = 0;
    int32_t y = 0;
    entry.FirstMemberPosition(&x, &y);

    int32_t target = 0;
    int32_t best = 0x4000;
    bool skipSearch = false;
    if ((entry.flags & 0xFF0u) == 0x40u && entry.TestFlagMode(1) != 0) {
        target = static_cast<int32_t>(entry.objectId);
        if (game::ai::ObjectKindNibbleFlagged(entry.objectId, 0xCu)) {
            /* the object's packed cell: the low word is x, the high word is y (signed) */
            const uint32_t packed = S4R_AIObjectTable_Dword4C_508AB0(entry.objectId);
            best = game::ai::MapCellDistance(static_cast<int32_t>(packed & 0xFFFFu) - static_cast<int32_t>(x),
                                             (static_cast<int32_t>(packed) >> 16) - y);
            skipSearch = best <= 10;
        }
    }
    if (!skipSearch) {
        /* the search's out pair: out[0] the object id, out[1] its distance */
        int32_t found[2] = {0, 0};
        /* the player's mask: the player object (the sector's +4) has its index at +0xC */
        const uint8_t *player = this->player;
        const uint32_t playerIndex = *reinterpret_cast<const uint32_t *>(player + 0x0C);
        const uint32_t mask = game::ai::AIMaskTables::SearchMasks()[playerIndex];
        const bool ok = S4R_AIMapCell_NearestSameCount_51DA40(found, static_cast<int32_t>(x), y, 0x20, mask) != 0;
        if (ok && found[1] < best - 10)
            target = found[0];
    }
    if (target > 0)
        return target;

    /* no target yet: the sector's squad list at +0x5AC (squadLists[3]) */
    agents::SAISquadList &list = SquadList(3);
    list.RefreshIfStale();
    if (list.count > 0)
        target = static_cast<int32_t>(list.entry[1].id);
    if (!game::ai::ObjectKindNibbleFlagged(static_cast<uint32_t>(target), 0xCu))
        target = 0;
    return target;
}

/* 0x5139F0 (thiscall, one stack argument: the key, ret 4): FindChild. The children are counted at kChildCount; the first child whose
   key04 equals the key gives its index. Otherwise (or with no children) -1. */
int32_t CAINormalSectorAI::FindChild(uint32_t key)
{
    const int32_t count = *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(this) + kChildCount);
    CAIEcoSectorAIEx **children = reinterpret_cast<CAIEcoSectorAIEx **>(reinterpret_cast<char *>(this) + kChildren);
    for (int32_t i = 0; i < count; ++i) {
        if (static_cast<uint32_t>(children[i]->sector) == key)
            return i;
    }
    return -1;
}

/* 0x513970 (thiscall, one stack argument: the key, ret 4): HasChild. The same search as FindChild, as a yes or no. */
bool CAINormalSectorAI::HasChild(uint32_t key)
{
    return FindChild(key) >= 0;
}

/* 0x513A80 (thiscall, no argument, ret 0): PruneChildren. The loop runs while the index is below the count. A child whose
   PairIsValid is true is kept and the index advances. Otherwise the child gets its slot 0 (the static deleting helper, stdcall,
   the child as its argument), the count drops by one, the last child moves into the index when that was not the last, and the new
   tail is nulled; the index does not advance then. */
void CAINormalSectorAI::PruneChildren()
{
    char *self = reinterpret_cast<char *>(this);
    CAIEcoSectorAIEx **children = reinterpret_cast<CAIEcoSectorAIEx **>(self + kChildren);
    int32_t &count = *reinterpret_cast<int32_t *>(self + kChildCount);
    int32_t index = 0;
    while (index < count) {
        CAIEcoSectorAIEx *child = children[index];
        if (child->PairIsValid()) {
            ++index;
            continue;
        }
        CAIEcoSectorAIEx::DeletingDtor(child);
        --count;
        if (index < count)
            children[index] = children[count];
        children[count] = nullptr;
    }
}

/* 0x513A20 (thiscall, one stack argument: the key, ret 4): RemoveChild. The child found by FindChild gets its slot 0 (the static
   deleting helper, called with the child as its one stack argument, stdcall). The count drops by one, the last child moves into
   the removed index when that was not the last, and the new tail is nulled. Returns true. */
bool CAINormalSectorAI::RemoveChild(uint32_t key)
{
    const int32_t index = FindChild(key);
    if (index < 0)
        return false;
    char *self = reinterpret_cast<char *>(this);
    CAIEcoSectorAIEx **children = reinterpret_cast<CAIEcoSectorAIEx **>(self + kChildren);
    CAIEcoSectorAIEx *const child = children[index];
    CAIEcoSectorAIEx::DeletingDtor(child);
    int32_t &count = *reinterpret_cast<int32_t *>(self + kChildCount);
    --count;
    if (index < count)
        children[index] = children[count];
    children[count] = nullptr;
    return true;
}

} /* namespace game::ai::sectors */

/* 0x512E80: thunk to CAINormalSectorAI::Load */
void CC_STDCALL S4R_CAINormalSectorAI_Load(CAINormalSectorAI *self, io::stream::CMemStream *stream)
{
    self->Load(*stream);
}

/* 0x513070: thunk to CAINormalSectorAI::Save */
void CC_STDCALL S4R_CAINormalSectorAI_Save(CAINormalSectorAI *self, io::stream::CMemStream *stream)
{
    self->Save(*stream);
}

/* 0x513DE0 (slot 8): thunk to CAINormalSectorAI::Slot8 (thiscall, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_Slot8(CAINormalSectorAI *self)
{
    self->Slot8();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x512CC0 (slot 9): thunk to CAINormalSectorAI::Slot9 (thiscall, ret 0) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot9(CAINormalSectorAI *self)
{
    return self->Slot9();
}

/* 0x510330 (cdecl, two arguments, ret 0): thunk to CAINormalSectorAI::Create */
CAINormalSectorAI *CC_CDECL S4R_CAINormalSectorAI_Create(void *secondary, uint32_t flag)
{
    return CAINormalSectorAI::Create(secondary, flag);
}

/* 0x512CD0 (slot 4): thunk to CAINormalSectorAI::ScalarDtor (thiscall, one stack argument, ret 4) */
CAINormalSectorAI *CC_THISCALL S4R_CAINormalSectorAI_ScalarDtor(CAINormalSectorAI *self, uint32_t flags)
{
    CAINormalSectorAI *r = self->ScalarDtor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}

/* 0x513F40: thunk to CAINormalSectorAI::ChildArray::Destroy (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_ChildArray_Destroy(CAINormalSectorAI::ChildArray *self)
{
    self->Destroy();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x512650: thunk to CAINormalSectorAI::Construct (thiscall, two stack arguments, ret 8; returns this) */
CAINormalSectorAI *CC_THISCALL S4R_CAINormalSectorAI_Construct(CAINormalSectorAI *self, void *secondary, int32_t packedPos)
{
    CAINormalSectorAI *const result = self->Construct(secondary, packedPos);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x512CF0: thunk to CAINormalSectorAI::DtorBody (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_DtorBody(CAINormalSectorAI *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x5134A0 (slot 7): thunk to CAINormalSectorAI::Slot7 (thiscall, four stack arguments, ret 0x10) */
void CC_THISCALL S4R_CAINormalSectorAI_Slot7(CAINormalSectorAI *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    self->Slot7(a, b, c, d);
    /* not a tail call: a jump at the end would hide this slot's ret 0x10 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x513290 (thiscall, four stack arguments, ret 0x10): thunk to CAINormalSectorAI::PushRecordToChildren */
void CC_THISCALL S4R_CAINormalSectorAI_PushRecordToChildren(CAINormalSectorAI *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    self->PushRecordToChildren(a, b, c, d);
    /* not a tail call: a jump at the end would hide the ret 0x10 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x513BF0 (slot 1): thunk to CAINormalSectorAI::Slot1 (stdcall, the object first, ret 4) */
void CC_STDCALL S4R_CAINormalSectorAI_Slot1(CAINormalSectorAI *self)
{
    self->Slot1();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x5136E0 (slot 10): thunk to CAINormalSectorAI::Slot10 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot10(CAINormalSectorAI *self, const uint32_t *record)
{
    return self->Slot10(record);
}

/* 0x5139F0: thunk to CAINormalSectorAI::FindChild (thiscall, one stack argument, ret 4) */
int32_t CC_THISCALL S4R_CAINormalSectorAI_FindChild(CAINormalSectorAI *self, uint32_t key)
{
    return self->FindChild(key);
}

/* 0x5139B0 (thiscall, one stack argument: the key, ret 4): OwnsSectorStrongly. The owner of the sector of the key (SectorOwner,
   a byte, zero-extended) must equal the player at +0xC of the object at kSectorRef; then the sector's Word24(1) must be 5 or
   more (signed compare). */
bool CAINormalSectorAI::OwnsSectorStrongly(uint32_t key)
{
    const char *self = reinterpret_cast<const char *>(this);
    const char *owner = *reinterpret_cast<const char *const *>(self + kSectorRef);
    const uint32_t ownerPlayer = *reinterpret_cast<const uint32_t *>(owner + 0x0C);
    if (ownerPlayer != game::ecosector::CEcoSectorManager::SectorOwner(key))
        return false;
    return static_cast<int32_t>(game::ecosector::CEcoSectorManager::SectorWord24One(key)) >= 5;
}

/* 0x513B00 (thiscall, two stack arguments: the key and the value, ret 8): AddChild. The pair must pass SerialMatches; the children
   are pruned; a key that is already a child is left alone; the sector of the key must be this object's sector number; the
   sector must pass OwnsSectorStrongly. The child made by 0x507D00 (CAIEcoSectorAIEx::Create, rebuilt) is stored at the
   count, and the count rises by one. */
void CAINormalSectorAI::AddChild(uint32_t key, uint32_t value)
{
    if (!game::ecosector::CEcoSectorManager::SerialMatches(key, value))
        return;
    PruneChildren();
    if (HasChild(key))
        return;
    char *self = reinterpret_cast<char *>(this);
    const uint32_t sectorNumber = *reinterpret_cast<const uint32_t *>(self + kSectorNumber);
    if (game::map::CTiling::SectorOfEcoSector(static_cast<int32_t>(key)) != sectorNumber)
        return;
    if (!OwnsSectorStrongly(key))
        return;
    void *child = CAIEcoSectorAIEx::Create(this, key);
    int32_t &count = *reinterpret_cast<int32_t *>(self + kChildCount);
    reinterpret_cast<void **>(self + kChildren)[count] = child;
    ++count;
}

/* 0x5139B0: thunk to CAINormalSectorAI::OwnsSectorStrongly (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_OwnsSectorStrongly(CAINormalSectorAI *self, uint32_t key)
{
    const bool result = self->OwnsSectorStrongly(key);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

/* 0x513B00: thunk to CAINormalSectorAI::AddChild (thiscall, two stack arguments, ret 8) */
void CC_THISCALL S4R_CAINormalSectorAI_AddChild(CAINormalSectorAI *self, uint32_t key, uint32_t value)
{
    self->AddChild(key, value);
    /* not a tail call: a jump at the end would hide this function's ret 8 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x513A80: thunk to CAINormalSectorAI::PruneChildren (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_PruneChildren(CAINormalSectorAI *self)
{
    self->PruneChildren();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x513970: thunk to CAINormalSectorAI::HasChild (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_HasChild(CAINormalSectorAI *self, uint32_t key)
{
    return self->HasChild(key);
}

/* 0x513A20: thunk to CAINormalSectorAI::RemoveChild (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_RemoveChild(CAINormalSectorAI *self, uint32_t key)
{
    return self->RemoveChild(key);
}

/* 0x513CC0: thunk to CAINormalSectorAI::ChooseMissionTarget (thiscall, one stack argument, ret 4) */
int32_t CC_THISCALL S4R_CAINormalSectorAI_ChooseMissionTarget(CAINormalSectorAI *self, game::ai::taskforce::CAITaskForce *entry)
{
    return self->ChooseMissionTarget(*entry);
}

/* 0x513E90: thunk to CAINormalSectorAI::OrderEntryToCell (thiscall, one stack argument, ret 4) */
void CC_THISCALL S4R_CAINormalSectorAI_OrderEntryToCell(CAINormalSectorAI *self, game::ai::taskforce::CAITaskForce *entry)
{
    self->OrderEntryToCell(*entry);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

/* 0x513260 (thiscall, four stack arguments: the agent, its number, a, b; ret 0x10): RegisterAgent, see the header. The order is
   the original's: the agent's owner is set first (CAIAgentEvalDefence::SetOwner, 0x5057D0), then the scheduler at the object of
   kSectorRef + 0x1C takes the agent (0x503240, S4R_CAIScheduler_Init). The thirteen calls of the constructor pass the same numbers. */
void CAINormalSectorAI::RegisterAgent(void *agent, uint32_t number, uint32_t a, uint32_t b)
{
    reinterpret_cast<agents::CAIAgentEvalDefence *>(agent)->SetOwner(this);
    char *sectorRef = *reinterpret_cast<char **>(reinterpret_cast<char *>(this) + kSectorRef);
    S4R_CAIScheduler_Init(reinterpret_cast<game::ai::agents::CAIScheduler *>(sectorRef + 0x1C), reinterpret_cast<game::ai::agents::CAIAgent *>(agent), number, a, b);
}

/* 0x513260: thunk to CAINormalSectorAI::RegisterAgent (thiscall, four stack arguments, ret 0x10) */
void CC_THISCALL S4R_CAINormalSectorAI_RegisterAgent(CAINormalSectorAI *self, void *agent, uint32_t number, uint32_t a, uint32_t b)
{
    self->RegisterAgent(agent, number, a, b);
    /* not a tail call: a jump at the end would hide this function's ret 0x10 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}
