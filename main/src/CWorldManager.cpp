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
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "CWorldManager.hpp"
#include "game/map/Landscape.hpp"
#include "game/movement/WalkTables.hpp"
#include "util/TSparseMapU8.hpp"

/* the game's vtable of CWorldManager (its slot 0 is the deleting destructor) */
#define VTBL_CWorldManager ((const void *)EXE_ADDRESS(0x005C1A54))
/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* one step of the chain: read the pointer global, zero the global that follows it in the chain, free the value read (when set).
   The read happens before the zeroing, as in the original. */
template <typename T, typename U>
static void ReleaseStep(T *&read, U *&zero)
{
    T *p = read;
    zero = nullptr;
    if (p)
        OPERATOR_DELETE(p);
}

void CWorldManager::ReleaseGlobals()
{
    /* the first step zeroes two globals before it frees */
    void *p = game::map::Landscape::Get().TileIds();
    game::map::Landscape::SizeGlobal() = 0;
    game::movement::WalkTables::CellLimit() = 0;
    if (p)
        OPERATOR_DELETE(p);

    game::map::Landscape land = game::map::Landscape::Get();
    ReleaseStep(land.PassWords(), land.TileIds());
    ReleaseStep(land.Cells(), land.PassWords());
    ReleaseStep(land.CellFlags(), land.Cells());
    ReleaseStep(land.CellWords(), land.CellFlags());
    ReleaseStep(land.ObjectStore(), land.CellWords());
    ReleaseStep(land.LevelBytes(), land.ObjectStore());
    ReleaseStep(land.StepFlags(), land.LevelBytes());
    ReleaseStep(CWorldManager::ChainTail(), land.StepFlags());

    /* the last step: the icon layer object is released through slot 2 with flag 1 (its vtable's deleting-destructor slot) */
    util::TSparseMapU8 *obj = util::TSparseMapU8::IconLayer();
    CWorldManager::ChainTail() = NULL;
    if (obj) {
        obj->CallScalarDeleting(1);
        util::TSparseMapU8::IconLayer() = NULL;
    }
}

void CWorldManager::Construct()
{
    *reinterpret_cast<const void **>(this) = VTBL_CWorldManager;
    game::map::Landscape::SizeGlobal() = 0;
    game::movement::WalkTables::CellLimit() = 0;
    util::TSparseMapU8::IconLayer() = nullptr;
}

CWorldManager *CC_THISCALL S4R_CWorldManager_Construct(CWorldManager *self)
{
    self->Construct();
    S4R_NO_TAIL_JUMP();
    return self; /* the original leaves this in eax */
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
void CC_CDECL S4R_CWorldManager_ZeroGlobal_4011B0(void)
{
    game::map::Landscape::Get().TileIds() = nullptr;
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401220(void)
{
    game::map::Landscape::Get().PassWords() = nullptr;
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401290(void)
{
    game::map::Landscape::Get().Cells() = nullptr;
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401300(void)
{
    game::map::Landscape::Get().CellFlags() = nullptr;
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401370(void)
{
    game::map::Landscape::Get().CellWords() = nullptr;
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_4013E0(void)
{
    game::map::Landscape::Get().ObjectStore() = nullptr;
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401450(void)
{
    game::map::Landscape::Get().LevelBytes() = nullptr;
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_4014C0(void)
{
    game::map::Landscape::Get().StepFlags() = nullptr;
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ZeroGlobal_401530(void)
{
    CWorldManager::ChainTail() = nullptr;
    S4R_NO_TAIL_JUMP();
}

/* one exit release of the original (0x4011D0..0x401550): when its guard bit is clear, it sets the bit, frees the global (when
   set) and zeroes the global. A set bit leaves everything as it is. */
template <typename T>
static void ReleaseAtExitOnce(uint8_t &flags, uint8_t bit, T *&slot)
{
    if (flags & bit)
        return;
    flags = static_cast<uint8_t>(flags | bit);
    T *p = slot;
    if (p)
        OPERATOR_DELETE(p);
    slot = nullptr;
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_4011D0(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlags(), 0x01, game::map::Landscape::Get().TileIds());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401240(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlags(), 0x02, game::map::Landscape::Get().PassWords());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_4012B0(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlags(), 0x04, game::map::Landscape::Get().Cells());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401320(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlags(), 0x08, game::map::Landscape::Get().CellFlags());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401390(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlags(), 0x10, game::map::Landscape::Get().CellWords());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401400(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlags(), 0x20, game::map::Landscape::Get().ObjectStore());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401470(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlags(), 0x40, game::map::Landscape::Get().LevelBytes());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_4014E0(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlags(), 0x80, game::map::Landscape::Get().StepFlags());
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CWorldManager_ReleaseAtExit_401550(void)
{
    ReleaseAtExitOnce(CWorldManager::ExitReleaseFlagsSecond(), 0x01, CWorldManager::ChainTail());
    S4R_NO_TAIL_JUMP();
}
