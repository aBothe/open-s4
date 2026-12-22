/**
 * @file ISelectableSettlerRole.cpp
 * @brief ISelectableSettlerRole (RTTI, vtable 0x5C80DC), the base of the selectable roles (CSoldierRole, CGeologistRole, and the constructors of CDoorRole, CDarkGardenerRole and others)
 * @details
 *   `src/game/roles/ISelectableSettlerRole.cpp` (with `ISelectableSettlerRole.hpp`)
 *   the interface: Construct (0x452C70: the settler base constructor, the vtable 0x5C80DC, the word +0x2C cleared; hooked), Load (0x452CC0: the stream constructor; calls ISettlerRole::Load 0x458710 first, then the vtable 0x5C80DC, a dword the original reads and does not use, and the word +0x2C; hooked; its EH frame has no cleanup and is not reproduced), SetWord20 (0x444A90), ReturnFalse (0x444AC0), ReturnZero (0x444AD0), the flag functions Flags, SetFlags, AddFlags, ClearFlags (0x452D90 to 0x452DD0), SetByKind (0x459410), GetByKind (0x459440), ResetBaseVtable (0x452CB0), the scalar deleting destructor (0x452C90). Original: the output (0x452D30), and the functions listed in the .cpp. Checked: checkrets 2154 hooks, 0 mismatches; dark-test seed trace identical with the Load hook skipped and on (6/6; one earlier run compared 5 lines of 6 because of timing, the rerun was 6/6).
 */

/* ISelectableSettlerRole.cpp - ISelectableSettlerRole (ISelectableSettlerRole.hpp): 0x444A90, 0x444AC0, 0x444AD0,
   0x452D90, 0x452DA0, 0x452DB0, 0x452DD0 (flag word), 0x452DF0 (goal check), 0x459410, 0x459440, 0x452CB0, 0x452C90,
   0x452D30 (the dump, slot 1), 0x452CC0 (the stream constructor, Load). Not rebuilt (original code): 0x458920 (the
   base dump of ISettlerRole, called by its address), 0x458C10, 0x4597F0, 0x459260, 0x459860,
   0x459870, 0x459890, 0x459470 (ISettlerRole's base release), 0x40C510 (returns the global 0x6829F0). */
#include "s4.h"
#include "game/roles/ISelectableSettlerRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* the global pointer that the goal check reads (0x452DF0; not identified, no class yet): its dword at +8 is the
   factor that scales the value when the goal object's flag 0x200000 is set */
#define ADJUST_SCALE_SOURCE     0x005D78A0
/* the byte table of the goal check (0x452DF0, not identified): one row per kind of the goal object (kind = byte
   +0x20 & 0xF); the reduction is the first byte of the row. The row size is 385 * 8 bytes. */
#define GOAL_REDUCE_TABLE       0x0072E8DC
#define GOAL_REDUCE_ROW         3080

/* the ISettlerRole vtable that the base destructor body stores (0x452CB0) */
#define ISELECTABLE_BASE_VTABLE  0x005C67A8

/* 0x458920 (thiscall, one argument: the stream; ret 4): ISettlerRole's dump (slot 1 of its vtable), not rebuilt */
#define ORIG_458920 ((void (CC_THISCALL *)(void *, void *))0x00458920)

/* the macro of the hook thunks: the thunk keeps its own ret N (no tail jump, see CGeologistRole.cpp) */

