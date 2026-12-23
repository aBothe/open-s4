/*
 * game/objects/CMushroom.cpp - the class word (0x4114A0), the scalar deleting destructor (0x4114B0) and the destructor helper (0x411560)
 * of CMushroom (CMushroom.hpp).
 */
#include "s4.h"
#include "game/objects/CMushroom.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/objects/CDecoObject.hpp"
#include "resources/CGfxManager.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"

using game::simulation::ObjectFlags;

namespace game::simulation {

#define MUSHROOM_VTBL        ((void *)0x005C2910)              /* CMushroom */
#define MUSHROOM_CLASS_WORD  GAME_VAR(int, 0x00626C64)         /* the dword returned by slot 0 */

/* 0x4114A0 (thiscall, no arguments; ret 0): virtual slot 0 */
int CMushroom::ClassWord()
{
    return MUSHROOM_CLASS_WORD;
}

/* 0x411560 (thiscall, no arguments; ret 0): the vtable store, then the decorative interface's destructor (0x40D800, a jump) */
void CMushroom::Destruct()
{
    vtbl = MUSHROOM_VTBL;
    reinterpret_cast<CDecoObject *>(this)->DestructInterface();
}

/* 0x4114B0 (thiscall, one argument: the flags; ret 4): virtual slot 2, the scalar deleting destructor */
CMushroom *CMushroom::ScalarDeleting(unsigned flags)
{
    Destruct();
    if ((flags & 1) != 0)
        CDecoObjects::FreeBlock(this);
    return this;
}

}

int CC_THISCALL S4R_CMushroom_ClassWord(game::simulation::CMushroom *self) { return self->ClassWord(); }
game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_ScalarDeleting(game::simulation::CMushroom *self, unsigned flags) { return self->ScalarDeleting(flags); }
void CC_THISCALL S4R_CMushroom_Destruct(game::simulation::CMushroom *self) { self->Destruct(); }

/* 0x4114D0 (thiscall, record, id, x, y; ret 0x10; returns this): the constructor, as listed. The original's exception frame (fs:[0])
   only restores the chain on the way out; it is not reproduced. */
game::simulation::CMushroom *game::simulation::CMushroom::Construct(const uint8_t *record, int id, int x, int y)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->InterfaceConstruct(record, id, x, y);
    vtbl = MUSHROOM_VTBL;
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x4C) = 0;
    deco->flag49 = 3;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxSeqJob5(gfx, static_cast<int>(this->type));
    deco->word26 = static_cast<uint16_t>(job + deco->flag49);
    deco->byte4A = record[0x4A];
    deco->byte24 = record[0x24];
    deco->flag48 = 1;
    return this;
}

game::simulation::CMushroom *CC_THISCALL S4R_CMushroom_Construct(game::simulation::CMushroom *self, const uint8_t *record, int id, int x, int y)
{
    return self->Construct(record, id, x, y);
}

/* 0x411960 (thiscall, one argument; ret 4; virtual slot 6): the constant 1 */
int32_t game::simulation::CMushroom::ReturnOne(int32_t unused)
{
    (void)unused;
    return 1;
}

