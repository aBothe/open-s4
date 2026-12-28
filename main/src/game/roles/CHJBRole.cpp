/**
 * @file CHJBRole.cpp
 * @brief CHJBRole (slot 39, 0x44E4A0)
 */

#include "engine/ExeImage.hpp"
#include "game/map/TileRecord.hpp"
#include "game/ai/AIMaskTables.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/roles/settlers/CSoldierRole.hpp"
#include "s4.h"
#include "game/roles/CWarriorBehavior.hpp"
#include "game/roles/settlers/CSquadLeaderRole.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/EntityConstants.hpp"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/roles/CHJBRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/CGameClock.hpp"
#include "game/CPlayerManager.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/ai/AIMapCells.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/SpiralSearch.hpp"
#include "game/map/HexDistance.hpp"
#include "game/astar/RangeTally.hpp"
#include "game/AlertSlots.hpp"
#include "game/simulation/CLogic.hpp"
#include "msvc6_stream.h"
#include "game/CGameType.hpp"
#include "game/cheats/CHJBMgr.hpp"
#include "game/states/CStateGame.hpp"
#include "game/map/CFogging.hpp"

/* the logic's sender (CLogic +0x24) gets its slot 4 with (code, 0, x, y, 0, 0, 0); returns eax. The sender is read from the
   logic at each call, as the originals do. */
static uint32_t SendToLogic(uint32_t code, uint32_t x, uint32_t y)
{
    void *sender = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
    return ((uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t))VFUNC(sender, 4))(
        sender, code, 0u, x, y, 0u, 0u, 0u);
}

/* the random step of the clock object at 0xA32A04: the counter at +0x50 goes up, the seed at +0x4C becomes
   seed * 0x6C078965 + 1. Returns the new seed. */
static uint32_t StepSeed()
{
    uint8_t *clock = reinterpret_cast<uint8_t *>(static_cast<void *>(game::states::game::CStateGame::Current()));
    *reinterpret_cast<uint32_t *>(clock + 0x50) += 1u;
    uint32_t &seed = *reinterpret_cast<uint32_t *>(clock + 0x4C);
    seed = seed * 0x6C078965u + 1u;
    return seed;
}

/* the position of the settler (packed: x low word, y high word) sent with code 0x4C to the logic's sender; returns eax */
static uint32_t SendHjbPosition(game::simulation::ObjectBase *settler)
{
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
    const uint32_t x = pos & 0xFFFFu;
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    return SendToLogic(0x4Cu, x, static_cast<uint32_t>(y));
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
    stream << ' ' << nextHealTick << ' ';
    stream << ' ' << nextSearchTick << ' ';
}

/* 0x44E690 (thiscall, one argument: the settler; ret 4): see the header. The original's steps: a null settler returns at once;
   0x45B710 (thiscall, one argument, ret 4; the shared goal setter, by address) runs first; then, unless the flag 0x04000000
   is set, the three stores and the call of slot 0 of the object at 0x629BCC. */
void CHJBRole::Slot3(game::simulation::ObjectBase *settler)
{
    if (settler == nullptr)
        return;
    reinterpret_cast<game::roles::settlers::CShamanRole *>(this)->SetGoalEntry(settler); /* 0x45B710 */
    if (settler->HasFlag(game::simulation::ObjectFlags::OutOfAction))
        return;
    game::cheats::CHJBMgr::ActivePlayer() = static_cast<int>(settler->Player());
    ::game::cheats::CHJBMgr::ResetFlag() = static_cast<uint32_t>(settler->id);
    game::cheats::CHJBMgr::Current()->Enabled();   /* vtable slot 0 (CHJBMgr has no subclass); the bool is not read */
}

