/* game/CEcoSector_Save.cpp - CEcoSector::Save (0x499C30, the sector's record in a save: virtual slot 1, thiscall, one
 * argument: the stream; ret 4). The record is text: every value is a space, the value, a space, through the stream
 * operators of MSVCP60 (the operator of each value is the one the original calls: char, int, unsigned, short, ushort).
 * The offsets are those of the original's reads from the sector (CEcoSector.hpp names the owner and the slot heads).
 */
#include "s4.h"
#include "msvc6_stream.h"
#include "game/ecosector/CEcoSector.hpp"
#include "msvc6_deque.h"
using game::ecosector::CEcoSector;

/* the stream operators of MSVCP60 (see ObjectBase_Save.cpp) */

/* the deque of one record (CEcoSector_Deque.cpp) */
void S4R_SaveUShortDeque(msvc6::OStream *stream, msvc6::DequeRecord<uint16_t> *rec);

/* one field: a space, the value, a space (the value's operator is the one named in the function) */
static void FieldInt(msvc6::OStream *s, int v)            { *s << (char)(' '); *s << (int)(v); *s << (char)(' '); }
static void FieldUInt(msvc6::OStream *s, unsigned v)      { *s << (char)(' '); *s << (unsigned)(v); *s << (char)(' '); }
static void FieldShort(msvc6::OStream *s, int v)          { *s << (char)(' '); *s << (short)(v); *s << (char)(' '); }
static void FieldUShort(msvc6::OStream *s, unsigned v)    { *s << (char)(' '); *s << (uint16_t)(v); *s << (char)(' '); }

/* count unsigned short values at p (the original's loops over the tables of the sector) */
static void SaveUShorts(msvc6::OStream *s, unsigned char *p, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
        FieldUShort(s, ((uint16_t *)p)[i]);
}

/* a byte group: the pointer at x (a dword) and the byte at x+4. The count is the byte at x+4 less the low byte of the
 * pointer (0 for a null pointer); the bytes are at the pointer. The original writes the count and then the bytes. */
static void SaveByteGroup(msvc6::OStream *s, unsigned char *x)
{
    unsigned ptr = *(unsigned *)x;
    int n = ptr ? (int)(unsigned char)(x[4] - (unsigned char)ptr) : 0;
    FieldInt(s, n);
    unsigned char *bytes = (unsigned char *)(uintptr_t)ptr;
    for (int i = 0; i < n; i++)
        FieldInt(s, bytes[i]);
}

/* 0x499C30 (thiscall, one argument: the stream; ret 4): virtual slot 1 */
void CC_THISCALL S4R_CEcoSector_Save(CEcoSector *self, msvc6::OStream *os)
{
    unsigned char *base = (unsigned char *)self;
    void *stream = os;   /* the raw stream, for the imports and the sub-objects' Save (void * in the original's calls) */

    ((void (CC_THISCALL *)(void *, void *))0x00408740)(self, stream);   /* the stamp */

    /* the two embedded objects, their Save (slot 1) */
    void *sub1 = base + 0x22C, *sub2 = base + 0x240;
    ((void (CC_THISCALL *)(void *, void *))VFUNC(sub1, 1))(sub1, stream);
    ((void (CC_THISCALL *)(void *, void *))VFUNC(sub2, 1))(sub2, stream);

    FieldInt(os, (int)0xCEE458C8u);
    FieldUInt(os, 7);
    FieldInt(os, *(int *)(base + 0xC));
    FieldUInt(os, *(unsigned *)(base + 4));
    FieldInt(os, base[0x12]);
    FieldInt(os, base[0x13]);
    FieldInt(os, base[0x14]);
    FieldInt(os, (signed char)base[0x15]);
    FieldInt(os, (signed char)base[0x16]);
    FieldShort(os, *(int16_t *)(base + 0x18));
    FieldShort(os, *(int16_t *)(base + 0x1A));
    FieldInt(os, base[0x1C]);
    FieldInt(os, base[0x1D]);
    FieldInt(os, base[0x1E]);
    FieldUShort(os, *(uint16_t *)(base + 0x20));
    FieldUShort(os, *(uint16_t *)(base + 0x22));
    FieldInt(os, *(int *)(base + 8));
    *(int *)(base + 8) = -1;                                /* the original's side effect */

    FieldUInt(os, 2);
    FieldUInt(os, 0x43);
    SaveUShorts(os, base + 0x24, 0x43);
    FieldUInt(os, 2);
    FieldUInt(os, 0x43);
    SaveUShorts(os, base + 0xAA, 0x43);
    FieldUInt(os, 2);
    FieldUInt(os, 0x2B);
    SaveUShorts(os, base + 0x130, 0x2B);

    /* 43 records of 0x30 bytes from the vector at +0x18C: an int at +0x2C, then the record's deque */
    unsigned char *records = *(unsigned char **)(base + 0x18C);
    for (int i = 0; i < 43; i++) {
        unsigned char *rec = records + i * 0x30;
        FieldInt(os, *(int *)(rec + 0x2C));
        S4R_SaveUShortDeque(os, (msvc6::DequeRecord<uint16_t> *)rec);
    }

    FieldUInt(os, 2);
    FieldUInt(os, 0x2A);
    SaveUShorts(os, base + 0x1D8, 0x2A);
    FieldUInt(os, 1);
    FieldUInt(os, 5);
    for (int i = 0; i < 5; i++)
        FieldInt(os, (signed char)base[0x2A4 + i]);
    FieldUInt(os, 1);
    FieldUInt(os, 2);
    for (int i = 0; i < 2; i++)
        FieldInt(os, (signed char)base[0x2A9 + i]);

    /* the vector of 16-byte entries at +0x19C (begin) and +0x1A0 (end): the count, then per entry a count and the
       ushort values from its first (+4) to its last (+8) */
    unsigned begin = *(unsigned *)(base + 0x19C), end = *(unsigned *)(base + 0x1A0);
    int entries = begin ? (int)(end - begin) >> 4 : 0;
    FieldInt(os, entries);
    for (int k = 0; k < entries; k++) {
        unsigned *entry = (unsigned *)(uintptr_t)(begin + 16 * (unsigned)k);
        unsigned first = entry[1], last = entry[2];
        int cnt = first ? (int)(last - first) >> 1 : 0;
        FieldInt(os, cnt);
        if (cnt > 0)
            for (unsigned char *p = (unsigned char *)(uintptr_t)first; p != (unsigned char *)(uintptr_t)last; p += 2)
                FieldUShort(os, *(uint16_t *)p);
    }

    FieldUInt(os, 2);
    FieldUInt(os, 0x2B);
    SaveUShorts(os, base + 0x2AC, 0x2B);
    FieldUInt(os, 2);
    FieldUInt(os, 0x2B);
    SaveUShorts(os, base + 0x302, 0x2B);
    FieldUInt(os, 1);
    FieldUInt(os, 0xA);
    for (int i = 0; i < 10; i++)
        FieldInt(os, (signed char)base[0x358 + i]);

    SaveByteGroup(os, base + 0x38C);
    SaveByteGroup(os, base + 0x39C);
    SaveByteGroup(os, base + 0x3AC);
    FieldInt(os, base[0x384]);
    SaveByteGroup(os, base + 0x368);
    SaveByteGroup(os, base + 0x378);
    FieldInt(os, 0x3FF7AC3D);
    FieldUInt(os, *(unsigned *)(base + 0x3B8));
    FieldUInt(os, *(unsigned *)(base + 0x3BC));
    FieldUInt(os, *(unsigned *)(base + 0x3C0));
    FieldUInt(os, *(unsigned *)(base + 0x3C4));
}
