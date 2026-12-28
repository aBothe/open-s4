/* game/simulation/CMapObjectMgr_Kill.cpp - `game::CMapObjectMgr::Kill` (0x476070, thiscall, id and attacker; ret 8). Transcribed from the
   disassembly block by block:
     0x476070-0x4760B7 prologue and the trace entry (0x41EDD0, then the format at 0x62C9F8);
     0x4760BA-0x4761B7 the object flag bits, the map cell release (0x526040, `ReleaseMapCell`: see CWalking.cpp), 0x4AF230, the
       object's virtual slots 21 and 4, the event manager (0x62C8DC) slot 7, the kill statistics when the attacker is set (the four
       kind counters), and the owned release (0x507EE0, `CAITaskForceMember::Release`);
     0x4761BE-0x4763DA the push of the id onto the front of the record of the manager's 32-slot ring (`DequeRecord::PushFront`: the
       block cases, the map shift and the map growth).
   The same address is `CMapObjectMgr::Update` in CMapObjectMgr.cpp, which calls it with (manager, id, value); those calls reach this
   code. The name Kill comes from the trace string in the binary; one of the two names needs changing once the owner class is known.
   Checked: checkrets 0 mismatches; romans1 identical (6 of 6, with Kill, the deque copy and the owned release skipped against on).
   Not verified in the game: the kill trace never appears in the romans1 comparison (it prints only out of sync), so whether Kill runs
   there is unknown; the push paths (map growth in particular) and the statistics for attacker > 0 are verified by reading only.
   The null-pointer check of the push (the id is written only when the new cursor is not null) is kept as the original has it.
   random-map runs through. */
#include "msvc6.h"
#include "msvc6_deque.h"
#include "util/CTraceRing.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/movement/CWalking.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "CInputProcessor.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/CGroupMgr.hpp"

using game::simulation::ObjectFlags;


namespace game::simulation {

using Record16 = msvc6::DequeRecord<uint16_t>;
using game::statistics::CStatistic;

/* 0x476070 (thiscall, two stack arguments; ret 8) */
/* The eax the original leaves at its ret 8 (see the header): already killed -> the serial word of the object (the early exit
   keeps it in eax); otherwise the new begin cursor of the killed list after the push (0 when there is none). */
uint32_t CMapObjectMgr::Kill(uint32_t id, int attacker)
{
    ObjectBase *o = CObjectList::Instance()[id];
    uint32_t kind = static_cast<uint8_t>(o->kind);
    uint32_t type = o->type;

    /* the trace entry (the sync trace ring): id, kind, type word, attacker */
    util::STraceEntry *e = util::CTraceRing::Instance().Next();
    if (e) {
        e->format = "CMapObjectMgr::Kill(): id %u, type %u / %u, attacker %i"; /* 'CMapObjectMgr::Kill(): id %u, type %u / %u, attacker %i' */
        e->a = id;
        e->b = kind;
        e->c = type;
        e->d = (unsigned)attacker;
    }

    if (o->serial & 0x20000000)
        return o->serial;
    o->serial |= 0x20000000;

    if (o->HasFlag(ObjectFlags::UnderConstruction))
        o->AddFlag(ObjectFlags::SettlerTask);
    else
        o->RemoveFlag(ObjectFlags::SettlerTask);
    o->RemoveFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25);
    o->AddFlag(ObjectFlags::OutOfAction);

    if (o->IsListed())
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(o)); /* 0x526040 */

    if (o->HasFlag(ObjectFlags::Selected | ObjectFlags::SelectedAux))
        game::CInputProcessor::Instance().RemoveId(o->id);

    /* the object's virtual slot 21 ([edx+0x54]): when it reports true, the event manager's slot 7 ([eax+0x1c]) with id */
    if (o->CallReturnZero21()) {
        ::CGroupMgr::Current()->CallProcessTable(id);
    }

    if (attacker > 0) {
        uint32_t ownerNibble = (uint32_t)(o->Player());
        if (kind == 1) {
            CStatistic::Instance().CountKindTable1(attacker, (int)type);
            CStatistic::Instance().CountKindTable2((int)ownerNibble, (int)type);
        } else if (kind == 2 || kind == 4) {
            CStatistic::Instance().CountKindTable3(attacker, (int)type);
            CStatistic::Instance().CountKindTable4((int)ownerNibble, (int)type);
        }
    }

    game::ai::taskforce::CAITaskForceMember *owned = o->aiMember;
    if (owned) {
        owned->Release();
        msvc6::DequeFree(owned);
        o->aiMember = nullptr;
    }

    /* the object's virtual slot 4 ([eax+0x10]) */
    o->CallNoOp();

    /* the record push: the id goes on the killed list before the current slot's */
    int32_t index = (currentSlot - 1) & 0x1F;
    Record16 *R = killedLists + index;
    R->PushFront(static_cast<uint16_t>(id));
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(R->begin.cur));
}

}

uint32_t CC_THISCALL S4R_CMapObjectMgr_Kill(game::simulation::CMapObjectMgr *self, uint32_t id, int attacker)
{
    const uint32_t eax = self->Kill(id, attacker);
    S4R_NO_TAIL_JUMP();
    return eax;
}
