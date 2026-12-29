/* game/movement/ship/CShipRegistry.hpp - the small routines of the ship registry (see CShipRegistry.cpp) */
#ifndef S4R_GAME_MOVEMENT_SHIP_CSHIPREGISTRY_HPP
#define S4R_GAME_MOVEMENT_SHIP_CSHIPREGISTRY_HPP

#include "game/movement/ship/ShipBucketTable.hpp"
#include "msvc6.h"

namespace game {
namespace movement {
namespace ship {

class CShipRegistry {
public:
    /* 0x526550 (cdecl; ret 0): clears the table B at 0x9F8CB4 and sets the flag 0xA094B8 */
    static void ClearTable();
    /* 0x526570 (cdecl; ret 0): clears the flag 0xA094B8 */
    static void ClearFlagB8();
    /* 0x526AD0 (cdecl; ret 0): clears the flag 0xA094C4 and the word array pointer 0xA094C8 */
    static void ResetWords();
    /* 0x526AA0 (cdecl, one argument; ret 0): resets, sets the word array, builds the coast map, sets 0xA094C4 */
    static void Init(uint16_t *words);
    /* 0x526C80 (fastcall, the argument in ecx; returns it): increments the counter 0xA094BC */
    static int IncCounter(int value);
    /* 0x526C90 (cdecl; ret 0): decrements the counter 0xA094BC */
    static void DecCounter();
    /* 0x526CD0 (cdecl; ret 0): when 0xA094C0 is set: clears 0xA094B8, resets the words, clears 0xA094C0 */
    static void CleanUp();
    /* 0x526CA0 (cdecl, one argument; ret 0): CleanUp, Init with the array, ClearTable, sets 0xA094C0 */
    static void Begin(uint16_t *words);

private:
    /* the table B at 0x9F8CB4 (0x4200 dwords, cleared by ClearTable) */
    static uint32_t *TableB() { return reinterpret_cast<uint32_t *>(&ShipBucketTable::Instance()); }
    /* the flag at 0xA094B8: set by ClearTable, cleared by ClearFlagB8 */
    static int &FlagB8() { static int value{}; return value; }
    /* the counter at 0xA094BC: IncCounter and DecCounter */
    static int &Counter() { static int value{}; return value; }
    /* the flag at 0xA094C0: set by Begin, cleared by CleanUp */
    static int &FlagC0() { static int value{}; return value; }
    /* the flag at 0xA094C4: set by Init, cleared by ResetWords */
    static int &FlagC4() { static int value{}; return value; }
};

}
}
}

void CC_CDECL S4R_ShipRegistry_ClearTable();
void CC_CDECL S4R_ShipRegistry_ClearFlagB8();
void CC_CDECL S4R_ShipRegistry_ResetWords();
void CC_CDECL S4R_ShipRegistry_Init(uint16_t *words);
int CC_FASTCALL S4R_ShipRegistry_IncCounter(int value);
void CC_CDECL S4R_ShipRegistry_DecCounter();
void CC_CDECL S4R_ShipRegistry_CleanUp();
void CC_CDECL S4R_ShipRegistry_Begin(uint16_t *words);

#endif