namespace game {
namespace roles {

/* 0x452C70 (thiscall, no arguments; ret 0; returns this) */
ISelectableSettlerRole *ISelectableSettlerRole::Construct()
{
    ISettlerRole::Construct();
    *(void **)this = (void *)0x005C80DC;
    Word2C() = 0;
    return this;
}

/* 0x452CC0 (thiscall, one argument: the stream; ret 4; returns this): the base load (0x458710) first, then the vtable
   0x5C80DC, a dword that the original reads into a stack slot and never uses, and the word at +0x2C. The original's
   EH frame (state -1, handler 0x5B3668) has no cleanup of its own, so it is not reproduced: an exception passes through
   as it does without it. */
ISelectableSettlerRole &ISelectableSettlerRole::Load(msvc6::IStream &stream)
{
    ISettlerRole::Load(stream);
    *(void **)this = (void *)0x005C80DC;
    unsigned discarded = 0;
    stream >> &discarded;
    stream >> &Word2C();
    return *this;
}

/* 0x444A90 (thiscall, one argument: the word; ret 4) */
void ISelectableSettlerRole::SetWord20(uint16_t value)
{
    word20 = value;
}

/* 0x444AC0 (thiscall, no arguments; ret 0) */
bool ISelectableSettlerRole::ReturnFalse()
{
    return false;
}

/* 0x444AD0 (thiscall, no arguments; ret 0) */
int ISelectableSettlerRole::ReturnZero()
{
    return 0;
}

/* the flag word at +0x2C (see the header) */
uint16_t &ISelectableSettlerRole::Word2C()
{
    return word2C;
}

/* 0x452D90 (thiscall, no arguments; ret 0) */
uint32_t ISelectableSettlerRole::Flags()
{
    return Word2C();
}

/* 0x452DA0 (thiscall, one argument: the value; ret 4) */
uint32_t ISelectableSettlerRole::SetFlags(uint32_t value)
{
    Word2C() = (uint16_t)value;
    return value & 0xFFFF;
}

/* 0x452DB0 (thiscall, one argument: the bits; ret 4) */
uint32_t ISelectableSettlerRole::AddFlags(uint32_t bits)
{
    Word2C() |= (uint16_t)bits;
    return Word2C();
}

/* 0x452DD0 (thiscall, one argument: the bits; ret 4) */
uint32_t ISelectableSettlerRole::ClearFlags(uint32_t bits)
{
    Word2C() &= (uint16_t)~bits;
    return Word2C();
}

/* 0x459410 (thiscall, two arguments: the kind, the value; ret 8) */
void ISelectableSettlerRole::SetByKind(int kind, int value)
{
    if (kind == 0)
        word20 = (uint16_t)value;
    else if (kind == 2)
        word14 = (uint16_t)value;
}

/* 0x459440 (thiscall, one argument: the kind; ret 4) */
uint32_t ISelectableSettlerRole::GetByKind(int kind)
{
    if (kind == 0)
        return word20;
    if (kind == 2)
        return word14;
    return 0;
}

/* 0x452DF0 (thiscall, one argument: the value; ret 4; returns an int): virtual slot 17, the goal check (see the header) */
int ISelectableSettlerRole::AdjustForGoal(int value)
{
    if (value <= 0)
        return 0;
    game::simulation::ObjectBase *goal = CObjectList::Instance()[word12];
    if (goal == nullptr)
        return value;
    if (static_cast<uint32_t>(goal->serial) & 0x20000000u)
        return 0;
    if (goal->HasFlag(ObjectFlags::Bit21)) {
        uint8_t *scaleSource = *reinterpret_cast<uint8_t **>(ADJUST_SCALE_SOURCE);
        int32_t scale = *reinterpret_cast<int32_t *>(scaleSource + 8);
        value = static_cast<int32_t>(static_cast<uint32_t>(scale) * static_cast<uint32_t>(value)) >> 8;
    }
    const game::RaceKind kind = goal->Race();
    if (kind == game::RaceKind::DarkTribe)
        value -= 1;
    else if (goal->settlerKind == SettlerKind::Squadleader)
        value -= *(reinterpret_cast<const uint8_t *>(GOAL_REDUCE_TABLE) + static_cast<unsigned>(kind) * GOAL_REDUCE_ROW);
    return value > 0 ? value : 1;
}

/* 0x452CB0 (thiscall, no arguments; ret 0) */
void ISelectableSettlerRole::ResetBaseVtable()
{
    *reinterpret_cast<uint32_t *>(this) = ISELECTABLE_BASE_VTABLE;
}

/* 0x452D30 (thiscall, one argument: the stream; ret 4). The base dump 0x458920 runs first with this (ecx is still the
   object), then ' ', 1 (unsigned), ' ', ' ', the flag word (16 bits), ' '. */
void ISelectableSettlerRole::Dump(msvc6::OStream &stream)
{
    ORIG_458920(this, &stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << static_cast<uint16_t>(Word2C()) << ' ';
}

/* 0x452C90 (thiscall, one argument: the flags; ret 4; returns this). The original calls the base destructor body
   (0x452CB0) and then frees the object (0x5AFEF6) when bit 0 of the flags is set. */
ISelectableSettlerRole *ISelectableSettlerRole::ScalarDeleting(unsigned flags)
{
    ResetBaseVtable();
    if (flags & 1)
        game_delete(this);
    return this;
}

}
}

CC_THISCALL game::roles::ISelectableSettlerRole *S4R_ISelectableSettlerRole_Construct(game::roles::ISelectableSettlerRole *self)
{
    return self->Construct();
}

/* hook entry: 0x452CC0 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_ISelectableSettlerRole_Load(game::roles::ISelectableSettlerRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL void S4R_ISelectableSettlerRole_SetWord20(game::roles::ISelectableSettlerRole *self, int value)
{
    self->SetWord20((uint16_t)value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint8_t S4R_ISelectableSettlerRole_ReturnFalse(game::roles::ISelectableSettlerRole *self)
{
    uint8_t result = self->ReturnFalse() ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_ISelectableSettlerRole_ReturnZero(game::roles::ISelectableSettlerRole *self)
{
    int result = self->ReturnZero();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_ISelectableSettlerRole_Flags(game::roles::ISelectableSettlerRole *self)
{
    uint32_t result = self->Flags();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_ISelectableSettlerRole_SetFlags(game::roles::ISelectableSettlerRole *self, uint32_t value)
{
    uint32_t result = self->SetFlags(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_ISelectableSettlerRole_AddFlags(game::roles::ISelectableSettlerRole *self, uint32_t bits)
{
    uint32_t result = self->AddFlags(bits);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_ISelectableSettlerRole_ClearFlags(game::roles::ISelectableSettlerRole *self, uint32_t bits)
{
    uint32_t result = self->ClearFlags(bits);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_ISelectableSettlerRole_SetByKind(game::roles::ISelectableSettlerRole *self, int kind, int value)
{
    self->SetByKind(kind, value);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_ISelectableSettlerRole_GetByKind(game::roles::ISelectableSettlerRole *self, int kind)
{
    uint32_t result = self->GetByKind(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_ISelectableSettlerRole_AdjustForGoal(game::roles::ISelectableSettlerRole *self, int value)
{
    int result = self->AdjustForGoal(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_ISelectableSettlerRole_ResetBaseVtable(game::roles::ISelectableSettlerRole *self)
{
    self->ResetBaseVtable();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::roles::ISelectableSettlerRole *S4R_ISelectableSettlerRole_ScalarDeleting(game::roles::ISelectableSettlerRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x452D30 (thiscall, one argument: the stream; ret 4) */
CC_THISCALL void S4R_ISelectableSettlerRole_Dump(game::roles::ISelectableSettlerRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
