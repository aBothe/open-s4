/**
 * @file CGeologistRole.cpp
 * @brief CGeologistRole (RTTI, vtable 0x5C7424, role id 0xC; the geologist), derived from ISelectableSettlerRole
 * @details
 *   `src/game/roles/settlers/CGeologistRole.cpp` (with `CGeologistRole.hpp`)
 *   Construct (0x44C8D0: ISelectableSettlerRole::Construct, the byte +0x30 (undefined in the original, stored as 0; BUGS.md row 138), the list sentinel at +0x34, the dword +0x38 = 0; hooked). Its stream constructor Load (0x44CA90: ISelectableSettlerRole::Load first, the byte +0x30 from the stale stream slot (BUGS.md row 140), the list sentinel, the vtable, the version 1 check, the entries via `ReadEntityObject` and `EntityTaskList::PushBack`, queueSkipCount and the ints +0x3C to +0x4C; hooked). Not rebuilt: the EH cleanup frame of 0x44CA90 (0x5B3493). Original: the destructor body 0x44C980 (called by address by the rebuilt scalar deleting destructor 0x44C960), the save, the state machines (see the .cpp header). Checked: checkrets 2157 hooks, 0 mismatches; seed trace dark-test (`1-dark-test.map`) 6/6 IDENTICAL with the hook skipped and on. The loader is not run in any test.
 */

/* CGeologistRole.cpp - CGeologistRole (CGeologistRole.hpp): 0x44C8D0 (Construct), 0x44C950 (TypeId), 0x44C940 (Kind), 0x44CDC0 (BeginWalk),
   0x44CE10 (CreateWalk), 0x452D90, 0x452DA0, 0x452DB0, 0x452DD0 (the flag word), 0x44CA90 (Load, the stream constructor).
   Rebuilt also: slot 3 ResetQueue (0x44CD50), slot 9 ReleaseStep (0x44D1B0), the destructor body DestroyBody (0x44C980),
   the cell test CellTest (0x44D7C0) and the target search SearchTarget (0x44D550).
   Also rebuilt: the deposit report ReportDeposits (0x44D940), called by WorkStep (state 16).
   Not rebuilt yet (original code, see the header): the save 0x44CBD0 (rebuilt elsewhere), slot 17 (0x452DF0). */
#include "game/CPlayerManager.hpp"
#include "s4.h"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CGeologistRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/map/Landscape.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/CEventHelper.hpp"
#include "game/roles/RoleEvent.hpp"
#include "CInputProcessor.hpp"
#include "msvc6_stream.h"
#include "game/ai/CAIMain.hpp"
#include "game/simulation/CDecoObjects.hpp"

using game::simulation::ObjectFlags;
using game::simulation::CObjectList;

/* original functions still called (their stack cleanup as in the disassembly) */
#define GEOLOGIST_TYPE_ID  GAME_VAR(int, 0x00629B9C)   /* the role's type id (slot 0) */

#define GEOLOGIST_FIELD50_WALK 0xC1      /* +0x50 after BeginWalk; its meaning is not known */

namespace game {
namespace roles {
namespace settlers {

/* 0x44C8D0 (thiscall, no arguments; ret 0; returns this) */
CGeologistRole *CGeologistRole::Construct()
{
    ISelectableSettlerRole::Construct();
    char *s = reinterpret_cast<char *>(this);
    /* the original copies the byte [esp+0x07] of its own frame into +0x30; no instruction writes that slot, so the value is
       undefined (BUGS.md row 138). The rebuild stores 0. */
    queue.allocator = 0;
    void *sentinel = InitListSentinel(game_new(0x20));
    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(sentinel);
    queue.size = 0;
    *(void **)s = (void *)0x005C7424;
    return this;
}

/* 0x44CA90 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor (the save load). The same shape
   as CGardenerRole::Load (0x44B730). The byte +0x30 is copied from the stale stream slot (BUGS.md row 140). The EH cleanup
   frame of the original (0x5B3493) is not rebuilt: it frees a partly read list when a read throws. */
CGeologistRole &CGeologistRole::Load(msvc6::IStream &stream)
{
    ISelectableSettlerRole::Load(stream);
    queue.allocator = (uint8_t)(uintptr_t)&stream; /* bug of the original kept (BUGS.md row 140) */

    queue.sentinel = static_cast<game::tasks::EntityTaskNode *>(InitListSentinel(game_new(0x20)));
    queue.size = 0;
    *reinterpret_cast<void **>(this) = (void *)0x005C7424;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        queue.PushBack(entity);
    }

