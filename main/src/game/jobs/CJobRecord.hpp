/* game/jobs/CJobRecord.hpp - CJobRecord (a guess, no RTTI: the name is after its use): the 0x18-byte record of a
   CJobGate's list (the list is msvc6::Vector<CJobRecord> at CJobGate+0xB0).
   Fields as the original uses them: the dispatch 0x466350 builds the record from the object table entry (kind = the
   kind byte at +0xA of the object, word = the word at +0xC, weight = 1, index = the table index, flags 0), and then sets
   flagA and flagB to 1 on the record it has just added. The copy 0x4672F0 moves 0x16 bytes (the two pad bytes are not
   copied); the rebuilt insert copies the whole struct, which differs only in those two pad bytes. */
#ifndef S4R_JOBRECORD_HPP
#define S4R_JOBRECORD_HPP

#include "msvc6.h"

namespace game::jobs {

struct CJobRecord {
    int32_t  kind;      /* +0x00: the object's kind byte (ObjectBase::kind), read as a dword */
    int32_t  word;      /* +0x04: the object's word at +0x0C */
    int32_t  weight;    /* +0x08: 1 when the record is made; the dispatch multiplies it into the gate's counters */
    uint32_t index;     /* +0x0C: the object table index */
    uint32_t reserved;  /* +0x10: 0 when the record is made */
    uint8_t  flagA;     /* +0x14: set to 1 by the dispatch */
    uint8_t  flagB;     /* +0x15: set to 1 by the dispatch */
    uint8_t  pad[2];    /* +0x16: not copied by 0x4672F0 */

    /* 0x4672F0 (cdecl, two arguments: the destination, the source; ret 0): copies 0x16 bytes */
    static void CopyFrom(CJobRecord *dst, const CJobRecord *src);
};

static_assert(sizeof(CJobRecord) == 0x18, "a job record is 0x18 bytes");
static_assert(offsetof(CJobRecord, weight) == 0x08, "weight");
static_assert(offsetof(CJobRecord, index) == 0x0C, "index");
static_assert(offsetof(CJobRecord, flagA) == 0x14, "flagA");
static_assert(offsetof(CJobRecord, flagB) == 0x15, "flagB");

}

/* the hook entry (cdecl, the same arguments) */
void CC_CDECL S4R_CJobRecord_CopyFrom(game::jobs::CJobRecord *dst, const game::jobs::CJobRecord *src);

#endif
