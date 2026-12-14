/* game/CBuildingLists.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CBUILDINGLISTS_HPP
#define S4R_CBUILDINGLISTS_HPP

#include "msvc6.h"

/* CBuildingLists.cpp */

/* The buildings of each player, listed by building type (the object at 0x6E4F80; the name is ours: the class has no
   RTTI). Entries are object ids; the first building of a player and type is at +0x1C + 4 * (type + 83 * player), and
   the next one is CBuilding::nextInList. 0x4261D0 (original) counts them. The savegame writes this object as
   "BUILDINGS".
   The first 0x1C bytes are the block pool of the building objects (the layout of game::animals::AnimalPool: the block size
   at +0, the free head at +0x10, the debug flag at +0x14). AllocBlock and FreeBlock are the pool's alloc and free. */
namespace game::simulation {
struct CBuildingLists {
    static CBuildingLists &Instance() { return GAME_VAR(CBuildingLists, 0x006E4F80); } /* the object at 0x6E4F80 */
    int FirstObject(int player, int kind); /* 0x426020 (ret 8) */

    /* 0x41EF40 (cdecl, one argument: the size; ret 0): a block of the building pool. A nonzero size larger than the block size
       throws "Sizes mismatch."; an empty free list is refilled (0x5888A0); the block is taken from the head; with the debug
       flag it is marked (0x5888E0) and the marked pointer is returned. */
    static void *AllocBlock(int size);

    /* 0x41EFB0 (cdecl, one argument: the block; ret 0): the building pool's free. With the debug flag the block is checked first
       (0x588910, kept original); the block goes to the head of the free list. */
    static void FreeBlock(void *block);
};
}
int CC_THISCALL S4R_CBuildingLists_FirstObject(game::simulation::CBuildingLists *self, int player, int kind);
void *CC_CDECL S4R_CBuildingLists_AllocBlock(int size);
void CC_CDECL S4R_CBuildingLists_FreeBlock(void *block);

#endif
