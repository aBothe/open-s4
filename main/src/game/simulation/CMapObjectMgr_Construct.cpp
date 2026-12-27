/* game/simulation/CMapObjectMgr_Construct.cpp - the constructor of the object manager (0x475150, thiscall, no arguments; ret 0; the
   object is returned in eax). Transcribed from the listing block by block:
     0x475150-0x475183 the frame and the stack byte of the first field: the original reads a stack byte it never wrote
                       (the allocator byte of MSVC6's empty container) and stores it in the tag bytes at +0x00 and +0x14. Here
                       those tags are 0, as the empty containers of this project are.
     0x475184-0x4751AF the second vector (+0x14) is cleared; the state of the unwind map goes to 1.
     0x4751B4-0x4751C5 the object table is cleared (0x40000 bytes from 0x738A4C, CObjectList::CAPACITY entries) and the id counters
                       start: SearchStart 1, LastId 0, PeakId 0, NextSerial 1 (CObjectList.hpp).
     0x4751CA-0x47529E six settlers: CSettler::AllocBlock(0x68), and when the block is not null
                       ConstructForLoad(0x44, AllocId()); the block is not kept. The unwind action of each is FreeBlock(block).
     0x4752A4-0x475385 the temporary record is cleared (its drain is the unwind action of states 8 and 9); the first vector gets
                       32 records (EcoVector::InsertQueues / EraseQueues: the original's vector<deque> insert and erase).
     0x475385-0x4753C1 the pop loop over the temporary record never runs: its element count is zero at that point.
     0x4753C5          currentSlot is 0.
     0x4753C9-0x47547D the second vector gets 32 records the same way.
     0x475486          the logic checksum is 1 (LogicCrc). The return is this.
   The unwind actions of the original, as the state machine of its frame: the vector at +0x14 and then the vector at +0x00 are
   destroyed (EcoVector::DestroyQueueRecords, 0x476D10), the settler block of the current state is freed, the temporary record is
   drained. Here: UnwindGuard objects in the same order. No try/catch in this function.
   Checked: the sequence against the listing; the helper vector functions are called through the rebuilt EcoVector members, which
   are the originals' 0x476FA0, 0x476FD0, 0x4775A0 and 0x476D10. Not verified in the game (not built here). */
#include "s4.h"
#include "UnwindGuard.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CSettler.hpp"
#include "game/ecosector/EcoVector.hpp"

namespace game::simulation {

namespace {

using Record = msvc6::DequeRecord<uint16_t>;
using Lists = game::ecosector::EcoVector;

/* the size of one list record in a vector (the original's 0x30 bytes) and the list count the object manager starts with */
constexpr uint32_t kListBytes = sizeof(Record);
constexpr int kListsPerVector = 0x20;
/* the settler block size and the settlers loaded by the constructor (the original's 0x68 bytes and six calls) */
constexpr int kSettlerBlockBytes = 0x68;
constexpr int kSettlerLoads = 6;
/* the word the original passes as +0x0C of the settler (0x44) */
constexpr uint16_t kSettlerWord0C = 0x44;

static_assert(kListBytes == 0x30, "list records are 0x30 bytes");

/* the destructor action of a list vector (EcoVector::DestroyQueueRecords, 0x476D10) */
void DestroyLists(Lists &lists)
{
    lists.DestroyQueueRecords();
}

}

/* 0x476FA0 is Lists::Count48(), 0x476FD0 is InsertQueues, 0x4775A0 is EraseQueues: the vector of 32 records a list holds at
   the start. Count below 32: insert the missing records at the end; above 32: erase the records from index 32 to the end.
   Shared with CMapObjectMgr_Load.cpp (0x475A50). The original's compares are signed here; the counts are never negative. */
void CMapObjectMgr::ResizeListsTo32(Lists &lists, const Record &value)
{
    const int32_t count = lists.Count48();
    if (count < kListsPerVector) {
        lists.InsertQueues(lists.end, static_cast<uint32_t>(kListsPerVector - count), &value);
    } else if (count > kListsPerVector) {
        lists.EraseQueues(lists.begin + kListsPerVector * kListBytes, lists.end);
    }
}

/* 0x475150 */
CMapObjectMgr *CMapObjectMgr::Construct()
{
    Lists &updates = UpdateVector();
    Lists &killed = KilledVector();

    /* the two list vectors are empty: the tag byte (the original's stack byte, see the file comment) and the three words */
    updates.tag = 0;
    updates.begin = 0;
    updates.end = 0;
    updates.capacity = 0;
    killed.tag = 0;
    killed.begin = 0;
    killed.end = 0;
    killed.capacity = 0;

    /* unwind actions of the states 0 and 1: the first vector (+0x00) is destroyed last, the second (+0x14) first */
    msvc6::UnwindGuard destroyUpdates([&] { DestroyLists(updates); });
    msvc6::UnwindGuard destroyKilled([&] { DestroyLists(killed); });

    /* the object table: every entry is null (CObjectList::CAPACITY pointers from 0x738A4C) */
    CObjectList &objects = CObjectList::Instance();
    for (unsigned id = 0; id < CObjectList::CAPACITY; ++id)
        objects[id] = nullptr;

    CObjectList::SearchStart() = 1;
    CObjectList::LastId() = 0;
    CObjectList::PeakId() = 0;
    CObjectList::NextSerial() = 1;

    /* six settlers are loaded and not kept. Each block is freed on unwind until its construction is done (states 2 to 7). */
    for (int i = 0; i < kSettlerLoads; ++i) {
        void *block = CSettler::AllocBlock(kSettlerBlockBytes);
        msvc6::UnwindGuard freeBlock([&] {
            if (block)
                CSettler::FreeBlock(block);
        });
        if (block) {
            CSettler *settler = static_cast<CSettler *>(block);
            settler->ConstructForLoad(kSettlerWord0C, CObjectList::Instance().AllocId());
        }
        freeBlock.Dismiss();
    }

    /* the template record: an empty list (the original's zeroed stack record). Its drain is the unwind action of states 8 and 9. */
    Record empty{};
    msvc6::UnwindGuard drainEmpty([&] { empty.Drain(); });

    ResizeListsTo32(updates, empty);
    currentSlot = 0;
    ResizeListsTo32(killed, empty);

    LogicCrc() = 1;

    destroyKilled.Dismiss();
    destroyUpdates.Dismiss();
    drainEmpty.Dismiss();
    return this;
}

}

game::simulation::CMapObjectMgr *CC_THISCALL S4R_CMapObjectMgr_Construct(game::simulation::CMapObjectMgr *self)
{
    self->Construct();
    S4R_NO_TAIL_JUMP();
    return self;
}