/* 0x44E6D0 (thiscall, one argument: the settler; ret 4; virtual slot 7; returns eax). Steps, as the original:
   1. When pendingJob is set it is cleared and the primary's slot 10 runs on the settler; the result is returned unless state is 0x1B.
   2. When the clock tick is past nextHealTick, nextHealTick moves on by 0x14 (or to tick + 10 when that is not past the tick) and the
      settler's slot 6 (AddHealth) gets 1.
   3. When the tick is past nextSearchTick and the cell word of the settler's cell minus the word of its team's cell is positive, the
      cell search (cdecl, 0x51D150, the settler's position, radius 13, the owner) finds a cell (found > 0): nextSearchTick moves on by
      0x32 (or to tick + 10), the second base's slot 3 runs with (settler, the cell word at 0x681E08, 4), and SendAndSearch
      (0x44EBD0, the settler, fx, fy) gives the result.
   4. Health below 8: the random seed is stepped (StepSeed), and the settler gets AddHealth(((seed >> 16) & 0x40) + 0x18). The
      sender sends the position, the settler is UnregisterAndHold, ChoosePosition (0x44E940) gives the position for
      SetPosAndRegister, the sender sends the position again, and the second base's slot 4 (with the settler) is the result.
   5. Health 8 or more: the flags & 0xC00000 call 0x45B860 (thiscall, the settler); otherwise 0x47B780 (thiscall on the second base,
      the settler, the dword that the global at 0xA326C0 points to, 0x10). Then, when the second base's mode byte (this + 0x38) is
      0 and lastSettlerPosition is positive, lastSettlerPosition is the result; else the settler's position is stored in lastSettlerPosition and returned.
   Bug of the original kept: the settler is used without a null check. */
uint32_t CHJBRole::Slot7(game::simulation::ObjectBase *settler)
{
    if (pendingJob != 0) {
        pendingJob = 0;
        const uint32_t pendingResult = ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(this, 10))(this, settler);
        if (state != 0x1B)
            return pendingResult;
    }

    const uint32_t tick = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    if (tick > nextHealTick) {
        const uint32_t moved = nextHealTick + 0x14u;
        nextHealTick = moved;
        if (moved <= tick)
            nextHealTick = tick + 10u;
        settler->CallAddHealthCapped(1);
    }

    void *secondBase = reinterpret_cast<uint8_t *>(this) + 0x30;

    if (tick > nextSearchTick) {
        const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
        const uint32_t owner = static_cast<uint32_t>(settler->Player());
        const int32_t cell = (static_cast<int32_t>(pos) >> 20) * 64 + static_cast<int32_t>((pos >> 4) & 0xFFFu);
        const int32_t team = game::CPlayerManager::Team(static_cast<int>(owner));
        const int32_t diff = static_cast<int32_t>(static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[9 * cell]))
                             - static_cast<int32_t>(static_cast<uint16_t>(game::movement::WalkTables::CellShorts()[team + 9 * cell]));
        if (diff > 0) {
            const int32_t found = S4R_AIMapCell_SearchTable807724_51D150(static_cast<int32_t>(pos & 0xFFFFu),
                                                                        static_cast<int32_t>(pos) >> 16, 13, owner);
            if (found > 0) {
                const uint32_t moved = nextSearchTick + 0x32u;
                nextSearchTick = moved;
                if (moved <= tick)
                    nextSearchTick = tick + 10u;
                const int32_t fx = found & 0xFFFF;
                const int32_t fy = found >> 16;
                const int32_t index = game::map::Landscape::Get().Size() * fy + fx;
                const uint16_t cellWord = game::map::Landscape::Get().CellWords()[index];
                ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, uint32_t, uint32_t))VFUNC(secondBase, 3))(
                    secondBase, settler, cellWord, 4u);
                return SendAndSearch(settler, fx, fy);
            }
        }
    }

    if (settler->health < 8) {
        const uint32_t seed = StepSeed();
        const uint32_t amount = ((seed >> 16) & 0x40u) + 0x18u;
        settler->CallAddHealthCapped(static_cast<int32_t>(amount));
        SendHjbPosition(settler);
        settler->CallUnregisterAndHold();
        const int32_t position = ChoosePosition(settler);
        settler->CallSetPosAndRegister(position);
        SendHjbPosition(settler);
        return ((uint32_t (CC_THISCALL *)(void *, game::simulation::ObjectBase *))VFUNC(secondBase, 4))(secondBase, settler);
    }

    if (settler->HasFlag(game::simulation::ObjectFlags::Bit22 | game::simulation::ObjectFlags::Stunned)) {
        reinterpret_cast<game::roles::settlers::CSoldierRole *>(this)->RoleStep(settler);
    } else {
        const uint32_t gameTypeWord = *reinterpret_cast<uint32_t *>(static_cast<void *>(game::CGameType::Current()));
        static_cast<game::roles::CWarriorBehavior *>(secondBase)->Step(settler, gameTypeWord, 0x10);
    }
    if (mode38 == 0) {
        const int32_t lastPositionValue = static_cast<int32_t>(lastSettlerPosition);
        if (lastPositionValue > 0)
            return lastSettlerPosition;
    }
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
    lastSettlerPosition = pos;
    return pos;
}

