/**
 * @file CWarShip.cpp
 * @brief CWarShip (RTTI, primary vtable 0x5CB250, derived from CVehicle)
 * @details
 *   Partial: the members of CWarShip.hpp (slots 0, 2, 5, 27, 36, 47, 55, 63 and the dtor body). The constructor is not rebuilt yet.
 */

#include "game/objects/RingScan.hpp"
#include "msvc6_stream.h"
#include "msvc6.h"
#include "s4.h"
#include "game/RttiTypes.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/objects/CShip.hpp"
#include "game/objects/CWarShip.hpp"
#include "game/objects/CCatapultMixin.hpp"
#include "game/objects/CPile.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/HexDistance.hpp"
#include "game/simulation/NearbyObjectIterator.hpp"
#include "game/statistics/CStatistic.hpp"
#include "game/objects/CShip.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "util/BlockPool.hpp"
#include "game/states/CStateGame.hpp"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/roles/buildings/CWorkshopBuildingRole.hpp"
#include "CInputProcessor.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/RaceKind.hpp"

namespace {

/* the dword global at 0x5CA4DC, added to a ship's timer (timerA4); the same global as CTransportShip reads. The name is a guess */
inline const uint32_t &ShipTimerInterval() { return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x005CA4DCu)); }
/* the global pointer at 0x5D78AC to a record (the same global as CVikingWarShip and CWarShip read) */
inline uint8_t *RecordPointerGlobal() { return *reinterpret_cast<uint8_t **>(EXE_ADDRESS(0x005D78ACu)); }

}

/* 0x46CE80 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, see CWarShip.hpp */
game::simulation::CWarShip *game::simulation::CWarShip::Construct(int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type,
                                                                   int32_t heading, uint32_t finished)
{
    reinterpret_cast<CShip *>(this)->Construct(x, y, player, id, type, heading, finished);

    /* the mixin at +0xA8: its constructor 0x47B320 (CWarriorBehavior::Construct, thiscall, no arguments) */
    game::roles::CWarriorBehavior *const mixinBehavior = reinterpret_cast<game::roles::CWarriorBehavior *>(&mixin);
    mixinBehavior->Construct();
    *reinterpret_cast<uint8_t *>(reinterpret_cast<uint8_t *>(this) + 0xC0) = 1; /* the byte at +0xC0 (not named yet) */
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB250));
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xA8) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB238));
    /* the mixin's init 0x47B350 (CWarriorBehavior::Init: the object, -1, 0) */
    mixinBehavior->Init(this, -1, 0u);
    return this;
}

game::simulation::CWarShip *CC_THISCALL S4R_CWarShip_Construct(game::simulation::CWarShip *self, int32_t x, int32_t y, uint32_t player,
                                                               uint32_t id, uint32_t type, int32_t heading, uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP();
    return self;
}

using game::simulation::ObjectFlags;
using game::tasks::CEntityTask;

uint32_t game::simulation::CWarShip::ClassConstant()
{
    return 4;
}

uint32_t CC_THISCALL S4R_CWarShip_ClassConstant(game::simulation::CWarShip *self)
{
    return self->ClassConstant();
}

uint32_t game::simulation::CWarShip::GlobalWord62C50C()
{
    return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0062C50Cu));
}

uint32_t CC_THISCALL S4R_CWarShip_GlobalWord62C50C(game::simulation::CWarShip *self)
{
    return self->GlobalWord62C50C();
}

void game::simulation::CWarShip::SaveKindRecord(msvc6::OStream &stream)
{
    Dump(stream);
    stream << ' ' << 1u << ' ';
}

/* 0x46D060 (thiscall, one argument: the stream; ret 4; virtual slot 1 of the warship kinds' writers): the debug dump. CShip::Write
   (0x4675A0) runs on this, then ' ' 1 ' ', then ' ' bool ' ' (the byte at +0xC0), ' ' int ' ' (the dword at +0xB4) and ' ' unsigned
   ' ' (the dword at +0xB8). */
