/* game/persistence/CLoadedObjectMap_ReadObject_Sweep12.cpp - 0x40C2D0 and 0x40C2F0 (sweep 12), cdecl, one stack argument (the input
 * stream), plain ret. Both read an id with CLoadedObjectMap::ReadId (0x408BD0, which throws on a failed stream) and return the object
 * of that id: 0x40C2D0 through Get (0x40C310), 0x40C2F0 through Find (0x40C360). Listing: mov eax, [esp+4]; push eax; call 0x408BD0;
 * push eax; call 0x40C310 (or 0x40C360); add esp, 8; ret. */
#include "s4.h"
#include "msvc6.h"
#include "game/persistence/CLoadedObjectMap.hpp"

namespace game {
namespace persistence {

void *CLoadedObjectMap::ReadGetObject(io::stream::TextReader &in)
{
    return Get(ReadId(in));
}

void *CLoadedObjectMap::ReadFindObject(io::stream::TextReader &in)
{
    return Find(ReadId(in));
}

}
}

/* 0x40C2D0 (cdecl; plain ret) */
void *CC_CDECL S4R_CLoadedObjectMap_ReadGetObject(io::stream::TextReader *in)
{
    void *object = game::persistence::CLoadedObjectMap::ReadGetObject(*in);
    S4R_NO_TAIL_JUMP();
    return object;
}

/* 0x40C2F0 (cdecl; plain ret) */
void *CC_CDECL S4R_CLoadedObjectMap_ReadFindObject(io::stream::TextReader *in)
{
    void *object = game::persistence::CLoadedObjectMap::ReadFindObject(*in);
    S4R_NO_TAIL_JUMP();
    return object;
}
