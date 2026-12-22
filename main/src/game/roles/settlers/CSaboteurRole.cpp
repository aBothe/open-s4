/**
 * @file CSaboteurRole.cpp
 * @brief CSaboteurRole (RTTI, vtable 0x5C7F80; secondary 0x5C7F68), derived from CSoldierRole
 * @details
 *   `src/game/roles/settlers/CSaboteurRole.cpp` (with `CSaboteurRole.hpp`)
 *   Construct (0x452940: CSoldierRole::Construct, the two vtables, the dword +0x64 cleared; hooked). Load (0x4529C0: CSoldierRole::Load 0x45B350 first, the two vtables, the version (unsigned): 2 zeroes +0x64, 3 reads it, else ThrowSettlerLoadError; hooked). Original: the state functions and slots 0 to 38 (listed in the .cpp). Checked: checkrets 2164 hooks, 0 mismatches; a direct load of 5-load-settlers (10 s): normal exit, no exception other than the file probes. The Load thunk did not run in that save (the log does not show a saboteur), so it is verified by the stack check and by reading only. Earlier seed traces (2131 hooks) were identical with the Construct hook on and off for romans1, vikings1, mayans1 (6/6 each).
 */

/* CSaboteurRole.cpp - CSaboteurRole (CSaboteurRole.hpp): 0x452940 (Construct), 0x452970 (TypeId), 0x452960 (Kind), 0x45CFF0 (CreateWalk),
   0x452980 (ScalarDeleting), 0x4529A0 (ResetVtable).
   0x452AC0 (BeginWalk, slot 11) is rebuilt too, and so are 0x452AE0 (Slot6, slot 6 of the 0x5C7F80 part) and 0x452BB0
   (MixinSlot3, slot 3 of the 0x5C7F68 part), and 0x452A60 (Dump, slot 1).
   Not rebuilt (original code): the vtable 0x5C7F68 slots 0 to 5 (0x47B350, 0x606C40; 0x45CF80 is rebuilt as CSoldierRole::SecondarySlot4,
   0x45CD60 and 0x45CFB0 as CSoldierRole::SecondarySlot1 and SecondarySlot2),
   the state functions (0x45B710, 0x45B8C0, 0x45BE40, 0x45C550, 0x45C1E0, 0x45C600, 0x45D010, 0x45D050,
   0x45D060) and the walk / save functions of slots 6 to 38. */
#include "s4.h"
#include "game/roles/settlers/CSaboteurRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/CGameType.hpp"
#include "game/CPlayerManager.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "msvc6_stream.h"
#include "util/CRandom.hpp"

/* the vtable of the ISelectableSettlerRole part of CSaboteurRole, stored by the destructor body 0x4529A0 */
#define SABOTEUR_VTABLE       0x005C7F80   /* the interface part at +0 */
#define SABOTEUR_OWN_VTABLE   0x005C7F68   /* the saboteur's own vtable at +0x30 */
#define SABOTEUR_TYPE_ID      GAME_VAR(int, 0x0062A004)  /* the role's type id (slot 0), the global read by 0x452970 */
#define SABOTEUR_WALK_TYPE    0                           /* the walk type passed to CWalking::Create (the first argument) */

/* the destructor body that the saboteur's destructor tail-jumps to (ret 0, thiscall) */
#define ORIG_45B2D0  ((void (CC_THISCALL *)(void *))0x0045B2D0)
/* the random interval of the settler (stdcall, one argument; ret 4; returns eax; not rebuilt, as in CThiefRole) */
#define ORIG_452FF0(s)  ((uint32_t (CC_STDCALL *)(void *))0x00452FF0)(s)
/* the primary object's settler step (thiscall on the primary object, one argument: the settler; ret 4; not rebuilt) */
#define ORIG_4530C0(owner, s)  ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x004530C0)(owner, s)
/* the soldier's secondary slot 3 (thiscall on the mixin, three arguments: the settler and two more; ret 0xC; returns eax; not
   rebuilt) */
#define ORIG_45CD90(sub, s, a, b)  ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, uint32_t, uint32_t))0x0045CD90)(sub, s, a, b)

/* the macro of the hook thunks: the thunk keeps its own ret N (no tail jump, see CGeologistRole.cpp) */

