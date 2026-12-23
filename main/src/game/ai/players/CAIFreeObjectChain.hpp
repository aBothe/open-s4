/* game/ai/players/CAIFreeObjectChain.hpp - the object chain walks of AddFreeObjectsToSlotList (CAIPlayerAI.cpp): the first id of a
   player's value and the next id of an id. The chains run through MovingEntity::nextListId (+0x2A, a word) of the objects of the
   shared object list (CObjectList); an id is a candidate when IsFree holds for its object. Rebuilt: 0x508E50, 0x508F00, 0x508EA0 and
   0x508F40, all cdecl with a plain ret. The name is a guess from the caller. Namespace game::ai::players. */
#ifndef S4R_GAME_AI_PLAYERS_CAIFREEOBJECTCHAIN_HPP
#define S4R_GAME_AI_PLAYERS_CAIFREEOBJECTCHAIN_HPP

#include "msvc6.h"

namespace game::simulation {
class ObjectBase;
}

namespace game::ai::players {

class CAIFreeObjectChain {
public:
    /* 0x508E50 (cdecl, two arguments: the player, the value; plain ret): the first id of the chain whose head is the word at
       0x732058 + 2 * (value + 6 * player). FirstMatching walks it; 0 when none. */
    static uint32_t FirstOfPlayerValue(uint32_t player, uint32_t value);
    /* 0x508F00 (cdecl, two arguments: the player, the value; plain ret): the first id of the chain whose head is
       CSettlers::Instance().Lookup(player, value) (0x455720, rebuilt). FirstMatching walks it; 0 when none. */
    static uint32_t FirstOfSettlerLookup(uint32_t player, uint32_t value);
    /* 0x508EA0 and 0x508F40 (cdecl, one argument: the id; plain ret). The two are identical: 0 for an id of 0; otherwise the walk
       starts at the next id of the object of the id (its +0x2A word). */
    static uint32_t NextAfter(uint32_t id);
    /* the free-object test of the walk: bit 25 (0x02000000) is set and bit 15 (Held, 0x8000) is clear. */
    static bool IsFree(const game::simulation::ObjectBase *obj);
    /* the walk from an id: while the id is above 0 (signed), the object of the id is tested with IsFree; the first match gives its
       id, otherwise the next id (+0x2A) is taken. Returns 0 at the end of the chain. */
    static int32_t FirstMatching(int32_t id);
};

}

/* hook entries (the rebuilt code of CAIFreeObjectChain.cpp; cdecl, plain ret) */
uint32_t CC_CDECL S4R_CAIFreeObjectChain_FirstOfPlayerValue(uint32_t player, uint32_t value);   /* 0x508E50 (ret 0) */
uint32_t CC_CDECL S4R_CAIFreeObjectChain_FirstOfSettlerLookup(uint32_t player, uint32_t value); /* 0x508F00 (ret 0) */
uint32_t CC_CDECL S4R_CAIFreeObjectChain_NextAfter(uint32_t id);                                 /* 0x508EA0 and 0x508F40 (ret 0) */

#endif
