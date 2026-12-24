/**
 * @file SectorTables.cpp
 * @brief game
 * @details
 *   three loops over the 0x3FFF entries of the table at +0x18 of an object (0x4A0920, 0x4A0940, 0x4A0960): each non-NULL entry is passed as this to a helper (0x49CD00, 0x49BF80, 0x49C3F0). Called in a row from 0x4B2905.
 *   0x49BF80 is ported as CEcoSector::ProcessPendingKinds and 0x49C3F0 as CEcoSector::ProcessKindFlags (this file). 0x49CD00 is still original. Not built or tested in this wave.
 */

/*
 * SectorTables.cpp - the loops over the 0x3FFF entries of the table at +0x18 of the object (the owner is not identified
 * yet): every entry that is not NULL is passed (as this) to one helper.
 */
#include "game/map/TileRecord.hpp"
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/ecosector/SectorTables.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/CPlayerManager.hpp"
#include "game/objects/CPile.hpp"
#include "game/ai/darktribe/CAIShaman.hpp"
#include "game/script/CGameScriptManager.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "CInputProcessor.hpp"
#include "game/roles/ISettlerRole.hpp"

namespace game::ecosector {

/* the loop shared by the two functions below */
static void EachEntry(void *self, void (CC_THISCALL *fn)(void *))
{
    void **p = (void **)((char *)self + 0x18);
    for (int i = 0; i < 0x3FFF; i++, p++)
        if (*p)
            fn(*p);
}

/* 0x49CD00 (thiscall on one entry, no arguments; ret 0; not rebuilt): the per-entry helper of the table at +0x18 (name by its use) */
#define EcoTableEntryStep ((void (CC_THISCALL *)(void *))0x0049CD00)

/* 0x4a0920: the helper at 0x49cd00 */
void CC_THISCALL S4R_SectorTable_0x4a0920(void *self)
{
    EachEntry(self, EcoTableEntryStep);
}

/* 0x4a0940: the helper at 0x49bf80 (CEcoSector::ProcessPendingKinds), the same loop with the member called directly */
void CC_THISCALL S4R_SectorTable_0x4a0940(void *self)
{
    void **p = (void **)((char *)self + 0x18);
    for (int i = 0; i < 0x3FFF; i++, p++)
        if (*p)
            static_cast<CEcoSector *>(*p)->ProcessPendingKinds();
}

/* 0x4a0960: the helper at 0x49c3f0 (CEcoSector::ProcessKindFlags), the same loop with the member called directly */
void CC_THISCALL S4R_SectorTable_0x4a0960(void *self)
{
    void **p = (void **)((char *)self + 0x18);
    for (int i = 0; i < 0x3FFF; i++, p++)
        if (*p)
            static_cast<CEcoSector *>(*p)->ProcessKindFlags();
}

namespace {

/* the vtable of an object (its first dword) */
void *const *VTableOf(const void *obj)
{
    return *reinterpret_cast<void *const *const *>(obj);
}

/* the cell map word of a cell, then the first dword of its sector record (five dwords a record) */
uint32_t SectorRecordDword(uint32_t cell)
{
    const uint16_t index = game::map::Landscape::Get().TileIds()[cell];
    return game::map::TileRecord::At(static_cast<uint32_t>(index)).SectorDword();
}

/* the entry that a CEntityEvent is sent to: the event's first dword is the vtable 0x5C2524 (the entity event vtable) */
void *EntityEventVtable()
{
    return reinterpret_cast<void *>(0x005C2524);
}

}

/* 0x49bf80 (thiscall, no arguments; ret 0): one pass over the five kinds of the table at 0x64FFB0 (the kind is the dword of
   each eight-byte entry). Each kind has a flag byte at +0x2A4 + i of the sector:
   - flag < 0: the settlers of the kind in the chain of CSettlers::Lookup(player, kind) that are not flagged 0x8000 in the
     word at +0x14 and whose sector record (cell map of the object) has the word10 of this sector in its high word get the
     call 0x453C50 (1, 1, 0); the flag rises by one for each. The flag is set to 0 at the end.
   - flag > 0: the pass runs flag times. Each step first returns from the whole function when word20 is at least
     Word24(1) - word22 (signed). The chain head (word +0xAC) gives a settler; its goal (a byte of the 44-byte role table at
     0x72E148 at index kind + 70 * (its low nibble of +0x20)) gives the node link (AINode::KindLink) and the nearest pile
     (NearestPileInChain of the link, the low and high words of +0x18); the pile gets an entry (CPile::AddEntry, id, 1, 2).
     A zero pile ends the pass. When the local player owns the sector, the chain head is added to the input list
     (0x4AF1B0) when the pending list is empty or every pending entry is an idle object of the kind. Then MoveToSlot(head,
     kind) runs, and an entity event goes to the head (the pile event 0x15 for kinds 0x2E, 0x2F, 0x31, 0x32; the event 0x14
     for the others), CGameScriptManager::FireEvent(0x12, kind) when its counter at +0x4E4 is above zero, and
     KeyedSectorByte(kind, -1).
   The exception frame of the original (fs:[0], handler 0x5B5FC0) is not reproduced: the body has no catch block and no
   object with a destructor. Callers: the table loop 0x4A0940 (above). The original returns with eax as the last value
   written; nothing reads it. */
void CEcoSector::ProcessPendingKinds()
{
    const uint32_t *entry = reinterpret_cast<const uint32_t *>(0x0064FFB0);
    int8_t *flag = reinterpret_cast<int8_t *>(reinterpret_cast<char *>(this) + 0x2A4);

    for (int i = 0; i < 5; ++i, entry += 2, ++flag) {
        const uint32_t kind = entry[0];
        const int8_t state = *flag;
        if (state == 0)
            continue;

        if (state < 0) {
            uint32_t id = game::simulation::CSettlers::Instance().Lookup(*reinterpret_cast<const uint8_t *>(reinterpret_cast<const char *>(this) + 0x12), kind);
            while (id != 0 && *flag < 0) {
                game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
                const uint32_t next = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const char *>(obj) + 0x2A);
                const uint32_t cell = obj->CellIndex();
                const uint32_t record = SectorRecordDword(cell);
                const uint32_t flags14 = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const char *>(obj) + 0x14);
                if ((record >> 16) == *reinterpret_cast<const uint16_t *>(reinterpret_cast<const char *>(this) + 0x10) && !(flags14 & 0x8000u)) {
                    SettlerCallWithFlag(obj, 1, 1, 0);
                    *flag = static_cast<int8_t>(*flag + 1);
                }
                id = next;
            }
            *flag = 0;
            continue;
        }