    queueSkipCount = game::roles::ReadByteField(stream);
    stream >> &field3C;
    stream >> &field40;
    stream >> &field44;
    stream >> &field48;
    stream >> &field4C;
    return *this;
}

/* 0x44C950 (thiscall, no arguments; ret 0) */
int CGeologistRole::TypeId()
{
    return GEOLOGIST_TYPE_ID;
}

/* 0x44C940 (thiscall, no arguments; ret 0) */
game::roles::SettlerRoleId CGeologistRole::Kind()
{
    return game::roles::SettlerRoleId::GEOLOGIST;
}

/* 0x44CDC0 (thiscall, one argument: the settler; ret 4) */
void CGeologistRole::BeginWalk(game::simulation::ObjectBase *settler)
{
    settlerId = settler->id;
    targetPos = 0;
    settler->AddFlag(ObjectFlags::SettlerGoal | ObjectFlags::Bit16 | ObjectFlags::Bit17);
    /* the walk's cleanup on the settler (0x526010, the walker's Reregister; the original passes the settler here too) */
    reinterpret_cast<game::movement::CWalking *>(settler)->Reregister();
    field3C = 0;
    field40 = 0;
    targetPos = 0;
    field44 = 0;
    field48 = 0;
    field4C = 0;
    field50 = GEOLOGIST_FIELD50_WALK;
}

/* 0x44CE10 (thiscall, one argument: the settler; ret 4; returns the walk) */
game::movement::CWalking *CGeologistRole::CreateWalk(game::simulation::ObjectBase *settler)
{
    int kind = (uint8_t)settler->Player();
    game::movement::CWalking *walk = game::movement::CWalking::Create(0, kind);
    walk->SetPosition(-1, 0); /* slot 2 (0x523A20), the same function in all five walker vtables: a direct call */
    return walk;
}

/* 0x44CD50 (virtual slot 3; thiscall, one argument: the settler; ret 4): the queue reset (see the header) */
void CGeologistRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    reinterpret_cast<game::movement::CWalking *>(settler)->Reregister(); /* 0x526010 */
    game::simulation::MovingEntity &mover = MovingOf(settler);
    if (queue.size != 0) {
        mover.word48 = 0xFFFF;
        mover.taskList = &queue;
    }
    mover.task = (mover.taskList != nullptr) ? mover.taskList->sentinel->next : nullptr;
    if (queueSkipCount != 0) {
        do {
            mover.task = mover.task->next;
            queueSkipCount--;
        } while (queueSkipCount != 0);
    }
    field50 = GEOLOGIST_FIELD50_WALK;
}

/* 0x44D1B0 (virtual slot 9; thiscall, one argument: the settler; ret 4): the step after a release (see the header) */
void CGeologistRole::ReleaseStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    game::tasks::EntityTaskList *record = mover.taskList;
    /* bug of the original kept: the sentinel is read before the queue ref is tested, so a 0 ref crashes here */
    game::tasks::EntityTaskNode *sentinel = record->sentinel;
    if (mover.task == sentinel)
        mover.task = (record != nullptr) ? sentinel->next : nullptr;
    game::roles::ISettlerRole::LogicStep(settler);
}

/* 0x44CBD0 (thiscall, one argument: the stream; ret 4). Steps as the original: 1. the base dump 0x452D30
   (ISelectableSettlerRole::Dump, called directly); 2. ' ' 1 ' '; 3. ' ' the queue's size (unsigned) ' '; 4. each queue
   entry's virtual slot 1 with the stream, in list order; 5. ' ' the index of the owner's cursor (a byte) ' ', as int; 6. the
   ints +0x3C, +0x40, +0x44, +0x48, +0x4C, each as ' ' value ' '.
   Step 5 (0x44CC3E to 0x44CCC0): the owner is CObjectList[settlerId]; its cursor (MovingEntity task, +0x5C) is searched in the
   queue from the first entry: the index is the number of entries before it, or the whole count when it is not in the list.
   The index is 0 when the list (or the size at the start) is empty, and when it is not below the size (the byte is then 0). */
