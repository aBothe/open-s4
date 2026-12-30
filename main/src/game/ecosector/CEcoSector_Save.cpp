/* game/CEcoSector_Save.cpp - CEcoSector::Save (0x499C30, the sector's record in a save: virtual slot 1, thiscall, one
 * argument: the stream; ret 4). The record is text: every value is a space, the value, a space, through the stream
 * operators of MSVCP60 (the operator of each value is the one the original calls: char, int, unsigned, short, ushort).
 * The offsets are those of the original's reads from the sector (CEcoSector.hpp names the owner and the slot heads).
 */
#include "s4.h"
#include "io/stream/TextWriter.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "msvc6_deque.h"
#include "game/ecosector/EcoSectorQueue.hpp"
using game::ecosector::CEcoSector;
using game::ecosector::EcoSectorQueue;
using game::ecosector::EcoVector;

/* the stream operators of MSVCP60 (see ObjectBase_Save.cpp) */

/* the deque of one record (CEcoSector_Deque.cpp) */
void S4R_SaveUShortDeque(io::stream::TextWriter &stream, msvc6::DequeRecord<uint16_t> *rec);

/* one field: a space, the value, a space (the value's operator is the one named in the function) */
static void FieldInt(io::stream::TextWriter &stream, int v)            { stream << (char)(' '); stream << (int)(v); stream << (char)(' '); }
static void FieldUInt(io::stream::TextWriter &stream, unsigned v)      { stream << (char)(' '); stream << (unsigned)(v); stream << (char)(' '); }
static void FieldShort(io::stream::TextWriter &stream, int v)          { stream << (char)(' '); stream << (short)(v); stream << (char)(' '); }
static void FieldUShort(io::stream::TextWriter &stream, unsigned v)    { stream << (char)(' '); stream << (uint16_t)(v); stream << (char)(' '); }

/* count unsigned short values at p (the original's loops over the tables of the sector) */
static void SaveUShorts(io::stream::TextWriter &stream, const uint16_t *p, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
        FieldUShort(stream, p[i]);
}

/* a byte group: the pointer at x (a dword) and the byte at x+4. The count is the byte at x+4 less the low byte of the
 * pointer (0 for a null pointer); the bytes are at the pointer. The original writes the count and then the bytes. */
static void SaveByteGroup(io::stream::TextWriter &stream, unsigned char *x)
{
    unsigned ptr = *(unsigned *)x;
    int n = ptr ? (int)(unsigned char)(x[4] - (unsigned char)ptr) : 0;
    FieldInt(stream, n);
    unsigned char *bytes = (unsigned char *)(uintptr_t)ptr;
    for (int i = 0; i < n; i++)
        FieldInt(stream, bytes[i]);
}

