/**
 * @file CVikingCatapult.cpp
 * @brief CVikingCatapult (CVikingCatapult.hpp): the Viking kind's getter.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/objects/CVikingCatapult.hpp"
#include "game/objects/ObjectBase.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/CCatapult.hpp"
#include "game/statistics/CStatistic.hpp"
#include "util/BlockPool.hpp"

namespace game::simulation {

namespace {

/* the global pointer at 0x5D78AC to a record (the same global as CVikingWarShip and CWarShip read) */
uint8_t *StatRecordPointer()
{
    return GAME_VAR(uint8_t *, EXE_ADDRESS(0x005D78ACu));
}

/* the count at 0x5D78AC + 8 (the original's global pointer to a record); 1 when it is not positive */
uint32_t StatCountOrOne()
{
    const int32_t n = *reinterpret_cast<int32_t *>(StatRecordPointer() + 8);
    return n > 0 ? static_cast<uint32_t>(n) : 1u;
}

/* the kind word of the Viking catapult (the dword at 0x62C214) */
inline const uint32_t &VikingKindWord() { return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0062C214)); }

} /* namespace */

/* 0x464780 (thiscall, no arguments; ret 0): ReturnKindWord. Returns the dword at 0x62C214. */
uint32_t CVikingCatapult::ReturnKindWord()
{
    return VikingKindWord();
}

/* 0x4647C0 (thiscall, no arguments; ret 0): DtorBody. A jump to CCatapult::DtorBody (0x463830) with the same this. */
void CVikingCatapult::DtorBody()
{
    reinterpret_cast<CCatapult *>(this)->DtorBody();
}

/* 0x4647A0 (thiscall, one stack argument: the flags, ret 4): DeletingDestructor. */
void *CVikingCatapult::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if (flags & 1u)
        FreeBlock(this);
    return this;
}

/* 0x464900 (cdecl, one argument: the block; ret 0): the pool free on the table at 0x731EF8, the same code as
   util::BlockPool::FreeShipPool. */
void CVikingCatapult::FreeBlock(void *block)
{
    util::BlockPool::FreeShipPool(block);
}

/* 0x4649A0 (thiscall, no arguments; ret 0): ReturnByte20HighNibble. The byte at +0x20 of the object, shifted right by four. */
uint32_t CVikingCatapult::ReturnByte20HighNibble()
{
    return reinterpret_cast<const ObjectBase *>(this)->Player();
}

/* 0x464940 (thiscall, no arguments; ret 0): CompareOwnerStat (see CVikingCatapult.hpp). The owner is the high nibble of +0x20
   (the same byte as ReturnByte20HighNibble); the mana is S4R_PlayerMana (0x4B72F0). setae al: only the low byte is
   the flag; the rest of eax is r's. */
uint32_t CVikingCatapult::CompareOwnerStat()
{
    const uint32_t n = StatCountOrOne();
    const uint32_t r = static_cast<uint32_t>(S4R_PlayerMana(static_cast<int>(ReturnByte20HighNibble())));
    const uint32_t flag = (r >= n) ? 1u : 0u;
    return (r & 0xFFFFFF00u) | flag;
}

/* 0x464970 (thiscall, no arguments; ret 0): OwnerStatShare (see CVikingCatapult.hpp). div: unsigned quotient in eax. */
uint32_t CVikingCatapult::OwnerStatShare()
{
    const uint32_t n = StatCountOrOne();
    const uint32_t r = static_cast<uint32_t>(S4R_PlayerMana(static_cast<int>(ReturnByte20HighNibble())));
    return r / n;
}

/* 0x464790 (thiscall, one stack argument, ret 4): IgnoreArgument. The original is a bare ret 4: nothing happens. */
void CVikingCatapult::IgnoreArgument(uint32_t argument)
{
    (void)argument;
}

/* 0x464860 (thiscall, one argument: the stream; ret 4; virtual slot 1): the debug dump. CCatapult::Dump (0x463940)
   runs on this, then ' ' 1 ' '. */
