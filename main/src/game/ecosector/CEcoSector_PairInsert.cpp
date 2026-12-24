/**
 * @file CEcoSector_PairInsert.cpp
 * @brief CEcoSector: the appends of 8-byte pairs to v1A8 (AddPairV1A8, 0x49AB10) and to v1C8 (AddOwnerKeyEntry, 0x49B0D0), and of
 *        the 12-byte records to v1B8 (AddTripleV1B8, 0x49ADA0)
 * @details
 *   The two originals are the same code on two EcoVectors; only the search and the helper addresses differ (PairCallees).
 *   Steps, as the listings give them:
 *   - the search (FindPairV1A8 or FindOwnerKeyEntry) answers -1: the pair is appended and al is 1; otherwise al is 0 and nothing runs.
 *   - room (capacity - end is at least one pair, or negative): the empty tail is copied (copyRange with first = end), the insert helper
 *     runs at the new end with a count of 1 minus the pairs it moved, the pair is written over [end, new end) and the end goes up by one pair.
 *   - no room: a block of rawCount pairs is allocated, rawCount = size + max(size, 1), where size is the pair count when begin is set,
 *     else 0 (the allocation uses max(rawCount, 0)). The pairs are copied to it, the new pair is inserted after them, the tail copy runs,
 *     EcoRangeDestroy runs on the old range (a bare ret 8 in the original), the old block is freed, and the vector takes the new block.
 *   The branch that shifts the tail (0x49B26F in 0x49B0D0, and 0x49ACAF in 0x49AB10) is unreachable: the room path always has pos == end.
 *   There is no EH frame in either original.
 *   Callers: the CStorageBuildingRole and CTradingBuildingRole code calls 0x49B0D0 and 0x49AB10 (the casts there ignore the result).
 */
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"
#include "game/ecosector/EcoRangeDestroy.hpp"
#include "game/ecosector/EcoRecordCopy.hpp"

namespace game::ecosector {

namespace {

/* the original's helpers of one pair list (not rebuilt, called by address with their conventions) */
struct PairCallees {
    uintptr_t copyPair;  /* cdecl (src, dst), copies one pair; ret 0 */
    uintptr_t insertN;   /* thiscall on the vector (pos, count, value pointer); ret 0xC */
    uintptr_t copyRange; /* thiscall on the vector (first, last, dest); ret 0xC */
};

/* v1C8 (owner keys): 0x49FC70, 0x49EA10, 0x49E9D0 */
const PairCallees kOwnerKeyCallees = {0x0049FC70u, 0x0049EA10u, 0x0049E9D0u};
/* v1A8 (pairs): 0x49FC30, 0x49E910, 0x49E8D0 */
const PairCallees kPairCallees = {0x0049FC30u, 0x0049E910u, 0x0049E8D0u};

using VectorCall3 = void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t);

/* the append of (first, second) at the end of vec (the shared body of 0x49B0D0 and 0x49AB10); returns al */
bool AppendPair(EcoVector &vec, uint32_t first, uint32_t second, const PairCallees &cal)
{
    /* the pair as the original keeps it on the stack: first at the lower address, second after it */
    uint32_t pair[2] = {first, second};
    const uint32_t pairAddress = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pair));

    const uint32_t end = vec.end;
    const int32_t freeCount = static_cast<int32_t>(vec.capacity - end) >> 3;
    if (static_cast<uint32_t>(freeCount) >= 1u) {
        /* room: the position is the old end (the original's edi and eax are the same here) */
        const uint32_t pos = end;
        reinterpret_cast<VectorCall3>(cal.copyRange)(&vec, pos, end, pos + 8u);

        const uint32_t endNow = vec.end;
        const uint32_t count = 1u - static_cast<uint32_t>(static_cast<int32_t>(endNow - pos) >> 3);
        reinterpret_cast<VectorCall3>(cal.insertN)(&vec, endNow, count, pairAddress);

        /* the pair is written over [pos, end) as it is after the insert; the original's loop compares with the end it reads here */
        const uint32_t endAfter = vec.end;
        for (uint32_t slot = pos; slot != endAfter; slot += 8u) {
            uint32_t *const dst = reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(slot));
            dst[0] = first;
            dst[1] = second;
        }
        vec.end = vec.end + 8u;
        return true;
    }

    /* no room: a new block */
    const uint32_t begin = vec.begin;
    const uint32_t oldSize = (begin != 0) ? static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3) : 0u;
    const uint32_t grow = (begin != 0 && oldSize > 1u) ? oldSize : 1u;
    const int32_t rawCount = static_cast<int32_t>(oldSize + grow);
    const uint32_t allocCount = (rawCount < 0) ? 0u : static_cast<uint32_t>(rawCount);
    const uint32_t block = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
        ((void *(CC_CDECL *)(uint32_t))0x005B0242)(allocCount * 8u)));

    /* the old pairs, from begin up to the old end, go to the new block */
    uint32_t cursor = block;
    for (uint32_t src = begin; src != end; src += 8u, cursor += 8u)
        reinterpret_cast<void (CC_CDECL *)(uint32_t, uint32_t)>(cal.copyPair)(src, cursor);

    reinterpret_cast<VectorCall3>(cal.insertN)(&vec, cursor, 1u, pairAddress);
    cursor += 8u;

    /* the tail after the old position (empty here, as the position is the end) */
    const uint32_t endBeforeTail = vec.end;
    reinterpret_cast<VectorCall3>(cal.copyRange)(&vec, end, endBeforeTail, cursor);

    EcoRangeDestroy(&vec, vec.begin, vec.end); /* 0x49E760 / 0x49E780: a bare ret 8 in the original */
    ((void (CC_CDECL *)(void *))0x005AFEF6)(reinterpret_cast<void *>(static_cast<uintptr_t>(vec.begin)));

    /* the capacity is taken from the raw count (the original stores it before the clamp) */
    vec.capacity = block + static_cast<uint32_t>(rawCount) * 8u;
    if (begin != 0) {
        const uint32_t oldSizeNow = static_cast<uint32_t>(static_cast<int32_t>(vec.end - begin) >> 3);
        vec.begin = block;
        vec.end = block + oldSizeNow * 8u + 8u;
    } else {
        vec.begin = block;
        vec.end = block + 8u;
    }
    return true;
}

