/* game/simulation/CMapObjectMgr_DumpOwners.cpp - `game::simulation::CMapObjectMgr::DumpObjectOwners` (0x476A90, thiscall,
   one stack argument `detail`; ret 4). Transcribed block by block from the disassembly:
     0x476A90-0x476AC4 the frame (0x2003C bytes) and the first loop over the object table (0x778A50 entries): it only reads
       the table and leaves its last value in a local that the next code overwrites; no effect, not reproduced;
     0x476AC4-0x476AE5 two tables of 0x10000 bytes: table 1 (the owner of each object id) filled with 0xFF, table 2 (the
       duplicate flag) filled with 0;
     0x476AEA-0x476B72 the 32 records of the update lists (CMapObjectMgr +0x04): each element (an unsigned short id) sets
       table 2 when table 1 already had an owner, and then stores the record index as its owner;
     0x476B78-0x476C1B the 32 records of the killed lists (+0x18): the same, with the owner stored as record index + 0x20;
     0x476C21-0x476CCF the dump: for each id 1..LastId that has an object (CObjectList entry), the text " %05i[%s%02i%s]"
       (id, prefix 's' or 'd' for the owner's list (0x20 and up), owner index within its list, suffix '#' when table 2 is set,
       else '+'), or " %05i[----]" for an id with no owner; the object's virtual slot 12 (+0x30) is then called with the
       detail argument and the text buffer (the callee takes the argument first, the buffer second, and returns with ret 8).
   The string literals are at 0x62CB0C (" %05i[%s%02i%s]"), 0x62CB2C (" %05i[----]"), 0x62CB1C 's', 0x62CB20 'd',
   0x62CB24 '+', 0x62CB28 '#'. The name is a guess from what the code does; the object's slot 12 is not known yet.
   Checked: the tables and the snprintf arguments by reading; not run in the game. */

#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_deque.h"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

namespace {

/* the owner table and the duplicate table have one byte per object id (the id is an unsigned short) */
constexpr uint8_t OWNER_NONE = 0xFF;
constexpr int32_t KILLED_OWNER_BASE = 0x20;        /* the killed lists take the owner values from 0x20 */
constexpr int32_t OWNERS_PER_LIST = 0x20;          /* 32 records in each of the two lists */

/* the elements of the records of one list: record i gets the owner values base + i. An id that already had an owner is
   marked in the duplicate table (the original's test of table 1 against 0xFF, before it stores the new owner) */
void MarkListOwners(uint8_t *owner, uint8_t *duplicate, const msvc6::DequeRecord<uint16_t> *lists, int32_t base)
{
    for (int32_t i = 0; i < OWNERS_PER_LIST; i++) {
        const msvc6::DequeRecord<uint16_t> *rec = lists + i;
        uint16_t *cur = rec->begin.cur;
        uint16_t *blockEnd = rec->begin.blockEnd;
        uint16_t **node = rec->begin.node;
        uint16_t *end = rec->end.cur;
        while (cur != end) {
            const uint16_t id = *cur;
            if (owner[id] != OWNER_NONE)
                duplicate[id] = 1;
            owner[id] = static_cast<uint8_t>(base + i);
            cur++;
            if (cur == blockEnd) {
                node++;
                cur = *node;
                blockEnd = cur + MSVC_DEQUE_BLOCK_BYTES / sizeof(uint16_t);
            }
        }
    }
}

} // namespace

void CMapObjectMgr::DumpObjectOwners(int32_t detail)
{
    /* 0x10000 entries each: indexed by the object id (table 2 is the duplicate flag of table 1) */
    uint8_t owner[CObjectList::CAPACITY];
    uint8_t duplicate[CObjectList::CAPACITY];
    for (unsigned i = 0; i < CObjectList::CAPACITY; i++) {
        owner[i] = OWNER_NONE;
        duplicate[i] = 0;
    }

    MarkListOwners(owner, duplicate, updateLists, 0);
    MarkListOwners(owner, duplicate, killedLists, KILLED_OWNER_BASE);

    const int32_t last = CObjectList::LastId();
    for (int32_t id = 1; id <= last; id++) {
        void *object = CObjectList::Instance()[static_cast<unsigned>(id)];
        if (object == nullptr)
            continue;

        char text[0x20];
        const int8_t value = static_cast<int8_t>(owner[id]);
        if (value < 0) {
            /* 0x476C40-0x476C5E: no owner (0xFF) */
            crt_snprintf(text, sizeof text, " %05i[----]", id);
        } else {
            /* 0x476C60-0x476CA5: the owner is a record of the killed lists when it is 0x20 or more */
            const bool killedList = value >= KILLED_OWNER_BASE;
            const int32_t index = killedList ? value - KILLED_OWNER_BASE : value;
            const char *prefix = killedList ? "d" : "s";
            const char *suffix = duplicate[id] != 0 ? "#" : "+";
            crt_snprintf(text, sizeof text, " %05i[%s%02i%s]", id, prefix, index, suffix);
        }

        /* 0x476CA8-0x476CB9: the object's virtual slot 12 (+0x30), the detail argument first, the text second */
        static_cast<game::simulation::ObjectBase *>(object)->EntitySlot12(detail, static_cast<int>(reinterpret_cast<uintptr_t>(text)));
    }
}

} // namespace game::simulation

void CC_THISCALL S4R_CMapObjectMgr_DumpObjectOwners(game::simulation::CMapObjectMgr *self, int32_t detail)
{
    self->DumpObjectOwners(detail);
}