void CGeologistRole::Dump(msvc6::OStream &stream)
{
    ISelectableSettlerRole::Dump(stream);
    stream << ' ' << 1u << ' ';
    const uint32_t startSize = queue.size;
    stream << ' ' << startSize << ' ';
    game::tasks::EntityTaskNode *sentinel = queue.sentinel;
    for (game::tasks::EntityTaskNode *node = sentinel->next; node != sentinel; node = node->next) {
        game::tasks::CEntityTask *task = &node->record;
        ((void (CC_THISCALL *)(void *, void *))VFUNC(task, 1))(task, &stream);
    }

    uint8_t index = 0; /* the byte of the original (inc cl wraps at 256) */
    if (startSize != 0 && sentinel->next != sentinel) {
        game::simulation::ObjectBase *owner = CObjectList::Instance()[settlerId];
        game::tasks::EntityTaskNode *cursor = MovingOf(owner).task;
        game::tasks::EntityTaskNode *node = sentinel->next;
        do {
            if (node == cursor)
                break;
            node = node->next;
            ++index;
        } while (node != sentinel);
    }
    if (static_cast<uint32_t>(index) >= queue.size)
        index = 0;
    stream << ' ' << static_cast<int>(index) << ' ';

    stream << ' ' << field3C << ' ';
    stream << ' ' << field40 << ' ';
    stream << ' ' << field44 << ' ';
    stream << ' ' << field48 << ' ';
    stream << ' ' << field4C << ' ';
}

/* 0x452D90 (thiscall, no arguments; ret 0) */
uint32_t CGeologistRole::Flags()
{
    return Word2C();
}

/* 0x452DA0 (thiscall, one argument: the value; ret 4) */
uint32_t CGeologistRole::SetFlags(uint32_t value)
{
    Word2C() = (uint16_t)value;
    return value & 0xFFFF;
}

/* 0x452DB0 (thiscall, one argument: the bits; ret 4) */
uint32_t CGeologistRole::AddFlags(uint32_t bits)
{
    Word2C() |= (uint16_t)bits;
    return Word2C();
}

/* 0x452DD0 (thiscall, one argument: the bits; ret 4) */
uint32_t CGeologistRole::ClearFlags(uint32_t bits)
{
    Word2C() &= (uint16_t)~bits;
    return Word2C();
}

/* the word at +0x2C (see the header) */
uint16_t &CGeologistRole::Word2C()
{
    return word2C;
}

/* the target's mark (0x44CE86, 0x44CFFD and 0x44D22F): clears the bit 0x20 of the landscape cell at the packed position (x low
   word, y high word), then of the cell above it (y - 1). The cells are one byte each: the cell index is y * Size() + x. */
static void ClearTargetMark(int packed)
{
    const int32_t width = game::map::Landscape::Get().Size();
    uint8_t *cells = game::map::Landscape::Get().CellFlags();
    const int32_t x = packed & 0xFFFF;
    const int32_t y = packed >> 16;
    cells[width * y + x] &= 0xDF;
    cells[width * (y - 1) + x] &= 0xDF;
}

/* 0x44D7C0 (stdcall-like: four stack arguments x, y, a, b; ret 0x10; returns al; ecx is not read, so static; a is not read).
   The cell test of the logic step. The order of the original: the cell (x, y) must be inside the map (unsigned); the tile
   record of the cell (4 bytes at 0x6829A0, the high nibble of byte +1) must be 0x20; the tile words (0x6829A4) of the cell, its
   left and right neighbours, the cell above (and its left neighbour) and the cell below (and its right neighbour) must all be 0.
   With b 0 the flag byte (0x681CF0) mask is 0x79; with b set the cell needs bit 0x20 and the mask is 0x59. A set mask bit fails.
   The word of 0x681E08 must be 0, or b must be set. */
bool game::roles::settlers::CGeologistRole::CellTest(int x, int y, int a, bool b)
{
    (void)a;
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (!(static_cast<uint32_t>(x) < width && static_cast<uint32_t>(y) < width))
        return false;
    const uint32_t index = width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const uint8_t *records = game::map::Landscape::Get().Bytes();
    if ((records[index * 4 + 1] & 0xF0) != 0x20)
        return false;

    const uint16_t *tiles = game::map::Landscape::Get().ObjectStore();
    if (tiles[index] != 0 || tiles[index - 1] != 0 || tiles[index + 1] != 0)
        return false;
    const uint32_t up = width * (static_cast<uint32_t>(y) - 1u) + static_cast<uint32_t>(x);
    if (tiles[up] != 0 || tiles[up - 1] != 0)
        return false;
    const uint32_t down = width * (static_cast<uint32_t>(y) + 1u) + static_cast<uint32_t>(x);
    if (tiles[down] != 0 || tiles[down + 1] != 0)
        return false;

    const uint8_t *flags = game::map::Landscape::Get().CellFlags();
    uint8_t mask = 0x79;
    if (b) {
        if ((flags[index] & 0x20) == 0)
            return false;
        mask = 0x59;
    }
    if ((flags[index] & mask) != 0)
        return false;
    if (game::map::Landscape::Get().CellWords()[index] == 0)
        return true;
    return b;
}