void game::simulation::CWarShip::Dump(msvc6::OStream &os)
{
    reinterpret_cast<game::simulation::CShip *>(this)->Write(os);
    os << ' ' << 1u << ' ' << ' ';
    const uint8_t *base = reinterpret_cast<const uint8_t *>(this);
    const uint8_t byteC0 = base[0xC0];
    const int32_t dwordB4 = *reinterpret_cast<const int32_t *>(base + 0xB4);
    const uint32_t dwordB8 = *reinterpret_cast<const uint32_t *>(base + 0xB8);
    os.OutBoolByte(byteC0) << ' ' << ' ' << dwordB4 << ' ' << ' ' << dwordB8 << ' ';
}

/* 0x46D290 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
game::simulation::DrawRecord *game::simulation::CWarShip::StepAndDraw()
{
    reinterpret_cast<CShip *>(this)->CShip::StepAndDraw();
    DrawRecord &record = DrawRecord::Instance();
    if (HasFlag(ObjectFlags::Selected)) {
        record.frame = static_cast<uint8_t>(HealthFrame());
        record.level = static_cast<uint8_t>(LevelTableEntry()); /* the level's table entry */
    }
    return &record;
}

CC_THISCALL game::simulation::DrawRecord *S4R_CWarShip_StepAndDraw(game::simulation::CWarShip *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

/* 0x46D1B0 (thiscall, one stack argument; ret 4): see CWarShip.hpp. */
void game::simulation::CWarShip::Slot27(const uint8_t *object)
{
    if (object == nullptr || *reinterpret_cast<const uint32_t *>(object + 4) != 0x11u
        || *reinterpret_cast<const uint32_t *>(object + 8) != 0xDu) {
        S4R_CShip_HandleEvent(reinterpret_cast<game::simulation::CShip *>(this), reinterpret_cast<const game::tasks::CEntityEvent *>(object)); /* 0x46A8F0 */
        return;
    }
    const uint32_t packed = *reinterpret_cast<const uint32_t *>(object + 0x10);
    const uint32_t x = packed & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(packed) >> 16;
    const uint8_t found = ScanRingCells(x, y);
    if (found == 0) {
        S4R_CShip_HandleEvent(reinterpret_cast<game::simulation::CShip *>(this), reinterpret_cast<const game::tasks::CEntityEvent *>(object)); /* 0x46A8F0 */
    }
}

void CC_THISCALL S4R_CWarShip_Slot27(game::simulation::CWarShip *self, const uint8_t *object)
{
    self->Slot27(object);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

/* 0x46D2C0 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
void game::simulation::CWarShip::Slot36()
{
    uint8_t *counter = reinterpret_cast<uint8_t *>(game::states::game::CStateGame::Current());
    const uint32_t clock = *reinterpret_cast<const uint32_t *>(counter + 0x20);
    const bool reached = clock >= readyAtTick;
    const uint8_t slotResult = static_cast<uint8_t>(CallHasByte6B());
    const uint32_t flags = (slotResult != 0 ? 0u : 2u) | (reached ? 0u : 1u);
    const uint32_t threshold = timerA4
        + ShipTimerInterval();
    if (threshold < clock) {
        LoadFromNearbyPile();
        const uint32_t object = FindNearbyMarkedObject();
        if (object != 0) {
            AddHealthStep(object);
        }
        timerA4 = clock;
    }
    /* the warship mixin has the same layout as the catapult mixin for this function (0x47BC10 is shared by both) */
    reinterpret_cast<game::simulation::CCatapultMixin *>(&mixin)->StepState(this, clock, flags);
}

void CC_THISCALL S4R_CWarShip_Slot36(game::simulation::CWarShip *self)
{
    self->Slot36();
    S4R_NO_TAIL_JUMP();
}

/* Entry 4 - q of the table at base, with the original's signed clamp: idx = 4 - q; a negative idx becomes 0, an idx above 4 becomes 4. */
static uint32_t WarShipLevelPick(uint32_t base, uint32_t q)
{
    uint32_t idx = 4u - q;
    if (static_cast<int32_t>(idx) < 0) {
        idx = 0u;
    } else if (static_cast<int32_t>(idx) > 4) {
        idx = 4u;
    }
    return *reinterpret_cast<const uint32_t *>(base + 4u * idx);
}

/* 0x46D1F0 (thiscall, no arguments; ret 0): see CWarShip.hpp. The original's SEH-free path; eax is the entry. */
uint32_t game::simulation::CWarShip::LevelTableEntry()
{
    const VehicleTypeData *rec = typeData;
    if (rec == nullptr) {
        return 0;
    }
    const uint8_t byte20 = this->playerAndRace;
    if ((byte20 & 0xFu) != 1u) {
        const uint32_t q = (static_cast<uint32_t>(ammoCount) * 4u) / rec->ammoCapacity54;
        return WarShipLevelPick(EXE_ADDRESS(0x0062C4F8u), q);
    }
    const uint8_t *g = RecordPointerGlobal();
    int32_t n = *reinterpret_cast<const int32_t *>(g + 8);
    if (n <= 0) {
        n = 1;
    }
    const uint32_t w = static_cast<uint32_t>(byte20) >> 4;
    uint32_t r = static_cast<uint32_t>(S4R_PlayerMana(static_cast<int>(w)));
    const uint32_t cap = static_cast<uint32_t>(n) * 40u;
    if (cap == 0) {
        return 0;                                   /* the original's shared "return 0" path */
    }
    if (r > cap) {
        r = cap;
    }
    return WarShipLevelPick(EXE_ADDRESS(0x0062C4F8u), (r * 4u) / cap);
}

uint32_t CC_THISCALL S4R_CWarShip_LevelTableEntry(game::simulation::CWarShip *self)
{
    const uint32_t result = self->LevelTableEntry();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* 0x46D570 (thiscall, two stack arguments; ret 8; returns al 1 on a hit): see CWarShip.hpp. Identical to 0x4642F0 except the
   mixin (+0xA8 here, +0xB0 in CCatapult). The loop runs for entries 0 to the word 0x66E5C6 inclusive. */
uint8_t game::simulation::CWarShip::ScanRingCells(uint32_t x, int32_t y)
{
    return ScanRingForTarget(this, mixin, x, y);
}

uint8_t CC_THISCALL S4R_CWarShip_ScanRingCells(game::simulation::CWarShip *self, uint32_t x, int32_t y)
{
    const uint8_t result = self->ScanRingCells(x, y);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 8 of this function */
    return result;
}

/* 0x46D6C0 (thiscall, no arguments; ret 0; returns eax, the nearest rival pile's id or 0): see CWarShip.hpp. The original has no
   SEH frame in this function (the frame at 0x46D890 belongs to another function). The iterator buffer is 0xF8 bytes. */
uint32_t game::simulation::CWarShip::NearestRival()
{
    uint32_t best = 0;
    int32_t bestDistance = 0x4000;
    const uint8_t race = static_cast<uint8_t>(Race());
    if (game::IsRace(race, game::RaceKind::Vikings))
        return 0;
    const uint32_t reference = typeData->ownerRef50;
    const uint32_t ownPos = static_cast<uint32_t>(static_cast<int>(this->pos));
    const int32_t ownX = static_cast<int32_t>(ownPos & 0xFFFFu);
    const int32_t ownY = static_cast<int32_t>(ownPos) >> 16;

    game::simulation::NearbyObjectIterator iterator;
    iterator.Start(ownX, ownY, 0x14);
    if (!iterator.Next())
        return best;
    do {
        game::simulation::ObjectBase *const current = iterator.object;
        if (current->type == 0x1F && static_cast<uint8_t>(current->Race()) == race) {
            void *const raw = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(current) + 0x58);
            void *const cast = msvc6::RTDynamicCast(
                raw, 0, game::RttiTypes::RoleSource(), game::RttiTypes::RoleTarget900(), 0);
            if (cast != nullptr && reinterpret_cast<game::roles::buildings::CWorkshopBuildingRole *>(cast)->HasIdWhereValue(static_cast<int>(reference))) {
                const uint32_t id = ((uint32_t(CC_THISCALL *)(void *, uint32_t))VFUNC(raw, 14))(raw, reference);
                game::simulation::ObjectBase *const other = game::simulation::CObjectList::Instance()[id];
                if (other != nullptr && other->kind == game::simulation::ObjectKind::Pile) {
                    game::simulation::CPile *const pile = static_cast<game::simulation::CPile *>(other);
                    if (static_cast<int32_t>(pile->amountByte) - static_cast<int32_t>(pile->claimedItemCount) > 0) {
                        const uint32_t otherPos = static_cast<uint32_t>(static_cast<int>(other->pos));
                        const int32_t distance = game::map::HexDistance(static_cast<int32_t>(otherPos & 0xFFFFu) - ownX,
                                                                        (static_cast<int32_t>(otherPos) >> 16) - ownY);
                        if (distance < bestDistance) {
                            bestDistance = distance;
                            best = id;
                        }
                    }
                }
            }
        }
    } while (iterator.Next());
    return best;
}

uint32_t CC_THISCALL S4R_CWarShip_NearestRival(game::simulation::CWarShip *self)
{
    const uint32_t result = self->NearestRival();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
    return result;
}

/* 0x46D630 (thiscall, no arguments; ret 0): see CWarShip.hpp. eax is not a result (the caller does not read it). */
void game::simulation::CWarShip::LoadFromNearbyPile()
{
    if (*(reinterpret_cast<const uint8_t *>(this) + 0xC0) == 0) {
        return;
    }
    if (static_cast<uint32_t>(ammoCount) >= typeData->ammoCapacity54) {
        return;
    }
    const uint32_t id = NearestRival();
    if (id == 0) {
        return;
    }
    game::simulation::CPile *pile = static_cast<game::simulation::CPile *>(game::simulation::CObjectList::Instance()[id]);
    const uint32_t slotA = CallClassConstant();
    const int32_t diff = static_cast<int32_t>(pile->amountByte) - static_cast<int32_t>(pile->claimedItemCount);
    const int32_t take = static_cast<int32_t>(slotA * static_cast<uint32_t>(diff));
    const int32_t room = static_cast<int32_t>(typeData->ammoCapacity54) - static_cast<int32_t>(ammoCount);
    int32_t smaller = take;
    if (!(take < room)) {
        smaller = room;
    }
    const uint32_t slotB = CallClassConstant();
    const int32_t count = smaller / static_cast<int32_t>(slotB);
    pile->TakeAmount(count);
    ammoCount = static_cast<uint8_t>(ammoCount + static_cast<uint8_t>(smaller));
}

void CC_THISCALL S4R_CWarShip_LoadFromNearbyPile(game::simulation::CWarShip *self)
{
    self->LoadFromNearbyPile();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

/* 0x46D340 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
void game::simulation::CWarShip::Slot47()
{
    ApplyRecord(nullptr);
    CWarShipMixin *const mixinPtr = &mixin;
    const uint8_t count = taskCursor;
    CEntityTask *entry = nullptr;
    if (count != 0) {
        entry = tasks.first + count - 1;
    }
    if (entry == nullptr) {
        reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, -1, 0u);
    } else {
        const uint8_t kind = entry->type;
        switch (kind) {
        case 6: {
            /* 0x46D3B8: the position of the words +0xA and +0xC, flag 0x200000 */
            const int16_t wa = static_cast<int16_t>(entry->x);
            const int16_t wc = static_cast<int16_t>(entry->y);
            const uint32_t pos = static_cast<uint32_t>((static_cast<int32_t>(wc) << 16) + static_cast<int32_t>(wa));
            reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, static_cast<int>(pos), 0x200000u);
            break;
        }
        case 7:
        case 8: {
            /* 0x46D40F (7) and 0x46D3E7 (8, the words are first taken from the dword +0x18 of this when one is negative) */
            int16_t *wa = reinterpret_cast<int16_t *>(&entry->x);
            int16_t *wc = reinterpret_cast<int16_t *>(&entry->y);
            if (kind == 8 && (*wc < 0 || *wa < 0)) {
                const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
                *wa = static_cast<int16_t>(packed & 0xFFFFu);
                *wc = static_cast<int16_t>(static_cast<int32_t>(packed) >> 16);
            }
            const uint32_t pos = static_cast<uint32_t>((static_cast<int32_t>(*wc) << 16) + static_cast<int32_t>(*wa));
            reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, static_cast<int>(pos), 0x100000u);
            break;
        }
        case 10: {
            /* 0x46D390: the zero-extended word +0x10, flag 0x600000 */
            const uint32_t pos = entry->word10;
            reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, static_cast<int>(pos), 0x600000u);
            break;
        }
        case 36: {
            /* 0x46D43E: clears the flag 0x100 of +0x14, then 0x46C350 on the table at 0x731EF8 with the word +8; no slot 36 */
            this->RemoveFlag(ObjectFlags::Visible);
            const uint32_t ownId = id;
            S4R_CInputProcessor_RemoveAndKill46C350(ownId); /* the original's ecx (table 0x731EF8) is not read */
            return;
        }
        default:
            reinterpret_cast<game::roles::CWarriorBehavior *>(mixinPtr)->CallInit(this, -1, 0u);
            break;
        }
    }
    CallStepWalk();
}

