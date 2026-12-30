/* game/tasks/CTaskEntryList.hpp - the fixed task list of 8 entries that a pile keeps as its sub-record at +0x5C (CPile::subRecord,
   0x21 bytes): four bytes per entry (the object id as a little-endian word, the amount byte, the flag byte), the count at +0x20.
   Clear (0x41BBF0), VisitSlot20 (0x41BB60) and VisitSlot17 (0x41BBA0) are
   defined in TaskEntryList.cpp, Add (0x41BAC0), Remove (0x41BB10), Load (0x41BC40, the sub-record load of CPile's load) and Save
   (0x41BCF0) in CTaskEntryList.cpp. The name is a guess from the use (a list of tasks for the objects it names).

   The original has no capacity check: a ninth entry (count 8) writes over the count byte itself, and the entries past 8 are
   outside the 0x21 bytes. That is kept (see the comments of Add). */
#ifndef S4R_CTASKENTRYLIST_HPP
#define S4R_CTASKENTRYLIST_HPP

#include "msvc6.h"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"

namespace game::tasks {

class CTaskEntryList {
public:
    static constexpr unsigned CAPACITY = 8;

    /* one entry: the object id as two bytes (low, high; not a uint16_t, which would pad the list to 0x22 bytes), the amount byte and
       the flag byte */
    struct Entry {
        uint8_t objectIdBytes[2];
        uint8_t amount;
        uint8_t flag;

        void SetObjectId(uint16_t id)
        {
            objectIdBytes[0] = static_cast<uint8_t>(id & 0xFFu);
            objectIdBytes[1] = static_cast<uint8_t>(id >> 8);
        }
        uint16_t ObjectId() const
        {
            return static_cast<uint16_t>(objectIdBytes[0] | (objectIdBytes[1] << 8));
        }
    };

    /* 0x41BAC0 (thiscall, four stack arguments: the flag, the pile's id, the object id, the amount; ret 0x10): stores the entry
       at the count (the id word, the amount byte, the flag byte), increments the count, then calls the object's virtual slot 17
       with (flag, pileId). The object is CObjectList::Instance()[objectId] (the shared table at 0x738A4C), with no NULL check,
       as the original. */
    void Add(int32_t flag, uint32_t pileId, uint32_t objectId, int32_t amount);

    /* 0x41BC40 (thiscall, one stack argument: the stream; ret 4): the sub-record load. ClearEntries (0x41BBF0) first; then the
       version (an unsigned, must be 1, else the invalid-entity-version exception of EntityLoad.hpp); then the count (a short, its
       low byte); then per entry: the object id (an unsigned short), the amount (a short, its low byte), the flag (a short, its low
       byte). Returns this (the original returns the object in eax). */
    CTaskEntryList *Load(io::stream::TextReader &stream);

    /* 0x41BC10 (thiscall, one stack argument: the object id; ret 4): the index of the first entry whose id word equals the id, or -1.
       The count is read as a byte; the id words are read from the raw bytes (4 bytes an entry), so a count above 8 reads past the
       entries as the original does. */
    int32_t FindIndex(uint32_t objectId) const;

    /* 0x41BB10 (thiscall, one stack argument: the object id; ret 4): the index of the entry with that id from FindIndex (-1 when
       none, then the result is 0). Otherwise the count goes down by one, the entry's flag and amount are read, the last entry
       is copied over the gap (when the gap is not the last one), and the object of the id (CObjectList) gets its slot 17 with
       (flag, 0). Returns the amount, a signed byte. No NULL check on the object, as the original. */
    int32_t Remove(uint32_t objectId);

    /* 0x41BCF0 (thiscall, one stack argument: the stream; ret 4): the debug and text save of the sub-record: ' ', 1 (unsigned), ' ', then
       ' ', the count (int), ' '; per entry ' ', the id (unsigned short), ' ', ' ', the amount (int, signed), ' ', ' ', the flag (int),
       ' '. The eax left at the ret is not reproduced: CPile::Dump, the only caller in the code, does not read it. */
    void Save(io::stream::TextWriter &stream);

    void Clear();                      /* 0x41BBF0: the 32 bytes and the count set to 0 */
    void VisitSlot20(uint32_t arg);    /* 0x41BB60: virtual slot 20 of each entry's object with the argument */
    void VisitSlot17();                /* 0x41BBA0: virtual slot 17 of each entry's object with (flag, 0), then Clear */

    Entry entries[CAPACITY];   /* +0x00..+0x1F */
    uint8_t count;             /* +0x20 */
};

static_assert(sizeof(CTaskEntryList) == 0x21, "CTaskEntryList is the 0x21-byte sub-record of CPile");
static_assert(offsetof(CTaskEntryList, count) == 0x20, "count");

}

/* the hook entries (thiscall) */
CC_THISCALL void S4R_CTaskEntryList_Add(game::tasks::CTaskEntryList *self, int32_t flag, uint32_t pileId, uint32_t objectId,
                                        int32_t amount); /* 0x41BAC0 (ret 0x10) */
CC_THISCALL game::tasks::CTaskEntryList *S4R_CTaskEntryList_Load(game::tasks::CTaskEntryList *self, void *stream); /* 0x41BC40 (ret 4) */
CC_THISCALL int32_t S4R_CTaskEntryList_Remove(game::tasks::CTaskEntryList *self, uint32_t objectId); /* 0x41BB10 (ret 4) */
CC_THISCALL int32_t S4R_CTaskEntryList_FindIndex(game::tasks::CTaskEntryList *self, uint32_t objectId); /* 0x41BC10 (ret 4) */
CC_THISCALL void S4R_CTaskEntryList_Save(game::tasks::CTaskEntryList *self, void *stream); /* 0x41BCF0 (ret 4) */

#endif
