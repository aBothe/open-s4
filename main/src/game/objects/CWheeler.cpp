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
#include "game/objects/DrawRecordConstants.hpp"
#include "msvc6_stream.h"
#include "game/objects/CWheeler.hpp"
#include "game/EntityLoad.hpp"
#include "resources/CGfxManager.hpp"

/* 0x46E030 (virtual slot 1): the save side. The base writer 0x469610 (CVehicle::Write, a CVehicle function kept at its original
   address) runs first; then the fields as in the original: ' ' 1u ' ', then ' ' value ' ' for each int at +0xA4, +0xA8, +0xAC. */
void game::simulation::CWheeler::Write(msvc6::OStream &stream)
{
    ((void (CC_THISCALL *)(void *, msvc6::OStream *))(uintptr_t)0x00469610u)(this, &stream);
    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);
    stream << ' ' << 1u << ' '
           << ' ' << *(int *)(self8 + 0xA4u) << ' '
           << ' ' << *(int *)(self8 + 0xA8u) << ' '
           << ' ' << *(int *)(self8 + 0xACu) << ' ';
}

void *game::simulation::CWheeler::StepAndDraw()
{
    const uint32_t kOutAddr = draw::kRecordBlock;
    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);

    if (GAME_VAR(uint8_t, draw::kPickFlagA) != 0 || GAME_VAR(uint8_t, draw::kPickFlagB) != 0) {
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
    GAME_VAR(uint8_t, draw::kRecordByte) = record[0];
    GAME_VAR(uint8_t, draw::kDirection) = GAME_VAR(uint8_t, (uintptr_t)self8 + 0x44u);
    GAME_VAR(uint8_t, draw::kByte45) = GAME_VAR(uint8_t, (uintptr_t)self8 + 0x45u);
    GAME_VAR(uint8_t, draw::kKind) = 4;
    GAME_VAR(uint8_t, draw::kFlag) = ((GAME_VAR(uint32_t, (uintptr_t)self8 + 0x14u) & 0x80100u) == 0x100u) ? 1 : 0;

    if (GAME_VAR(uint32_t, (uintptr_t)self8 + 0x14u) & 0x1000000u) {
        const int a = GAME_VAR(uint8_t, (uintptr_t)self8 + 0x20u) & 0x0Fu;
        S4R_GfxGetImage30(gfx, out, a, 0x2Eu, 2, 0u, 0u, 0);
        const uint32_t product = (uint32_t)GAME_VAR(uint16_t, (uintptr_t)self8 + 0x7Cu) *
                                 (uint32_t)GAME_VAR(uint16_t, (uintptr_t)self8 + 0x78u);
        GAME_VAR(uint32_t, draw::kDwordF4) = 0xFFFEu - product;
    }

    const uint32_t state = GAME_VAR(uint32_t, (uintptr_t)self8 + 0x14u);
    if (state & 0x200u) {
        GAME_VAR(uint8_t, draw::kStateKind) = 0x49;
        return (void *)(uintptr_t)kOutAddr;
    }
    if (state & 0x400u) {
        GAME_VAR(uint8_t, draw::kStateKind) = 0x5A;
    }
    return (void *)(uintptr_t)kOutAddr;
}

/* 0x46DF60 (virtual slot 2): the scalar deleting destructor. The base destructor 0x45FA80 runs on this (a bare jump to the hooked
   CVehicle::DestroyBase 0x469250), then bit 1 of flags frees the object. */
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

void CC_THISCALL S4R_CWheeler_Write(game::simulation::CWheeler *self, msvc6::OStream *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x46DF80 (the load side): the base loader 0x469300 runs on this, then the vtable is set to 0x5CB800. The version must be 1;
   otherwise the entity-version error throws. Then the three ints at +0xA4, +0xA8 and +0xAC. */
game::simulation::CWheeler *game::simulation::CWheeler::ConstructForLoad(msvc6::IStream &stream)
{
    ((void (CC_THISCALL *)(void *, msvc6::IStream *))(uintptr_t)0x00469300u)(this, &stream);
    *(void **)this = (void *)(uintptr_t)0x005CB800u;

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::simulation::ThrowInvalidEntityVersion();

    uint8_t *self8 = reinterpret_cast<uint8_t *>(this);
    stream >> ((int *)(self8 + 0xA4u));
    stream >> ((int *)(self8 + 0xA8u));
    stream >> ((int *)(self8 + 0xACu));
    return this;
}

game::simulation::CWheeler *CC_THISCALL S4R_CWheeler_ConstructForLoad(game::simulation::CWheeler *self, msvc6::IStream *stream)
{
    game::simulation::CWheeler *r = self->ConstructForLoad(*stream);
    S4R_NO_TAIL_JUMP();
    return r;
}

/* 0x4637E0 (thiscall, one argument; ret 4): virtual slot 37. The original body is only the return. */
void game::simulation::CWheeler::Slot37(uint32_t arg)
{
    (void)arg;
}

void CC_THISCALL S4R_CWheeler_Slot37(game::simulation::CWheeler *self, uint32_t arg)
{
    self->Slot37(arg);
    S4R_NO_TAIL_JUMP();
}

/* 0x4637F0 (thiscall, one argument; ret 4): virtual slot 55. The original body is only the return. */
void game::simulation::CWheeler::Slot55(uint32_t arg)
{
    (void)arg;
}

void CC_THISCALL S4R_CWheeler_Slot55(game::simulation::CWheeler *self, uint32_t arg)
{
    self->Slot55(arg);
    S4R_NO_TAIL_JUMP();
}
