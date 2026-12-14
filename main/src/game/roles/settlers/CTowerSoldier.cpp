/* game/roles/settlers/CTowerSoldier.cpp - CTowerSoldier (CTowerSoldier.hpp): 0x45E8B0 (the stream constructor, Load) and
   0x45E880 (the scalar deleting destructor, ScalarDelete). Rebuilt here; the other functions of the class are not.

   The stream constructor's exception frame (handler 0x5B3C28) only restores the exception chain; the rebuilt code
   unwinds natively, and no destructor of a member needs to run (the object has no members with destructors).
   Checked: checkrets, the romans1 seed trace (identical with the two hooks left out), random-map.ps1. Not logged in
   any test run, so the functions are verified by reading and the gates only. */

#include "s4.h"
#include "game/roles/settlers/CTowerSoldier.hpp"
#include "game/ObjectIds.hpp"
#include "game/roles/settlers/SettlerConstants.hpp"
#include "game/ai/AIConstants.hpp"
#include "game/movement/CWalkingCells.hpp"
#include "game/FlyingEntityBuckets.hpp"
#include "util/HexDistance.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/CCallReport.hpp"
#include "game/roles/RoleConstants.hpp"

/* the vtable the stream constructor stores after the base load */
#define TOWER_SOLDIER_VTABLE   0x005C9A1C
/* the vtable the base destructor 0x45E8A0 stores (ISettlerRole) */
#define ISETTLER_BASE_VTABLE   0x005C67A8

