/* game/CStatistic_Count.cpp - CStatistic::CountEvent (0x4B9020): one counted event of a player and a kind. */
#include "msvc6.h"
#include "game/CStatistic.hpp"

namespace game::simulation {

#define STAT_KIND_CLASS  ((uint8_t *)0x0072E0B4)   /* the class of each kind (a byte per kind) */

/* 0x4B9020 (thiscall, two stack arguments; ret 8) */
void CStatistic::CountEvent(int player, int kind)
{
    /* the count of the pair (player, kind): index = kind + player * 0x44A, the table at +4 */
    int index = kind + player * 0x44A;
    *(int *)((char *)this + 4 + index * 4) += 1;

    /* the player's block (stride 0x1128): its total at +0x110 */
    char *block = (char *)this + player * 0x1128;
    *(int *)(block + 0x110) += 1;

    switch (STAT_KIND_CLASS[kind]) {
    case 0:
        *(int *)(block + 0x224) += 1;
        return;
    case 1:
    case 6:
    case 7:
    case 0xE:
        break;
    default:
        *(int *)(block + 0x228) += 1;
        break;
    }
}

}

void CC_THISCALL S4R_CStatistic_CountEvent(game::simulation::CStatistic *self, int player, int kind)
{
    self->CountEvent(player, kind);
}
