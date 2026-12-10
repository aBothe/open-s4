/* CObjectLists.cpp - CObjectLists (CObjectLists.hpp) */
#include "s4.h"
#include "game/CObjectLists.hpp"
using game::simulation::CObjectLists;

/* 0x426020 */
int CObjectLists::FirstObject(int player, int kind)
{
    return *(int *)((char *)this + 0x1C + 4 * (kind + 83 * player));
}

int CC_THISCALL S4R_CObjectLists_FirstObject(CObjectLists *self, int player, int kind) { return self->FirstObject(player, kind); }
