/*
 * SaveEcoSectors.cpp - the eco sectors chunk of a save game: 0x4A0140 (fastcall in the original: the eco sector manager
 * at ECX, the chunk file as the argument; thiscall here). Chunk 0xB4, text in an ostrstream (count 0x40000).
 *
 * The writer first runs its pre-pass (EcoSectorsPrepare, 0x4A1E40): a table T of 0x4000 ints on the stack (all -1),
 * filled from the grid at 0x83DC2C: its blocks are size/16 by size/16 dwords (rows 0x100 bytes apart, columns 4 bytes),
 * the low word of each is the first record of a chain of link records (0x9040F8, 20 bytes each: a dword at +4 whose high
 * word is a sector id s, a dword at +8 whose high word is a row y and low word a column x, and the next record's
 * id as a word at +0xE, 0 at the end). For each record of a chain whose sector id s has T[s] < 0, T[s] = y * size + x.
 * Then sector i (1-based) of the manager gets the value T[i] at its +8.
 *
 * The text: " 3 ", the manager's values at +0, +4, +8 (the sector count), +0xC and +0x10, the count of the non-empty sectors
 * (1-based, at +0x18 on), each of their Save (vtable slot 1, with the text stream), the value at +0x14, " 4 ", " 9 ",
 * the 9 values at +0x18 + 4 * i of the group, " 9 ", then 9 lists: each list is the elements of the unsigned shorts between
 * two pointers (begin at +0x10040 + 16 * i, end at +0x10044 + 16 * i; the count is (end - begin) / 2, 0 without a begin).
 * Then a zero character; the text goes out as chunk 0xB4 with its length; the exception mask is restored.
 *
 * The pre-pass writes only the sectors' +8 values. Known deviation: a sector id of 0x4000 or more is not stored (the
 * original writes past the table, on the stack; not reachable with the game's data).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"

#define ECO_SIZE_GLOBAL  GAME_VAR(int, 0x006829A8)     /* the map size (cells per side) */
#define ECO_GRID         ((const uint8_t *)0x0083DC2C)
#define ECO_RECORDS      ((const uint8_t *)0x009040F8)  /* 20-byte link records */

/* 0x4A1E40: the pre-pass. `self` is the manager: [+8] the sector count, [+0x18 ...] the sectors */
static void EcoSectorsPrepare(void *self)
{
    int32_t *m = (int32_t *)self;
    const int size = ECO_SIZE_GLOBAL;
    const int rows = size >> 4;
    static int32_t table[0x4000];
    for (int k = 0; k < 0x4000; k++)
        table[k] = -1;
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < rows; c++) {
            uint32_t id = *(const uint16_t *)(ECO_GRID + r * 0x100 + c * 4);
            while (id != 0) {
                const uint8_t *rec = ECO_RECORDS + 20 * id;
                uint32_t s = *(const uint32_t *)(rec + 4) >> 16;
                if (s > 0 && s < 0x4000 && table[s] < 0) {
                    uint32_t pos = *(const uint32_t *)(rec + 8);
                    table[s] = (int32_t)(int16_t)(pos >> 16) * size + (int32_t)(pos & 0xFFFF);
                }
                id = *(const uint16_t *)(rec + 0xE);
            }
        }
    }
    int count = m[2];
    for (int i = 0; i < count; i++) {
        void *sector = (void *)m[6 + i];
        if (sector != 0)
            *(int32_t *)((char *)sector + 8) = table[1 + i];
    }
}

static void BlockInt(io::stream::COStrStream &s, int v)
{
    s.InsertChar(' ');
    s.InsertInt(s.Stream(), v);
    s.InsertChar(' ');
}

static void BlockUint(io::stream::COStrStream &s, uint32_t v)
{
    s.InsertChar(' ');
    s.InsertUint(s.Stream(), v);
    s.InsertChar(' ');
}

/* 0x4A0140 */
void CC_THISCALL S4R_EcoSectors_Save(void *self, io::CMapFile *f)
{
    EcoSectorsPrepare(self);
    const int *m = (const int *)self;
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct(0x40000);
    BlockUint(s, 3);
    BlockInt(s, m[0]);
    BlockInt(s, m[1]);
    BlockInt(s, m[2]);
    BlockInt(s, m[3]);
    BlockInt(s, m[4]);
    int count = 0;
    for (int i = 1; i <= m[2]; i++) {
        if (m[i + 5] != 0)
            count++;
    }
    BlockInt(s, count);
    for (int i = 1; i <= m[2]; i++) {
        void *sector = (void *)m[i + 5];
        if (sector != 0)
            ((void (CC_THISCALL *)(void *, void *))VFUNC(sector, 1))(sector, s.Stream());
    }
    BlockInt(s, m[0x4005]);
    BlockUint(s, 4);
    BlockUint(s, 9);
    for (int i = 0; i < 9; i++)
        BlockInt(s, m[0x4006 + i]);
    BlockUint(s, 9);
    for (int i = 0; i < 9; i++) {
        const uint16_t *begin = (const uint16_t *)(uintptr_t)m[0x4010 + 4 * i];
        const uint16_t *end = (const uint16_t *)(uintptr_t)m[0x4011 + 4 * i];
        int n = begin == 0 ? 0 : (int)((intptr_t)end - (intptr_t)begin) >> 1;
        BlockInt(s, n);
        for (const uint16_t *p = begin; p != end && n > 0; p++) {
            s.InsertChar(' ');
            s.InsertUshort(s.Stream(), *p);
            s.InsertChar(' ');
        }
    }
    s.PutChar('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    f->WriteChunk(0xB4, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}