/* 0x44E940 (thiscall, one argument: the settler; ret 4; int result). The object (ecx) is only saved and never used, so the member
   is static. The steps, as the original:
   - the settler's cell (x low word, y high word, the map width at 0x6829A8) gives its id: the low word of the 20-byte record at
     0x9040FC that the cell word of 0x681DFC selects;
   - for radius 32, 30, ... (the loop stops after radius 10, or early at radius 20 or less when a better score was found):
     the seed is stepped (StepSeed); the candidate is (x + dx, y + dy) with dx = (r & 0xF) + radius, negated when bit 8 of
     r = seed >> 16 is set, and dy = ((r >> 4) & 0xF) + radius, negated when bit 9 is set. 0x44EAC0 (stdcall, three arguments
     (x, y, id), ret 0xC; not rebuilt, called by address) gives a packed position of a cell or -1;
   - when it is above 0, RangeTally::Count and RangeTally::CountLinked (radius 15, the settler's player) are taken around the
     candidate, and score = HexDistance(x - cx, y - cy) + out1[1] - 2 * out1[2] - out2[2] (out1 from Count, out2 from
     CountLinked). A score above the best (initially -1000000, strictly greater wins) keeps the candidate;
   - the result: when the best x is above 0, (best y << 16) + best x; else the settler's position. */
int32_t CHJBRole::ChoosePosition(game::simulation::ObjectBase *settler)
{
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
    const int32_t x = static_cast<int32_t>(pos & 0xFFFFu);
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    const int32_t cell = game::map::Landscape::Get().Size() * y + x;
    const uint16_t *cells = game::map::Landscape::Get().TileIds();
    const uint32_t id = game::map::TileRecord::At(cells[cell]).SectorKey();

    int32_t bestScore = -1000000; /* 0xFFF0BDC0 */
    int32_t bestX = -1;
    int32_t bestY = -1;
    int32_t radius = 0x20;
    do {
        const uint32_t seed = StepSeed();
        const uint32_t seedDraw = seed >> 16;
        int32_t dx = static_cast<int32_t>(seedDraw & 0xFu) + radius;
        if ((seedDraw & 0x100u) != 0)
            dx = -dx;
        int32_t dy = static_cast<int32_t>((seedDraw >> 4) & 0xFu) + radius;
        if ((seedDraw & 0x200u) != 0)
            dy = -dy;

        const int32_t res = FindKeyCell(x + dx, y + dy, id);
        if (res > 0) {
            const int32_t candX = res & 0xFFFF;
            const int32_t candY = res >> 16;
            const int32_t owner = static_cast<int32_t>(settler->Player());
            uint32_t out1[6];
            uint32_t out2[4];
            game::astar::RangeTally::Count(out1, candX, candY, 15, owner);
            game::astar::RangeTally::CountLinked(out2, candX, candY, 15, owner);
            const uint32_t dist = static_cast<uint32_t>(game::map::HexDistance(x - candX, y - candY));
            const int32_t score = static_cast<int32_t>(dist + out1[1] - 2u * out1[2] - out2[2]);
            if (score > bestScore) {
                bestScore = score;
                bestX = candX;
                bestY = candY;
                if (radius <= 0x14)
                    break;
            }
        }
        radius -= 2;
    } while (radius > 8);

    if (bestX > 0)
        return static_cast<int32_t>((static_cast<uint32_t>(bestY) << 16) + static_cast<uint32_t>(bestX));
    return static_cast<int32_t>(pos);
}

/* 0x44EAC0 (stdcall, three stack arguments: x, y, key; ret 0xC; returns the packed cell (y << 16) + x, or -1). ecx is not read.
   The steps, as the listing:
   - key <= 0 (signed) gives -1.
   - The ring at 0x66E6ED (four bytes an entry: dx at 4i - 1, dy at 4i) runs for i = 0 .. count, both ends included; count is the
     word at 0x66E5FA.
   - The cell (x + dx, y + dy) must be inside the map (unsigned compares). Its tile word (the grid 0x681DFC) selects the 20-byte record
     at 0x9040FC, and the low word of the record must equal the key. The cell's word in the grid 0x681E08 must be 0.
   - A cell whose word in the grid 0x68299C is above 0 is the result at once. Otherwise the first such cell is kept as a fallback
     (while bestX is still below 0).
   - Nothing found: -1. */
