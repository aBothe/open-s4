/* game/MapObjectMgrKill.cpp - 0x476070 (CMapObjectMgr::Kill). Transcribed from the disassembly block by block:
     0x476070-0x4760B7 prologue and trace entry; 0x4760BA-0x4761B7 the flags, the cell release, 0x4AF230, the object's
     virtual calls, the statistics and the owned release; 0x4761BE-0x4763DA the record push (PushFrontRecord below).
   Not verified in the game: the record push paths (map growth in particular) and the statistics for attacker > 0. */
#include "msvc6.h"
#include "msvc6_deque.h"
#include "util/CTraceRing.hpp"
#include "game/CStatistic.hpp"
#include "game/MapCellRelease.hpp"
#include "game/OwnedMembersRelease.hpp"
#include "game/MapObjectMgrKill.hpp"
#include "game/CObjectList.hpp"

using game::simulation::CObjectList;

namespace game {

namespace {

using Record16 = msvc6::DequeRecord<uint16_t>;
using Iter16 = msvc6::DequeIterator<uint16_t>;

const uint32_t kBlockBytes = 0x1000;   /* one block of the deque: 0x800 uint16 elements */
const int kBlockElems = 0x800;

/* the game's allocator (0x5B0242, cdecl, one argument) */
void *AllocGame(uint32_t bytes)
{
    return ((void *(CC_CDECL *)(uint32_t))0x005B0242)(bytes);
}

/* Pushes the id onto the front of the record (uint16 elements in 0x1000-byte blocks; the map of block pointers grows
   when it has no room at the front). Cases, as the original branches:
     count == 0                         new block, map of two slots, the iterator at the block's element 0x401 (0x802 bytes);
     begin.cur != begin.blockFirst      the element is pushed in the front block;
     otherwise                          a new front block: into the map's free slot in front, or (the map has no room)
                                        the map is shifted (end == begin) or rebuilt with the blocks centred (the map grows). */
void PushFrontRecord(Record16 *R, uint16_t id)
{
    if (R->count == 0) {
        uint16_t *blk = (uint16_t *)AllocGame(kBlockBytes);
        R->mapSize = 2;
        uint16_t **map = (uint16_t **)AllocGame(8);
        R->map = map;
        map[1] = blk;
        Iter16 t;
        t.Init((uint16_t *)((char *)blk + 0x802), &map[1]);
        R->begin = t;
        R->end = t;
    } else if (R->begin.cur == R->begin.blockFirst) {
        uint16_t *blk = (uint16_t *)AllocGame(kBlockBytes);
        if ((void *)R->map < (void *)R->begin.node) {
            /* room in front of the map: the new block takes the slot in front of begin */
            R->begin.node -= 1;
            *R->begin.node = blk;
            Iter16 t;
            t.Init(blk + kBlockElems, R->begin.node);
            R->begin = t;
        } else if (R->end.node == R->begin.node) {
            /* one block only and no room in front: the front block moves to the next slot, the new block takes its place */
            R->end.node = R->begin.node + 1;
            R->begin.node[1] = *R->begin.node;
            *R->begin.node = blk;
            Iter16 t;
            t.Init(blk + kBlockElems, R->begin.node);
            R->begin = t;
        } else {
            /* the map grows: 2N slots, the N used slots are copied to the centre, the new block comes in front */
            int N = (int)(R->end.node - R->begin.node) + 1;
            uint16_t **newMap = (uint16_t **)AllocGame((uint32_t)(8 * N));
            uint16_t **newBegin = newMap + ((2 * N) >> 2);
            S4R_DequeCopyRange((void *const *)R->begin.node, (void *const *)(R->end.node + 1), (void **)newBegin);
            msvc6::DequeFree(R->map);
            R->mapSize = (uint32_t)(2 * N);
            R->map = newMap;
            uint16_t **front = newBegin - 1;
            *front = blk;
            Iter16 tb;
            tb.Init(blk + kBlockElems, front);
            Iter16 te;
            te.Init(R->end.cur, front + N);
            R->begin = tb;
            R->end = te;
        }
    }

    /* 0x4763C0: the element goes in front of begin's cursor */
    uint16_t *p = (uint16_t *)((char *)R->begin.cur - 2);
    R->begin.cur = p;
    if (p)
        *p = id;
    R->count++;
}

}

/* 0x476070 (thiscall, two stack arguments; ret 8) */
void KillObjectMgr(void *mgr, uint32_t id, int attacker)
{
    uint8_t *o = reinterpret_cast<uint8_t *>(CObjectList::Instance()[id]);
    uint32_t kind = o[0xA];
    uint32_t type = *(uint16_t *)(o + 0xC);

    /* the trace entry (the sync trace ring at *0x65D588): id, kind, type word, attacker */
    util::STraceEntry *e = ((util::STraceEntry *(CC_THISCALL *)(void *))0x0041EDD0)(*(void **)0x0065D588);
    if (e) {
        e->format = (const char *)0x0062C9F8; /* 'CMapObjectMgr::Kill(): id %u, type %u / %u, attacker %i' */
        e->a = id;
        e->b = kind;
        e->c = type;
        e->d = (unsigned)attacker;
    }

    uint32_t *flags4 = (uint32_t *)(o + 4);
    if (*flags4 & 0x20000000)
        return;
    *flags4 |= 0x20000000;

    uint32_t v = *(uint32_t *)(o + 0x14);
    if (v & 0x1000000)
        v |= 0x100000;
    else
        v &= 0xFFEFFFFF;
    *(uint32_t *)(o + 0x14) = v;
    v = (v & 0xFCFFFFFF) | 0x4000000;
    *(uint32_t *)(o + 0x14) = v;

    if (*(uint32_t *)(o + 0x1C) != 0xFFFF)
        game::simulation::ReleaseMapCell(o);

    if (*(uint32_t *)(o + 0x14) & 0x600)
        ((void (CC_THISCALL *)(void *, uint32_t))0x004AF230)((void *)0x00794B98, *(uint16_t *)(o + 8));

    /* the object's virtual slot 21 ([edx+0x54]): when it reports true, the event manager's slot 7 ([eax+0x1c]) with id */
    if (((int (CC_THISCALL *)(void *))VFUNC(static_cast<void *>(o), 21))(o)) {
        void *events = *(void **)0x0062C8DC;
        ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(events, 7))(events, id);
    }

