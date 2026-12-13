/**
 * @file SectorTables.cpp
 * @brief game
 * @details
 *   three loops over the 0x3FFF entries of the table at +0x18 of an object not identified yet (0x4A0920, 0x4A0940, 0x4A0960): each non-NULL entry is passed as this to a helper (0x49CD00, 0x49BF80, 0x49C3F0; still original). Called in a row from 0x4B2905. Checked: Romans 1 seed trace identical; the mission may not reach these loops, so the check is weak.
 */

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