namespace game {
namespace roles {
namespace settlers {

/* 0x452940 (thiscall, no arguments; ret 0; returns this) */
CSaboteurRole *CSaboteurRole::Construct()
{
    CSoldierRole::Construct();
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(SABOTEUR_VTABLE);
    mixin.vtable = (void *)SABOTEUR_OWN_VTABLE;
    field64 = 0;
    return this;
}

/* 0x4529C0 (thiscall, one argument: the stream; ret 4; returns this): the stream loader constructor. Steps, as the original:
   1. The soldier's loader CSoldierRole::Load (0x45B350) first.
   2. The vtables 0x5C7F80 at +0 and 0x5C7F68 at +0x30.
   3. The version (unsigned): 2 zeroes the dword +0x64; 3 reads it (unsigned); any other version throws the settler exception. */
CSaboteurRole &CSaboteurRole::Load(msvc6::IStream &stream)
{
    CSoldierRole::Load(stream);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(SABOTEUR_VTABLE);
    mixin.vtable = (void *)SABOTEUR_OWN_VTABLE;

    unsigned version = 0;
    stream >> &version;
    if (version == 2)
        field64 = 0;
    else if (version == 3)
        stream >> reinterpret_cast<unsigned *>(&field64);
    else
        game::roles::ThrowSettlerLoadError();
    return *this;
}

/* 0x452970 (thiscall, no arguments; ret 0) */
int CSaboteurRole::TypeId()
{
    return SABOTEUR_TYPE_ID;
}

/* 0x452960 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CSaboteurRole::Kind()
{
    return game::roles::SettlerRoleId::SABOTEUR;
}

/* 0x45CFF0 (one argument: the settler; ret 4). The original takes the settler from the stack into ecx, so the role
   object (ecx on entry) is not used. The walk is created as CGeologistRole::CreateWalk creates its walk, without the
   start call. The original function at 0x45CFF0 is shared with CShamanRole (the same code, walk type 0), and that
   class's thunk is the one hooked: S4R_CSaboteurRole_CreateWalk is not in kHooks. */
game::movement::CWalking *CSaboteurRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->byte20 >> 4;
    return game::movement::CWalking::Create(SABOTEUR_WALK_TYPE, kind);
}

/* 0x452980 (thiscall, one argument: the flags; ret 4; returns this) */
CSaboteurRole *CSaboteurRole::ScalarDeleting(unsigned flags)
{
    ResetVtable();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* the walk start of the soldier code, shared with CShamanRole::BeginWalk (0x45B7D0, thiscall, one argument; ret 4). Called by
   address with this as the role, as the original calls it: the hook thunk of that address runs the shared code. */
#define ORIG_45B7D0 ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045B7D0)

/* 0x452AC0 (thiscall, one argument: the settler; ret 4): virtual slot 11. Calls the walk start 0x45B7D0 with the settler (ecx is
   still the role), then zeroes the dword +0x64 */
void CSaboteurRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    ORIG_45B7D0(this, settler);
    field64 = 0;
}

/* 0x452AE0 (thiscall, one argument: the settler; ret 4). Name unknown. Steps, as the original:
   1. tick = CGameType::Current()->tick (the dword at 0xA326C0 + 0). When the tick is not below field64 (unsigned),
      field64 = tick + 0x452FF0(settler).
   2. When the state byte (+0x04) is 0x10 it becomes 0x1B, and the target is CObjectList[word +0x22] (the word22 of the role).
   3. The target must be non-null, with flags 0x2000000 and 0x30000 both set.
   4. The generator (the CRandom at 0xA32A04 + 0x4C) makes one step; its high word must be below the dword at 0x72E144 (unsigned).
   5. When the target's owner (byte +0x20 >> 4) is the local player, the message 0x990 is shown at the target's position
      (CTextMsgHandler::ShowMessageAt: the low word of the position is x, the high word signed is y).
   6. The target's virtual slot 7 gets the byte +0x03 of the object at field60 (read as a pointer, as the original does) and the
      settler's owner (byte +0x20 >> 4).
   7. Every path ends in the base step 0x458C10 (S4R_CShamanRole_StepTarget, called with this as the role, as CCarrierRole does). */
void CSaboteurRole::Slot6(game::simulation::ObjectBase *settler)
{
    const uint32_t tick = static_cast<uint32_t>(game::CGameType::Current()->tick);
    if (tick >= field64)
        field64 = tick + ORIG_452FF0(settler);

    if (static_cast<int8_t>(state) == 0x10) {
        state = 0x1B;
        game::simulation::ObjectBase *target = game::simulation::CObjectList::Instance()[word22];
        const uint32_t targetFlags = target != nullptr ? static_cast<uint32_t>(target->flags) : 0;
        if (target != nullptr && (targetFlags & 0x2000000u) != 0 && (targetFlags & 0x30000u) != 0) {
            ::util::CRandom *rng = reinterpret_cast<::util::CRandom *>(reinterpret_cast<uint8_t *>(GAME_VAR(void *, 0x00A32A04)) + 0x4C);
            if ((rng->Step() >> 16) < GAME_VAR(uint32_t, 0x0072E144)) {
                if (target->OwnerPlayer() == static_cast<unsigned>(game::CPlayerManager::LocalPlayer())) {
                    const uint32_t posBits = *reinterpret_cast<const uint32_t *>(&target->pos);
                    game::CTextMsgHandler::ShowMessageAt(0x990, static_cast<int>(target->OwnerPlayer()),
                                                         static_cast<int>(posBits & 0xFFFFu), static_cast<int>(static_cast<int32_t>(posBits) >> 16));
                }
                const uint8_t *holder = reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(field60));
                ((void (CC_THISCALL *)(void *, uint32_t, uint32_t))VFUNC(target, 7))(target, holder[3], settler->OwnerPlayer());
            }
        }
    }

