/**
 * @file CHJBRole.cpp
 * @brief CHJBRole (slot 39, 0x44E4A0)
 */

#include "s4.h"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/CHJBRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/CGameClock.hpp"
#include "game/CPlayerManager.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CLogic.hpp"
#include "msvc6_stream.h"

/* the logic's sender (CLogic +0x24) gets its slot 4 with (0x4C, 0, x, y, 0, 0, 0), the settler's position unpacked (x the low
   word, y the high word, signed). Returns eax. */
static uint32_t SendHjbPosition(game::simulation::ObjectBase *settler)
{
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
    const uint32_t x = pos & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    void *sender = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, int32_t, uint32_t, uint32_t, uint32_t))VFUNC(sender, 4))(
        sender, 0x4Cu, 0u, x, y, 0u, 0u, 0u);
}

/* 0x45D250 (thiscall, one argument: the stream; ret 4): the squad leader's dump, not rebuilt here; the HJB dump calls it on its
   own object, as the original does */

/* 0x44E600 (thiscall, one argument: the stream; ret 4). Steps, as the original: 0x45D250 on this and the stream; ' ', 1
   (unsigned), ' '; then the dwords +0x74, +0x78 and +0x7C (unsigned), each as ' ' value ' '. */
void CHJBRole::Dump(msvc6::OStream &stream)
{
    reinterpret_cast<game::roles::settlers::CSquadLeaderRole *>(this)->Dump(stream);
    stream << ' ' << 1u << ' ';
    stream << ' ' << field74 << ' ';
    stream << ' ' << field78 << ' ';
    stream << ' ' << field7C << ' ';
}

/* 0x44E690 (thiscall, one argument: the settler; ret 4): see the header. The original's steps: a null settler returns at once;
   0x45B710 (thiscall, one argument, ret 4; the shared goal setter, by address) runs first; then, unless the flag 0x04000000
   is set, the three stores and the call of slot 0 of the object at 0x629BCC. */
void CHJBRole::Slot3(game::simulation::ObjectBase *settler)
{
    if (settler == nullptr)
        return;
    ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045B710)(this, settler);
    if (settler->HasFlag(game::simulation::ObjectFlags::OutOfAction))
        return;
    GAME_VAR(uint32_t, 0x0072C41C) = settler->Player();
    GAME_VAR(uint32_t, 0x00629BC8) = static_cast<uint32_t>(settler->id);
    void *object = GAME_VAR(void *, 0x00629BCC);
    ((void (CC_THISCALL *)(void *))VFUNC(object, 0))(object);
}

/* 0x44E6D0 (thiscall, one argument: the settler; ret 4; virtual slot 7; returns eax). Steps, as the original:
   1. When field50 is set it is cleared and the primary's slot 10 runs on the settler; the result is returned unless state is 0x1B.
   2. When the clock tick is past field78, field78 moves on by 0x14 (or to tick + 10 when that is not past the tick) and the
      settler's slot 6 (AddHealth) gets 1.
   3. When the tick is past field7C and the cell word of the settler's cell minus the word of its team's cell is positive, the
      cell search (cdecl, 0x51D150, the settler's position, radius 13, the owner) finds a cell (found > 0): field7C moves on by
      0x32 (or to tick + 10), the second base's slot 3 runs with (settler, the cell word at 0x681E08, 4), and 0x44EBD0 (thiscall,
      the settler, fx, fy) gives the result.
   4. Health below 8: the random seed at the clock +0x4C is stepped (seed * 0x6C078965 + 1, the clock's +0x50 counts up) and the
      settler gets AddHealth(((seed >> 16) & 0x40) + 0x18). The sender sends the position, the settler is UnregisterAndHold, 0x44E940
      (thiscall, the settler; int result) gives the position for SetPosAndRegister, the sender sends the position again, and the
      second base's slot 4 (with the settler) is the result.
   5. Health 8 or more: the flags & 0xC00000 call 0x45B860 (thiscall, the settler); otherwise 0x47B780 (thiscall on the second base,
      the settler, the dword that the global at 0xA326C0 points to, 0x10). Then, when the second base's mode byte (this + 0x38) is
      0 and field70 is positive, field70 is the result; else the settler's position is stored in field70 and returned.
   Bug of the original kept: the settler is used without a null check. */
