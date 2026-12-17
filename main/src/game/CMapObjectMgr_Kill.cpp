/* game/CMapObjectMgr_Kill.cpp - 0x476070 (CMapObjectMgr::Kill). Transcribed from the disassembly block by block:
     0x476070-0x4760B7 prologue and trace entry; 0x4760BA-0x4761B7 the flags, the cell release, 0x4AF230, the object's
     virtual calls, the statistics and the owned release; 0x4761BE-0x4763DA the record push (DequeRecord::PushFront).
   Not verified in the game: the record push paths (map growth in particular) and the statistics for attacker > 0. */
#include "msvc6.h"
#include "msvc6_deque.h"
#include "util/CTraceRing.hpp"
#include "game/CStatistic.hpp"
#include "game/movement/CWalking.hpp"
#include "game/ai/taskforce/CAITaskForceMember.hpp"
#include "game/CMapObjectMgr.hpp"
#include "game/CObjectList.hpp"
#include "game/CSelection.hpp"
#include "game/objects/ObjectBase.hpp"


namespace game::simulation {

using Record16 = msvc6::DequeRecord<uint16_t>;

/* 0x476070 (thiscall, two stack arguments; ret 8) */
void CMapObjectMgr::Kill(uint32_t id, int attacker)
{
    ObjectBase *o = CObjectList::Instance()[id];
    uint32_t kind = static_cast<uint8_t>(o->kind);
    uint32_t type = o->word0C;

    /* the trace entry (the sync trace ring): id, kind, type word, attacker */
    util::STraceEntry *e = util::CTraceRing::Instance().Next();
    if (e) {
        e->format = (const char *)0x0062C9F8; /* 'CMapObjectMgr::Kill(): id %u, type %u / %u, attacker %i' */
        e->a = id;
        e->b = kind;
        e->c = type;
        e->d = (unsigned)attacker;
    }

    if (o->serial & 0x20000000)
        return;
    o->serial |= 0x20000000;

    uint32_t v = static_cast<uint32_t>(o->field14);
    if (v & 0x1000000)
        v |= 0x100000;
    else
        v &= 0xFFEFFFFF;
    o->field14 = static_cast<int>(v);
    v = (v & 0xFCFFFFFF) | 0x4000000;
    o->field14 = static_cast<int>(v);

    if (o->field1C != 0xFFFF)
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(o)); /* 0x526040 */

    if (o->field14 & 0x600)
        S4R_CSelection_RemoveId(reinterpret_cast<game::CSelection *>(0x00794B98), o->id);

    /* the object's virtual slot 21 ([edx+0x54]): when it reports true, the event manager's slot 7 ([eax+0x1c]) with id */
    if (((int (CC_THISCALL *)(void *))VFUNC(static_cast<void *>(o), 21))(o)) {
        void *events = *(void **)0x0062C8DC;
        ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(events, 7))(events, id);
    }

    if (attacker > 0) {
        uint32_t ownerNibble = (uint32_t)(o->byte20 >> 4);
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
    ((void (CC_THISCALL *)(void *))VFUNC(static_cast<void *>(o), 4))(o);

    /* the record push: the id goes on the killed list before the current slot's */
    int32_t index = (currentSlot - 1) & 0x1F;
    Record16 *R = killedLists + index;
    R->PushFront(static_cast<uint16_t>(id));
}

}

void CC_THISCALL S4R_CMapObjectMgr_Kill(game::simulation::CMapObjectMgr *self, uint32_t id, int attacker)
{
    self->Kill(id, attacker);
}