int32_t CHJBRole::FindKeyCell(int32_t x, int32_t y, uint32_t key)
{
    if (static_cast<int32_t>(key) <= 0)
        return -1;

    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t count = static_cast<int32_t>(*reinterpret_cast<const uint16_t *>(uintptr_t(EXE_ADDRESS(0x0066E5FAu))));
    const int8_t *ring = game::CellOffsetTable::Steps();
    int32_t bestX = -1;
    int32_t bestY = -1;
    int32_t i = 0;
    while (i <= count) {
        const int32_t cx = x + ring[4 * i - 1];
        const int32_t cy = y + ring[4 * i];
        ++i;
        if (static_cast<uint32_t>(cx) >= static_cast<uint32_t>(width) || static_cast<uint32_t>(cy) >= static_cast<uint32_t>(width))
            continue;
        const int32_t cell = width * cy + cx;
        const uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
        const uint32_t recordKey = game::map::TileRecord::At(tile).SectorKey();
        if (recordKey != key)
            continue;
        if (game::map::Landscape::Get().CellWords()[cell] != 0)
            continue;
        if (game::map::Landscape::Get().PassWords()[cell] > 0) {
            bestX = cx;
            bestY = cy;
            break;
        }
        if (bestX < 0) {
            bestX = cx;
            bestY = cy;
        }
    }
    if (bestX < 0)
        return -1;
    return static_cast<int32_t>((static_cast<uint32_t>(bestY) << 16) + static_cast<uint32_t>(bestX));
}

/* 0x44EBD0 (thiscall, three stack arguments: the settler, fx, fy; ret 0xC; returns eax). The object (ecx) is not used, so the
   member is static. The steps, as the original:
   1. The logic's sender gets slot 4 with (0x2A, fx, fy).
   2. The spiral search 0x51E280 (thiscall; the context below; one stack argument: the out pointer of the found object),
      rebuilt as game::map::SpiralSearch::Step, runs. When it returns a false low byte, its eax is the result.
   3. Loop, at most six times: the seed is stepped; amount = ((seed >> 16) & 7) + 12. When the found object's owner is the
      dword at 0x7D2080, AlertSlots::Add (0x7792F8, rebuilt) takes its position. Slot 8 of the found object runs with amount.
      The sender gets slot 4 with (0x38, found x, found y); the sixth result is returned. Otherwise 0x51E280 runs again: a
      false low byte returns its eax, a true one repeats the loop.
   The EH frame of the original is not reproduced (it has none in its listing). */
uint32_t CHJBRole::SendAndSearch(game::simulation::ObjectBase *settler, int32_t fx, int32_t fy)
{
    SendToLogic(0x2Au, static_cast<uint32_t>(fx), static_cast<uint32_t>(fy));

    const uint32_t owner = settler->Player();
    game::map::SpiralSearch ctx{};
    ctx.Init(fx, fy, 6u); /* kind 6: count = ::game::map::CFogging::SpreadCount() (0x66E5D6) */
    ctx.mask = game::ai::AIMaskTables::SearchMasks()[owner];
    ctx.limit = 0xFCu;

    game::simulation::ObjectBase *found = nullptr;
    uint32_t result = ctx.Step(&found);
    if (static_cast<uint8_t>(result) == 0)
        return result;

    uint32_t visits = 0;
    for (;;) {
        const uint32_t seed = StepSeed();
        const uint32_t amount = ((seed >> 16) & 7u) + 0xCu;
        if (found->Player() == static_cast<uint32_t>(game::CPlayerManager::LocalPlayer())) {
            const uint32_t foundPos = *reinterpret_cast<const uint32_t *>(&found->pos);
            game::AlertSlots::Instance().Add(static_cast<int32_t>(foundPos & 0xFFFFu),
                                                                    static_cast<int32_t>(foundPos) >> 16);
        }
        found->CallSubHealth(static_cast<int>(amount));
        const uint32_t sent = SendToLogic(0x38u, static_cast<uint32_t>(ctx.foundX), static_cast<uint32_t>(ctx.foundY));
        ++visits;
        if (visits >= 6)
            return sent;
        result = ctx.Step(&found);
        if (static_cast<uint8_t>(result) == 0)
            return result;
    }
}

/* 0x44E4A0 (thiscall, no arguments, ret; virtual slot 39): returns true. */
bool CHJBRole::Slot39()
{
    return true;
}