void CVikingCatapult::Dump(msvc6::OStream &os)
{
    reinterpret_cast<CCatapult *>(this)->Dump(os);
    os << ' ' << 1u << ' ';
}

} /* namespace game::simulation */

void CC_THISCALL S4R_CVikingCatapult_Dump(game::simulation::CVikingCatapult *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
}

void CC_THISCALL S4R_CVikingCatapult_IgnoreArgument(game::simulation::CVikingCatapult *self, uint32_t argument)
{
    self->IgnoreArgument(argument);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnByte20HighNibble(game::simulation::CVikingCatapult *self)
{
    const uint32_t result = self->ReturnByte20HighNibble();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

void *CC_THISCALL S4R_CVikingCatapult_DeletingDestructor(game::simulation::CVikingCatapult *self, uint32_t flags)
{
    void *result = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this function's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}
void CC_THISCALL S4R_CVikingCatapult_DtorBody(game::simulation::CVikingCatapult *self)
{
    self->DtorBody();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
}

void CC_CDECL S4R_CVikingCatapult_FreeBlock_464900(void *block)
{
    game::simulation::CVikingCatapult::FreeBlock(block);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0 of this function */
}

uint32_t CC_THISCALL S4R_CVikingCatapult_ReturnKindWord(game::simulation::CVikingCatapult *self)
{
    return self->ReturnKindWord();
}

uint32_t CC_THISCALL S4R_CVikingCatapult_CompareOwnerStat(game::simulation::CVikingCatapult *self)
{
    const uint32_t result = self->CompareOwnerStat();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}

uint32_t CC_THISCALL S4R_CVikingCatapult_OwnerStatShare(game::simulation::CVikingCatapult *self)
{
    const uint32_t result = self->OwnerStatShare();
    /* not a tail call: a jump at the end would hide this function's ret 0 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return result;
}
namespace game::simulation {

/* 0x464730 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct. The catapult constructor 0x463700
   (CCatapult::Construct) runs first on this with the seven arguments; then the kind's vtable and the mixin vtable
   are stored, as the original does. */
CVikingCatapult *CVikingCatapult::Construct(int32_t x, uint32_t y, uint32_t player, uint32_t id, uint32_t type, uint32_t heading,
                  uint32_t finished)
{
    reinterpret_cast<CCatapult *>(this)->Construct(x, y, player, id, type, heading, finished);
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9F60));
    *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(this) + 0xB0) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9F48));
    return this;
}

} /* namespace game::simulation */

game::simulation::CVikingCatapult *CC_THISCALL S4R_CVikingCatapult_Construct(game::simulation::CVikingCatapult *self, int32_t x, uint32_t y, uint32_t player,
                                                   uint32_t id, uint32_t type, uint32_t heading, uint32_t finished)
{
    self->Construct(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 0x1C of this function */
    return self;
}

/* 0x4647D0 (thiscall, one argument: the stream; ret 4; returns this): the load constructor of the Viking kind. CCatapult::ConstructForLoad
   (0x463850) runs first; its unwind action is the base body CCatapult::DtorBody (0x463830). Then the kind's vtable, the mixin's
   vtable, and the version (must be 1; else the invalid-map exception). */
game::simulation::CVikingCatapult *game::simulation::CVikingCatapult::ConstructForLoad(msvc6::IStream &stream)
{
    CCatapult *base = reinterpret_cast<CCatapult *>(this);
    base->ConstructForLoad(stream);

    msvc6::UnwindGuard onThrow([base] { base->DtorBody(); });
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9F60u));
    base->mixin.vtbl = reinterpret_cast<void *>(EXE_ADDRESS(0x005C9F48u));

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    onThrow.Dismiss();
    return this;
}

game::simulation::CVikingCatapult *CC_THISCALL S4R_CVikingCatapult_ConstructForLoad(game::simulation::CVikingCatapult *self, void *stream)
{
    game::simulation::CVikingCatapult *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