/* 0x44D550 (thiscall, one argument: the settler; ret 4; returns al). The order of the original:
   - the settler's tile record key (low word of the record of the tile at the cell) must equal the key of the cell above it;
     otherwise false;
   - for the 0x40 spiral offsets from field48 (dy at the byte, dx at the byte before it; the table at 0x66E6ED, four bytes each):
     the candidate (x + dx, y + dy) passes CellTest(.., 0, 0) and CellTest(.., up, 1, 0); each passing candidate counts (the count
     stops the search after 0x20); the metric M = 3*((87C)^2 + (50(2D-C))^2) + (87A)^2 + (50(2B-A))^2 with
     A = cy - field40, B = cx - field3C, C = cy - y, D = cx - x (unsigned 32-bit wrap); the smallest M wins, the first on a tie stays;
   - no candidate: false. Otherwise the old target's marks are cleared (ClearTargetMark), the best cell and the cell above it are
     marked 0x20, field48 and field44 become 0, the target becomes the best cell, and true. */
bool game::roles::settlers::CGeologistRole::SearchTarget(game::simulation::ObjectBase *settler)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const uint16_t *tiles = game::map::Landscape::Get().TileIds();
    const uint32_t *records = reinterpret_cast<const uint32_t *>(0x009040FC);
    const int8_t *spiral = reinterpret_cast<const int8_t *>(0x0066E6ED);
    const int32_t x = settler->pos.X();
    const int32_t y = settler->pos.Y();

    const int32_t here = width * y + x;
    const int32_t above = width * (y - 1) + x;
    if ((records[tiles[here] * 5] & 0xFFFF) != (records[tiles[above] * 5] & 0xFFFF))
        return false;

    int32_t bestX = -1;
    int32_t bestY = 0;
    uint32_t bestMetric = 0xFFFFFFFFu;
    int32_t count = 0;
    const int32_t end = field48 + 0x40;
    for (int32_t i = field48; i < end; ++i) {
        const int32_t dy = spiral[4 * i];
        const int32_t dx = spiral[4 * i - 1];
        const int32_t cx = x + dx;
        const int32_t cy = y + dy;
        if (CellTest(cx, cy, 0, false) && CellTest(cx, cy - 1, 1, false)) {
            ++count;
            const uint32_t A = static_cast<uint32_t>(cy - field40);
            const uint32_t B = static_cast<uint32_t>(cx - field3C);
            const uint32_t C = static_cast<uint32_t>(cy - y);
            const uint32_t D = static_cast<uint32_t>(cx - x);
            const uint32_t c87 = 87u * C;
            const uint32_t d50 = 50u * (2u * D - C);
            const uint32_t a87 = 87u * A;
            const uint32_t b50 = 50u * (2u * B - A);
            const uint32_t metric = 3u * (c87 * c87 + d50 * d50) + a87 * a87 + b50 * b50;
            if (metric < bestMetric) {
                bestMetric = metric;
                bestX = cx;
                bestY = cy;
            }
        }
        if (count > 0x1F)
            break;
    }
    if (bestX == -1)
        return false;

    if (static_cast<int>(targetPos) != 0) {
        ClearTargetMark(static_cast<int>(targetPos));
        targetPos = 0;
    }
    uint8_t *cells = game::map::Landscape::Get().CellFlags();
    cells[width * bestY + bestX] |= 0x20;
    cells[width * (bestY - 1) + bestX] |= 0x20;
    field48 = 0;
    field44 = 0;
    targetPos = static_cast<int>((static_cast<uint32_t>(bestY) << 16) + static_cast<uint32_t>(bestX));
    return true;
}

/* 0x44CE40 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the work step (the name is from its use). The state
   switch has four cases (the table at 0x44CF18, the targets at 0x44CF04); the others do nothing. */
void CGeologistRole::WorkStep(game::simulation::ObjectBase *settler)
{
    switch (static_cast<int>(state)) {
    case 6:
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;
    case 13:
    case 31:
        game::roles::ISettlerRole::ReleaseStep(settler);
        return;
    case 16:
        if (static_cast<int>(targetPos) != 0) {
            ReportDeposits(settler);
            ClearTargetMark(static_cast<int>(targetPos));
            targetPos = 0;
        }
        game::roles::ISettlerRole::ReleaseStep(settler);
        return;
    default:
        return;
    }
}