    if (attacker > 0) {
        uint32_t ownerNibble = (uint32_t)(*(uint8_t *)(o + 0x20) >> 4);
        if (kind == 1) {
            game::simulation::CStatistic::Instance().CountKindTable1(attacker, (int)type);
            game::simulation::CStatistic::Instance().CountKindTable2((int)ownerNibble, (int)type);
        } else if (kind == 2 || kind == 4) {
            game::simulation::CStatistic::Instance().CountKindTable3(attacker, (int)type);
            game::simulation::CStatistic::Instance().CountKindTable4((int)ownerNibble, (int)type);
        }
    }

    void *owned = *(void **)(o + 0x10);
    if (owned) {
        game::ReleaseOwnedMembers(owned);
        msvc6::DequeFree(owned);
        *(void **)(o + 0x10) = nullptr;
    }

    /* the object's virtual slot 4 ([eax+0x10]) */
    ((void (CC_THISCALL *)(void *))VFUNC(static_cast<void *>(o), 4))(o);

    /* the record push: the ring of 32 records of 0x30 bytes at mgr+0x18, the index is (mgr+0x10 - 1) & 0x1F */
    uint8_t *m = (uint8_t *)mgr;
    int32_t index = (*(int32_t *)(m + 0x10) - 1) & 0x1F;
    Record16 *R = (Record16 *)(*(uint8_t **)(m + 0x18) + index * 0x30);
    PushFrontRecord(R, (uint16_t)id);
}

}

void CC_THISCALL S4R_MapObjectMgrKill(void *mgr, uint32_t id, int attacker)
{
    game::KillObjectMgr(mgr, id, attacker);
}
