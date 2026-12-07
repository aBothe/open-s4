/*
 * SaveBuildings.cpp - the buildings chunks of a save game: 0x423F30 (fastcall in the original: the buildings'
 * manager at ECX, the chunk file as the argument, one stack argument: thiscall here). Two chunks:
 *  - 0xA2, text in an ostrstream: " 2 " then the manager's tables as text: 9 groups of (a value at +0x472D0, a value
 *    at +0x472AC, 20 values at +0x46FDC), one value at +0x18, 9 * 0x53 unsigned values at +0x1C, 9 * 0x53 pairs of
 *    unsigned values at +0x2F2 (in dwords), 9 * 0x53 ints at +0x2320; then the count of the entries with the flag 8
 *    or 10 (at +0xA), and the Save of each such entry, and a zero character. Every value is written as " <value> ".
 *  - 0xB6, binary: 0x44112 bytes made of 0x3443 (a word), the 0x400 bytes at +0x467DB, the 0x400 bytes at +0x46BDB, the
 *    0x4390C bytes at +0x2ECD, a word from +0x467D9, and the word 0x5115 at its end.
 * The text's exception mask is restored before the binary chunk. The entries are the list at 0x738A4C from index 0
 * to the last index (0x778A50, inclusive; the same bound in the save loop, as the original's assembly shows).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"

#define OBJECT_LIST   ((void **)0x00738A4C)
#define OBJECT_LAST   GAME_VAR(int, 0x00778A50)

static void CopyBytes(void *dst, const void *src, unsigned n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (unsigned i = 0; i < n; i++)
        d[i] = s[i];
}

/* 0x423F30 */
void CC_THISCALL S4R_Buildings_Save(void *self, io::CMapFile *f)
{
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    char *m = (char *)self;
    void *r = s.InsertChar(' ');
    r = s.InsertUint(r, 2);
    s.InsertChar(' ');
    for (int i = 0; i < 9; i++) {
        s.InsertChar(' ');
        s.InsertInt(s.Stream(), *(int *)(m + 0x472D0 + 4 * i));
        s.InsertChar(' ');
        s.InsertChar(' ');
        s.InsertInt(s.Stream(), *(int *)(m + 0x472AC + 4 * i));
        s.InsertChar(' ');
        for (int k = 0; k < 0x14; k++) {
            s.InsertChar(' ');
            s.InsertInt(s.Stream(), *(int *)(m + 0x46FDC + (k + i * 0x14) * 4));
            s.InsertChar(' ');
        }
    }
    s.InsertChar(' ');
    s.InsertInt(s.Stream(), *(int *)(m + 0x18));
    s.InsertChar(' ');
    for (int i = 0; i < 9; i++) {
        for (int k = 0; k < 0x53; k++) {
            s.InsertChar(' ');
            s.InsertUint(s.Stream(), *(uint32_t *)(m + 0x1C + (k + i * 0x53) * 4));
            s.InsertChar(' ');
        }
    }
    for (int i = 0; i < 9; i++) {
        for (int k = 0; k < 0x53; k++) {
            for (int j = 0; j < 2; j++) {
                s.InsertChar(' ');
                s.InsertUint(s.Stream(), *(uint32_t *)(m + (j + 0x2F2 + (k + i * 0x53) * 2) * 4));
                s.InsertChar(' ');
            }
        }
    }
    for (int i = 0; i < 9; i++) {
        for (int k = 0; k < 0x53; k++) {
            s.InsertChar(' ');
            s.InsertInt(s.Stream(), *(int *)(m + 0x2320 + (k + i * 0x53) * 4));
            s.InsertChar(' ');
        }
    }
    unsigned count = 0;
    int last = OBJECT_LAST;
    for (int i = 0; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && (*(uint8_t *)((char *)p + 0xA) == 8 || *(uint8_t *)((char *)p + 0xA) == 0xA))
            count++;
    }
    s.InsertChar(' ');
    r = s.InsertUint(r, count);
    s.InsertChar(' ');
    for (int i = 0; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && (*(uint8_t *)((char *)p + 0xA) == 8 || *(uint8_t *)((char *)p + 0xA) == 0xA))
            ((void (CC_THISCALL *)(void *, void *))VFUNC(p, 1))(p, s.Stream());
    }
    s.PutChar('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    ORIG_CMapFile_WriteChunk(f, 0xA2, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);

    /* the binary chunk 0xB6 (0x44112 bytes, see the comment above) */
    const unsigned size = 0x44112;
    uint8_t *buf = (uint8_t *)game_new(size);
    *(uint16_t *)(buf + 0) = 0x3443;
    CopyBytes(buf + 0x002, m + 0x467DB, 0x400);
    CopyBytes(buf + 0x402, m + 0x46BDB, 0x400);
    CopyBytes(buf + 0x802, m + 0x2ECD, 0x10E43 * 4);
    *(uint16_t *)(buf + 0x4410E) = *(const uint16_t *)(m + 0x467D9);
    *(uint16_t *)(buf + 0x44110) = 0x5115;
    ORIG_CMapFile_WriteChunk(f, 0xB6, 0, size, buf, 0);
    game_delete(buf);
    s.Destroy();
}