        /* state > 0: the pass runs state times */
        const uint16_t *const pendBegin = *reinterpret_cast<const uint16_t *const *>(0x00794C0C);
        const uint16_t *const pendEnd = *reinterpret_cast<const uint16_t *const *>(0x00794C10);
        const int32_t pendWords = pendBegin ? static_cast<int32_t>(pendEnd - pendBegin) : 0;
        const bool pendingEmpty = pendWords == 0;

        for (int32_t times = state; times > 0; --times) {
            const int32_t word22 = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const char *>(this) + 0x22);
            const int32_t word24One = static_cast<int32_t>(Word24(1));
            const int32_t word20 = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const char *>(this) + 0x20);
            if (word20 >= word24One - word22)
                return;

            const uint32_t head = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const char *>(this) + 0xAC);
            if (head == 0)
                continue;

            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[head];
            const uint32_t low = *reinterpret_cast<const uint8_t *>(reinterpret_cast<const char *>(obj) + 0x20) & 0xFu;
            const uint32_t x = kind + 70u * low;
            const uint8_t goal = *reinterpret_cast<const uint8_t *>(0x0072E14D + 44u * x);

            uint32_t pileId = 0;
            if (goal != 0) {
                const uint16_t link = S4R_AINode_KindLink(this, goal);
                const uint32_t dw18 = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const char *>(obj) + 0x18);
                pileId = NearestPileInChain(link, static_cast<int32_t>(dw18 & 0xFFFFu), static_cast<int32_t>(dw18) >> 16);
                if (pileId == 0)
                    break;
                game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[pileId];
                const uint16_t objectId = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const char *>(obj) + 0x08);
                S4R_CPile_AddEntry(reinterpret_cast<game::simulation::CPile *>(pile), objectId, 1, 2);
            }

            if (*reinterpret_cast<const uint8_t *>(reinterpret_cast<const char *>(this) + 0x12) == game::CPlayerManager::LocalPlayer()) {
                bool addHead = true;
                if (!pendingEmpty) {
                    for (const uint16_t *p = pendBegin; p != pendEnd; ++p) {
                        game::simulation::ObjectBase *o = game::simulation::CObjectList::Instance()[*p];
                        if (!o || *reinterpret_cast<const uint8_t *>(reinterpret_cast<const char *>(o) + 0x0A) != 1 ||
                            *reinterpret_cast<const uint16_t *>(reinterpret_cast<const char *>(o) + 0x0C) != 1) {
                            addHead = false;
                            break;
                        }
                        void *sub = *reinterpret_cast<void **>(reinterpret_cast<char *>(o) + 0x64);
                        const int32_t v = reinterpret_cast<int32_t (CC_THISCALL *)(void *)>(VTableOf(sub)[0x70 / 4])(sub);
                        if (v != static_cast<int32_t>(kind)) {
                            addHead = false;
                            break;
                        }
                    }
                }
                if (addHead)
                    CInputProcessor::Instance().AddId(static_cast<int>(head));
            }

            MoveToSlot(head, static_cast<int32_t>(kind));

            /* the jump table at 0x49C2A8: kinds 0x2E, 0x2F, 0x31 and 0x32 send the pile event, the others the default event */
            const uint32_t sel = kind - 0x2Eu;
            if (sel <= 4u && sel != 2u) {
                game::tasks::CEntityEvent ev = {EntityEventVtable(), 0x15, 0, static_cast<int32_t>(kind), static_cast<int32_t>(pileId), 0};
                reinterpret_cast<void (CC_THISCALL *)(void *, void *)>(VTableOf(obj)[0x50 / 4])(obj, &ev);
            } else {
                game::tasks::CEntityEvent ev = {EntityEventVtable(), 0x14, 0, static_cast<int32_t>(kind), 0, 0};
                reinterpret_cast<void (CC_THISCALL *)(void *, void *)>(VTableOf(obj)[0x50 / 4])(obj, &ev);
            }

            game::script::CGameScriptManager *const mgr = game::script::CGameScriptManager::OfGameRun();
            if (*reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(mgr) + 0x4E4) > 0)
                mgr->FireEvent(0x12, static_cast<int32_t>(kind));
            KeyedSectorByte(kind, -1);
        }
    }
}