/* 12-byte records (v1B8, AddTripleV1B8): Copy12 calls the rebuilt thunk; Fill12 and CopyRange12 still call the original by
   address, because their thunks take no this pointer */
/* 0x49FC50: S4R_EcoRecordCopy_CopyTriple (cdecl, two arguments: dst, src): copies one 12-byte record when dst is not null */
void Copy12(uint32_t dst, uint32_t src)
{
    S4R_EcoRecordCopy_CopyTriple(dst, src);
}

/* 0x49E990 (thiscall on the vector, three stack arguments: pos, count, the value's address; ret 0xC): fills count copies of
   the record at value from pos on (the eax it returns is not used by the caller) */
void Fill12(EcoVector *vec, uint32_t pos, uint32_t count, uint32_t value)
{
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x0049E990)(vec, pos, count, value);
}

/* 0x49E940 (thiscall on the vector, three stack arguments: first, last, dest; ret 0xC): copies [first, last) to dest */
void CopyRange12(EcoVector *vec, uint32_t first, uint32_t last, uint32_t dest)
{
    ((void (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t))0x0049E940)(vec, first, last, dest);
}

} /* namespace */

/* 0x49B0D0 (thiscall, two stack arguments: the owner and the key; ret 8; returns al) */
bool CEcoSector::AddOwnerKeyEntry(uint32_t owner, uint32_t key)
{
    if (FindOwnerKeyEntry(owner, key) != -1)
        return false;
    return AppendPair(v1C8, owner, key, kOwnerKeyCallees);
}

/* 0x49AB10 (thiscall, two stack arguments: the owner and the id; ret 8; returns al) */
bool CEcoSector::AddPairV1A8(uint32_t owner, uint32_t id)
{
    if (FindPairV1A8(owner, id) != -1)
        return false;
    return AppendPair(v1A8, owner, id, kPairCallees);
}

/* 0x49ADA0 (thiscall, three stack arguments: the owner, the id and the value; ret 0xC; returns al). The search (FindTripleV1B8,
   0x49B550) answers -1: the 12-byte record (owner, id, value) is appended to v1B8 and al is 1; otherwise al is 0 and nothing runs.
   Same steps as AppendPair, with 12-byte records:
   - room (capacity - end is at least one record, unsigned): the empty tail is copied (0x49E940, first = end), the fill runs at the
     end with a count of 1 minus the records it moved (0x49E990), and the end goes up by one record. The shifting branch of the
     original (0x49AF9A) needs a position before the end; the position is always the end here, so it is not reproduced.
   - no room: a block of rawCount records is allocated, rawCount = size + max(size, 1), size the record count when begin is set, else 0
     (the allocation uses max(rawCount, 0)). The old records, from begin to the old end, are copied to it (0x49FC50 each), the record is
     filled in after them (0x49E990), the empty tail is copied (0x49E940), EcoRangeDestroy runs (0x49E770, a bare ret 8), the old block is
     freed (0x5AFEF6), and the vector takes the new block: capacity = block + rawCount * 12, end = block + (size + 1) * 12.
   The original keeps the record (owner, id, value) at [esp+0x10] and the raw count in the argument slot at [esp+0x28]; the eax it leaves
   at the ret is not reproduced beyond al (the wrapper at 0x43B030 in CTradingBuildingRole returns it, see the note there). The
   original's SEH frame: none. */
