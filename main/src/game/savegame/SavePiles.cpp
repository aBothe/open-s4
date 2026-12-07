/*
 * SavePiles.cpp - the piles chunk of a save game: 0x41AD60 (thiscall: the manager at ECX, the chunk file as the
 * argument). Like the animals chunk (SaveAnimals.cpp) the text is built in an ostrstream: " 1 " then the number of
 * the list's entries with the flag 0x10 (at +0xA), " ", each such entry's Save (its vtable slot 1, with the text
 * stream), a zero character; the text is written as chunk 0xA3 with its length. Then the stream's exception mask
 * is set back to the value it had before (the original's EBX & 7, read at the start), the state is checked again
 * and the stream is destroyed. The shared list is at 0x738A4C with its last index at 0x778A50 (inclusive).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"

#define OBJECT_LIST   ((void **)0x00738A4C)
#define OBJECT_LAST   GAME_VAR(int, 0x00778A50)

/* 0x41AD60 */
void CC_THISCALL S4R_Piles_Save(void *self, io::CMapFile *f)
{
    (void)self;
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    void *r = s.InsertChar(' ');
    r = s.InsertUint(r, 1);
    s.InsertChar(' ');
    unsigned count = 0;
    int last = OBJECT_LAST;
    for (int i = 0; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && *(uint8_t *)((char *)p + 0xA) == 0x10)
            count++;
    }
    r = s.InsertChar(' ');
    r = s.InsertUint(r, count);
    s.InsertChar(' ');
    for (int i = 0; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && *(uint8_t *)((char *)p + 0xA) == 0x10)
            ((void (CC_THISCALL *)(void *, void *))VFUNC(p, 1))(p, s.Stream());
    }
    s.PutChar('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    ORIG_CMapFile_WriteChunk(f, 0xA3, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}