/* 0x44E490 (thiscall, no arguments, ret; virtual slot 6): returns the dword at the global 0x629C6C. */
int32_t CHJBRole::Slot6()
{
    return CHJBRole::GlobalReturned();
}

/* 0x44E8E0 (thiscall, one argument; ret 4; virtual slot 17 of the second vtable): see the header. The word at +0x12 is read
   from the raw bytes, as the header does not declare it. */
int32_t CHJBRole::Slot17(int32_t amount)
{
    const int32_t goal = reinterpret_cast<game::roles::ISelectableSettlerRole *>(this)->AdjustForGoal(amount); /* 0x452DF0 */
    if (goal <= 0) {
        return 0;
    }
    const int32_t step = goal <= 3 ? 1 : goal - 3;
    const uint16_t id = healthObjectId;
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

int32_t CC_THISCALL S4R_CHJBRole_ChoosePosition(CHJBRole *self, game::simulation::ObjectBase *settler)
{
    (void)self;
    const int32_t result = CHJBRole::ChoosePosition(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

uint32_t CC_THISCALL S4R_CHJBRole_SendAndSearch(CHJBRole *self, game::simulation::ObjectBase *settler, int32_t fx, int32_t fy)
{
    (void)self;
    const uint32_t result = CHJBRole::SendAndSearch(settler, fx, fy);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_STDCALL S4R_CHJBRole_FindKeyCell(int32_t x, int32_t y, uint32_t key)
{
    const int32_t result = CHJBRole::FindKeyCell(x, y, key);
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

/* 0x44E450 (thiscall, no arguments; ret 0; returns this): the constructor. The base constructor (0x45D170, the squad leader's
   S4R_CSquadLeaderRole_Construct) runs on the same object, then the vptr 0x5C768C, zero in +0x74, +0x78 and +0x7C, and the
   vptr 0x5C7674 at +0x30. */
CHJBRole *CHJBRole::Construct()
{
    S4R_CSquadLeaderRole_Construct(reinterpret_cast<game::roles::settlers::CSquadLeaderRole *>(this));
    vtable = EXE_ADDRESS(0x005C768C);
    field74 = 0;
    nextHealTick = 0;
    nextSearchTick = 0;
    *reinterpret_cast<uintptr_t *>(reinterpret_cast<uint8_t *>(this) + 0x30) = EXE_ADDRESS(0x005C7674);
    return this;
}

CHJBRole *CC_THISCALL S4R_CHJBRole_Construct(CHJBRole *self)
{
    CHJBRole *result = self->Construct();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x44E4D0 (thiscall, no arguments; ret 0): the stores of the original (0x5C7730 at +0, 0x5C7718 at +0x30), then the jump to the
   soldier's destructor body 0x45B2D0, here a direct call (the original's tail jump). */
void CHJBRole::DestructorBody()
{
    vtable = EXE_ADDRESS(0x005C7730);
    *reinterpret_cast<uintptr_t *>(reinterpret_cast<uint8_t *>(this) + 0x30) = EXE_ADDRESS(0x005C7718);
    reinterpret_cast<game::roles::settlers::CSoldierRole *>(this)->DestructorBody();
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

/* 0x44E550 (thiscall, one argument: the stream; ret 4; returns this): the load constructor. The original enters EH state 0 after
   the base load; the unwind action is CSquadLeaderRole::DestructorBody (0x44E530, on this). The base is CSquadLeaderRole::Load
   (0x45D1A0). Then the vtable 0x5C768C, the second vptr 0x5C7674 at +0x30, the version (must be 1) and the dwords +0x74, +0x78, +0x7C. */
CHJBRole *CHJBRole::ConstructForLoad(msvc6::IStream &stream)
{
    game::roles::settlers::CSquadLeaderRole *const base = reinterpret_cast<game::roles::settlers::CSquadLeaderRole *>(this);
    base->Load(stream);
    msvc6::UnwindGuard onThrow([base] { base->DestructorBody(); });
    vtable = EXE_ADDRESS(0x005C768Cu);
    vtable30 = EXE_ADDRESS(0x005C7674u);

    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (&field74);
    stream >> (&nextHealTick);
    stream >> (&nextSearchTick);
    onThrow.Dismiss();
    return this;
}

CHJBRole *CC_THISCALL S4R_CHJBRole_ConstructForLoad(CHJBRole *self, void *stream)
{
    CHJBRole *const result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CHJBRole_Dump(CHJBRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
