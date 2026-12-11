/* game/CEcoSector_Save.cpp - CEcoSector::Save (0x499C30, the sector's record in a save: virtual slot 1, thiscall, one
 * argument: the stream; ret 4). The record is text: every value is a space, the value, a space, through the stream
 * operators of MSVCP60 (the operator of each value is the one the original calls: char, int, unsigned, short, ushort).
 * The offsets are those of the original's reads from the sector (CEcoSector.hpp names the owner and the slot heads).
 */
#include "s4.h"
#include "game/ecosector/CEcoSector.hpp"
#include "msvc6_deque.h"
using game::ecosector::CEcoSector;

/* the stream operators of MSVCP60 (see ObjectBase_Save.cpp) */
#define SAVE_CHAR(stream, c)    ((void *(CC_CDECL *)(void *, char))IAT_PTR(0x005C14E0))((stream), (c))
#define SAVE_INT(stream, v)     ((void *(CC_THISCALL *)(void *, int))IAT_PTR(0x005C158C))((stream), (int)(v))
#define SAVE_UINT(stream, v)    ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C157C))((stream), (unsigned)(v))
#define SAVE_SHORT(stream, v)   ((void *(CC_THISCALL *)(void *, short))IAT_PTR(0x005C159C))((stream), (short)(v))
#define SAVE_USHORT(stream, v)  ((void *(CC_THISCALL *)(void *, unsigned))IAT_PTR(0x005C15B0))((stream), (unsigned)(v))

/* the deque of one record (CEcoSector_Deque.cpp) */
void S4R_SaveUShortDeque(void *stream, msvc6::DequeRecord<uint16_t> *rec);

/* one field: a space, the value, a space (the value's operator is the one named in the function) */
static void FieldInt(void *s, int v)            { SAVE_CHAR(s, ' '); SAVE_INT(s, v); SAVE_CHAR(s, ' '); }
static void FieldUInt(void *s, unsigned v)      { SAVE_CHAR(s, ' '); SAVE_UINT(s, v); SAVE_CHAR(s, ' '); }
static void FieldShort(void *s, int v)          { SAVE_CHAR(s, ' '); SAVE_SHORT(s, v); SAVE_CHAR(s, ' '); }
static void FieldUShort(void *s, unsigned v)    { SAVE_CHAR(s, ' '); SAVE_USHORT(s, v); SAVE_CHAR(s, ' '); }

/* count unsigned short values at p (the original's loops over the tables of the sector) */
static void SaveUShorts(void *s, unsigned char *p, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
        FieldUShort(s, ((uint16_t *)p)[i]);
}

/* a byte group: the pointer at x (a dword) and the byte at x+4. The count is the byte at x+4 less the low byte of the
 * pointer (0 for a null pointer); the bytes are at the pointer. The original writes the count and then the bytes. */
static void SaveByteGroup(void *s, unsigned char *x)
{
    unsigned ptr = *(unsigned *)x;
    int n = ptr ? (int)(unsigned char)(x[4] - (unsigned char)ptr) : 0;
    FieldInt(s, n);
    unsigned char *bytes = (unsigned char *)(uintptr_t)ptr;
    for (int i = 0; i < n; i++)
        FieldInt(s, bytes[i]);
}

