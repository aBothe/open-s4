/**
 * @file CWheeler.cpp
 * @brief CWheeler::StepAndDraw (0x46E5E0, virtual slot 5 of CWheeler 0x5CB800), rebuilt.
 * @details
 *   `src/game/objects/CWheeler.cpp` (with `CWheeler.hpp`). The body is the same as CCart::StepAndDraw (0x460C30): the
 *   flags 0x794C02 / 0x794BCC run 0x470E50, 0x46A020 runs, the speed byte +0x65 selects the virtual slot 46, and the
 *   sprite and the tail globals are set as in the cart. The one difference is the job: CWheeler uses the word +0x26 as it is,
 *   with no HasWork bump.
 */
#include "s4.h"
#include "game/objects/CWheeler.hpp"
#include "resources/CGfxManager.hpp"

void *game::simulation::CWheeler::StepAndDraw()
{
    const uint32_t kOutAddr = 0x00732C98u;
    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);

    if (GAME_VAR(uint8_t, 0x00794C02u) != 0 || GAME_VAR(uint8_t, 0x00794BCCu) != 0) {
        ((void(CC_THISCALL *)(void *))(uintptr_t)0x00470E50u)(this);
    }
    ((void(CC_THISCALL *)(void *))(uintptr_t)0x0046A020u)(this);

    resources::CGfxManager *gfx = static_cast<resources::CGfxManager *>(GAME_VAR(void *, 0x00A32A1Cu));
    uintptr_t *out = (uintptr_t *)(uintptr_t)kOutAddr;

    if (GAME_VAR(uint8_t, (uintptr_t)self8 + 0x65u) != 0) {
        ((void(CC_THISCALL *)(void *))VFUNC(this, 46))(this);
    } else {
        const int a = GAME_VAR(uint8_t, (uintptr_t)self8 + 0x20u) & 0x0Fu;
        const uint32_t job = (uint32_t)GAME_VAR(uint16_t, (uintptr_t)self8 + 0x26u);
        const int dir = (int8_t)GAME_VAR(uint8_t, (uintptr_t)self8 + 0x44u);
        const unsigned frame = GAME_VAR(uint8_t, (uintptr_t)self8 + 0x24u);
        S4R_GfxGetImage30(gfx, out, a, job, dir, frame, 0u, 0);
    }

    /* the common tail: the record of the cell's table and the globals */
    const uint8_t high = (uint8_t)(GAME_VAR(uint8_t, (uintptr_t)self8 + 0x20u) >> 4);
    const uint8_t *record = (const uint8_t *)(uintptr_t)(0x007D19C4u + 48u * high);
    GAME_VAR(uint8_t, 0x00732F63u) = record[0];
    GAME_VAR(uint8_t, 0x00732F65u) = GAME_VAR(uint8_t, (uintptr_t)self8 + 0x44u);
    GAME_VAR(uint8_t, 0x00732F64u) = GAME_VAR(uint8_t, (uintptr_t)self8 + 0x45u);
    GAME_VAR(uint8_t, 0x00732F60u) = 4;
    GAME_VAR(uint8_t, 0x00732F62u) = ((GAME_VAR(uint32_t, (uintptr_t)self8 + 0x14u) & 0x80100u) == 0x100u) ? 1 : 0;

    if (GAME_VAR(uint32_t, (uintptr_t)self8 + 0x14u) & 0x1000000u) {
        const int a = GAME_VAR(uint8_t, (uintptr_t)self8 + 0x20u) & 0x0Fu;
        S4R_GfxGetImage30(gfx, out, a, 0x2Eu, 2, 0u, 0u, 0);
        const uint32_t product = (uint32_t)GAME_VAR(uint16_t, (uintptr_t)self8 + 0x7Cu) *
                                 (uint32_t)GAME_VAR(uint16_t, (uintptr_t)self8 + 0x78u);
        GAME_VAR(uint32_t, 0x00732CF4u) = 0xFFFEu - product;
    }

    const uint32_t state = GAME_VAR(uint32_t, (uintptr_t)self8 + 0x14u);
    if (state & 0x200u) {
        GAME_VAR(uint8_t, 0x00732CAEu) = 0x49;
        return (void *)(uintptr_t)kOutAddr;
    }
    if (state & 0x400u) {
        GAME_VAR(uint8_t, 0x00732CAEu) = 0x5A;
    }
    return (void *)(uintptr_t)kOutAddr;
}

/* 0x46DF60 (virtual slot 2): the scalar deleting destructor. The base destructor 0x45FA80 runs on this, then bit 1 of flags frees
   the object. */
game::simulation::CWheeler *game::simulation::CWheeler::DeletingDestructor(unsigned flags)
{
    ((void (CC_THISCALL *)(void *))0x0045FA80)(this);
    if (flags & 1u)
        ((void (CC_CDECL *)(void *))0x005AFEF6)(this);
    return this;
}

void *CC_THISCALL S4R_CWheeler_StepAndDraw(game::simulation::CWheeler *self)
{
    auto r = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return r;
}

game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_DeletingDestructor(game::simulation::CWheeler *self, unsigned flags)
{
    game::simulation::CWheeler *r = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return r;
}
