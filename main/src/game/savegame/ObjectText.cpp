/*
 * ObjectText.cpp - the text chunks of the objects of the shared list at 0x738A4C (last index at 0x778A50,
 * inclusive): the animals (0x414EA0, chunk 0xA5, flag 0x80), the piles (0x41AD60, chunk 0xA3, flag 0x10) and
 * the vehicles (0x46B7A0, chunk 0xA6, flags 0x02 and 0x04). The text is built in an ostrstream:
 * " 1 " then the count of the matching objects, " ", each matching object's Save (its vtable slot 1, with the
 * text stream), a zero character; the text is written with its length (the stream's put position minus the start).
 * The animals' writer has no mask restore; the piles' and the vehicles' do (see restoreMask).
 */
#include "s4.h"
#include "io/CMapFile.hpp"
#include "io/stream/COStrStream.hpp"
#include "game/savegame/ObjectText.hpp"

#define OBJECT_LIST   ((void **)0x00738A4C)
#define OBJECT_LAST   GAME_VAR(int, 0x00778A50)

namespace game {
namespace savegame {

void WriteObjectText(io::CMapFile *f, unsigned chunk, bool (*match)(uint8_t flag), bool restoreMask)
{
    io::stream::COStrStream s;
    uint32_t oldMask = s.Construct();
    void *r = s.InsertChar(' ');
    r = s.InsertUint(r, 1);
    s.InsertChar(' ');
    unsigned count = 0;
    int last = OBJECT_LAST;
    for (int i = 0; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && match(*(uint8_t *)((char *)p + 0xA)))
            count++;
    }
    r = s.InsertChar(' ');
    r = s.InsertUint(r, count);
    s.InsertChar(' ');
    for (int i = 0; i <= last; i++) {
        void *p = OBJECT_LIST[i];
        if (p != 0 && match(*(uint8_t *)((char *)p + 0xA)))
            ((void (CC_THISCALL *)(void *, void *))VFUNC(p, 1))(p, s.Stream());
    }
    s.PutChar('\0');
    s.Freeze(true);
    unsigned length = s.PCount();
    s.Freeze(true);
    ORIG_CMapFile_WriteChunk(f, chunk, 0, length, s.Str(), 0);
    s.Freeze(false);
    if (restoreMask)
        s.RestoreMask(oldMask);
    s.Destroy();
}

}
}
