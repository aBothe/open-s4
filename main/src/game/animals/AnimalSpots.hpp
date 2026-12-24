/* game/animals/AnimalSpots.hpp - the map tests of the animal manager (free functions, no class), see s4.h */
#ifndef S4R_ANIMALSPOTS_HPP
#define S4R_ANIMALSPOTS_HPP

#include "msvc6.h"

namespace game {
namespace animals {

/* 0x416110 (stdcall, two arguments): the cell (x, y) has the terrain kind 0x10 (high nibble of its flag byte) */
bool IsCell10(int x, int y);

/* 0x4160A0 (stdcall, two arguments): the cell (x, y) is of the kind 0x10 and one of its twelve neighbours
   (the offsets at 0x66E708) is of that kind too. The neighbours are not range checked (kept as in the original). */
bool HasNeighbourCell10(int x, int y);

/* 0x416310 (stdcall, two arguments): the cell (x, y) and one of its twelve neighbours are open (see AnimalSpots.cpp) */
bool HasOpenNeighbour(int x, int y);

/* 0x416190 (stdcall, two arguments): the cell (x, y) has a terrain of the set 0x10, 0x20, 0x70 and so does a neighbour */
bool HasNeighbourInTerrainSet(int x, int y);

/* 0x50E010 (cdecl, three arguments): the cell (x, y) is of the kind test (see AnimalSpots.cpp) */
bool MatchesCell(int test, int x, int y);

/* 0x4177B0 (stdcall, one argument): the cell index is free for an animal */
bool CellIsFree(int idx);

/* 0x417760 (stdcall, two arguments): the non-zero shorts of three cell records around (x, y) */
int CountCellGroups(int x, int y);

/* 0x40EA80 (stdcall, one argument): the object type id is one of 0xB8 .. 0xBC (what they are is not known) */
bool IsAnimalTypeId(int id);

}
}

/* the hook entries */
bool CC_STDCALL S4R_IsCell10(int x, int y);
bool CC_STDCALL S4R_HasNeighbourCell10(int x, int y);
bool CC_STDCALL S4R_HasOpenNeighbour(int x, int y);        /* 0x416310 (stdcall, ret 8) */
bool CC_STDCALL S4R_HasNeighbourInTerrainSet(int x, int y); /* 0x416190 (stdcall, ret 8) */
bool CC_STDCALL S4R_IsAnimalTypeId(int id);
uint8_t CC_CDECL S4R_MatchesCell(int test, int x, int y);
bool CC_STDCALL S4R_CellIsFree(int idx);
int CC_STDCALL S4R_CountCellGroups(int x, int y);

#endif