/* 0x44D940 (thiscall, one argument: the settler; ret 4; the member is void because WorkStep, its only caller, does not read eax).
   The geologist's report. The steps, as the listing:
   1. c = the settler's cell (ObjectBase::CellIndex, pure; the original calls it twice); x = c % W and y = c / W (signed).
      b = the byte of the grid 0x681E0C at (x, y - 1). Its high nibble h gives the base code: 1 -> 0xC2, 2 -> 0xC8, 3 -> 0xC5,
      4 -> 0xCE, 5 -> 0xCB; any other h gives 0xC1 with no level. The level is (low nibble - 1, or 0 when it is 0) / 5.
      (The original compares the high nibble with itself before the low nibble is used: that branch is dead.)
   2. The deco manager 0x682A38 gets 0x40E8D0 (thiscall, five arguments, ret 0x14, not rebuilt) with (x, y - 1, base + level, 0, 1).
      When the third value is 0xC1 (the default), the function ends here.
   3. The settler's position is read again: sx (low word) and sy (high word, signed).
   4. A level of 2: the event sender (CLogic::Current() + 0x24) gets slot 4 with (0, 0x26, sx, sy, 0, 0, 0), thiscall.
   5. The ring at 0x66E6ED (four bytes an entry: dx at 4i - 1, dy at 4i, control at 4i + 1) runs for i = 1, 2, ... while the
      control byte of the entry is below 4. A cell (sx + dx, sy + dy) inside the map: its object id is the word of the grid
      0x6829A4; id 0 counts nothing; an object of kind DecoObject whose type is base .. base + 3 is counted.
      Bug of the original kept: a cell off the map does not advance the entry (0x44DB22). The same entry is tested again, so the
      loop never ends while its control byte stays below 4. The volatile read only keeps the compiler from assuming it ends.
   6. The settler's player must be the local player (0x7D2080), or the function ends.
   7. count >= 5: the message 0x78F (base 0xC2), 0x790 (0xC5), 0x791 (0xC8), 0x792 (0xCB) or 0x793 (0xCE) goes to the settler's
      player at (sx, sy). 1 <= count <= 4: ends when field50 already holds base; else field50 = base and the message 0x77F to
      0x783 goes out in the same order. count 0: nothing. */
void CGeologistRole::ReportDeposits(game::simulation::ObjectBase *settler)
{
    const int32_t width = game::map::Landscape::Get().Size();
    const int32_t cell = static_cast<int32_t>(settler->CellIndex());
    const int32_t x = cell % width;
    const int32_t y = cell / width;

    const uint8_t above = game::map::Landscape::Get().LevelBytes()[width * (y - 1) + x];
    const uint32_t high = above >> 4;
    int32_t level = above & 0xF;
    if (level > 0)
        --level;
    level /= 5;

    int32_t base = 0xC1;
    switch (high) {
    case 1: base = 0xC2; break;
    case 2: base = 0xC8; break;
    case 3: base = 0xC5; break;
    case 4: base = 0xCE; break;
    case 5: base = 0xCB; break;
    default: break;
    }
    const int32_t arg = (high >= 1 && high <= 5) ? base + level : 0xC1;
    /* 0x0040E8D0 (thiscall, five arguments, ret 0x14; rebuilt as CDecoObjects::MarkCell; the result is not read here) */
    game::simulation::CDecoObjects::Instance().MarkCell(x, y - 1, arg, 0, 1);
    if (arg == 0xC1)
        return;

    const uint32_t packed = *reinterpret_cast<const uint32_t *>(&settler->pos);
    const int32_t sx = static_cast<int32_t>(packed & 0xFFFFu);
    const int32_t sy = static_cast<int32_t>(packed) >> 16;

    if (level == 2) {
        void *sender = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(game::simulation::CLogic::Current()) + 0x24);
        ((void (CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, int32_t))VFUNC(sender, 4))(
            sender, 0, 0x26, sx, sy, 0, 0, 0);
    }

    int32_t count = 0;
    const int8_t *ring = reinterpret_cast<const int8_t *>(0x0066E6EDu);
    if (static_cast<uint8_t>(ring[5]) < 4) {
        int32_t i = 1;
        do {
            const int32_t cx = sx + ring[4 * i - 1];
            const int32_t cy = sy + ring[4 * i];
            if (static_cast<uint32_t>(cx) >= static_cast<uint32_t>(width) ||
                static_cast<uint32_t>(cy) >= static_cast<uint32_t>(width)) {
                /* bug of the original kept (0x44DB22): no advance, so the same entry is tested again */
                (void)*static_cast<const volatile int8_t *>(&ring[4 * i + 1]);
                continue;
            }
            const uint16_t id = game::map::Landscape::Get().ObjectStore()[width * cy + cx];
            if (id != 0) {
                const game::simulation::ObjectBase *obj = CObjectList::Instance()[id];
                if (obj->kind == game::simulation::ObjectKind::DecoObject && obj->type >= base && obj->type <= base + 3)
                    ++count;
            }
            ++i;
        } while (static_cast<uint8_t>(ring[4 * i + 1]) < 4);
    }

    const uint32_t player = settler->Player();
    if (static_cast<int32_t>(player) != game::CPlayerManager::LocalPlayer())
        return;

    int32_t index = -1;
    switch (base) {
    case 0xC2: index = 0; break;
    case 0xC5: index = 1; break;
    case 0xC8: index = 2; break;
    case 0xCB: index = 3; break;
    case 0xCE: index = 4; break;
    default: break;
    }

    if (count >= 5) {
        if (index >= 0)
            game::CTextMsgHandler::ShowMessageAt(0x78F + index, static_cast<int32_t>(player), sx, sy);
        return;
    }
    if (count == 0)
        return;
    if (field50 == base)
        return;
    field50 = base;
    if (index >= 0)
        game::CTextMsgHandler::ShowMessageAt(0x77F + index, static_cast<int32_t>(player), sx, sy);
}