    S4R_CShamanRole_StepTarget(reinterpret_cast<game::roles::settlers::CShamanRole *>(this), settler);
}

/* 0x452BB0 (on the mixin, three arguments: the settler and two more; ret 0xC; returns eax). Steps, as the original:
   1. The primary object's field64 (the mixin's dword +0x34) = the game tick + 0x2D.
   2. When the settler's flags have bit 0x10000000, 0x4530C0 on the primary object with the settler.
   3. Returns the result of 0x45CD90 on the mixin with the settler and the two arguments (eax passed through). */
uint32_t game::roles::settlers::CSaboteurRole::MixinSlot3(game::roles::CWarriorBehavior *sub, game::simulation::ObjectBase *settler, uint32_t a2, uint32_t a3)
{
    CSaboteurRole *owner = static_cast<CSaboteurRole *>(CSoldierRole::PrimaryOfSecondary(sub));
    owner->field64 = static_cast<uint32_t>(game::CGameType::Current()->tick) + 0x2D;
    if ((static_cast<uint32_t>(settler->flags) & 0x10000000u) != 0)
        ORIG_4530C0(owner, settler);
    return ORIG_45CD90(sub, settler, a2, a3);
}

/* 0x4529A0 (thiscall, no arguments; ret 0): stores the vtable 0x5C7F80 at +0 and 0x5C7F68 at +0x30, then the original
   tail-jumps to 0x45B2D0 (the destructor body that the soldier shares; it stores the soldier vtables 0x5C967C / 0x5C9664
   and frees the list at +0x58). The rebuild calls it and returns, so the thunk keeps its own ret 0.
   Uncertain (see the report): the saboteur's destructor ends in the soldier's destructor body; kept as the original does. */
void CSaboteurRole::ResetVtable()
{
    *reinterpret_cast<uint32_t *>(this) = SABOTEUR_VTABLE;
    mixin.vtable = reinterpret_cast<void *>(SABOTEUR_OWN_VTABLE);
    ORIG_45B2D0(this);
    S4R_NO_TAIL_JUMP();
}

/* 0x452A60 (slot 1, thiscall, one argument: the stream; ret 4). Steps, as the original: the soldier's dump 0x45B590
   (CSoldierRole::Dump, called directly); then ' ', 3 (unsigned), ' '; then ' ', field64 (unsigned), ' '. */
void CSaboteurRole::Dump(msvc6::OStream &stream)
{
    CSoldierRole::Dump(stream);
    stream << ' ' << 3u << ' ';
    stream << ' ' << field64 << ' ';
}

}
}
}

CC_THISCALL game::roles::settlers::CSaboteurRole *S4R_CSaboteurRole_Construct(game::roles::settlers::CSaboteurRole *self)
{
    return self->Construct();
}

CC_THISCALL int S4R_CSaboteurRole_TypeId(game::roles::settlers::CSaboteurRole *self)
{
    int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CSaboteurRole_Kind(game::roles::settlers::CSaboteurRole *self)
{
    int result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::movement::CWalking *S4R_CSaboteurRole_CreateWalk(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::settlers::CSaboteurRole *S4R_CSaboteurRole_ScalarDeleting(game::roles::settlers::CSaboteurRole *self, unsigned flags)
{
    auto result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CSaboteurRole_BeginWalk(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler)
{
    self->BeginWalk(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSaboteurRole_Dump(game::roles::settlers::CSaboteurRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSaboteurRole_ResetVtable(game::roles::settlers::CSaboteurRole *self)
{
    self->ResetVtable();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CSaboteurRole_Slot6(game::roles::settlers::CSaboteurRole *self, game::simulation::ObjectBase *settler)
{
    self->Slot6(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL uint32_t S4R_CSaboteurRole_MixinSlot3(game::roles::CWarriorBehavior *self, game::simulation::ObjectBase *settler, uint32_t a2, uint32_t a3)
{
    uint32_t result = game::roles::settlers::CSaboteurRole::MixinSlot3(self, settler, a2, a3);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x4529C0 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_CSaboteurRole_Load(game::roles::settlers::CSaboteurRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}