int32_t CC_THISCALL S4R_CMushroom_ReturnOne(game::simulation::CMushroom *self, int32_t unused)
{
    const int32_t result = self->ReturnOne(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x411900 (thiscall, one argument, unused; ret 4; virtual slot 8): one step of the mushroom's sequence, the same instructions
   as CPlant::AdvanceFrames (0x411FF0) with step 1. The gfx manager is the global at 0x00A32A1C, read before each call as the
   original does. The name is a guess. */
void game::simulation::CMushroom::AdvanceFrames(int32_t unused)
{
    (void)unused;
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->flag49 = (uint8_t)(deco->flag49 + 1);
    this->RemoveFlag(ObjectFlags::Bit25);
    deco->byte24 = 0;
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const uint32_t job = S4R_GfxSeqJob5(gfx, (int)this->type);
    const uint16_t frame = (uint16_t)(job + deco->flag49);
    deco->word26 = frame;
    gfx = resources::CGfxManager::Current();
    deco->byte4A = (uint8_t)S4R_GfxObjectFrames(gfx, (unsigned)frame);
    /* the original stores a dword zero at +0x4C (word4C and the two bytes after it) */
    *reinterpret_cast<uint32_t *>(reinterpret_cast<uint8_t *>(this) + 0x4C) = 0;
    RegisterForLogicUpdate(0x1F);
}

void CC_THISCALL S4R_CMushroom_AdvanceFrames(game::simulation::CMushroom *self, int32_t unused)
{
    self->AdvanceFrames(unused);
    S4R_NO_TAIL_JUMP();
}

/* 0x411790 (thiscall, no arguments; ret 0; virtual slot 5): the same instructions as CHive::StepAndDraw (0x410F40), see CHive.cpp */
game::simulation::DrawRecord *game::simulation::CMushroom::StepAndDraw()
{
    CDecoObject &deco = *reinterpret_cast<CDecoObject *>(this);
    deco.AdvanceAnimation(true);
    return deco.DrawImage(0x10, deco.byte24, 1);
}

namespace {

/* the dword at +0x4C (the header has a word there; the original reads and writes a dword) */
int32_t &Counter4C(void *obj)
{
    return *reinterpret_cast<int32_t *>(reinterpret_cast<uint8_t *>(obj) + 0x4C);
}

/* adds to the counter at +0x4C (unsigned add, as the original) and returns the new value for the signed compares */
int32_t AddCounter4C(void *obj, uint32_t add)
{
    int32_t &counter = Counter4C(obj);
    counter = static_cast<int32_t>(static_cast<uint32_t>(counter) + add);
    return counter;
}

} /* namespace */

/* 0x411810 (thiscall, no arguments; ret 0; virtual slot 25): see CMushroom.hpp. Only the state-3 path returns before the
   registration with 0x1F (after the cell marks); the removal path returns too. */
void game::simulation::CMushroom::LogicUpdate()
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    const uint8_t state = deco->flag49;
    switch (state) {
    case 0:
    case 1:
    case 2:
        if (AddCounter4C(this, 1u) >= 5) {
            Counter4C(this) = 0;
            const uint8_t next = static_cast<uint8_t>(state + 1);
            deco->flag49 = next;
            const uint32_t job = S4R_GfxSeqJob5(resources::CGfxManager::Current(), (int)type);
            deco->word26 = (uint16_t)(job + next);
            if (next == 3) {
                CDecoObjects::Instance().SetCellMarks(pos.X(), pos.Y(), (int)type, 0);
                return;
            }
        }
        break;
    case 3:
        Counter4C(this) = 0;
        break;
    case 4:
        if (AddCounter4C(this, 1u) >= 5) {
            deco->byte24 = static_cast<uint8_t>(deco->byte24 + 1);
            Counter4C(this) = 0;
            const uint32_t frames = S4R_GfxObjectFrames(resources::CGfxManager::Current(), deco->word26);
            if (static_cast<uint32_t>(deco->byte24) >= frames) {
                /* the object is removed: the deco manager's removal (0x40EA10, thiscall, the id) */
                CDecoObjects::Instance().RemoveObject((int)id);
                return;
            }
        }
        break;
    default:
        return;
    }
    RegisterForLogicUpdate(0x1F);
}

void CC_THISCALL S4R_CMushroom_LogicUpdate(game::simulation::CMushroom *self)
{
    self->LogicUpdate();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::simulation::DrawRecord *S4R_CMushroom_StepAndDraw(game::simulation::CMushroom *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x411630 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump (CMushroom.hpp). The dword at +0x4C is
   read as a dword: the decorative word4C and the two bytes after it. */
void game::simulation::CMushroom::Dump(msvc6::OStream &os)
{
    CDecoObject *deco = reinterpret_cast<CDecoObject *>(this);
    deco->SaveInterface(os);
    os << ' '; os << 1u; os << ' ';
    os << ' '; os.OutBoolByte(deco->flag48); os << ' ';
    os << ' '; os << static_cast<int>(deco->flag49); os << ' ';
    os << ' '; os << static_cast<int>(deco->byte4A); os << ' ';
    os << ' '; os << *reinterpret_cast<int32_t *>(&deco->word4C); os << ' ';
}

void CC_THISCALL S4R_CMushroom_Dump(game::simulation::CMushroom *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