/* 0x44D530 (thiscall, one argument: the settler; ret 4). The role's state (byte +4) becomes 0x11, then the settler registers
   for the logic update with 1. Called by LogicStep, state 13, when field44 passes 0x38. Reads no other field. */
void CGeologistRole::EnterWaitState(game::simulation::ObjectBase *settler)
{
    state = 0x11;
    settler->RegisterForLogicUpdate(1);
}

/* 0x44CF40 (thiscall, one argument: the settler; ret 4). Virtual slot 10: the logic step. See the header. The state switch
   (the table at 0x44D18C, the targets at 0x44D16C): states 7 and 10 share one code (0x44D077 and 0x44D121). */
void CGeologistRole::LogicStep(game::simulation::ObjectBase *settler)
{
    if (WalkCheck(settler))
        return;
    game::simulation::MovingEntity &mover = MovingOf(settler);
    SetCursor(settler, mover.task->record);

    switch (static_cast<int>(state)) {
    case 7:
    case 10:
        /* the walk: the frame is 1; the target is set from the step of the task when a step is not zero or below; the walk goes
           to the target (flags 0) and the state becomes 6 with the action Walk; then the base step */
        mover.frame = 1;
        if (stepX > 0 || stepY > 0)
            SetTargetPos(settler, stepX, stepY);
        WalkSettler(settler, static_cast<int>(targetPos), 0);
        state = 6;
        mover.action = game::EntityAction::Walk;
        BaseStep(settler);
        return;

    case 13: /* 0x44D098 */
        if (SearchTarget(settler)) {
            game::roles::ISettlerRole::ReleaseStep(settler);
            return;
        }
        field48 += 0x40;
        ++field44;
        if (field44 > 0x38) {
            EnterWaitState(settler);
            return;
        }
        mover.frame = 0;
        /* the cursor: the first node of the settler's list (0 without a list), then two nodes on, then the release step, which
           moves the cursor one node more (the original's order) */
        mover.task = (mover.taskList != nullptr) ? mover.taskList->sentinel->next : nullptr;
        mover.task = mover.task->next;
        mover.task = mover.task->next;
        game::roles::ISettlerRole::ReleaseStep(settler);
        return;

    case 16: /* 0x44D062 */
        mover.action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(static_cast<int>(duration));
        return;

    case 17: /* 0x44CF84 */
        mover.action = game::EntityAction::None;
        settler->RegisterForLogicUpdate(1);
        return;

    case 24: { /* 0x44D100: the target object's slot 32 with the settler's id */
        game::simulation::ObjectBase *target = CObjectList::Instance()[targetId];
        ((void (CC_THISCALL *)(void *, int))VFUNC(target, 32))(target, settler->id);
        return;
    }

    case 31: { /* 0x44CF96 */
        const int packed = static_cast<int>(settler->pos);
        const int x = packed & 0xFFFF;
        const int y = packed >> 16;
        field4C = field4C + 1;
        if (field4C > 5)
            field4C = 0;
        if (CellTest(x, y, 0, true) && CellTest(x, y - 1, 1, true)) {
            mover.action = game::EntityAction::InPlace;
            settler->RegisterForLogicUpdate(static_cast<int>(duration));
            return;
        }
        if (static_cast<int>(targetPos) != 0) {
            ClearTargetMark(static_cast<int>(targetPos));
            targetPos = 0;
        }
        mover.task = mover.task->next;
        game::roles::ISettlerRole::ReleaseStep(settler);
        return;
    }

    default: /* 0x44D165 */
        return;
    }
}

/* 0x44D200 (thiscall, two arguments: the settler, the event; ret 8). Virtual slot 14: the goal event. See the header. The switch
   on the event type (the table at 0x44D508, the targets at 0x44D4EA, 0x44D48C, 0x44D22F, 0x44D2DD, 0x44D41D). */
void CGeologistRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    field50 = GEOLOGIST_FIELD50_WALK;
    const game::RaceKind kind = settler->Race();

    switch (ev->type) {
    case 7: { /* 0x44D48C: the flags, the goal of the kind and the word of the settler's type, then the AI call */
        const uint32_t objectId = ev->objectId;
        settler->flags = (settler->flags & ~ObjectFlags::Held) | ObjectFlags::SettlerGoal;
        game::roles::GoalTable::Send(settler, kind, settler->type);
        state = 0x1B;
        void *ai = static_cast<void *>(game::ai::CAIMain::Current());
        ((void (CC_THISCALL *)(void *, int, unsigned, unsigned, unsigned))VFUNC(ai, 11))(ai, 0x15, settler->Player(), settler->id, objectId);
        return;
    }

    case 17: { /* 0x44D22F: the target position is cleared; the event must have subtype 0xD and not be taken by CEventHelper */
        if (static_cast<int>(targetPos) != 0) {
            ClearTargetMark(static_cast<int>(targetPos));
            targetPos = 0;
        }
        if (ev->subType != 0xD)
            return;
        if (game::roles::CEventHelper::Take(this, settler, ev))
            return;
        const uint32_t entity = ev->entity;
        const int x = static_cast<int>(entity & 0xFFFF);
        const int y = static_cast<int32_t>(entity) >> 16;
        unsigned word = 0xB1;
        if ((ev->objectId & 4) != 0) {
            word = 0xB2;
        } else {
            field48 = 0;
            field44 = 0;
            field3C = x;
            field40 = y;
        }
        SetTargetPos(settler, x, y);
        game::roles::GoalTable::Send(settler, kind, static_cast<uint16_t>(word));
        return;
    }

    case 24: { /* 0x44D2DD: the target object's slot 35 decides; the goal of the object, the removal and the AI call */
        game::simulation::ObjectBase *target = CObjectList::Instance()[ev->objectId];
        const int result = ((int (CC_THISCALL *)(void *, int, unsigned))VFUNC(target, 35))(target, 1, settler->id);
        if (result != 0 && target->HasFlag(game::simulation::ObjectFlags::Bit24 | game::simulation::ObjectFlags::Bit25)) {
            uint8_t *entry = game::roles::GoalTable::Entry(kind, settler->type);
            SetTarget(settler, result);
            const uint16_t word = game::roles::GoalTable::Word(entry, 0);
            game::roles::GoalTable::Send(settler, kind, word);
            if (settler->Player() == game::CPlayerManager::LocalPlayer())
                game::CInputProcessor::Instance().RemoveId(settler->id);
            ((void (CC_THISCALL *)(void *, int))VFUNC(target, 41))(target, settler->id);
            settler->flags = settler->flags & ~(ObjectFlags::SettlerGoal | ObjectFlags::Selected);
            void *g = GAME_VAR(void *, 0x0062C8DC);
            ((void (CC_THISCALL *)(void *, int))VFUNC(g, 7))(g, settler->id);
            void *ai = static_cast<void *>(game::ai::CAIMain::Current());
            ((void (CC_THISCALL *)(void *, int, unsigned, unsigned, unsigned))VFUNC(ai, 11))(ai, 0x12, settler->Player(), settler->id, targetId);
            return;
        }
        settler->flags = settler->flags | ObjectFlags::SettlerGoal;
        game::roles::GoalTable::Send(settler, kind, settler->type);
        return;
    }

    case 25: { /* 0x44D41D: the entity's report, the walk registration, the flags, the AI call and the target object cleared */
        const uint32_t entity = ev->entity;
        const int x = static_cast<int>(entity & 0xFFFF);
        const int y = static_cast<int32_t>(entity) >> 16;
        reinterpret_cast<game::simulation::CSettlers *>(static_cast<uintptr_t>(0x0072C450u))->Report(static_cast<int>(settler->id), x, y);
        reinterpret_cast<game::movement::CWalking *>(settler)->Reregister(); /* 0x526010 */
        settler->flags = (settler->flags & ~ObjectFlags::Held) | ObjectFlags::SettlerGoal | ObjectFlags::Visible;
        state = 0x1B;
        void *ai = static_cast<void *>(game::ai::CAIMain::Current());
        ((void (CC_THISCALL *)(void *, int, unsigned, unsigned, unsigned))VFUNC(ai, 11))(ai, 0x15, settler->Player(), settler->id, targetId);
        targetId = 0;
        return;
    }

    default: /* 0x44D4EA: the settler is registered for the logic step unless its flag 0x20000000 is set */
        if (settler->HasNoFlag(ObjectFlags::EventHandled))
            settler->RegisterForLogicUpdate(1);
        return;
    }
}

}
}
}