/* 0x49c3f0 (thiscall, no arguments; ret 0; the fs:[0] frame of the original is not reproduced: its only local object is the
   entity event, which the listing destroys without a call): two passes (i = 0 and 1) over the table at 0x64FFE0 (8-byte
   entries: the kind, then a slot value). The flag of pass i is the signed byte bytes2A9[i]; a flag of 0 skips the pass.
   - flag < 0: the first id of the kind's slot (slotHead[kind]) is removed from its slot (Remove), the object gets
     0x453C50 (1, 1, 0), and KeyValueStep(kind, 1) runs.
   - flag > 0: when word20 is at least Word24(1) - word22 (signed), the function returns at once (the rest of the passes
     are skipped). The object is the head of slot 1 (slotHead[1], the word at +0xAC). Its goal is the byte of the 44-byte
     role table at 0x72E148 for index kind + 70 * (the low nibble of its byte +0x20). A goal gives the node link
     (KindLink), the nearest pile of that link (NearestPileInChain, the low and high words of the object's dword +0x18), and
     the pile gets an entry (CPile::AddEntry, the object's word +0x08, 1, 2); a zero pile ends the pass. Then MoveToSlot(head,
     kind), the entity event {0x5C2524, 0x15, 0, kind, pile id, 0} goes to the object (virtual slot 0x50), FireEvent(0x12, kind)
     runs when the script manager's counter at +0x4E4 is above zero, and KeyValueStep(kind, -1).
   The name is a guess. */
