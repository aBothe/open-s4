/* game/CObjectLists.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_COBJECTLISTS_HPP
#define S4R_COBJECTLISTS_HPP

#include "msvc6.h"

/* CObjectLists.cpp */

/* The per player lists of the game's objects by kind (the object at 0x6E4F80; the name is a guess: the
   class has no RTTI). Entries are object ids; the first one of a player and kind is at
   +0x1C + 4 * (kind + 83 * player). 0x4261D0 (original) counts them.
   The first 0x1C bytes are the block pool of the shared object table (the layout of game::animals::AnimalPool: the block size
   at +0, the free head at +0x10, the debug flag at +0x14). AllocBlock and FreeBlock are the pool's alloc and free, used by
   every object of the table (CBuilding, the walkers). */
namespace game::simulation {
struct CObjectLists {
    static CObjectLists &Instance() { return GAME_VAR(CObjectLists, 0x006E4F80); } /* the object at 0x6E4F80 */
    int FirstObject(int player, int kind); /* 0x426020 (ret 8) */

    /* 0x41EF40 (cdecl, one argument: the size; ret 0): a block of the object pool. A nonzero size larger than the block size
       throws "Sizes mismatch."; an empty free list is refilled (0x5888A0); the block is taken from the head; with the debug
       flag it is marked (0x5888E0) and the marked pointer is returned. */
    static void *AllocBlock(int size);

    /* 0x41EFB0 (cdecl, one argument: the block; ret 0): the object pool's free. With the debug flag the block is checked first
       (0x588910, kept original); the block goes to the head of the free list. */
    static void FreeBlock(void *block);
};
}
int CC_THISCALL S4R_CObjectLists_FirstObject(game::simulation::CObjectLists *self, int player, int kind);
void *CC_CDECL S4R_CObjectLists_AllocBlock(int size);
void CC_CDECL S4R_CObjectLists_FreeBlock(void *block);

#endif
