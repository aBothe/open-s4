/*
 * SaveMapObjects.cpp - the map objects chunk of a save game: 0x475610 (fastcall in the original: the manager at ECX,
 * the chunk file as the argument; thiscall here). Chunk 0xAA, text in an ostrstream with a count of 0x40100:
 *   " 1 ", the int globals 0x62C978, 0x778A50, 0x778A54 and 0x62C97C, the unsigned globals 0x62C980 and the manager's
 *   +0x10, then 0x20. Then 32 records of the first list (the manager's +4 pointer, 0x30 bytes each): the count at
 *   +0x2C, and the list's elements, a deque of unsigned shorts in blocks of 0x800 (the record's +8 block end, +0xC
 *   current position, +0x10 map slot, +0x1C end). Then " 0x20 " and the same for the second list (+0x18).
 *   A zero character ends the text; the text is written with its length. The exception mask is restored at the end.
 * Only one freeze(true) comes before the chunk (unlike the other writers; the original's assembly shows it).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"

/* the elements of one list (a deque of unsigned shorts) as the record describes them */
static void WriteRecords(io::stream::COStrStream &s, const char *base)
{
    for (int i = 0; i < 0x20; i++) {
        const char *rec = base + i * 0x30;
        uint32_t count = *(const uint32_t *)(rec + 0x2C);
        void *r = s.InsertChar(' ');
        r = s.InsertUint(r, count);
        s.InsertChar(' ');

        uint16_t *cur = *(uint16_t **)(rec + 0x0C);
        uint16_t *blockEnd = *(uint16_t **)(rec + 0x08);
        uint32_t *node = *(uint32_t **)(rec + 0x10);
        uint16_t *end = *(uint16_t **)(rec + 0x1C);
        while (cur != end) {
            s.InsertChar(' ');
            s.InsertUshort(s.Stream(), *cur);
            s.InsertChar(' ');
            cur++;
            if (cur == blockEnd) {
                node++;
                cur = *(uint16_t **)node;
                blockEnd = cur + 0x800;
            }
        }
    }
}

/* one block of the text: a space, the value, a space (each value of the original's chain) */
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

/* 0x475610 */
void CC_THISCALL S4R_MapObjects_Save(void *self, io::CMapFile *f)
{
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct(0x40100);
    BlockUint(s, 1);
    BlockInt(s, GAME_VAR(int, 0x0062C978));
    BlockInt(s, GAME_VAR(int, 0x00778A50));
    BlockInt(s, GAME_VAR(int, 0x00778A54));
    BlockInt(s, GAME_VAR(int, 0x0062C97C));
    BlockUint(s, GAME_VAR(uint32_t, 0x0062C980));
    BlockUint(s, *(uint32_t *)((char *)self + 0x10));
    BlockUint(s, 0x20);
    WriteRecords(s, *(const char *const *)((char *)self + 0x04));
    BlockUint(s, 0x20);
    WriteRecords(s, *(const char *const *)((char *)self + 0x18));
    s.PutChar('\0');
    unsigned length = s.PCount();
    s.Freeze(true);
    ORIG_CMapFile_WriteChunk(f, 0xAA, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}