/**
 * @file CWorldManager.cpp
 * @brief CWorldManager (global namespace): the release of the world's global buffers, the destructor body and the deleting
 *        destructor.
 */

/*
 * CWorldManager.cpp - the release function (0x4018E0) frees nine global buffers in a chain: each step reads one global,
 * zeroes the next one in the chain, and frees the value it read. The last step releases the object at 0x681CEC through slot 2
 * of its vtable with flag 1, then clears that global.
 */
#include "s4.h"
#include "CWorldManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"

/* the game's vtable of CWorldManager (its slot 0 is the deleting destructor) */
#define VTBL_CWorldManager ((const void *)0x005C1A54)
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* one step of the chain: read the global at read_addr, zero the global at zero_addr, free the value read (when set) */
#define CWORLD_RELEASE_STEP(read_addr, zero_addr)              \
    do {                                                        \
        void *p_ = GAME_VAR(void *, (read_addr));               \
        GAME_VAR(void *, (zero_addr)) = NULL;                   \
        if (p_)                                                 \
            OPERATOR_DELETE(p_);                                \
    } while (0)

void CWorldManager::ReleaseGlobals()
{
    /* the first step zeroes two globals before it frees */
    void *p = game::map::Landscape::Get().TileIds();
    game::map::Landscape::SizeGlobal() = 0;
    game::movement::WalkTables::CellLimit() = 0;
    if (p)
        OPERATOR_DELETE(p);

    CWORLD_RELEASE_STEP(0x0068299C, 0x00681DFC);
    CWORLD_RELEASE_STEP(0x006829A0, 0x0068299C);
    CWORLD_RELEASE_STEP(0x00681CF0, 0x006829A0);
    CWORLD_RELEASE_STEP(0x00681E08, 0x00681CF0);
    CWORLD_RELEASE_STEP(0x006829A4, 0x00681E08);
    CWORLD_RELEASE_STEP(0x00681E0C, 0x006829A4);
    CWORLD_RELEASE_STEP(0x00681E04, 0x00681E0C);
    CWORLD_RELEASE_STEP(0x00681E50, 0x00681E04);

    /* the last step: the object at 0x681CEC is released through slot 2 with flag 1 (its vtable's deleting-destructor slot) */
    void *obj = GAME_VAR(void *, 0x00681CEC);
    GAME_VAR(void *, 0x00681E50) = NULL;
    if (obj) {
        ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 2))(obj, 1);
        GAME_VAR(void *, 0x00681CEC) = NULL;
    }
}

void CWorldManager::DtorBody()
{
    *reinterpret_cast<const void **>(this) = VTBL_CWorldManager;
    ReleaseGlobals();
}

void *CWorldManager::DeletingDestructor(uint8_t flags)
{
    DtorBody();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

void *CC_THISCALL S4R_CWorldManager_DeletingDestructor(CWorldManager *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}

void CC_CDECL S4R_CWorldManager_ReleaseGlobals(void)
{
    CWorldManager::ReleaseGlobals();
    S4R_NO_TAIL_JUMP();
}

/* the nine helpers 0x4011B0..0x401530: each is `mov dword [global], 0; ret` (the global is the one named in the header) */
void CWorldManager::ZeroGlobal(uintptr_t addr)
{
    GAME_VAR(uint32_t, addr) = 0;
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_4011B0(void)
{
    CWorldManager::ZeroGlobal(0x00681DFC);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401220(void)
{
    CWorldManager::ZeroGlobal(0x0068299C);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401290(void)
{
    CWorldManager::ZeroGlobal(0x006829A0);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401300(void)
{
    CWorldManager::ZeroGlobal(0x00681CF0);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401370(void)
{
    CWorldManager::ZeroGlobal(0x00681E08);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_4013E0(void)
{
    CWorldManager::ZeroGlobal(0x006829A4);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401450(void)
{
    CWorldManager::ZeroGlobal(0x00681E0C);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_4014C0(void)
{
    CWorldManager::ZeroGlobal(0x00681E04);
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401530(void)
{
    CWorldManager::ZeroGlobal(0x00681E50);
    S4R_NO_TAIL_JUMP();
}