/* the hook thunks end in their own ret N: no tail jump (tools\checkrets.py cannot follow a jump) */

CC_THISCALL game::roles::settlers::CGeologistRole *S4R_CGeologistRole_Construct(game::roles::settlers::CGeologistRole *self)
{
    return self->Construct();
}

void *CC_THISCALL S4R_CGeologistRole_Load(game::roles::settlers::CGeologistRole *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL int S4R_CGeologistRole_TypeId(game::roles::settlers::CGeologistRole *self)
{
    auto result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_CGeologistRole_Kind(game::roles::settlers::CGeologistRole *self)
{
    auto result = static_cast<int>(self->Kind());
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGeologistRole_BeginWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->BeginWalk(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL game::movement::CWalking *S4R_CGeologistRole_CreateWalk(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    auto result = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_Flags(game::roles::settlers::CGeologistRole *self)
{
    auto result = self->Flags();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_SetFlags(game::roles::settlers::CGeologistRole *self, uint32_t value)
{
    auto result = self->SetFlags(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_AddFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits)
{
    auto result = self->AddFlags(bits);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_CGeologistRole_ClearFlags(game::roles::settlers::CGeologistRole *self, uint32_t bits)
{
    auto result = self->ClearFlags(bits);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGeologistRole_ResetQueue(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->ResetQueue(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGeologistRole_ReleaseStep(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGeologistRole_Dump(game::roles::settlers::CGeologistRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* 0x44C980 (thiscall, no arguments; ret 0): the destructor body. The order of the original: the vtable 0x5C7424; the kind object
   (the object list at word +0x12) is unregistered by 0x526040 when its flags lack 0x8000; when the target (+0x18) is not 0 its marks
   are cleared (ClearTargetMark) and the target becomes 0; the list (+0x30) nodes are unlinked and freed (0x5AFEF6), the count (+0x38)
   dropping for each; the sentinel is freed (also when it is the only node), the sentinel and the count become 0; then
   ResetBaseVtable (0x452CB0). The EH frame of the original is not reproduced (it has no catch block). */
void game::roles::settlers::CGeologistRole::DestroyBody()
{
    *reinterpret_cast<void **>(this) = reinterpret_cast<void *>(0x005C7424);

    game::simulation::ObjectBase *kindObject = game::simulation::CObjectList::Instance()[settlerId];
    if ((static_cast<uint32_t>(kindObject->flags) & 0x8000u) == 0)
        S4R_CWalking_UnregisterIfListed(reinterpret_cast<game::movement::CWalking *>(kindObject));

    if (static_cast<int>(targetPos) != 0) {
        ClearTargetMark(static_cast<int>(targetPos));
        targetPos = 0;
    }

    game::tasks::EntityTaskNode *const sentinel = queue.sentinel;
    game::tasks::EntityTaskNode *node = sentinel->next;
    while (node != sentinel) {
        game::tasks::EntityTaskNode *const current = node;
        node = current->next;
        current->prev->next = current->next;
        current->next->prev = current->prev;
        CALL_OPERATOR_DELETE(current);
        queue.size = queue.size - 1;
    }
    CALL_OPERATOR_DELETE(queue.sentinel);
    queue.sentinel = nullptr;
    queue.size = 0;

    ResetBaseVtable();
}

/* 0x44C960 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Runs DestroyBody;
   the object is freed only with bit 0. */
game::roles::settlers::CGeologistRole *game::roles::settlers::CGeologistRole::ScalarDeleting(unsigned flags)
{
    DestroyBody();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CGeologistRole *S4R_CGeologistRole_ScalarDeleting(game::roles::settlers::CGeologistRole *self, unsigned flags)
{
    game::roles::settlers::CGeologistRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CGeologistRole_WorkStep(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->WorkStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGeologistRole_LogicStep(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGeologistRole_ReportDeposits(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->ReportDeposits(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGeologistRole_EnterWaitState(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    self->EnterWaitState(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CGeologistRole_HandleEvent(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

bool CC_STDCALL S4R_CGeologistRole_CellTest(int x, int y, int a, uint8_t b)
{
    return game::roles::settlers::CGeologistRole::CellTest(x, y, a, b != 0);
}

bool CC_THISCALL S4R_CGeologistRole_SearchTarget(game::roles::settlers::CGeologistRole *self, game::simulation::ObjectBase *settler)
{
    return self->SearchTarget(settler);
}

void CC_THISCALL S4R_CGeologistRole_DestroyBody(game::roles::settlers::CGeologistRole *self)
{
    self->DestroyBody();
}
