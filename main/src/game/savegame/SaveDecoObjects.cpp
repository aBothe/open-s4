/*
 * SaveDecoObjects.cpp - the deco objects chunk of a save game: 0x40E120 (thiscall: the deco manager at ECX, the
 * chunk file as the argument). Its text (chunk 0xA4) is built in an ostrstream, like the animals, piles and
 * vehicles (ObjectText.cpp), but it differs in its header and per entry:
 *   " 1 " then the manager's flag at +0x1C (as a bool), " ", " ", the number of entries with the flag 0x20 (at +0xA),
 *   " ", then for each such entry: " ", its byte at +0x44 (as a bool), " ", and its Save (vtable slot 1, with the
 *   text stream). A zero character ends the text, which is written with its length. The exception mask is restored
 *   at the end (the original's EBX & 7, read at the start). The deco objects' own Save functions are the deco
 *   class's (still original).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"

#define OBJECT_LIST   ((void **)0x00738A4C)
#define OBJECT_LAST   GAME_VAR(int, 0x00778A50)

/* 0x40E120 */
void CC_THISCALL S4R_DecoObjects_Save(void *self, io::CMapFile *f)
{
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    void *r = s.InsertChar(' ');
    r = s.InsertUint(r, 1);
    s.InsertChar(' ');
    s.InsertChar(' ');
    s.InsertBool(s.Stream(), *(uint8_t *)((char *)self + 0x1C));
    s.InsertChar(' ');
    unsigned count = 0;
    int last = OBJECT_LAST;
    for (int i = 0; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && *(uint8_t *)((char *)p + 0xA) == 0x20)
            count++;
    }
    s.InsertChar(' ');
    r = s.InsertUint(r, count);
    s.InsertChar(' ');
    for (int i = 0; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && *(uint8_t *)((char *)p + 0xA) == 0x20) {
            s.InsertChar(' ');
            s.InsertBool(s.Stream(), *(uint8_t *)((char *)p + 0x44));
            s.InsertChar(' ');
            ((void (CC_THISCALL *)(void *, void *))VFUNC(p, 1))(p, s.Stream());
        }
    }
    s.PutChar('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    ORIG_CMapFile_WriteChunk(f, 0xA4, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.RestoreMask(oldMask);
    s.Destroy();
}