/* 0x499C30 (thiscall, one argument: the stream; ret 4): virtual slot 1 */
void CC_THISCALL S4R_CEcoSector_Save(CEcoSector *self, void *stream)
{
    unsigned char *base = (unsigned char *)self;

    ((void (CC_THISCALL *)(void *, void *))0x00408740)(self, stream);   /* the stamp */

    /* the two embedded objects, their Save (slot 1) */
    void *sub1 = base + 0x22C, *sub2 = base + 0x240;
    ((void (CC_THISCALL *)(void *, void *))VFUNC(sub1, 1))(sub1, stream);
    ((void (CC_THISCALL *)(void *, void *))VFUNC(sub2, 1))(sub2, stream);

    FieldInt(stream, (int)0xCEE458C8u);
    FieldUInt(stream, 7);
    FieldInt(stream, *(int *)(base + 0xC));
    FieldUInt(stream, *(unsigned *)(base + 4));
    FieldInt(stream, base[0x12]);
    FieldInt(stream, base[0x13]);
    FieldInt(stream, base[0x14]);
    FieldInt(stream, (signed char)base[0x15]);
    FieldInt(stream, (signed char)base[0x16]);
    FieldShort(stream, *(int16_t *)(base + 0x18));
    FieldShort(stream, *(int16_t *)(base + 0x1A));
    FieldInt(stream, base[0x1C]);
    FieldInt(stream, base[0x1D]);
    FieldInt(stream, base[0x1E]);
    FieldUShort(stream, *(uint16_t *)(base + 0x20));
    FieldUShort(stream, *(uint16_t *)(base + 0x22));
    FieldInt(stream, *(int *)(base + 8));
    *(int *)(base + 8) = -1;                                /* the original's side effect */

    FieldUInt(stream, 2);
    FieldUInt(stream, 0x43);
    SaveUShorts(stream, base + 0x24, 0x43);
    FieldUInt(stream, 2);
    FieldUInt(stream, 0x43);
    SaveUShorts(stream, base + 0xAA, 0x43);
    FieldUInt(stream, 2);
    FieldUInt(stream, 0x2B);
    SaveUShorts(stream, base + 0x130, 0x2B);

    /* 43 records of 0x30 bytes from the vector at +0x18C: an int at +0x2C, then the record's deque */
    unsigned char *records = *(unsigned char **)(base + 0x18C);
    for (int i = 0; i < 43; i++) {
        unsigned char *rec = records + i * 0x30;
        FieldInt(stream, *(int *)(rec + 0x2C));
        S4R_SaveUShortDeque(stream, (msvc6::DequeRecord<uint16_t> *)rec);
    }

    FieldUInt(stream, 2);
    FieldUInt(stream, 0x2A);
    SaveUShorts(stream, base + 0x1D8, 0x2A);
    FieldUInt(stream, 1);
    FieldUInt(stream, 5);
    for (int i = 0; i < 5; i++)
        FieldInt(stream, (signed char)base[0x2A4 + i]);
    FieldUInt(stream, 1);
    FieldUInt(stream, 2);
    for (int i = 0; i < 2; i++)
        FieldInt(stream, (signed char)base[0x2A9 + i]);

    /* the vector of 16-byte entries at +0x19C (begin) and +0x1A0 (end): the count, then per entry a count and the
       ushort values from its first (+4) to its last (+8) */
    unsigned begin = *(unsigned *)(base + 0x19C), end = *(unsigned *)(base + 0x1A0);
    int entries = begin ? (int)(end - begin) >> 4 : 0;
    FieldInt(stream, entries);
    for (int k = 0; k < entries; k++) {
        unsigned *entry = (unsigned *)(uintptr_t)(begin + 16 * (unsigned)k);
        unsigned first = entry[1], last = entry[2];
        int cnt = first ? (int)(last - first) >> 1 : 0;
        FieldInt(stream, cnt);
        if (cnt > 0)
            for (unsigned char *p = (unsigned char *)(uintptr_t)first; p != (unsigned char *)(uintptr_t)last; p += 2)
                FieldUShort(stream, *(uint16_t *)p);
    }

    FieldUInt(stream, 2);
    FieldUInt(stream, 0x2B);
    SaveUShorts(stream, base + 0x2AC, 0x2B);
    FieldUInt(stream, 2);
    FieldUInt(stream, 0x2B);
    SaveUShorts(stream, base + 0x302, 0x2B);
    FieldUInt(stream, 1);
    FieldUInt(stream, 0xA);
    for (int i = 0; i < 10; i++)
        FieldInt(stream, (signed char)base[0x358 + i]);

    SaveByteGroup(stream, base + 0x38C);
    SaveByteGroup(stream, base + 0x39C);
    SaveByteGroup(stream, base + 0x3AC);
    FieldInt(stream, base[0x384]);
    SaveByteGroup(stream, base + 0x368);
    SaveByteGroup(stream, base + 0x378);
    FieldInt(stream, 0x3FF7AC3D);
    FieldUInt(stream, *(unsigned *)(base + 0x3B8));
    FieldUInt(stream, *(unsigned *)(base + 0x3BC));
    FieldUInt(stream, *(unsigned *)(base + 0x3C0));
    FieldUInt(stream, *(unsigned *)(base + 0x3C4));
}
