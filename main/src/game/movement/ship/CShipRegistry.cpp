/*
 * game/movement/ship/CShipRegistry.cpp - the small routines of the ship registry (CShipRegistry, see CShipRegistry.hpp):
 * 0x526550 (ClearTable), 0x526570 (ClearFlagB8), 0x526AD0 (ResetWords), 0x526AA0 (Init, cdecl with the ship word array),
 * 0x526C80 (IncCounter, fastcall: returns its argument), 0x526C90 (DecCounter), 0x526CD0 (CleanUp), 0x526CA0 (Begin, cdecl
 * with the ship word array). The globals: 0xA094B8 (flag set by ClearTable, cleared by ClearFlagB8), 0xA094BC (counter),
 * 0xA094C0 (flag set by Begin, cleared by CleanUp), 0xA094C4 (flag set by Init, cleared by ResetWords), 0xA094C8 (the ship
 * word array, set by Init, cleared by ResetWords); the table cleared by ClearTable is the registry table B at 0x9F8CB4.
 */
#include "s4.h"
#include "game/movement/ship/CShipRegistry.hpp"
#include "game/movement/ship/CShipCoastMap.hpp"
#include "game/map/Landscape.hpp"

namespace game {
namespace movement {
namespace ship {

#define REG_FLAG_B8   (*(int *)0x00A094B8)
#define REG_COUNTER   (*(int *)0x00A094BC)
#define REG_FLAG_C0   (*(int *)0x00A094C0)
#define REG_FLAG_C4   (*(int *)0x00A094C4)
#define REG_TABLE_B   ((uint32_t *)0x009F8CB4)

/* 0x526550 (cdecl, no arguments; ret 0): clears the table B (0x4200 dwords) and sets the flag 0xA094B8 */
void CShipRegistry::ClearTable()
{
    memset(REG_TABLE_B, 0, 0x4200 * sizeof(uint32_t));
    REG_FLAG_B8 = 1;
}

/* 0x526570 (cdecl, no arguments; ret 0): clears the flag 0xA094B8 */
void CShipRegistry::ClearFlagB8()
{
    REG_FLAG_B8 = 0;
}

/* 0x526AD0 (cdecl, no arguments; ret 0): clears the flag 0xA094C4 and the word array pointer */
void CShipRegistry::ResetWords()
{
    REG_FLAG_C4 = 0;
    game::map::Landscape::Get().ShipWords() = nullptr;
}

/* 0x526AA0 (cdecl, one argument: the ship word array; ret 0): resets, sets the array, builds the coast map, sets 0xA094C4 */
void CShipRegistry::Init(uint16_t *words)
{
    ResetWords();
    game::map::Landscape::Get().ShipWords() = words;
    CShipCoastMap::Build();
    REG_FLAG_C4 = 1;
}

/* 0x526C80 (fastcall, the argument in ecx; returns it): increments the counter 0xA094BC */
int CShipRegistry::IncCounter(int value)
{
    REG_COUNTER += 1;
    return value;
}

/* 0x526C90 (cdecl, no arguments; ret 0): decrements the counter 0xA094BC */
void CShipRegistry::DecCounter()
{
    REG_COUNTER -= 1;
}

/* 0x526CD0 (cdecl, no arguments; ret 0): when 0xA094C0 is set, clears 0xA094B8, resets the words and clears 0xA094C0 */
void CShipRegistry::CleanUp()
{
    if (REG_FLAG_C0 != 0) {
        ClearFlagB8();
        ResetWords();
        REG_FLAG_C0 = 0;
    }
}

/* 0x526CA0 (cdecl, one argument: the ship word array; ret 0): cleans up, initializes with the array, clears the table, sets 0xA094C0 */
void CShipRegistry::Begin(uint16_t *words)
{
    CleanUp();
    Init(words);
    ClearTable();
    REG_FLAG_C0 = 1;
}

}
}
}

void CC_CDECL S4R_ShipRegistry_ClearTable() { game::movement::ship::CShipRegistry::ClearTable(); }
void CC_CDECL S4R_ShipRegistry_ClearFlagB8() { game::movement::ship::CShipRegistry::ClearFlagB8(); }
void CC_CDECL S4R_ShipRegistry_ResetWords() { game::movement::ship::CShipRegistry::ResetWords(); }
void CC_CDECL S4R_ShipRegistry_Init(uint16_t *words) { game::movement::ship::CShipRegistry::Init(words); }
int CC_FASTCALL S4R_ShipRegistry_IncCounter(int value) { return game::movement::ship::CShipRegistry::IncCounter(value); }
void CC_CDECL S4R_ShipRegistry_DecCounter() { game::movement::ship::CShipRegistry::DecCounter(); }
void CC_CDECL S4R_ShipRegistry_CleanUp() { game::movement::ship::CShipRegistry::CleanUp(); }
void CC_CDECL S4R_ShipRegistry_Begin(uint16_t *words) { game::movement::ship::CShipRegistry::Begin(words); }
