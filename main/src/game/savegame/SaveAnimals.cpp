/*
 * SaveAnimals.cpp - the animals chunk of a save game: 0x414EA0 (thiscall: the animal list's manager at ECX, the
 * chunk file as the argument). The text of the chunk is built in an ostrstream (io/stream/COStrStream.hpp):
 *   " 1 " then the number of animals of the kind with the flag 0x80 (at +0xA of the object) between " ", then
 *   each such animal's Save (its vtable slot 1, the text stream as argument), a zero character, and the text
 *   is written as chunk 0xA5 with its length (the stream's put position minus its start).
 * The animals' own Save functions are the animal class's (still original). The list is at 0x738A4C with its last
 * index at 0x778A50 (inclusive).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"

#define ANIMAL_LIST   ((void **)0x00738A4C)
#define ANIMAL_LAST   GAME_VAR(int, 0x00778A50)

/* 0x414EA0 */
void CC_THISCALL S4R_Animals_Save(void *self, io::CMapFile *f)
{
    (void)self;
    io::stream::COStrStream s;
    s.Construct();
    void *r = s.InsertChar(' ');
    r = s.InsertUint(r, 1);
    s.InsertChar(' ');
    /* the animals with the flag 0x80 */
    unsigned count = 0;
    int last = ANIMAL_LAST;
    for (int i = 0; i <= last; i++) {
        void *a = ANIMAL_LIST[i];
        if (a != 0 && *(uint8_t *)((char *)a + 0xA) == 0x80)
            count++;
    }
    r = s.InsertChar(' ');
    r = s.InsertUint(r, count);
    s.InsertChar(' ');
    for (int i = 0; i <= last; i++) {
        void *a = ANIMAL_LIST[i];
        if (a != 0 && *(uint8_t *)((char *)a + 0xA) == 0x80)
            ((void (CC_THISCALL *)(void *, void *))VFUNC(a, 1))(a, s.Stream());
    }
    s.PutChar('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    ORIG_CMapFile_WriteChunk(f, 0xA5, 0, length, s.Str(), 0);
    s.Freeze(false);
    s.Destroy();
}
