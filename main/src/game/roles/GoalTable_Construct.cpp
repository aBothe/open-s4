/* game/roles/GoalTable_Construct.cpp - the constructor of the goal table, the original 0x00473030 (thiscall, no arguments; ret 0;
   eax = this; the caller allocates 0x14DC bytes).

   1. The object's 0x537 dwords are zeroed: entries[kind][word] for kind 0..4, word 0..266.
   2. Table A: for kind 0..4 and word 1..66, the GfxManager lookup (0x585FC0) gives the job of the kind. When it is nonzero and the
      kind-0 cell of that word is empty, a list is made for the cell (0x4474D0 head) and one record is inserted into it. Otherwise
      the cell copies the kind-0 cell of the word (shared lists).
   3. Table B: the same for word 67..131 (kind-0 cell at word 66 + index, index 1..65); the alloc path inserts two records.
   4. JobInfo.xml (GoalTable_LoadJobInfo.cpp) and then jobSoundList.xml (GoalTable_LoadJobSoundList.cpp). A missing JobInfo.xml ends
      the constructor (the sound list is not loaded).

   The records and the list calls are the original's: see GoalTableRecord.hpp and GoalTableConstruct.hpp. */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/roles/GoalTableConstruct.hpp"

namespace game::roles {

namespace {

/* the vptr that the original stores in every record */
const uint32_t kRecordVtable = EXE_ADDRESS(0x005C3018u);
/* the table A columns: words 1..66 (0x43 is the exclusive end of the original's loop) */
constexpr uint32_t kTableAEnd = 0x43u;
/* the table B columns: index 1..65 (0x42 is the exclusive end), at word 66 + index */
constexpr uint32_t kTableBEnd = 0x42u;
constexpr uint32_t kTableBWordBase = 66u;
/* the table A/B argument for the GfxManager byte lookup (the literal 2 pushed by the original) */
constexpr uint32_t kGfxByteThird = 2u;

/* the table A record of an alloc: the byte values of the original's first record */
GoalTableRecord MakeTableARecord(uint8_t lookupByte, uint32_t lookup)
{
    GoalTableRecord record = {};
    record.vtable = kRecordVtable;
    record.task = 0x11;
    record.entity = 0;
    record.direction = 0xFF;
    record.duration = 1;
    record.lookupByte = lookupByte;
    record.trigger = 0;
    record.x = 0;
    record.y = 0;
    record.jobPart = static_cast<uint16_t>(lookup);
    record.word10 = 0;
    record.word12 = 0;
    record.visible = 1;
    record.forward = 1;
    return record;
}

/* the table B records of an alloc: the first (0x0A, 0xFF) and the second (0x18) */
GoalTableRecord MakeTableBRecordFirst(uint8_t lookupByte, uint32_t lookup)
{
    GoalTableRecord record = {};
    record.vtable = kRecordVtable;
    record.task = 0x0A;
    record.entity = 0;
    record.direction = 1;
    record.duration = 0xFF;
    record.lookupByte = lookupByte;
    record.trigger = 0;
    record.x = 0;
    record.y = 0;
    record.jobPart = static_cast<uint16_t>(lookup);
    record.word10 = 0;
    record.word12 = 0;
    record.visible = 1;
    record.forward = 1;
    return record;
}

GoalTableRecord MakeTableBRecordSecond(uint8_t lookupByte, uint32_t lookup)
{
    GoalTableRecord record = {};
    record.vtable = kRecordVtable;
    record.task = 0x18;
    record.entity = 0;
    record.direction = 1;
    record.duration = 0xFF;
    record.lookupByte = lookupByte;
    record.trigger = 0;
    record.x = 0;
    record.y = 0;
    record.jobPart = static_cast<uint16_t>(lookup);
    record.word10 = 0;
    record.word12 = 0;
    record.visible = 1;
    record.forward = 0;
    return record;
}

} /* namespace */

GoalTable *ConstructGoalTable(GoalTable *self)
{
    /* 1. the 0x537 dwords of the object (5 kinds of 267 words) */
    __builtin_memset(reinterpret_cast<void *>(self), 0, 0x537u * sizeof(uint32_t));
    void *gfx = GoalTableGfxManager();

    /* 2. table A: kind outer, word 1..66 inner (the kind-0 cell of a word is the shared one) */
    for (uint32_t kind = 0; kind < static_cast<uint32_t>(GoalTable::kRows); ++kind) {
        for (uint32_t index = 1; index < kTableAEnd; ++index) {
            const uint32_t lookup = reinterpret_cast<goal_table_raw::GfxLookupFn>(EXE_ADDRESS(0x00585FC0u))(gfx, kind, index);
            uint32_t *row0 = GoalTableCell(self, 0, index);
            uint32_t *target = GoalTableCell(self, kind, index);
            if (lookup != 0 && *row0 == 0) {
                void *list = GoalTableNewList();
                *target = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list));
                if (list != nullptr) {
                    GoalTableEraseAll(list);
                    const uint8_t lookupByte = reinterpret_cast<goal_table_raw::GfxByteFn>(EXE_ADDRESS(0x00585FA0u))(gfx, kind, lookup, kGfxByteThird);
                    const GoalTableRecord record = MakeTableARecord(lookupByte, lookup);
                    GoalTableInsertRecord(list, &record);
                }
            } else {
                *target = *row0;
            }
        }
    }

    /* 3. table B: word index 1..65 outer, kind inner (the kind-0 cell at word 66 + index is the one tested) */
    for (uint32_t index = 1; index < kTableBEnd; ++index) {
        for (uint32_t kind = 0; kind < static_cast<uint32_t>(GoalTable::kRows); ++kind) {
            const uint32_t lookup = reinterpret_cast<goal_table_raw::GfxLookupFn>(EXE_ADDRESS(0x00585FC0u))(gfx, kind, index);
            uint32_t *row0 = GoalTableCell(self, 0, kTableBWordBase + index);
            uint32_t *target = GoalTableCell(self, kind, kTableBWordBase + index);
            if (lookup != 0 && *row0 == 0) {
                void *list = GoalTableNewList();
                *target = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(list));
                if (list != nullptr) {
                    GoalTableEraseAll(list);
                    const uint8_t lookupByte = reinterpret_cast<goal_table_raw::GfxByteFn>(EXE_ADDRESS(0x00585FA0u))(gfx, kind, lookup, kGfxByteThird);
                    const GoalTableRecord first = MakeTableBRecordFirst(lookupByte, lookup);
                    GoalTableInsertRecord(list, &first);
                    const GoalTableRecord second = MakeTableBRecordSecond(lookupByte, lookup);
                    GoalTableInsertRecord(list, &second);
                }
            } else {
                *target = *row0;
            }
        }
    }

    /* 4. the two XML loads; a missing JobInfo.xml ends the constructor */
    if (!ConstructLoadJobInfo(self)) {
        return self;
    }
    ConstructLoadJobSoundList(self);
    return self;
}

} /* namespace game::roles */

/* hook entry: the constructor 0x00473030 (thiscall, no arguments; ret 0; eax = this) */
game::roles::GoalTable *CC_THISCALL S4R_GoalTable_Construct(game::roles::GoalTable *self)
{
    game::roles::GoalTable *result = game::roles::ConstructGoalTable(self);
    S4R_NO_TAIL_JUMP();
    return result;
}