bool CEcoSector::AddTripleV1B8(uint32_t owner, uint32_t id, uint32_t value)
{
    if (FindTripleV1B8(owner, id, value) != -1)
        return false;

    /* the record the original keeps at [esp+0x10]: owner, id, value */
    uint32_t record[3] = {owner, id, value};
    const uint32_t recordAddress = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(record));

    EcoVector &vec = v1B8;
    const uint32_t end = vec.end;
    const uint32_t freeCount = static_cast<uint32_t>(static_cast<int32_t>(vec.capacity - end) / 12);
    if (freeCount >= 1u) {
        /* room: the position is the end (0x49AF22) */
        const uint32_t pos = end;
        CopyRange12(&vec, pos, end, pos + 12u);                             /* 0x49AF3B: empty range */
        const uint32_t endNow = vec.end;
        const uint32_t count = 1u - static_cast<uint32_t>(static_cast<int32_t>(endNow - pos) / 12);
        Fill12(&vec, endNow, count, recordAddress);                         /* 0x49AF6E */
        vec.end = vec.end + 12u;                                            /* 0x49AFF5 */
        return true;
    }

    /* no room (0x49AE09) */
    const uint32_t begin = vec.begin;
    const uint32_t oldSize = (begin != 0) ? static_cast<uint32_t>(static_cast<int32_t>(end - begin) / 12) : 0u;
    const uint32_t grow = (begin != 0 && oldSize > 1u) ? oldSize : 1u;
    const int32_t rawCount = static_cast<int32_t>(oldSize + grow);
    const uint32_t allocCount = (rawCount < 0) ? 0u : static_cast<uint32_t>(rawCount);
    const uint32_t block = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
        ((void *(CC_CDECL *)(uint32_t))0x005B0242)(allocCount * 12u)));

    /* the old records, from begin up to the old end, go to the new block */
    uint32_t cursor = block;
    for (uint32_t src = begin; src != end; src += 12u, cursor += 12u)
        Copy12(cursor, src);

    Fill12(&vec, cursor, 1u, recordAddress);                                /* the new record after them */
    cursor += 12u;

    /* the tail after the old end: empty (the old end is read again here, as the original does) */
    CopyRange12(&vec, end, vec.end, cursor);
    EcoRangeDestroy(&vec, vec.begin, vec.end);                              /* 0x49E770: a bare ret 8 */
    ((void (CC_CDECL *)(void *))0x005AFEF6)(reinterpret_cast<void *>(static_cast<uintptr_t>(vec.begin)));

    /* the capacity is taken from the raw count (stored before the new begin is written) */
    vec.capacity = block + static_cast<uint32_t>(rawCount) * 12u;
    if (vec.begin != 0) {
        /* the old begin is still in the field here: the size is read from it */
        const uint32_t oldCount = static_cast<uint32_t>(static_cast<int32_t>(vec.end - vec.begin) / 12);
        vec.begin = block;
        vec.end = block + (oldCount + 1u) * 12u;
    } else {
        vec.begin = block;
        vec.end = block + 12u;
    }
    return true;
}

} /* namespace game::ecosector */

/* the hook entries (thiscall; the stack cleanup of the original, ret 8) */
uint8_t CC_THISCALL S4R_CEcoSector_AddOwnerKeyEntry(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t key)
{
    const uint8_t result = self->AddOwnerKeyEntry(owner, key) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

uint8_t CC_THISCALL S4R_CEcoSector_AddPairV1A8(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t id)
{
    const uint8_t result = self->AddPairV1A8(owner, id) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x49ADA0: the hook of CEcoSector::AddTripleV1B8 (thiscall, ret 0xC) */
uint8_t CC_THISCALL S4R_CEcoSector_AddTripleV1B8(game::ecosector::CEcoSector *self, uint32_t owner, uint32_t id, uint32_t value)
{
    const uint8_t result = self->AddTripleV1B8(owner, id, value) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}
