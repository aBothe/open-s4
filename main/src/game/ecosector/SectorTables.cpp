/*
 * SectorTables.cpp - the loops over the 0x3FFF entries of the table at +0x18 of the object (the owner is not identified
 * yet): every entry that is not NULL is passed (as this) to one helper. The helpers are still original.
 */
#include "s4.h"
#include "game/ecosector/SectorTables.hpp"

namespace game::ecosector {

/* the loop shared by the three functions below */
static void EachEntry(void *self, void (CC_THISCALL *fn)(void *))
{
    void **p = (void **)((char *)self + 0x18);
    for (int i = 0; i < 0x3FFF; i++, p++)
        if (*p)
            fn(*p);
}

/* 0x4a0920: the helper at 0x49cd00 */
void CC_THISCALL S4R_SectorTable_0x4a0920(void *self)
{
    EachEntry(self, (void (CC_THISCALL *)(void *))0x0049CD00);
}

/* 0x4a0940: the helper at 0x49bf80 */
void CC_THISCALL S4R_SectorTable_0x4a0940(void *self)
{
    EachEntry(self, (void (CC_THISCALL *)(void *))0x0049BF80);
}

/* 0x4a0960: the helper at 0x49c3f0 */
void CC_THISCALL S4R_SectorTable_0x4a0960(void *self)
{
    EachEntry(self, (void (CC_THISCALL *)(void *))0x0049C3F0);
}

}