namespace game {
namespace roles {
namespace settlers {

/* 0x45E8B0 (thiscall, one argument: the stream; ret 4; returns this) */
CTowerSoldier &CTowerSoldier::Load(msvc6::IStream &stream)
{
    ISettlerRole::Load(stream);
    *reinterpret_cast<uintptr_t *>(this) = TOWER_SOLDIER_VTABLE;

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        ThrowSettlerLoadError();

    byte2C = ReadByteField(stream);
    RawByte(0x2D) = ReadByteField(stream);
    RawByte(0x2E) = ReadByteField(stream);
    RawByte(0x2F) = ReadByteField(stream);
    stream >> &field30;
    return *this;
}

/* 0x45E880 (thiscall, one argument: the flags; ret 4; returns this) */
CTowerSoldier *CTowerSoldier::ScalarDelete(unsigned flags)
{
    *reinterpret_cast<uintptr_t *>(this) = ISETTLER_BASE_VTABLE;
    if (flags & 1)
        game_delete(this);
    return this;
}

/* the type id global of the class (0x62C0C0; nothing in this tree writes it) */
#define TOWER_SOLDIER_TYPE_ID  GAME_VAR(int, 0x0062C0C0)

/* 0x45E870 (virtual slot 0; thiscall; ret 0) */
int CTowerSoldier::TypeId()
{
    return TOWER_SOLDIER_TYPE_ID;
}

/* 0x45E850 (virtual slot 7; thiscall, one argument; ret 4): the original is a bare return */
void CTowerSoldier::Slot7(game::simulation::ObjectBase *target)
{
    (void)target;
}

/* 0x45E860 (virtual slot 18; thiscall; ret 0) */
int CTowerSoldier::Kind()
{
    return 0x16;
}

/* 0x45EA60 (virtual slot 3; thiscall, one argument; ret 4): the original is a bare return */
void CTowerSoldier::Slot3(game::simulation::ObjectBase *settler)
{
    (void)settler;
}

/* 0x45EA70 (virtual slot 11; thiscall, one argument; ret 4) */
void CTowerSoldier::Reset(game::simulation::ObjectBase *settler)
{
    word12 = settler->id;
    reinterpret_cast<uint8_t *>(settler)[0x46] = 10;
    byte2C = 0;
    RawByte(0x2D) = 0;
    RawByte(0x2E) = 0;
}

/* 0x45EEF0 (virtual slot 16; thiscall, two arguments; ret 8; returns false) */
uint8_t CTowerSoldier::Release(game::simulation::ObjectBase *settler, int value)
{
    (void)value;
    if (word20 != 0) {
        game::simulation::ObjectBase *target = g_objects[word20];
        void *role = *reinterpret_cast<void **>(reinterpret_cast<uint8_t *>(target) + 0x58);
        ((void (CC_THISCALL *)(void *, unsigned))VFUNC(role, 20))(role, settler->id);
        word20 = 0;
    }
    return 0;
}

/* 0x45F230 (cdecl; two arguments: the player index, the position (x in the low word, y in the high word, signed); ret: the
   id of the object found, or 0). The six neighbours of the position are tried in order (the offsets at 0x66E6F0, dx then dy
   as int8). A neighbour is skipped when the cell's flags have bit 0 set (blocked), when its object id is 0, when the
   object's low nibble at +0x14 is 0, when the object's team (its owner's team in 0x8076DC) equals the player's team, or
   when the object's type bits (+0x14 and 0x3020000) are not 0x2020000. A neighbour is taken when the tile record of its
   cell (the tile index word at 0x9A4124, the record at 0x9040F8 + tile * 20, owner in its low nibble) belongs to the
   player's team or to no team. Bug of the original kept: no map-edge check, and an object id without an object (a null
   object) is read. */
int FindNeighbourBuilding(int player, uint32_t pos)
{
    const int x = static_cast<int>(pos & 0xFFFF);
    const int y = static_cast<int>(static_cast<int16_t>(pos >> 16));
    const uint32_t playerTeam = AI_PLAYER_TEAM_TABLE[player];
    const uint8_t *flags = GAME_VAR(uint8_t *, 0x00681CF0);
    const uint16_t *cellIds = GAME_VAR(uint16_t *, 0x00681E08);
    const uint16_t *cellTiles = GAME_VAR(uint16_t *, 0x009A4124);
    const int width = GAME_VAR(int, 0x006829A8);

    for (int i = 0; i < 6; ++i) {
        const int dx = *reinterpret_cast<const int8_t *>(0x0066E6F0 + i * 4);
        const int dy = *reinterpret_cast<const int8_t *>(0x0066E6F1 + i * 4);
        const int cell = x + (y + dy) * width + dx;
        if (flags[cell] & 1)
            continue;
        const uint16_t id = cellIds[cell];
        if (id == 0)
            continue;
        const uint8_t *object = reinterpret_cast<const uint8_t *>(g_objects[id]);
        const uint32_t state = *reinterpret_cast<const uint32_t *>(object + 0x14);
        if ((state & 0xF) == 0)
            continue;
        const uint32_t owner = object[0x20] >> 4;
        if (AI_PLAYER_TEAM_TABLE[owner] == playerTeam)
            continue;
        if ((state & 0x3020000) != 0x2020000)
            continue;
        const uint32_t tile = cellTiles[cell];
        const uint32_t recordOwner = *reinterpret_cast<const uint32_t *>(0x009040F8 + tile * 20) & 0xF;
        const uint32_t recordTeam = AI_PLAYER_TEAM_TABLE[recordOwner];
        if (recordTeam == playerTeam || recordTeam == 0)
            return id;
    }
    return 0;
}

/* 0x45F320 (cdecl, two arguments: the group, the position; ret 0). Three searches, in this order:
   1. When no block within 20 holds walkers of another group (CWalkingCells::HasOtherGroupNear), the result is 0.
   2. The nearest flying entity within 20 among the players of kind 3 (the record's dword at +0; the 1-based 0x30-byte
      records at 0x7D19E4 with the count 0x7D207C) of another team than the group's: the bucket (player, sub 1) of
      FlyingEntityBuckets, the entity must have the flag 0x2000000 (at +0x14). Ties keep the first one found.
   3. Otherwise the first cell of the ring of offsets (the neighbour table at 0x66E6EC + 4n, n from the low word of the dword at
      0x66E5C0 to the word at 0x66E60E) within hex distance 20 that passes the test of FindNeighbourBuilding with the group's team
      (blocked cells, the object of another team, the type bits 0x2020000, not 0x8000000, the tile of the team or none).
   Returns the object id, or 0. The name is a guess from the use. Kept: no map-edge check; the object table is read
   without a null check (as the original). */
int FindRivalTarget(int group, MapPosition pos)
{
    const int x = pos.FineX();
    const int y = pos.FineY();
    if (!game::movement::CWalkingCells::HasOtherGroupNear(x, y, 20, group))
        return 0;

    const uint32_t value = AI_PLAYER_TEAM_TABLE[group];
    const int count = GAME_VAR(int, 0x007D207C);
    int bestId = -1;
    int bestDistance = 20;
    for (int player = 1; player <= count; ++player) {
        const int kind = *reinterpret_cast<const int *>(0x007D19E4 + 0x30 * (player - 1));
        if (kind != 3)
            continue;
        if (AI_PLAYER_TEAM_TABLE[player] == value)
            continue;
        const int id = reinterpret_cast<game::simulation::FlyingEntityBuckets *>(0x00732BC0)->FindNearest(player, 1, x, y, 0);
        if (id == 0)
            continue;
        const uint8_t *object = reinterpret_cast<const uint8_t *>(g_objects[id]);
        if ((*reinterpret_cast<const uint32_t *>(object + 0x14) & 0x2000000) == 0)
            continue;
        const MapPosition objPos(*reinterpret_cast<const int *>(object + 0x18));
        const int objX = objPos.FineX();
        const int objY = objPos.FineY();
        const int distance = util::HexDistance(objX - x, objY - y);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestId = id;
        }
    }
    if (bestId != -1)
        return bestId;