void CEcoSector::ProcessKindFlags()
{
    const uint32_t *entry = reinterpret_cast<const uint32_t *>(0x0064FFE0);

    for (int i = 0; i < 2; ++i, entry += 2) {
        const int8_t flag = bytes2A9[i];
        if (flag == 0)
            continue;
        const uint32_t kind = entry[0];

        if (flag < 0) {
            const uint32_t id = slotHead[kind];
            if (id == 0)
                continue;
            game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[id];
            Remove(id);
            SettlerCallWithFlag(obj, 1, 1, 0);
            KeyValueStep(kind, 1);
            continue;
        }

        /* flag > 0 */
        const int32_t threshold = static_cast<int32_t>(Word24(1)) - static_cast<int32_t>(word22);
        if (static_cast<int32_t>(word20) >= threshold)
            return;

        const uint32_t head = slotHead[1];
        if (head == 0)
            continue;
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[head];
        const uint32_t low = *reinterpret_cast<const uint8_t *>(reinterpret_cast<const char *>(obj) + 0x20) & 0xFu;
        const uint32_t x = kind + 70u * low;
        const uint8_t goal = *reinterpret_cast<const uint8_t *>(0x0072E14D + 44u * x);

        uint32_t pileId = 0;
        if (goal != 0) {
            const uint16_t link = S4R_AINode_KindLink(this, goal);
            const uint32_t dw18 = *reinterpret_cast<const uint32_t *>(reinterpret_cast<const char *>(obj) + 0x18);
            pileId = NearestPileInChain(link, static_cast<int32_t>(dw18 & 0xFFFFu), static_cast<int32_t>(dw18) >> 16);
            if (pileId == 0)
                continue;
            game::simulation::ObjectBase *pile = game::simulation::CObjectList::Instance()[pileId];
            const uint16_t objectId = *reinterpret_cast<const uint16_t *>(reinterpret_cast<const char *>(obj) + 0x08);
            S4R_CPile_AddEntry(reinterpret_cast<game::simulation::CPile *>(pile), objectId, 1, 2);
        }

        MoveToSlot(head, static_cast<int32_t>(kind));

        game::tasks::CEntityEvent ev = {EntityEventVtable(), 0x15, 0, static_cast<int32_t>(kind), static_cast<int32_t>(pileId), 0};
        reinterpret_cast<void (CC_THISCALL *)(void *, void *)>(VTableOf(obj)[0x50 / 4])(obj, &ev);

        game::script::CGameScriptManager *const mgr = game::script::CGameScriptManager::OfGameRun();
        if (*reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(mgr) + 0x4E4) > 0)
            mgr->FireEvent(0x12, static_cast<int32_t>(kind));
        KeyValueStep(kind, -1);
    }
}

}

/* the hook entry (thiscall, no arguments; ret 0) of 0x49BF80 */
void CC_THISCALL S4R_CEcoSector_ProcessPendingKinds(game::ecosector::CEcoSector *self)
{
    self->ProcessPendingKinds();
    S4R_NO_TAIL_JUMP();
}

/* the hook entry (thiscall, no arguments; ret 0) of 0x49C3F0 */
void CC_THISCALL S4R_CEcoSector_ProcessKindFlags(game::ecosector::CEcoSector *self)
{
    self->ProcessKindFlags();
    S4R_NO_TAIL_JUMP();
}
