/* CMapObject.cpp - CMapObject (CMapObject.hpp) */
#include "s4.h"

#define g_objects ((char **)0x00738A4C) /* object table, index = object id */
#define g_mapSize GAME_VAR(int, 0x006829A8)

/* the object of an id if it is a valid one (type byte at +0xA is 1), else NULL */
CMapObject *CMapObject::Valid(unsigned id)
{
    char *o = g_objects[id];
    return (CMapObject *)((o && o[0xA] == 1) ? o : NULL);
}

/* 0x472930 */
unsigned CMapObject::CellIndex()
{
    int pos = *(int *)((char *)this + 0x18);
    return (unsigned)((pos >> 16) * g_mapSize + (pos & 0xFFFF));
}

unsigned CC_THISCALL S4R_CMapObject_CellIndex(CMapObject *self) { return self->CellIndex(); }
