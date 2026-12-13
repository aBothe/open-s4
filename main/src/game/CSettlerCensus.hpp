/* game/CSettlerCensus.hpp - CSettlerCensus (a guess, no RTTI: the object that counts the settlers of each player and kind; the
   lookup 0x4551D0 runs on it, and its own table is at +0x988). The table holds one count per (player, kind) pair, the index
   kind + player * 0x43; the statistics object gets the same event (CStatistic::CountEvent). */
#ifndef S4R_CSETTLERCENSUS_HPP
#define S4R_CSETTLERCENSUS_HPP

#include "msvc6.h"

namespace game::simulation {

class CSettlerCensus {
public:
    /* 0x455860 (thiscall, two stack arguments: the player and the kind; ret 8): counts one settler of the player and kind in
       the table at +0x988, then the statistics object counts the event (CStatistic::CountEvent) */
    void CountSettler(int player, int kind);
};

}

/* the hook entry (thiscall, the same arguments) */
void CC_THISCALL S4R_CSettlerCensus_CountSettler(game::simulation::CSettlerCensus *self, int player, int kind);

#endif
