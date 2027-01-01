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
 * CAINormalSectorAI.cpp - the normal AI of one sector (CAINormalSectorAI.hpp). The stream is a io::stream::CMemStream. The
 * first five parts are CAIGoalCache objects (Load slot 0, Save slot 1).
 */
#include "game/ai/CAIGoalCache.hpp"
#include "game/ai/CAIMain.hpp"
#include "game/ai/CAIPlayerSlotTable.hpp"
#include "msvc6.h"
#include "game/CGameSettings.hpp"
#include "game/net/CNetGame.hpp"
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
const uint8_t &PlayerFlagByte(uint32_t player) { return reinterpret_cast<const uint8_t &>(game::ai::CAIPlayerSlotTable::Instance().slots[player].flagBits); }

const uint32_t kTagBegin = 0xA5922000;
const uint32_t kTagBase = 0xA5920002;
const uint32_t kTagEnd = 0xA5922001;

/* the sub-objects of the two groups, in the order of the original code */
uint32_t &GlobalCounter7D8950()
{
    return game::ai::CAIMain::GameTick();
}

} /* namespace */

namespace game::ai::sectors {

/* 0x512650 (thiscall, two stack arguments, ret 8; returns this). The original's exception frame (it destroys the parts built
   so far when a later constructor throws) is not reproduced. 0x510130, 0x505F10, 0x5066A0, 0x50C2F0, 0x513260 and
   stay original. */
CAINormalSectorAI::CAINormalSectorAI(void *secondary, int32_t packedPos)
    : CAISectorAI(static_cast<uint8_t *>(secondary))
{
    /* the five goal caches, each then reset as a keyed list (0x50B510) */
    for (uint32_t i = 0; i < 5; ++i) {
        ::new (static_cast<void *>(&squadLists[i])) game::ai::CAIGoalCache;
        KeyedList(i).Reset();
    }

    /* seven task forces; the player index is read from the player for each one */
    Part *const forces[7] = {&part8C4, &geologists, &intruders, &part9B4, &towers, &pioneers, &partAA4};
    for (uint32_t i = 0; i < 7; ++i) {
        taskforce::CAITaskForce *const force = ::new (static_cast<void *>(forces[i])) taskforce::CAITaskForceReservoir();
        force->Construct(player->playerIndex, 1, 1, 0x80000000u);
    }

    /* the agents: each is built by its class's constructor (the name of the original; the owner is zeroed there) */
    ::new (static_cast<void *>(&attackAgent)) agents::CAIAgentAttack();
    ::new (static_cast<void *>(&evalDefence)) agents::CAIAgentEvalDefence();
    ::new (static_cast<void *>(&evalOffence)) agents::CAIAgentEvalOffence("offence evaluation");
    ::new (static_cast<void *>(&geologistsAgent)) agents::CAIAgentGeologists("geologists");
    ::new (static_cast<void *>(&gardeners)) agents::CAIAgentGardeners("gardeners");
    ::new (static_cast<void *>(&intruderCombat)) agents::CAIAgentIntruderCombat();
    ::new (static_cast<void *>(&movingHome)) agents::CAIAgentMovingHome("moving home");
    agents::CAIAgentNormalSectorConstruct(&pioneersAgent);
    S4R_CAIAgentRecruitment_Ctor(&recruitment);
    ::new (static_cast<void *>(&suicideMissions)) agents::CAIAgentSuicideMissions("suicide missions");
    ::new (static_cast<void *>(&squads)) agents::CAIAgentSquads();
    ::new (static_cast<void *>(&thieves)) agents::CAIAgentThieves("thieves");
    ::new (static_cast<void *>(&towerOccupation)) agents::CAIAgentTowerOccupation("tower occupation");

    children.count = 0;
    for (uint32_t i = 0; i < 0x200; ++i)
        children.items[i] = nullptr;

    const uint32_t owner = player->playerIndex;
    S4R_CBuildingKindCursor_Setup(&kindCursor, static_cast<uint32_t>(static_cast<int32_t>(1u << (owner & 31)) >> 1), 0x2E, 0x30);
    S4R_CBuildingKindCursor_Setup(&searchCursor, game::ai::AIMaskTables::SearchMasks()[owner], 0x2E, 0x30);

    const struct { agents::CAIAgent *agent; uint32_t number; } registered[13] = {
        {&attackAgent, 0x64}, {&evalDefence, 5}, {&evalOffence, 0xA}, {&gardeners, 0x64}, {&geologistsAgent, 0x64},
        {&intruderCombat, 0x25}, {&movingHome, 0x64}, {&pioneersAgent, 0x64}, {&recruitment, 0xFA},
        {&suicideMissions, 0x64}, {&squads, 0x64}, {&thieves, 0x64}, {&towerOccupation, 0x96}};
    for (uint32_t i = 0; i < 13; ++i)
        S4R_CAINormalSectorAI_RegisterAgent(this, registered[i].agent, registered[i].number, 0x100, 8);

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
    return ::new (block) CAINormalSectorAI(secondary, static_cast<int32_t>(flag));
}

/* 0x512E80 (ret 8): slot 5, Load. The tag, a check (1, 1; not used), the base's Load, the tag 2, the group 1 sub-objects
   (slot 0), the group 2 sub-objects (slot 3), the end tag. */
void CAINormalSectorAI::Load(io::stream::CMemStream &stream)
{
    stream.ReadDwordExpect(kTagBegin);
    stream.ReadIndex(1, 1);
    CAISectorAI::Load(stream);
    stream.ReadDwordExpect(kTagBase);

    for (uint32_t i = 0; i < 5; ++i)
        GoalCache(i).Load(stream);
    Part *const forces[7] = {&part8C4, &geologists, &intruders, &part9B4, &towers, &pioneers, &partAA4};
    for (Part *part : forces)
        part->TaskForce().Load(stream);
    agents::CAIAgent *const agentsInOrder[13] = {&attackAgent, &evalDefence, &evalOffence, &geologistsAgent, &gardeners,
        &intruderCombat, &movingHome, &pioneersAgent, &recruitment, &suicideMissions, &squads, &thieves, &towerOccupation};
    for (agents::CAIAgent *agent : agentsInOrder)
        agent->Load(stream);

    stream.ReadDwordExpect(kTagEnd);
}

/* 0x513070 (ret 8): slot 6, Save. The tag, the dword 1, the base's Save, the tag 2, the group 1 sub-objects (slot 1), the
   group 2 sub-objects (slot 4), the end tag. */
void CAINormalSectorAI::Save(io::stream::CMemStream &stream)
{
    stream.WriteTag(kTagBegin);
    stream << 1;
    CAISectorAI::Save(stream);
    stream.WriteTag(kTagBase);

    for (uint32_t i = 0; i < 5; ++i)
        GoalCache(i).Save(stream);
    Part *const forces[7] = {&part8C4, &geologists, &intruders, &part9B4, &towers, &pioneers, &partAA4};
    for (Part *part : forces)
        part->TaskForce().Save(stream);
    agents::CAIAgent *const agentsInOrder[13] = {&attackAgent, &evalDefence, &evalOffence, &geologistsAgent, &gardeners,
        &intruderCombat, &movingHome, &pioneersAgent, &recruitment, &suicideMissions, &squads, &thieves, &towerOccupation};
    for (agents::CAIAgent *agent : agentsInOrder)
        agent->Save(stream);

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
    S4R_AILog(
        "SectorAI player %i, base ( %4i, %4i ), sector %i",
        player->playerIndex,
        posX,
        posY,
        sectorNumber);

    KeyedList(0).PrintStub("Defence goal 'Influ'");
    KeyedList(1).PrintStub("Defence goal 'Owner'");
    KeyedList(2).PrintStub("Offence goal 'Dist'");
    KeyedList(3).PrintStub("Offence goal 'Influ'");
    KeyedList(4).PrintStub("Offence goal 'Res'");

    for (uint32_t i = 0; i < 0xF; ++i) {
        const taskforce::CAITaskForce *reservoir = items[i];
        if (reservoir != nullptr) {
            S4R_AILog(
                "Reservoir %i: %i entities.", i, reservoir->childCount);
        }
    }
}

/* 0x5136E0 (slot 10): a record dispatch. The record's first dword is its type; the index map and the jump table of the
   original select one of the eight cases below (types 3, 13, 14, 16, 20, 27, 28, 31); the other types return false. The
   helpers are called by their addresses, with the calling conventions read from their code (thiscall callees clean the
   stack, the cdecl ones are cleaned by the caller). */
bool CAINormalSectorAI::Slot10(const uint32_t *record)
{
    switch (record[0]) {
    case 3: { /* 0x5138F7 */
        if (record[3] == player->playerIndex) {
            Slot7(0x1F, player->playerIndex, record[2], 0x0A);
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
        if (static_cast<uint32_t>(children.items[index]->tick) >= GlobalCounter7D8950()) {
            return true;
        }
        const uint32_t value = ecosector::CEcoSectorManager::SectorSerial(low);
        RemoveChild(low);
        S4R_CAINormalSectorAI_AddChild(this, low, value);
        return true;
    }
    case 20: /* 0x5138DD */
        part9B4.TaskForce().AddCandidate(record[2], 0u);
        return true;
    case 27: /* 0x513734 */
        attackAgent.StartAttack(record[2], record[3]);
        return true;
    case 28: { /* 0x513750 */
        if (part9B4.TaskForce().childCount <= 0) {
            return true;
        }
        const uint32_t ebp = record[2];
        const uint32_t arg = (ebp == 9 ? 1u : 0u) + 3u;
        taskforce::CAITaskForce *const obj = group.CreateTaskForce(arg);
        taskforce::CAITaskForceMember *node = part9B4.TaskForce().childHead;
        while (node != nullptr) {
            taskforce::CAITaskForceMember *next = node->next;
            const uint32_t code = node->id;
            const uint32_t shift = S4R_AIObjectTable_KindNibble(code);
            const uint32_t bit = 1u << (shift & 31u);
            if ((bit & 0x1Cu) != 0) {
                obj->CallAddChild(node, 0u);
            }
            node = next;
        }
        if (static_cast<int32_t>(obj->childCount) > 0) {
            CollectSectorObjects();
            if (ebp == 9) {
                const int32_t idx = ChooseMissionTarget(*obj);
                if (idx > 0) {
                    obj->CallSlot8(4u, static_cast<uint32_t>(idx), 0u);
                    /* the tail: the embedded object at kPartCB0 is read through its pointer */
                    const uint32_t sum = suicideMissions.reserved08[0] + GlobalCounter7D8950();
                    const uint32_t limit = suicideMissions.key1;
                    agents::CAIScheduler *target = suicideMissions.parent;
                    if (sum < limit && target != nullptr) {
                        S4R_CAIScheduler_SetKey(target, &suicideMissions, sum);
                    }
                    return true;
                }
            }
            OrderEntryToCell(*obj);
            return true;
        }
        if (obj != nullptr) {
            obj->CallScalarDtor(1u);
        }
        return true;
    }
    case 31: { /* 0x513707 (falls into the record type 27 call) */
        const uint32_t ebp = S4R_AIObjectTable_ByteNibble20(record[2]);
        S4R_CAIKeyedRecordList_Insert(&KeyedList(3), record[2], 0x7FFFFFFFu);
        attackAgent.StartAttack(ebp, 0x0Au);
        attackAgent.StartAttack(record[2], record[3]);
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
void CAINormalSectorAI::Update()
{
    DrainEvents();
    const uint32_t playerIndex = player->playerIndex;
    const int32_t count = children.count;
    if (count <= 0) {
        return;
    }
    const bool flagged = (PlayerFlagByte(playerIndex) & 1u) != 0;
    for (int32_t i = 0; i < count; ++i) {
        CAIEcoSectorAIEx *child = children.items[i];
        if (flagged) {
            child->queue.head = 0;
            child->queue.items.last = child->queue.items.first;
        } else {
            child->Execute();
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
   each child's vtable slot 0 (its deleting destructor, stdcall with the child) is called;
   the slot is then zeroed. The count is zeroed last. */
void CAINormalSectorAI::ChildArray::Destroy()
{
    for (int32_t i = 0; i < count; ++i) {
        CAIEcoSectorAIEx **slot = items + i;
        CAIEcoSectorAIEx *child = *slot;
        child->DeletingDtor();
        *slot = nullptr;
    }
    count = 0;
}

/* 0x512CF0: the destructor's body (thiscall, no argument, ret 0). The original's SEH frame (fs:[0] and its state bytes) is not
   kept. The calls are the original's, in its order: the child array (0x513F40), 13 sub-objects by 0x5030F0
   (0xD28 down to 0xAF4), 7 sub-objects by 0x514720 (0xAA4 down to 0x8C4), then the base body 0x5104F0 last. */
CAINormalSectorAI::~CAINormalSectorAI()
{
    children.Destroy();
    agents::CAIAgent *const destroyedAgents[13] = {&towerOccupation, &thieves, &squads, &suicideMissions, &recruitment,
        &pioneersAgent, &movingHome, &intruderCombat, &gardeners, &geologistsAgent, &evalOffence, &evalDefence, &attackAgent};
    for (agents::CAIAgent *agent : destroyedAgents)
        S4R_CAIAgent_DtorBody(agent);
    Part *const destroyedForces[7] = {&partAA4, &pioneers, &towers, &part9B4, &intruders, &geologists, &part8C4};
    for (Part *part : destroyedForces)
        part->TaskForce().DtorBody();
}

/* 0x5134A0 (slot 7): the object's own vector at +0x10 gets the record (MSVC6 insert at the end, through 0x511D70), then each
   child's record vector at +0x18 gets it too, for each child in kChildren. */
void CAINormalSectorAI::Slot7(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const game::ai::CAIEventQueue::Item record = {{a, b, c, d}};
    /* the object's own record vector is the event queue's */
    CAIDarkTribeSectorAI::Entries16 *const vec = reinterpret_cast<CAIDarkTribeSectorAI::Entries16 *>(&events.items);
    vec->Insert(vec->end, 1u, reinterpret_cast<const CAIDarkTribeSectorAI::Entry16 *>(&record));
    const int32_t count = children.count;
    for (int32_t i = 0; i < count; ++i) {
        PushBack(children.items[i]->queue.items, record);
    }
}

/* 0x513290 (thiscall, four stack arguments: the record a, b, c, d; ret 0x10): PushRecordToChildren. Each child in kChildren gets
   the record pushed onto its record vector (+0x18) with PushBack, in child order, when the child count (kChildCount) is positive.
   Unlike Slot7 it does not touch the object's own vector at +0x10. */
void CAINormalSectorAI::PushRecordToChildren(uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    const game::ai::CAIEventQueue::Item record = {{a, b, c, d}};
    const int32_t count = children.count;
    for (int32_t i = 0; i < count; ++i) {
        PushBack(children.items[i]->queue.items, record);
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
    const uint32_t position = (posY << 16) + posX;
    entry.CallSlot8(1u, position, 0u);
    const uint32_t timer = movingHome.reserved08[0] + GlobalCounter7D8950();
    const uint32_t limit = movingHome.key1;
    agents::CAIScheduler *scheduler = movingHome.parent;
    if (timer < limit && scheduler != nullptr) {
        S4R_CAIScheduler_SetKey(scheduler, &movingHome, timer);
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
        const uint32_t playerIndex = player->playerIndex;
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
    const int32_t count = children.count;
    for (int32_t i = 0; i < count; ++i) {
        if (static_cast<uint32_t>(children.items[i]->sector) == key)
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
   PairIsValid is true is kept and the index advances. Otherwise the child gets its slot 0 (its deleting destructor, stdcall,
   the child as its argument), the count drops by one, the last child moves into the index when that was not the last, and the new
   tail is nulled; the index does not advance then. */
void CAINormalSectorAI::PruneChildren()
{
    int32_t &count = children.count;
    int32_t index = 0;
    while (index < count) {
        CAIEcoSectorAIEx *child = children.items[index];
        if (child->PairIsValid()) {
            ++index;
            continue;
        }
        child->DeletingDtor();
        --count;
        if (index < count)
            children.items[index] = children.items[count];
        children.items[count] = nullptr;
    }
}

/* 0x513A20 (thiscall, one stack argument: the key, ret 4): RemoveChild. The child found by FindChild gets its slot 0 (the
   deleting destructor, stdcall with the child as its one stack argument). The count drops by one, the last child moves into
   the removed index when that was not the last, and the new tail is nulled. Returns true. */
bool CAINormalSectorAI::RemoveChild(uint32_t key)
{
    const int32_t index = FindChild(key);
    if (index < 0)
        return false;
    CAIEcoSectorAIEx *const child = children.items[index];
    child->DeletingDtor();
    int32_t &count = children.count;
    --count;
    if (index < count)
        children.items[index] = children.items[count];
    children.items[count] = nullptr;
    return true;
}

} /* namespace game::ai::sectors */

/* 0x512E80: thunk to CAINormalSectorAI::Load */
void CC_STDCALL S4R_CAINormalSectorAI_Load(CAINormalSectorAI *self, io::stream::CMemStream *stream)
{
    self->CAINormalSectorAI::Load(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x513070: thunk to CAINormalSectorAI::Save */
void CC_STDCALL S4R_CAINormalSectorAI_Save(CAINormalSectorAI *self, io::stream::CMemStream *stream)
{
    self->CAINormalSectorAI::Save(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x513DE0 (slot 8): thunk to CAINormalSectorAI::Slot8 (thiscall, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_Slot8(CAINormalSectorAI *self)
{
    self->CAINormalSectorAI::Slot8();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x512CC0 (slot 9): thunk to CAINormalSectorAI::Slot9 (thiscall, ret 0) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot9(CAINormalSectorAI *self)
{
    const bool result = self->CAINormalSectorAI::Slot9();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x510330 (cdecl, two arguments, ret 0): thunk to CAINormalSectorAI::Create */
CAINormalSectorAI *CC_CDECL S4R_CAINormalSectorAI_Create(void *secondary, uint32_t flag)
{
    return CAINormalSectorAI::Create(secondary, flag);
}

/* 0x512CD0 (slot 4): the deleting destructor (thiscall, one stack argument, ret 4) */
CAINormalSectorAI *CC_THISCALL S4R_CAINormalSectorAI_ScalarDtor(CAINormalSectorAI *self, uint32_t flags)
{
    self->CAINormalSectorAI::~CAINormalSectorAI();
    if ((flags & 1u) != 0)
        msvc6::OperatorDelete(self);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return self;
}

/* 0x513F40: thunk to CAINormalSectorAI::ChildArray::Destroy (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_ChildArray_Destroy(CAINormalSectorAI::ChildArray *self)
{
    self->Destroy();
    /* not a tail call: a jump at the end would hide this slot's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x512650: thunk to the constructor (thiscall, two stack arguments, ret 8; returns this) */
CAINormalSectorAI *CC_THISCALL S4R_CAINormalSectorAI_Construct(CAINormalSectorAI *self, void *secondary, int32_t packedPos)
{
    CAINormalSectorAI *const result = ::new (static_cast<void *>(self)) CAINormalSectorAI(secondary, packedPos);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x512CF0: thunk to CAINormalSectorAI::~CAINormalSectorAI (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_DtorBody(CAINormalSectorAI *self)
{
    self->CAINormalSectorAI::~CAINormalSectorAI();
    /* not a tail call: a jump at the end would hide this ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x5134A0 (slot 7): thunk to CAINormalSectorAI::Slot7 (thiscall, four stack arguments, ret 0x10) */
void CC_THISCALL S4R_CAINormalSectorAI_Slot7(CAINormalSectorAI *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    self->CAINormalSectorAI::Slot7(a, b, c, d);
    /* not a tail call: a jump at the end would hide this slot's ret 0x10 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x513290 (thiscall, four stack arguments, ret 0x10): thunk to CAINormalSectorAI::PushRecordToChildren */
void CC_THISCALL S4R_CAINormalSectorAI_PushRecordToChildren(CAINormalSectorAI *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    self->PushRecordToChildren(a, b, c, d);
    /* not a tail call: a jump at the end would hide the ret 0x10 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x513BF0 (slot 1): thunk to CAINormalSectorAI::Update (stdcall, the object first, ret 4) */
void CC_STDCALL S4R_CAINormalSectorAI_Slot1(CAINormalSectorAI *self)
{
    self->CAINormalSectorAI::Update();
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x5136E0 (slot 10): thunk to CAINormalSectorAI::Slot10 (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_Slot10(CAINormalSectorAI *self, const uint32_t *record)
{
    const bool result = self->CAINormalSectorAI::Slot10(record);
    S4R_NO_TAIL_JUMP();
    return result;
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
    const uint32_t ownerPlayer = player->playerIndex;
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
    if (game::map::CTiling::SectorOfEcoSector(static_cast<int32_t>(key)) != sectorNumber)
        return;
    if (!OwnsSectorStrongly(key))
        return;
    CAIEcoSectorAIEx *child = CAIEcoSectorAIEx::Create(this, key);
    children.items[children.count] = child;
    ++children.count;
}

/* 0x5139B0: thunk to CAINormalSectorAI::OwnsSectorStrongly (thiscall, one stack argument, ret 4) */
bool CC_THISCALL S4R_CAINormalSectorAI_OwnsSectorStrongly(CAINormalSectorAI *self, uint32_t key)
{
    const bool result = self->OwnsSectorStrongly(key);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x513B00: thunk to CAINormalSectorAI::AddChild (thiscall, two stack arguments, ret 8) */
void CC_THISCALL S4R_CAINormalSectorAI_AddChild(CAINormalSectorAI *self, uint32_t key, uint32_t value)
{
    self->AddChild(key, value);
    /* not a tail call: a jump at the end would hide this function's ret 8 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}

/* 0x513A80: thunk to CAINormalSectorAI::PruneChildren (thiscall, no argument, ret 0) */
void CC_THISCALL S4R_CAINormalSectorAI_PruneChildren(CAINormalSectorAI *self)
{
    self->PruneChildren();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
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
    S4R_NO_TAIL_JUMP();
}

/* 0x513260 (thiscall, four stack arguments: the agent, its number, a, b; ret 0x10): RegisterAgent, see the header. The order is
   the original's: the agent's owner is set first (CAIAgentEvalDefence::SetOwner, 0x5057D0), then the scheduler at the object of
   kSectorRef + 0x1C takes the agent (0x503240, S4R_CAIScheduler_Init). The thirteen calls of the constructor pass the same numbers. */
void CAINormalSectorAI::RegisterAgent(void *agent, uint32_t number, uint32_t a, uint32_t b)
{
    reinterpret_cast<agents::CAIAgentEvalDefence *>(agent)->SetOwner(this);
    S4R_CAIScheduler_Init(&player->scheduler, reinterpret_cast<game::ai::agents::CAIAgent *>(agent), number, a, b);
}

/* 0x513260: thunk to CAINormalSectorAI::RegisterAgent (thiscall, four stack arguments, ret 0x10) */
void CC_THISCALL S4R_CAINormalSectorAI_RegisterAgent(CAINormalSectorAI *self, void *agent, uint32_t number, uint32_t a, uint32_t b)
{
    self->RegisterAgent(agent, number, a, b);
    /* not a tail call: a jump at the end would hide this function's ret 0x10 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
}
