/*
 * SaveSettlers.cpp - the settlers chunk of a save game: 0x454B30 (thiscall: the settlers' manager at ECX, the chunk
 * file as the argument). Chunk 0xA1, text in an ostrstream:
 *   " 1 " then the count of the entries with the flag 0x01 (at +0xA), " ", the Save of each such entry (vtable slot
 *   1, with the text stream), then three tables of 9 * 0x43 ints of the manager (at +0x1C, +0x988 and +0x12F4), each
 *   value written as " <value> ", and a zero character. The text is written with its length. The entries are the
 *   list at 0x738A4C from index 1 to the last index (0x778A50, inclusive). The exception mask is not restored.
 * The settlers' own Save functions are their class's (still original).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"

#define OBJECT_LIST   ((void **)0x00738A4C)
#define OBJECT_LAST   GAME_VAR(int, 0x00778A50)

#define SETTLER_TABLE_INTS  (9 * 0x43)

/* 0x454B30 */
void CC_THISCALL S4R_Settlers_Save(void *self, io::CMapFile *f)
{
    io::stream::COStrStream s;
    s.Construct();
    void *r = s.InsertChar(' ');
    r = s.InsertUint(r, 1);
    s.InsertChar(' ');
    unsigned count = 0;
    int last = OBJECT_LAST;
    for (int i = 1; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && *(uint8_t *)((char *)p + 0xA) == 0x01)
            count++;
    }
    r = s.InsertChar(' ');
    r = s.InsertUint(r, count);
    s.InsertChar(' ');
    for (int i = 1; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && *(uint8_t *)((char *)p + 0xA) == 0x01)
            ((void (CC_THISCALL *)(void *, void *))VFUNC(p, 1))(p, s.Stream());
    }
    static const uint32_t tableOffsets[3] = {0x1C, 0x988, 0x12F4};
    for (int t = 0; t < 3; t++) {
        for (int k = 0; k < SETTLER_TABLE_INTS; k++) {
            s.InsertChar(' ');
            s.InsertInt(s.Stream(), *(int *)((char *)self + tableOffsets[t] + 4 * k));
            s.InsertChar(' ');
        }
    }
    s.PutChar('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    ORIG_CMapFile_WriteChunk(f, 0xA1, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.Destroy();
}