void CC_THISCALL S4R_CWarShip_Slot47(game::simulation::CWarShip *self)
{
    self->Slot47();
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 of this function */
}

/* 0x46CF60 (thiscall, no arguments; ret 0): see CWarShip.hpp. */
void game::simulation::CWarShip::DtorBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB250));
    mixin.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB238));
    S4R_CShip_Dtor(reinterpret_cast<game::simulation::CShip *>(this)); /* 0x467500: the CShip destructor body */
}

void CC_THISCALL S4R_CWarShip_DtorBody(game::simulation::CWarShip *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* the load of the four kinds (0x46D890, 0x46D9F0, 0x46DBC0, 0x46DD10; see CWarShip.hpp): EH state 0 starts after the base load;
   its unwind action is DtorBody on this (0x46CF60). */
game::simulation::CWarShip *game::simulation::CWarShip::LoadKindRecord(msvc6::IStream &stream, uintptr_t kindVtable, uintptr_t mixinVtable)
{
    S4R_CWarShip_ConstructForLoad(this, &stream);
    msvc6::UnwindGuard onThrow([this] { DtorBody(); });
    *reinterpret_cast<uintptr_t *>(this) = kindVtable;
    mixin.vtbl = reinterpret_cast<void *>(mixinVtable);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    onThrow.Dismiss();
    return this;
}

/* 0x46CF80 (thiscall, one argument: the stream; ret 4; returns this): the warship's load constructor (see CWarShip.hpp). The unwind
   guard is set after the base load (EH state 0), as in LoadKindRecord; its action is the CShip destructor body (0x467500). */
game::simulation::CWarShip *game::simulation::CWarShip::ConstructForLoad(msvc6::IStream &stream)
{
    reinterpret_cast<CShip *>(this)->ConstructForLoad(stream);
    msvc6::UnwindGuard onThrow([this] { S4R_CShip_Dtor(reinterpret_cast<CShip *>(this)); });

    /* the mixin at +0xA8: its constructor 0x47B320 (CWarriorBehavior::Construct) */
    game::roles::CWarriorBehavior *const mixinBehavior = reinterpret_cast<game::roles::CWarriorBehavior *>(&mixin);
    mixinBehavior->Construct();
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB250));
    mixin.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005CB238));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> reinterpret_cast<bool *>(reinterpret_cast<uint8_t *>(this) + 0xC0); /* the byte at +0xC0 (not named yet) */
    int32_t target = 0;
    stream >> (&target);
    int32_t flags = 0;
    stream >> (&flags);
    /* the mixin's init 0x47B350 (CWarriorBehavior::Init: the object, the target, the flags) */
    mixinBehavior->Init(this, target, static_cast<unsigned>(flags));
    onThrow.Dismiss();
    return this;
}

game::simulation::CWarShip *CC_THISCALL S4R_CWarShip_ConstructForLoad(game::simulation::CWarShip *self, void *stream)
{
    game::simulation::CWarShip *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

/* 0x46CF40 (thiscall, one argument: the flags; ret 4): see CWarShip.hpp. */
game::simulation::CWarShip *game::simulation::CWarShip::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if ((flags & 1u) != 0) {
        FreeBlock(this);
    }
    return this;
}

game::simulation::CWarShip *CC_THISCALL S4R_CWarShip_DeletingDestructor(game::simulation::CWarShip *self, uint32_t flags)
{
    game::simulation::CWarShip *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

/* 0x46D170 (cdecl, one argument: the block; ret 0): the pool free on the table at 0x731EF8, the same code as
   util::BlockPool::FreeBlock (see CWarShip.hpp) */
void game::simulation::CWarShip::FreeBlock(void *block)
{
    util::BlockPool::Instance().FreeBlock(block);
}

void CC_CDECL S4R_CWarShip_FreeBlock_46D170(void *block)
{
    game::simulation::CWarShip::FreeBlock(block);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 0 here (no tail jump) */
}

void CC_THISCALL S4R_CWarShip_Dump(game::simulation::CWarShip *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