    const uint32_t first = GAME_VAR(uint32_t, 0x0066E5C0) & 0xFFFF;
    const uint32_t last = GAME_VAR(uint16_t, 0x0066E60E);
    if (first > last)
        return 0;
    const int width = GAME_VAR(int, 0x006829A8);
    const uint8_t *flags = GAME_VAR(uint8_t *, 0x00681CF0);
    const uint16_t *cellIds = GAME_VAR(uint16_t *, 0x00681E08);
    const uint16_t *cellTiles = GAME_VAR(uint16_t *, 0x009A4124);
    for (uint32_t n = first; n <= last; ++n) {
        const int dx = *reinterpret_cast<const int8_t *>(0x0066E6EC + 4 * n);
        const int dy = *reinterpret_cast<const int8_t *>(0x0066E6ED + 4 * n);
        if (util::HexDistance(dx, dy) > 20)
            continue;
        const int cell = (x + dx) + (y + dy) * width;
        if (flags[cell] & 1)
            continue;
        const uint16_t id = cellIds[cell];
        if (id == 0)
            continue;
        const uint8_t *object = reinterpret_cast<const uint8_t *>(g_objects[id]);
        const uint32_t state = *reinterpret_cast<const uint32_t *>(object + 0x14);
        if ((state & 0xF) == 0)
            continue;
        const uint32_t owner = object[0x20] >> 4;
        if (AI_PLAYER_TEAM_TABLE[owner] == value)
            continue;
        if ((state & 0x3020000) != 0x2020000)
            continue;
        if (state & 0x8000000)
            continue;
        const uint32_t tile = cellTiles[cell];
        const uint32_t recordOwner = *reinterpret_cast<const uint32_t *>(0x009040F8 + tile * 20) & 0xF;
        const uint32_t recordTeam = AI_PLAYER_TEAM_TABLE[recordOwner];
        if (recordTeam == value || recordTeam == 0)
            return id;
    }
    return 0;
}

/* 0x402D70 (cdecl, the id; ret 0): the id when the object's kind byte (+0x0A) is 1, else 0 */
static int IdWhenKindOne(int id)
{
    const uint8_t *object = reinterpret_cast<const uint8_t *>(g_objects[id]);
    if (object != nullptr && object[0x0A] == 1)
        return id;
    return 0;
}

/* 0x45EF60 (thiscall, the settler and its position; ret 8). See the header. */
bool CTowerSoldier::FindWalkerTarget(game::simulation::ObjectBase *settler, game::MapPosition pos)
{
    using FindCellFn = int(CC_CDECL *)(int, int, int, int);
    uint8_t *raw = reinterpret_cast<uint8_t *>(settler);
    const int owner = raw[0x20] >> 4;
    /* 0x51D150 (original): the packed cell position of the nearest walker cell (x, y, radius 3, owner), or -1 */
    const int found = reinterpret_cast<FindCellFn>(0x0051D150)(pos.FineX(), pos.FineY(), 3, owner);
    if (found == -1)
        return false;

    const game::MapPosition cell(found);
    const int cx = cell.FineX();
    const int cy = cell.FineY();
    const uint16_t id = GAME_VAR(uint16_t *, 0x00681E08)[cy * GAME_VAR(int, 0x006829A8) + cx];
    word22 = static_cast<uint16_t>(id > 0 ? IdWhenKindOne(id) : 0);

    const game::MapPosition from(*reinterpret_cast<const int *>(raw + 0x18));
    raw[0x44] = static_cast<uint8_t>(util::HexSector(cx - from.FineX(), cy - from.FineY()));
    return true;
}

/* the case table at 0x45F21C: the case of event (id - 7); 0 = events 7 and 9, 1 = event 15, 2 = event 25, 3 = the default */
static const uint8_t kEventCase[19] = {0, 3, 0, 3, 3, 3, 3, 3, 1, 3, 3, 3, 3, 3, 3, 3, 3, 3, 2};

/* the goal of the settler for (kind, word) (GoalTable::Lookup, the goal object at ROLE_GOAL_OBJECT) and the settler's
   virtual slot 28 with it (the original's call, thiscall with two arguments) */
static void SendGoalToSettler(game::simulation::ObjectBase *settler, int kind, int word)
{
    const int goal = game::roles::GoalTable::Lookup((game::roles::GoalTable *)ROLE_GOAL_OBJECT, kind, word);
    ((void(CC_THISCALL *)(void *, int, int))VFUNC(settler, 28))(settler, goal, word);
}

/* 0x45F030 (virtual slot 14). See the header. The three cases and the default; the tail (0x45F0D3) is shared by the
   first and the third case. */
void CTowerSoldier::ConvertEventIntoGoal(game::simulation::ObjectBase *settler, const uint8_t *event)
{
    uint8_t *raw = reinterpret_cast<uint8_t *>(settler);
    const uint32_t id = *reinterpret_cast<const uint32_t *>(event + 4);
    const uint32_t index = id - 7;
    const uint8_t kind = index <= 0x12 ? kEventCase[index] : 3;

    if (kind == 0) {
        /* events 7 and 9: the role must have a target (word +0x20 non-zero) */
        if (word20 == 0)
            return;
        uint32_t state = *reinterpret_cast<const uint32_t *>(raw + 0x14);
        state = (state & ~0x8000u) | 0x2000u;
        *reinterpret_cast<uint32_t *>(raw + 0x14) = state;
        const uint16_t wordC = *reinterpret_cast<const uint16_t *>(raw + 0x0C);
        SendGoalToSettler(settler, raw[0x20] & 0xF, wordC);
    } else if (kind == 1) {
        /* event 15: a walker cell for the event's position; the settler walks there */
        const game::MapPosition pos(*reinterpret_cast<const int *>(event + 0x10));
        if (!FindWalkerTarget(settler, pos))
            return;
        CCallReport::Instance()->Report(*reinterpret_cast<const uint16_t *>(raw + 8), pos.FineX(), pos.FineY());
        ((void(CC_CDECL *)(void *))0x00526010)(settler);
        uint32_t state = *reinterpret_cast<const uint32_t *>(raw + 0x14);
        state = (state & 0xFFFF7FFDu) | 0x1010Du;
        *reinterpret_cast<uint32_t *>(raw + 0x14) = state;

        const int owner = raw[0x20] & 0xF;
        const uint32_t k = *reinterpret_cast<const uint16_t *>(raw + 0x0C) + 70u * static_cast<uint32_t>(owner);
        const uint8_t *entry = reinterpret_cast<const uint8_t *>(0x0072E148 + 44 * k);
        const uint8_t *table = *reinterpret_cast<const uint8_t *const *>(entry + 0x1C);
        const uint16_t p = *reinterpret_cast<const uint16_t *>(table + 2);
        SendGoalToSettler(settler, owner, p);

        /* the direction to the target object (word +0x22) */
        const game::MapPosition target(*reinterpret_cast<const int *>(
            reinterpret_cast<const uint8_t *>(g_objects[word22]) + 0x18));
        const game::MapPosition from(*reinterpret_cast<const int *>(raw + 0x18));
        raw[0x44] = static_cast<uint8_t>(util::HexSector(target.FineX() - from.FineX(), target.FineY() - from.FineY()));
        return;
    } else if (kind == 2) {
        /* event 25: the walker report for the event's position */
        const game::MapPosition pos(*reinterpret_cast<const int *>(event + 0x10));
        CCallReport::Instance()->Report(*reinterpret_cast<const uint16_t *>(raw + 8), pos.FineX(), pos.FineY());
        ((void(CC_CDECL *)(void *))0x00526010)(settler);
        uint32_t state = *reinterpret_cast<const uint32_t *>(raw + 0x14);
        state = (state & ~0x8000u) | 0x2100u;
        *reinterpret_cast<uint32_t *>(raw + 0x14) = state;
        RawByte(4) = 0x1B;
    } else {
        /* other events: nothing when the settler's state bit 29 is set; otherwise the log and the settler's task 1 */
        const uint32_t state = *reinterpret_cast<const uint32_t *>(raw + 0x14);
        if ((state & 0x20000000u) != 0)
            return;
        ((int(CC_CDECL *)(const char *, int))0x004F69B0)(reinterpret_cast<const char *>(0x0062C004), static_cast<int>(id));
        settler->SetTaskByManager(1);
        return;
    }

    /* the common tail (0x45F0D3): the dispatcher's virtual slot 11 with the event 0x15, the owner, the settler's word +8
       and the role's word +0x20; then the role's word +0x20 is cleared */
    void *dispatcher = GAME_VAR(void *, 0x0065F01C);
    ((void(CC_THISCALL *)(void *, int, int, int, int))VFUNC(dispatcher, 11))(dispatcher, 0x15, raw[0x20] >> 4,
                                                                             *reinterpret_cast<const uint16_t *>(raw + 8), word20);
    word20 = 0;
}

/* 0x45EAC0 (virtual slot 10; thiscall, one argument: the settler; ret 4): the cursor at +0x5C plus 8 goes to SetCursor.
   Then the state +0x04 selects: 16 sets the settler's task to the role's byte +0x06, 17 sets it to 1; other states do
   nothing. */
void CTowerSoldier::LogicStep(game::simulation::ObjectBase *settler)
{
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    uint32_t cursor = *reinterpret_cast<uint32_t *>(s + SETTLER_QUEUE_NODE);
    SetCursor(settler, reinterpret_cast<const uint8_t *>(static_cast<uintptr_t>(cursor + 8)));

    switch (state) {
    case 16:
        settler->SetTaskByManager(byte6);
        break;
    case 17:
        settler->SetTaskByManager(1);
        break;
    default:
        break;
    }
}

/* 0x45F580 (virtual slot 17; thiscall, one argument; ret 4) */
void CTowerSoldier::Slot17(int unused)
{
    (void)unused;
    const uint8_t *object = GAME_VAR(uint8_t *, 0x00A32A04);
    field30 = *reinterpret_cast<const uint32_t *>(object + 0x20);
}

/* 0x45EEA0 (virtual slot 9; thiscall, one argument; ret 4). The same as CSlaveRole::ReleaseStep. */
void CTowerSoldier::ReleaseStep(game::simulation::ObjectBase *settler)
{
    auto deref = [](uint32_t address) -> uint32_t {
        return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(address));
    };
    uint8_t *s = reinterpret_cast<uint8_t *>(settler);
    uint32_t *cursor = reinterpret_cast<uint32_t *>(s + 0x5C);
    *cursor = deref(*cursor);
    uint32_t record = *reinterpret_cast<uint32_t *>(s + 0x58);
    uint32_t next = deref(record + 4);
    if (*cursor == next)
        *cursor = (record != 0) ? deref(next) : 0;
    ((void (CC_THISCALL *)(void *, void *))VFUNC(this, 10))(this, settler);
}

/* 0x45EA90 (virtual slot 5; thiscall, one argument; ret 4; returns the walk). The same as CSlaveRole::CreateWalk. */
game::movement::CWalking *CTowerSoldier::CreateWalk(game::simulation::ObjectBase *settler)
{
    const int kind = (uint8_t)settler->byte20 >> 4;
    game::movement::CWalking *walk = game::movement::CWalking::Create(0, kind);
    walk->SetPosition(-1, 0);
    return walk;
}

} /* namespace settlers */
} /* namespace roles */
} /* namespace game */