/* 0x499C30 (thiscall, one argument: the stream; ret 4): virtual slot 1 */
void CEcoSector::Save(io::stream::TextWriter &stream)
{
    CEcoSector *const self = this;
    WriteStamp(stream);

    /* the two embedded objects, their slot 1 (the one body of each class in the family, called directly): the supply
       table's Save and the transport priority's */
    self->supplyPriority.Save(stream);
    self->transportPriority.Save(stream);

    FieldInt(stream, (int)0xCEE458C8u);
    FieldUInt(stream, 7);
    FieldInt(stream, self->aiEventData);
    FieldUInt(stream, self->cellCount);
    FieldInt(stream, self->owner);
    FieldInt(stream, self->byte13);
    FieldInt(stream, self->flagClaimCount);
    FieldInt(stream, self->diggerClaimCount);
    FieldInt(stream, self->builderClaimCount);
    FieldShort(stream, self->diggerClaimAmount);
    FieldShort(stream, self->builderClaimAmount);
    FieldInt(stream, self->boardClaimCount);
    FieldInt(stream, self->stoneClaimCount);
    FieldInt(stream, self->limitMargin);
    FieldUShort(stream, self->word20);
    FieldUShort(stream, self->settlerSlotCount);
    FieldInt(stream, self->savedCellIndex);
    self->savedCellIndex = -1;                                /* the original's side effect */

    FieldUInt(stream, 2);
    FieldUInt(stream, 0x43);
    SaveUShorts(stream, self->words24, 0x43);
    FieldUInt(stream, 2);
    FieldUInt(stream, 0x43);
    SaveUShorts(stream, self->slotHead, 0x43);
    FieldUInt(stream, 2);
    FieldUInt(stream, 0x2B);
    SaveUShorts(stream, self->words130, 0x2B);

    /* 43 records of 0x30 bytes from the vector at +0x18C: an int at +0x2C, then the record's deque */
    EcoSectorQueue *records = (EcoSectorQueue *)(uintptr_t)self->kindQueues.begin;
    for (int i = 0; i < 43; i++) {
        EcoSectorQueue *rec = records + i;
        FieldInt(stream, rec->field2C);
        S4R_SaveUShortDeque(stream, (msvc6::DequeRecord<uint16_t> *)rec->deque);
    }

    FieldUInt(stream, 2);
    FieldUInt(stream, 0x2A);
    SaveUShorts(stream, self->buildingEntryCounts, 0x2A);
    FieldUInt(stream, 1);
    FieldUInt(stream, 5);
    for (int i = 0; i < 5; i++)
        FieldInt(stream, self->keyedSectorBytes[i]);
    FieldUInt(stream, 1);
    FieldUInt(stream, 2);
    for (int i = 0; i < 2; i++)
        FieldInt(stream, self->keyValueSectorBytes[i]);

    /* the vector of 16-byte entries at +0x19C (begin) and +0x1A0 (end): the count, then per entry a count and the
       ushort values from its first (+4) to its last (+8) */
    unsigned begin = self->wordArrayRecords.begin, end = self->wordArrayRecords.end;
    int entries = begin ? (int)(end - begin) >> 4 : 0;
    FieldInt(stream, entries);
    for (int k = 0; k < entries; k++) {
        const EcoVector *entry = (const EcoVector *)(uintptr_t)(begin + 16 * (unsigned)k);
        unsigned first = entry->begin, last = entry->end;
        int cnt = first ? (int)(last - first) >> 1 : 0;
        FieldInt(stream, cnt);
        if (cnt > 0)
            for (unsigned char *p = (unsigned char *)(uintptr_t)first; p != (unsigned char *)(uintptr_t)last; p += 2)
                FieldUShort(stream, *(uint16_t *)p);
    }

    FieldUInt(stream, 2);
    FieldUInt(stream, 0x2B);
    SaveUShorts(stream, self->stock, 0x2B);
    FieldUInt(stream, 2);
    FieldUInt(stream, 0x2B);
    SaveUShorts(stream, self->words302, 0x2B);
    FieldUInt(stream, 1);
    FieldUInt(stream, 0xA);
    for (int i = 0; i < 10; i++)
        FieldInt(stream, self->bytes358[i]);

    SaveByteGroup(stream, (unsigned char *)&self->roundRobinAmountsType16.begin);
    SaveByteGroup(stream, (unsigned char *)&self->roundRobinKeysType16.begin);
    SaveByteGroup(stream, (unsigned char *)&self->storedDwordBytes.begin);
    FieldInt(stream, self->byte384);
    SaveByteGroup(stream, (unsigned char *)&self->roundRobinAmountsType15.begin);
    SaveByteGroup(stream, (unsigned char *)&self->roundRobinKeysType15.begin);
    FieldInt(stream, 0x3FF7AC3D);
    FieldUInt(stream, self->dwords3B8[0]);
    FieldUInt(stream, self->dwords3B8[1]);
    FieldUInt(stream, self->dwords3B8[2]);
    FieldUInt(stream, self->dwords3B8[3]);
}

void CC_THISCALL S4R_CEcoSector_Save(CEcoSector *self, io::stream::TextWriter &stream)
{
    self->CEcoSector::Save(stream);
    S4R_NO_TAIL_JUMP();
}