uint32_t CHJBRole::Slot7(game::simulation::ObjectBase *settler)
{
    if (field50 != 0) {
        field50 = 0;
        const uint32_t r = ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(this, 10))(this, settler);
        if (state != 0x1B)
            return r;
    }

    const uint32_t tick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    if (tick > field78) {
        const uint32_t moved = field78 + 0x14u;
        field78 = moved;
        if (moved <= tick)
            field78 = tick + 10u;
        ((void (CC_THISCALL *)(void *, int32_t))VFUNC(settler, 6))(settler, 1);
    }

    void *sub = reinterpret_cast<uint8_t *>(this) + 0x30;

    if (tick > field7C) {
        const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
        const uint32_t owner = static_cast<uint32_t>(settler->Player());
        const int32_t cell = (static_cast<int32_t>(pos) >> 20) * 64 + static_cast<int32_t>((pos >> 4) & 0xFFFu);
        const int32_t team = game::CPlayerManager::Team(static_cast<int>(owner));
        const uint16_t *words = reinterpret_cast<const uint16_t *>(0x00820324u); /* the array itself (indexed [idx*2 + 0x820324]) */
        const int32_t diff = static_cast<int32_t>(words[9 * cell]) - static_cast<int32_t>(words[team + 9 * cell]);
        if (diff > 0) {
            const int32_t found = S4R_AIMapCell_SearchTable807724_51D150(static_cast<int32_t>(pos & 0xFFFFu),
                                                                        static_cast<int32_t>(pos) >> 16, 13, owner);
            if (found > 0) {
                const uint32_t moved = field7C + 0x32u;
                field7C = moved;
                if (moved <= tick)
                    field7C = tick + 10u;
                const int32_t fx = found & 0xFFFF;
                const int32_t fy = found >> 16;
                const int32_t index = game::map::Landscape::Get().Size() * fy + fx;
                const uint16_t cellWord = GAME_VAR(uint16_t *, 0x00681E08)[index];
                ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, uint32_t, uint32_t))VFUNC(sub, 3))(
                    sub, settler, cellWord, 4u);
                return ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int32_t, int32_t))0x0044EBD0)(
                    this, settler, fx, fy);
            }
        }
    }

    if (settler->health < 8) {
        uint8_t *clock = reinterpret_cast<uint8_t *>(GAME_VAR(void *, 0x00A32A04));
        *reinterpret_cast<uint32_t *>(clock + 0x50) += 1u;
        uint32_t &seed = *reinterpret_cast<uint32_t *>(clock + 0x4C);
        seed = seed * 0x6C078965u + 1u;
        const uint32_t amount = ((seed >> 16) & 0x40u) + 0x18u;
        ((void (CC_THISCALL *)(void *, uint32_t))VFUNC(settler, 6))(settler, amount);
        SendHjbPosition(settler);
        ((void (CC_THISCALL *)(void *))VFUNC(settler, 14))(settler);
        const int32_t r = ((int32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0044E940)(this, settler);
        ((void (CC_THISCALL *)(void *, int32_t))VFUNC(settler, 13))(settler, r);
        SendHjbPosition(settler);
        return ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(sub, 4))(sub, settler);
    }

    if ((game::simulation::Bits(settler->flags) & 0x00C00000u) != 0) {
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *))0x0045B860)(this, settler);
    } else {
        const uint32_t first = *reinterpret_cast<uint32_t *>(GAME_VAR(void *, 0x00A326C0));
        ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, uint32_t, int32_t))0x0047B780)(sub, settler, first, 0x10);
    }
    if (mode38 == 0) {
        const int32_t f70 = static_cast<int32_t>(field70);
        if (f70 > 0)
            return field70;
    }
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
    field70 = pos;
    return pos;
}

/* 0x44E4A0 (thiscall, no arguments; ret; virtual slot 39): returns true. */
bool CHJBRole::Slot39()
{
    return true;
}

/* 0x44E490 (thiscall, no arguments, ret; virtual slot 6): returns the dword at the global 0x629C6C. */
int32_t CHJBRole::Slot6()
{
    return GAME_VAR(int32_t, 0x00629C6C);
}

/* 0x44E8E0 (thiscall, one argument; ret 4; virtual slot 17 of the second vtable): see the header. The word at +0x12 is read
   from the raw bytes, as the header does not declare it. */
int32_t CHJBRole::Slot17(int32_t amount)
{
    const int32_t goal = ((int32_t (CC_THISCALL *)(CHJBRole *, int32_t))0x00452DF0u)(this, amount);
    if (goal <= 0) {
        return 0;
    }
    const int32_t step = goal <= 3 ? 1 : goal - 3;
    const uint16_t id = word12;
    const game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[id];
    if (object == nullptr) {
        return 0;
    }
    const uint8_t health = object->health;
    if (health <= 1) {
        return 0;
    }
    return step < static_cast<int32_t>(health) ? step : static_cast<int32_t>(health) - 1;
}

void CC_THISCALL S4R_CHJBRole_Slot3(CHJBRole *self, game::simulation::ObjectBase *settler)
{
    self->Slot3(settler);
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_THISCALL S4R_CHJBRole_Slot7(CHJBRole *self, game::simulation::ObjectBase *settler)
{
    const uint32_t result = self->Slot7(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_THISCALL S4R_CHJBRole_Slot39(CHJBRole *self)
{
    const bool result = self->Slot39();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CHJBRole_Slot6(CHJBRole *self)
{
    const int32_t result = self->Slot6();
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_CHJBRole_Slot17(CHJBRole *self, int32_t amount)
{
    const int32_t result = self->Slot17(amount);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x44E4B0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2 of the vtable 0x5C768C (at +0), the scalar
   deleting destructor. The object is freed only with bit 0 of the flags. */
CHJBRole *CHJBRole::ScalarDeleting(unsigned flags)
{
    DestructorBody();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

/* 0x44E4D0 (thiscall, no arguments; ret 0): the stores of the original (0x5C7730 at +0, 0x5C7718 at +0x30), then the jump to the
   soldier's destructor body 0x45B2D0, here a call by address (the original's tail jump). */
void CHJBRole::DestructorBody()
{
    vtable = 0x005C7730;
    *reinterpret_cast<uintptr_t *>(reinterpret_cast<uint8_t *>(this) + 0x30) = 0x005C7718;
    ((void (CC_THISCALL *)(void *))0x0045B2D0)(this);
}

CHJBRole *CC_THISCALL S4R_CHJBRole_ScalarDeleting(CHJBRole *self, unsigned flags)
{
    CHJBRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CHJBRole_DestructorBody(CHJBRole *self)
{
    self->DestructorBody();
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CHJBRole_Dump(CHJBRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
