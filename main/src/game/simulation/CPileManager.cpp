/**
 * @file CPileManager.cpp
 * @brief CPileManager (namespace game::simulation; the object at 0x68CF60, a guess from the source name PileMgr.cpp; its first part is the pile pool, the creation counter at +0x18), PileRoleOwner (the owned role pair, a guess), the free function game::roles::piles::CreatePileRole
 * @details
 *   `src/game/simulation/CPileManager.cpp` (with `CPileManager.hpp`, `PileRoleOwner.hpp/.cpp`, `game/roles/piles/PileRoleFactory.hpp/.cpp`)
 *   the creation 0x41B1D0 (nine arguments, ret 0x24: the counter with its cap 0x4E20, the role factory 0x41B2D0, CObjectList::AllocId 0x475F50, the pool block 0x41A080 (CPile::AllocBlock, in CPile.cpp, the twin of FreeBlock), the ownership move 0x41BA20, the constructor 0x419AD0, the owned role's slot 19 only when no pile took it); the role factory 0x41B2D0 (six kinds, the internal error with int3 for any other kind). Not reproduced: the EH frames of 0x41B1D0 (handler 0x5B2063) and 0x41B2D0 (handler 0x5B207B), so an exception does not free the owned role. Still original: the load factory 0x41B4D0 (CPile.cpp), the 19 direct callers of 0x41B1D0 (in other subsystems, they call it at the fixed address). Boundary: operator new 0x5B0242 (game_new), _CxxThrowException 0x5B0280, the BBSupportDbgReport import (0x5C1054), RefillPool 0x5888A0 and MarkBlock 0x5888E0 (rebuilt with the animals). Checked: checkrets (0 mismatches), the build; the game was not run.
 */

/*
 * CPileManager.cpp - the creation of a pile, 0x41B1D0 (CPileManager.hpp), and its hook entry.
 */
#include "s4.h"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/PileRoleOwner.hpp"
#include "game/roles/IPileRole.hpp"
#include "game/roles/piles/PileRoleFactory.hpp"
#include "game/simulation/CMapObjectMgr.hpp"
#include "util/BlockPool.hpp"

namespace game::simulation {

/* the most piles the creation counter allows (0x4E20; the counter at +0x18 is not decremented by the creation) */
static const int kPileCreationCap = 0x4E20;
/* the size of the pile block the pool gives (the CPile record) */
static const int kPileBlockSize = 0x80;

/* 0x41B1D0 (thiscall, nine arguments; ret 0x24): see CPileManager.hpp. The order of the original is kept: the counter, the role
   factory, the object id, the pool block, the ownership move, the constructor, then the owned role's slot 19 (only when the
   owned flag is still set, that is when no pile took the role). */
int CPileManager::Create(int x, int y, uint8_t pileKind, int amount, unsigned roleKind, uint8_t byte4A, uint8_t byte49,
                         uint16_t word4C, uint16_t word4E)
{
    /* the cap: a signed compare (jge) in the original; the counter is only raised below the cap */
    if (creations >= kPileCreationCap)
        return 0;
    creations++;

    /* the role of the kind; its pair owns it when the factory made one (NULL gives an unowned pair) */
    PileRoleOwner ownedRole;
    ownedRole.role = game::roles::piles::CreatePileRole(roleKind);
    ownedRole.owned = ownedRole.role != nullptr ? 1 : 0;

    int id = CObjectList::Instance().AllocId();
    /* bug of the original kept: the id is not checked; AllocId returns -1 when no id is free, and the pile is then made
       with that id anyway. The id of a pile that is not made (no block below) is returned and never released. */
    void *block = CPile::AllocBlock(kPileBlockSize);
    if (block != nullptr) {
        /* the pair handed to the constructor takes the ownership: the source's flag is cleared, so the slot 19 below does not
           run for a role that the pile now owns */
        PileRoleOwner moved;
        moved.MoveFrom(&ownedRole);
        static_cast<CPile *>(block)->Construct(x, y, pileKind, amount, moved.owned, moved.role, id, byte4A, byte49, word4C,
                                               word4E);
    }
    /* the owned role is freed through its slot 19 with 1 when no pile took it */
    if (ownedRole.owned != 0 && ownedRole.role != nullptr)
        ownedRole.role->CallScalarDeleting(1);
    return id;
}

/* 0x41B1C0 (thiscall, no argument; plain ret): the creation counter (+0x18) is set to 0. */
void CPileManager::ClearCreations()
{
    creations = 0;
}

/* 0x41AD20 (thiscall, no arguments; ret 0; returns this): the constructor, see the header. */
CPileManager *CPileManager::Construct()
{
    reinterpret_cast<util::BlockPool *>(this)->Init(0x80, 0x20, 0);
    creations = 0;
    field1C = 0;
    return this;
}

/* 0x41B620 (thiscall in the original, but ecx is never read; one stack argument: the id; ret 4): the pile pool's stub. Nothing
   happens; the argument is unused. */
void CPileManager::IgnoreId(uint32_t id)
{
    (void)id;
}

/* 0x41B5E0 (thiscall, one argument: the id; ret 4). The code at 0x41B600 is byte for byte the same (it has no direct caller that
   the tools find). A zero id returns 0 without touching the counter. Otherwise the counter goes down by one, then
   CMapObjectMgr::Kill (0x476070, thiscall, ecx = the pointer at 0xA32A2C, arguments id then 0) runs; the eax it leaves is the
   result (the original reads it through the ret 4 of this function). */
uint32_t CPileManager::KillPile(uint32_t id)
{
    if (id == 0)
        return 0;
    --creations;
    return game::simulation::CMapObjectMgr::Current()->Kill(id, 0);
}

}

/* the hook entry */
int CC_THISCALL S4R_CPileManager_Create(game::simulation::CPileManager *self, int x, int y, uint8_t pileKind, int amount,
                                        unsigned roleKind, uint8_t byte4A, uint8_t byte49, uint16_t word4C, uint16_t word4E)
{
    return self->Create(x, y, pileKind, amount, roleKind, byte4A, byte49, word4C, word4E);
}

void CC_THISCALL S4R_CPileManager_ClearCreations(game::simulation::CPileManager *self)
{
    self->ClearCreations();
    S4R_NO_TAIL_JUMP();
}

/* 0x41AD20 (thiscall, no arguments; ret 0; returns self) */
game::simulation::CPileManager *CC_THISCALL S4R_CPileManager_Construct(game::simulation::CPileManager *self)
{
    return self->Construct();
}

void CC_STDCALL S4R_CPileManager_IgnoreId_41B620(uint32_t id)
{
    game::simulation::CPileManager::IgnoreId(id);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_CPileManager_KillPile(game::simulation::CPileManager *self, uint32_t id)
{
    return self->KillPile(id);
}

uint32_t CC_THISCALL S4R_CPileManager_KillPile_41B600(game::simulation::CPileManager *self, uint32_t id)
{
    return self->KillPile(id);
}
