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

    /* 0x455740 (thiscall, one stack argument: the settler; ret 4): places the settler in the census: its flags get bit 30 and
       lose bit 6, the id goes into the census list of its (kind, word) index (the table at +0x1C), the index's count in the
       second table at +0x12F4 is raised, the settler's own word at +0x28 is cleared and its word at +0x2A takes the old id
       of the list; the old object of that id gets the settler's id at +0x28 when it is a kind-1 object. */
    void PlaceSettler(void *settler);

    /* 0x455E70 (stdcall, the player and the settler index as stack arguments; ret 8; returns the role object or null):
       the role of the settler index of the player (CSettlerCensus_Role.cpp) */
    static void *CreateRole(int player, int index);
};

}

/* the hook entry (thiscall, the same arguments) */
void CC_THISCALL S4R_CSettlerCensus_CountSettler(game::simulation::CSettlerCensus *self, int player, int kind);
void CC_THISCALL S4R_CSettlerCensus_PlaceSettler(game::simulation::CSettlerCensus *self, void *settler);
void *CC_STDCALL S4R_CSettlerCensus_CreateRole(int player, int index);

#endif
