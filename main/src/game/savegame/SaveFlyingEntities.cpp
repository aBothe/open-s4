/*
 * SaveFlyingEntities.cpp - the flying entities chunk of a save game: 0x46EE00 (thiscall: the manager at ECX, which
 * also holds two tables of 18 ints, the chunk file as the argument). Chunk 0xA8, text in an ostrstream:
 *   " 1 " then the count of the entries with the flag 0x40 (at +0xA), " ", the Save of each such entry (vtable
 *   slot 1, with the text stream), then the 18 ints of the table at +4 and the 18 ints of the table at +0x4C, each
 *   written as " <value> ". The entries are the list at 0x738A4C from index 1 to the last index (0x778A50,
 *   inclusive). There is no zero character and the exception mask is not restored (the original does neither).
 * The flying entities' own Save functions are their class's (still original).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"

#define OBJECT_LIST   ((void **)0x00738A4C)
#define OBJECT_LAST   GAME_VAR(int, 0x00778A50)

/* the entry of the list at index i if it is a flying entity (flag 0x40), else null (0x46F3B0) */
static void *FlyingEntry(int i)
{
    void *p = OBJECT_LIST[i];
    if (p == 0 || *(uint8_t *)((char *)p + 0xA) != 0x40)
        return 0;
    return p;
}

/* 0x46EE00 */
void CC_THISCALL S4R_FlyingEntities_Save(void *self, io::CMapFile *f)
{
    io::stream::COStrStream s;
    s.Construct();
    void *r = s.InsertChar(' ');
    r = s.InsertUint(r, 1);
    s.InsertChar(' ');
    unsigned count = 0;
    int last = OBJECT_LAST;
    for (int i = 1; i <= last; i++) {
        if (FlyingEntry(i) != 0)
            count++;
    }
    r = s.InsertChar(' ');
    r = s.InsertUint(r, count);
    s.InsertChar(' ');
    for (int i = 1; i <= last; i++) {
        void *p = FlyingEntry(i);
        if (p != 0)
            ((void (CC_THISCALL *)(void *, void *))VFUNC(p, 1))(p, s.Stream());
    }
    for (int j = 0; j < 18; j++) {
        s.InsertChar(' ');
        s.InsertInt(s.Stream(), *(int *)((char *)self + 4 + 4 * j));
        s.InsertChar(' ');
    }
    for (int j = 0; j < 18; j++) {
        s.InsertChar(' ');
        s.InsertInt(s.Stream(), *(int *)((char *)self + 0x4C + 4 * j));
        s.InsertChar(' ');
    }
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    ORIG_CMapFile_WriteChunk(f, 0xA8, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.Destroy();
}