/* hook entry: 0x45E870 (see TypeId) */
CC_THISCALL int S4R_CTowerSoldier_TypeId(game::roles::settlers::CTowerSoldier *self)
{
    const int result = self->TypeId();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45E850 (see Slot7) */
CC_THISCALL void S4R_CTowerSoldier_Slot7(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *target)
{
    self->Slot7(target);
    S4R_NO_TAIL_JUMP();
}

#define ORIG_458920  ((void (CC_THISCALL *)(void *, void *))0x00458920)

/* 0x45E990 (virtual slot 1; thiscall, one argument: the stream; ret 4): the base dump, then " 1 ", then the bytes +0x2C to
   +0x2F as ints and the dword +0x30 as unsigned, each surrounded by spaces. */
void game::roles::settlers::CTowerSoldier::Dump(msvc6::OStream &stream)
{
    ORIG_458920(this, &stream);
    msvc6::OStream &s = stream;
    s << (char)(' ') << (unsigned)(1) << (char)(' ');
    s << (char)(' ') << (int)(byte2C) << (char)(' ');
    s << (char)(' ') << (int)(RawByte(0x2D)) << (char)(' ');
    s << (char)(' ') << (int)(RawByte(0x2E)) << (char)(' ');
    s << (char)(' ') << (int)(RawByte(0x2F)) << (char)(' ');
    s << (char)(' ') << (unsigned)(field30) << (char)(' ');
}

/* hook entry: 0x45E990 (see Dump) */
CC_THISCALL void S4R_CTowerSoldier_Dump(game::roles::settlers::CTowerSoldier *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45F320 (see FindRivalTarget) */
int CC_CDECL S4R_FindRivalTarget(int group, uint32_t pos)
{
    const int result = game::roles::settlers::FindRivalTarget(group, game::MapPosition(static_cast<int>(pos)));
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45F230 (see FindNeighbourBuilding) */
int CC_CDECL S4R_FindNeighbourBuilding(int player, uint32_t pos)
{
    const int result = game::roles::settlers::FindNeighbourBuilding(player, pos);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45EAC0 (see LogicStep) */
CC_THISCALL void S4R_CTowerSoldier_LogicStep(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->LogicStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EEF0 (see Release) */
CC_THISCALL uint8_t S4R_CTowerSoldier_Release(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, int value)
{
    const uint8_t result = self->Release(settler, value);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45F580 (see Slot17) */
CC_THISCALL void S4R_CTowerSoldier_Slot17(game::roles::settlers::CTowerSoldier *self, int unused)
{
    self->Slot17(unused);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EEA0 (see ReleaseStep) */
CC_THISCALL void S4R_CTowerSoldier_ReleaseStep(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->ReleaseStep(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA60 (see Slot3) */
CC_THISCALL void S4R_CTowerSoldier_Slot3(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->Slot3(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA70 (see Reset) */
CC_THISCALL void S4R_CTowerSoldier_Reset(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    self->Reset(settler);
    S4R_NO_TAIL_JUMP();
}

/* hook entry: 0x45EA90 (see CreateWalk) */
CC_THISCALL game::movement::CWalking *S4R_CTowerSoldier_CreateWalk(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler)
{
    game::movement::CWalking *walk = self->CreateWalk(settler);
    S4R_NO_TAIL_JUMP();
    return walk;
}

/* hook entry: 0x45E860 (see Kind) */
CC_THISCALL int S4R_CTowerSoldier_Kind(game::roles::settlers::CTowerSoldier *self)
{
    const int result = self->Kind();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45E8B0 (thiscall, one argument: the stream; ret 4); returns the role */
CC_THISCALL void *S4R_CTowerSoldier_Load(game::roles::settlers::CTowerSoldier *self, void *stream)
{
    self->Load(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

/* hook entry: 0x45E880 (thiscall, one argument: the flags; ret 4; returns this) */
CC_THISCALL game::roles::settlers::CTowerSoldier *S4R_CTowerSoldier_ScalarDelete(game::roles::settlers::CTowerSoldier *self, unsigned flags)
{
    game::roles::settlers::CTowerSoldier *result = self->ScalarDelete(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45EF60 (see CTowerSoldier::FindWalkerTarget) */
uint8_t CC_THISCALL S4R_CTowerSoldier_FindWalkerTarget(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, int pos)
{
    const uint8_t result = self->FindWalkerTarget(settler, game::MapPosition(pos)) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook entry: 0x45F030 (see CTowerSoldier::ConvertEventIntoGoal) */
void CC_THISCALL S4R_CTowerSoldier_Slot14(game::roles::settlers::CTowerSoldier *self, game::simulation::ObjectBase *settler, const uint8_t *event)
{
    self->ConvertEventIntoGoal(settler, event);
    S4R_NO_TAIL_JUMP();
}
