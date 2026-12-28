/**
 * @file CMapObjectMgr_LogicUpdate.cpp
 * @brief CMapObjectMgr::LogicUpdate (CMapObjectMgr.hpp): the objects of one tick
 * @details
 *   `LogicUpdate` (0x476470, thiscall, ret 0): once per tick from CLogic::Update. The sync checksum (`CMapObjectMgr::LogicCrc`,
 *   0x62C980, which uses `util::Adler32`) takes the ids of the tick's update list and the 32 list sizes (trace line
 *   "CMapObjectMgr::LogicUpdate(): size ..."). Each id is taken off the front of the slot's list and its object gets slot 25
 *   (LogicUpdate). The objects on the tick's killed list are deleted, and `currentSlot` advances.
 *   Checked: checkrets 0 mismatches; the sync checksum of every tenth tick is identical to the original's on Romans 1 and the
 *   dark test map (13 lines each, original run with both hooks skipped); the seed traces match the baselines; a random map
 *   renders and exits normally.
 */

/* game/simulation/CMapObjectMgr_LogicUpdate.cpp - see CMapObjectMgr.hpp. */
#include "msvc6.h"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "util/Adler32.hpp"
#include "util/CTraceRing.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define LOGIC_CRC_CHUNK_ELEMS    0x400u       /* the ids go into the checksum 0x400 at a time (0x800 bytes) */
#define LOGIC_LIST_COUNT         0x20         /* the lists of the ring */

/* the first id of the list, taken off the front (the original's inlined pop_front: a block is freed when it is used up) */
static unsigned PopId(msvc6::DequeRecord<uint16_t> &list)
{
    const unsigned id = *list.begin.cur;
    list.begin.cur += 1;
    list.count -= 1;
    if (list.count == 0 || list.begin.cur == list.begin.blockEnd)
        list.PopFront();
    return id;
}

/* 0x476470 */
void CMapObjectMgr::LogicUpdate()
{
    unsigned &crc = LogicCrc();
    msvc6::DequeRecord<uint16_t> &list = updateLists[currentSlot];

    /* the checksum over the ids of the list (the same list is walked below), in chunks of 0x400 and a rest */
    const unsigned crcBefore = crc;
    unsigned crcChunks = crc;
    const unsigned count = list.count;
    if (count != 0) {
        uint16_t ids[LOGIC_CRC_CHUNK_ELEMS];
        unsigned index = 0;
        for (unsigned chunk = count / LOGIC_CRC_CHUNK_ELEMS; chunk > 0; chunk--) {
            for (unsigned i = 0; i < LOGIC_CRC_CHUNK_ELEMS; i++) {
                msvc6::DequeIterator<uint16_t> it = list.begin;
                it.Add(static_cast<int>(index++));
                ids[i] = *it.cur;
            }
            crc = util::Adler32(ids, LOGIC_CRC_CHUNK_ELEMS * 2, crc);
        }
        crcChunks = crc;
        const unsigned rest = count % LOGIC_CRC_CHUNK_ELEMS;
        if (rest != 0) {
            for (unsigned i = 0; i < rest; i++) {
                msvc6::DequeIterator<uint16_t> it = list.begin;
                it.Add(static_cast<int>(index++));
                ids[i] = *it.cur;
            }
            crc = util::Adler32(ids, rest * 2, crc);
        }
    }
    const unsigned crcList = crc;

    /* and over the sizes of all 32 lists */
    uint32_t sizes[LOGIC_LIST_COUNT];
    for (int i = 0; i < LOGIC_LIST_COUNT; i++)
        sizes[i] = updateLists[i].count;
    crc = util::Adler32(sizes, sizeof(sizes), crc);

    if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
        entry->format = "CMapObjectMgr::LogicUpdate(): size %u, CRCs 0x%08x, 0x%08x, 0x%08x, 0x%08x"; /* "CMapObjectMgr::LogicUpdate(): size %u, CRCs 0x%08x, 0x%08x, 0x%08x, 0x%08x" */
        entry->a = list.count;
        entry->b = crcBefore;
        entry->c = crcChunks;
        entry->d = crcList;
        entry->e = crc;
    }

    /* the objects of the list: each is taken off the front first, the flag cleared, then it runs its slot 25 */
    while (list.count != 0) {
        const unsigned id = PopId(list);
        ObjectBase *object = CObjectList::Instance()[id];
        if (object == nullptr)
            continue;
        object->RemoveFlag(ObjectFlags::OnUpdateList);
        if (util::STraceEntry *entry = util::CTraceRing::Instance().Next()) {
            entry->format = reinterpret_cast<const char *>(EXE_ADDRESS(0x005CC398)); /* "LogicUpdate(): id %u, type %u / %u" */
            entry->a = id;
            entry->b = static_cast<uint8_t>(object->kind);
            entry->c = object->type;
        }
        object->CallLogicUpdate();
    }

    /* the objects killed one ring turn ago go now (Kill put them on the list before the current one) */
    msvc6::DequeRecord<uint16_t> &killed = killedLists[currentSlot];
    while (killed.count != 0)
        CObjectList::Instance().Delete(static_cast<int>(PopId(killed)));

    currentSlot = (currentSlot + 1) & 0x1F;
}

}

void CC_THISCALL S4R_CMapObjectMgr_LogicUpdate(game::simulation::CMapObjectMgr *self)
{
    self->LogicUpdate();
}
