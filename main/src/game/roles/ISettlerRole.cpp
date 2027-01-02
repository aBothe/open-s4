/**
 * @file ISettlerRole.cpp
 * @brief ISettlerRole (RTTI, vtable 0x5C67A8)
 * @details
 *   `src/game/roles/ISettlerRole.cpp` (class ISettlerRole, `game/roles/ISettlerRole.hpp`)
 *   the base load 0x458710 (thiscall, the stream; returns the role): stores the vtable, reads the version (a dword; 0 throws at once), then the fields in the original's order: the bytes +0x04..+0x07, the word +0x08, the bytes +0x0A and +0x0B, the shorts +0x0E and +0x10, the word +0x12, the int +0x18 (the target position), the int +0x1C (the previous position), the word +0x20 (the target object's id), the word +0x22, the float tokens +0x24 and +0x28 (text, read as in the original and converted with atof). Version 2 adds the word +0x14 and the byte +0x0C; 3 and up is read like 2 and then thrown. The error is the invalid-map exception (throw info 0x60C650, `_CxxThrowException` 0x5B0280, as EntityLoad.hpp). Boundary (original or imports): the MSVCP60 stream operators, atof (MSVCRT), the throw. The byte +0x0C is named `queueSkipCount` (the queue count of the gardener, dark gardener and thief, which read it through ROLE_BYTE_SKIP). Bug of the original kept: BUGS.md 139. Checked: `checkrets.py` 2153 hooks, 0 mismatches; dark-test seed trace identical with the hook skipped and on (6 of 6). Not reached by the test: no save is loaded on dark-test, so the loader is checked by reading only.
 *   `ISettlerRole::FindCellNear` (0x459630, thiscall, the object and an index; ret 8): the ring search of a settler role. It walks the
 *   neighbour offsets of the index range (words 0x66E5B8 / 0x66E5BE, int8 pairs at 0x66E6EC + 4n), takes the first neighbour that is
 *   on the map, in the start cell's sector (high word of the records at 0x9040FC) and has no 0x77 flag bit, and stores (ny << 16) + nx
 *   at +0x1C. The name is a guess from the use. Verified by reading and checkrets; not logged in any test run.
 *   `ISettlerRole::StartWalkTasks` (0x459260, thiscall, five stack arguments: the settler, the walk list, two words, the flags; ret 0x14):
 *   puts two walk tasks (types 7 and 0x11) in front of the list head, sets the settler walk chain (+0x58) and +0x48 = 0xFFFF, and with a
 *   list of exactly two tasks sets the cursor and calls the role's slot 10. Checked: checkrets 0 mismatches; romans1 identical; random-map
 *   runs through. Not confirmed that the test trace reaches it.
 *   `ISettlerRole::BaseStep` (0x458F20, slot 4, thiscall, the settler; ret 4): the goal check 0x454550 (original, the MovingEntity
 *   boundary) goes to +0x05, and its bits run slot 9, slot 16 with -1, or RegisterForLogicUpdate with the duration 9, 8 or 7 by the cell
 *   flag at 0x681E04. `ScalarDeleting` (0x444B70, slot 2) and `BaseReturnArg` (0x444AB0, slot 17) are rebuilt too. Checked: checkrets 0
 *   mismatches; romans1 identical with the three left out (6 of 6).
 *   `DumpBase` (0x458920, slot 1) is rebuilt as well; the double it passes to `_fpclass` lies over the dead arguments of the last
 *   stream call, not over saved registers.
 */

/* ISettlerRole.cpp - ISettlerRole (ISettlerRole.hpp): 0x4586C0, 0x458FE0, 0x444AA0, 0x459750, 0x459790, 0x459470, 0x452F40, 0x4504B0 */
#include "CS4InvalidMapException.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/cheats/Menuman.hpp"
#include "game/cheats/NonOriginalCheatsFlag.hpp"
#include "game/RingStepTable.hpp"
#include "game/objects/SelectionMark.hpp"
#include "game/objects/CPile.hpp"
#include "game/objects/CCart.hpp"
#include "game/objects/CastEntity.hpp"
#include "game/movement/CWalking.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "game/ai/AIMapCells.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "thrown/CBBException.hpp"
#include "game/CGameClock.hpp"
#include "game/CPlayerManager.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/MovingEntity.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/simulation/CLogic.hpp"
#include "game/persistence/CPersistenceRegistry.hpp"
#include "game/animals/CAnimal.hpp"
#include "resources/CSoundManager.hpp"
#include "resources/CGfxManager.hpp"

#include "game/ecosector/CEcoSector.hpp"
#include "game/tasks/CEntityTask.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/tasks/EntityTaskNode.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/objects/CSettler.hpp"
#include "game/roles/settlers/CFleeRole.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/IBuildingRole.hpp"
#include "game/map/CFogging.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "msvc6_crt.h"

using game::simulation::SettlerKind;

using game::simulation::ObjectFlags;

using game::simulation::CObjectList;

/* original functions called by the base release (the shared layer does not include the family headers, so they are
   spelled here; the stack cleanup as in the disassembly) */

/* game globals of the base release (the same as the piles' records, see game/roles/piles/PileConstants.hpp) */
/* the index of each map cell's TileRecord (index = cell) */
/* the eco sectors by index (CEcoSectorManager's g_ecoSectorObjects) */

namespace game {
namespace roles {

/* 0x4586C0 (thiscall, no arguments; ret 0). The fields are set in the original's order; the bytes +0x0A and +0x0C
   are the bytes forward and queueSkipCount (padD is the byte after queueSkipCount). The float walk values are zeroed as the original's dwords (0.0f is 0). */
void ISettlerRole::Construct()
{
    state = 0;
    goalFlags = 0;
    duration = 1;
    frames = 1;
    elapsedTicks = 0;
    forward = 1;
    entity = 0;
    queueSkipCount = 0;
    padD = 0;
    stepX = 0;
    stepY = 0;
    settlerId = 0;
    linkedObjectId = 0;
    targetPos = 0;
    prevPos = 0;
    targetId = 0;
    taskObjectId = 0;
    walkX = 0.0f;
    walkY = 0.0f;
}

void ThrowSettlerLoadError()
{
    CS4InvalidMapException::Throw();
}

/* a byte field of the stream: the original reads a 16-bit value (0x5C151C) and stores its low byte. Shared with the
   thief loader (CThiefRole::Load), so it is declared in ISettlerRole.hpp. */
uint8_t ReadByteField(io::stream::TextReader &stream)
{
    int16_t value = 0;
    stream >> &value;
    return (uint8_t)value;
}

/* one entry of an entity list: the persistence registry's reader (0x4088D0), then the object as a task (the original casts
   with __RTDynamicCast, 0x5B03B0) */
game::tasks::CEntityTask *ReadEntityObject(io::stream::TextReader &stream)
{
    return game::tasks::CEntityTask::FromPersistent(S4R_PersistenceRegistry_ReadObject(&stream));
}

/* a float field (+0x24, +0x28): the original skips the spaces, then reads the characters up to the next space (the space
   is read too) into a 256-byte stack buffer and converts the text with atof. Bug of the original fixed: its buffer was not
   bounded; here a longer token is cut. The end of the text ends the loop by the reader's exception. */
float ReadFloatToken(io::stream::TextReader &stream)
{
    char buf[0x100];
    for (int i = 0; i < 0x100; ++i)
        buf[i] = 0;
    do {
        stream.Read(buf, 1);
    } while (buf[0] == ' ');
    char *cursor = buf + 1;
    for (;;) {
        stream.Read(cursor, 1);
        const bool space = *cursor == ' ';
        if (cursor < buf + sizeof buf - 2)
            ++cursor;
        if (space)
            break;
    }
    return (float)crt_atof(buf);
}

/* 0x458710 (thiscall, one argument: the stream; ret 4): the base load of a settler role. Then
   reads the version (a dword): 0 is thrown at once. The fields follow: the bytes +0x04..+0x07, the word +0x08, the bytes
   +0x0A and +0x0B, the shorts +0x0E and +0x10, the word +0x12, the int +0x18 (the target position), the int +0x1C (the
   previous position), the word +0x20 (the target object's id), the word +0x22, the float tokens +0x24 and +0x28. Version 2 adds the
   word +0x14 and the byte +0x0C. A version of 3 or more is read like 2 and then thrown. Returns the role (the original
   returns its this in eax). */
ISettlerRole &ISettlerRole::Load(io::stream::TextReader &stream)
{
    unsigned version = 0;
    stream >> &version;
    if (version == 0)
        ThrowSettlerLoadError();
    state = (int8_t)ReadByteField(stream);
    goalFlags = (int8_t)ReadByteField(stream);
    duration = (int8_t)ReadByteField(stream);
    frames = (int8_t)ReadByteField(stream);
    stream >> &elapsedTicks;
    forward = ReadByteField(stream);
    entity = ReadByteField(stream);
    stream >> &stepX;
    stream >> &stepY;
    stream >> &settlerId;
    stream >> &targetPos; /* the packed int, read by msvc6's MapPosition overload */
    stream >> &prevPos;
    stream >> &targetId;
    stream >> &taskObjectId;
    walkX = ReadFloatToken(stream);
    walkY = ReadFloatToken(stream);
    if (version >= 2) {
        stream >> &linkedObjectId;
        queueSkipCount = ReadByteField(stream);
    }
    if (version >= 3)
        ThrowSettlerLoadError();
    return *this;
}

/* the settler's fields by offset: ObjectBase is 0x24 bytes, the rest belongs to the settler's object (not in the
   struct yet): +0x24 and +0x26 are the task's step and word, +0x45 the task flag (their names follow the use in the
   cursor copy; CFleeRole also writes +0x46). */

/* settler flag bits used by the cursor copy: 0x800 is set for the record kinds listed in CursorKindFlagged (its meaning is
   not known), 0x100 when the record's byte +0x14 is non-zero (its meaning is not known either) */

/* the cursor record's kinds (byte +4) that set the 0x800 flag of the settler */
static bool CursorKindFlagged(uint8_t kind)
{
    switch (kind) {
    case 0x00: case 0x01: case 0x1D: case 0x02: case 0x05: case 0x04: case 0x1E:
        return true;
    default:
        return false;
    }
}

/* 0x459020 (thiscall, two arguments: the settler, the cursor record; ret 8): the base pre-step of the logic. Copies the
   record into the role (state +4, byte +5 = 0x48, byte +6 and +7 from the record's +7 and +8, the target of the walk) and
   into the settler (the 0x800 and 0x100 flags, the heading, the task step +0x24 and word +0x26). The record's
   object (its byte +9, a kind id) is passed to the original helper when that object is of kind 8. */
void ISettlerRole::SetCursor(game::simulation::ObjectBase *settler, const game::tasks::CEntityTask &record)
{
    /* the 0x800 flag of the settler, by the record's kind */
    if (CursorKindFlagged(record.type))
        settler->AddFlag(ObjectFlags::Bit11);
    else
        settler->RemoveFlag(ObjectFlags::Bit11);
    MovingOf(settler).stepRemaining = 0;
    stepX = (int16_t)record.x;
    stepY = (int16_t)record.y;

    /* the heading, when the record's +6 is not negative (signed compare, as the original's jl) */
    if ((int8_t)record.dir >= 0)
        MovingOf(settler).heading = static_cast<game::map::Heading>(record.dir);

    /* the 0x100 flag of the settler, by the record's byte +0x14 */
    if (record.visible != 0)
        settler->AddFlag(ObjectFlags::Visible);
    else
        settler->RemoveFlag(ObjectFlags::Visible);

    /* the object of the role's target (word +0x20): when the record has an object of its own and the object is of kind 8 */
    uint8_t kindObj = record.trigger;
    if (kindObj != 0 && targetId != 0) {
        game::simulation::CBuilding *obj = CObjectList::Instance().Get<game::simulation::CBuilding>(targetId);
        if (obj != nullptr)
            /* the building's role applies the kind (0x42A3C0, IBuildingRole::ApplyKind) */
            obj->role->ApplyKind(kindObj);
    }

    goalFlags = 0x48;
    state = (int8_t)record.type;
    duration = (int8_t)record.duration;
    frames = (int8_t)record.frames;
    if (record.word10 != 0)
        taskObjectId = record.word10;
    if (record.entity != 0)
        entity = record.entity;
    MovingOf(settler).frame = 0;
    MovingOf(settler).gfxJob = record.gfxJob;
    forward = record.forward;
    /* the step is the role's byte +7 minus one when the record's byte +0x15 is zero, else 0 */
    MovingOf(settler).frame = (record.forward == 0) ? (uint8_t)(frames - 1) : 0;
}

/* 0x459000 (thiscall, four arguments: the settler, x, y, the flag (unused); ret 0x10). The position is (y << 16) + x. */
void ISettlerRole::SetTargetPos(game::simulation::ObjectBase *settler, int x, int y)
{
    SetTarget(settler, game::map::MapPosition::Pack(x, y));
}

/* the settler's walk (0x479FD0): the settler is a MovingEntity, its walker is at +0x54 */
void ISettlerRole::WalkSettler(game::simulation::ObjectBase *settler, int pos, int flags)
{
    MovingOf(settler).WalkTo(pos, flags);
}

/* 0x4530C0 (stdcall, the settler; ret 4; ecx not read; eax = the settler at the ret): bit 28 cleared, 0x30000 set */
game::simulation::ObjectBase *ISettlerRole::SetAreaWatchFlags(game::simulation::ObjectBase *settler)
{
    settler->RemoveFlag(game::simulation::ObjectFlags::AreaWatchOff);
    settler->AddFlag(ObjectFlags::Bit16 | ObjectFlags::Bit17);
    return settler;
}

/* the team of a player: the dword of the team table 0x8076DC at 4 * player */
static uint32_t TeamOfPlayer(unsigned player)
{
    return static_cast<uint32_t>(game::CPlayerManager::Team(static_cast<int>(player)));
}

/* 0x4530E0 (stdcall, the settler; ret 4; eax = the settler at the ret): bit 28 set, 0x30000 cleared */
game::simulation::ObjectBase *ISettlerRole::ClearAreaWatchFlags(game::simulation::ObjectBase *settler)
{
    settler->RemoveFlag(game::simulation::ObjectFlags::Bit16 | game::simulation::ObjectFlags::Bit17);
    settler->AddFlag(game::simulation::ObjectFlags::AreaWatchOff);
    return settler;
}

/* 0x452FF0 (thiscall, the settler; ret 4): the area watch, see the header. The enemy checks are the area check 0x51CDB0 (rebuilt,
   S4R_AIMapCell_EnemyInArea_51CDB0); the clear is ClearAreaWatchFlags (0x4530E0; the original's caller ignores its eax). */
int32_t ISettlerRole::WatchAreaInterval(game::simulation::ObjectBase *settler)
{
    const uint32_t pos = *reinterpret_cast<const uint32_t *>(&settler->pos);
    const int x = static_cast<int>(pos & 0xFFFFu);
    const int y = static_cast<int>(static_cast<int32_t>(pos) >> 16);
    const int width = static_cast<int>(game::map::Landscape::Get().Size());
    const uint16_t cell = game::map::Landscape::Get().TileIds()[y * width + x];
    const uint32_t cellTeam = TeamOfPlayer(game::map::TileRecord::At(cell).OwningPlayer());
    const int32_t player = static_cast<int32_t>(settler->Player());

    if (!settler->HasFlag(game::simulation::ObjectFlags::AreaWatchOff)) {
        if (cellTeam == TeamOfPlayer(static_cast<unsigned>(player)) || cellTeam == 0) {
            if (!S4R_AIMapCell_EnemyInArea_51CDB0(x, y, 15, 0x3C, player))
                ClearAreaWatchFlags(settler);
        }
    } else {
        if (S4R_AIMapCell_EnemyInArea_51CDB0(x, y, 6, 0x3C, player))
            SetAreaWatchFlags(settler);
    }
    return settler->HasFlag(game::simulation::ObjectFlags::AreaWatchOff) ? 15 : 45;
}


/* 0x458FE0 (thiscall, two arguments: the settler, the value; ret 0xC) */
void ISettlerRole::SetTarget(game::simulation::ObjectBase *settler, int value)
{
    prevPos = settler->pos;
    targetPos = value;
}

/* 0x444AA0 (thiscall, one argument; ret 4) */
void ISettlerRole::SetTask(uint16_t value)
{
    taskObjectId = value;
}

/* 0x4504B0 (thiscall, no arguments; ret 0): the position (+0x18) of the object whose id is the word at +0x22; the object
   table gives the object of the id (0 when there is none, and the id 0 has none, so the result is 0 then) */
game::map::MapPosition ISettlerRole::TaskObjectPos() const
{
    game::simulation::ObjectBase *obj = CObjectList::Instance()[taskObjectId];
    if (obj == nullptr)
        return game::map::MapPosition();
    return obj->pos;
}

/* 0x459750 (thiscall, one argument: the settler; ret 4). The release goes through the virtual slot 16 of the role
   (0x450460 for the hunter), so the derived class's release runs. */
/* 0x459630 (thiscall, the object and the index; ret 8). The ring search of a settler role: the index selects the range
   [low, high] (words at 0x66E5B8 and 0x66E5BE, 4 bytes a step). The neighbour offsets (int8 pairs, dx at 0x66E6EC + 4*n,
   dy at 0x66E6ED + 4*n) are tried from high down to low. A neighbour inside the map (both coordinates unsigned below the
   width), in the same sector as the start cell (TileRecord::ecoSector) and with no bit 0x77 in
   its flag byte is taken: +0x1C gets (ny << 16) + nx and the result is true. Otherwise false, and +0x1C is not written. */
bool ISettlerRole::FindCellNear(const game::simulation::ObjectBase *from, int index)
{
    const map::MapPosition at = from->pos;
    const int startX = (uint16_t)at.X();
    const int startY = at.Y();
    const int width = game::map::Landscape::Get().Size();
    const int low = *(const uint16_t *)(::game::RingStepTable::Bytes(0x00u) + index * 4);
    const int high = *(const uint16_t *)(::game::RingStepTable::Bytes(0x06u) + index * 4);
    for (int n = high; n >= low; --n)
    {
        const int dx = ::game::CellOffsetTable::StepDx(static_cast<uint32_t>(n));
        const int dy = ::game::CellOffsetTable::StepDy(static_cast<uint32_t>(n));
        const int nx = startX + dx;
        const int ny = startY + dy;
        if ((unsigned)nx >= (unsigned)width || (unsigned)ny >= (unsigned)width)
            continue;

        const int startCell = startY * width + startX;
        const int cell = ny * width + nx;
        if (::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[startCell]).EcoSector() != ::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[cell]).EcoSector())
            continue;
        if (game::map::Landscape::Get().CellFlags()[cell] & 0x77)
            continue;

        prevPos = (ny << 16) + nx;
        return true;
    }
    return false;
}

bool ISettlerRole::CheckGoal(game::simulation::ObjectBase *settler)
{
    if (targetId != 0)
        return true;
    ReleaseVirtual(settler, -1);
    return false;
}

/* 0x452F40 (thiscall, the settler; ret 4). The settler's queue node (+0x5C) holds the cursor record at node + 8; the check
   needs its byte +4 (node + 0x0C) to be 7. The record is copied (SetCursor); the settler's byte +0x24 is kept when the
   word +0x26 did not change during the copy, it is 1 when it did (the original's order). The settler walks to the role's
   target (+0x18), its byte +0x46 becomes 5 and the role's state 6. Then, when the word +0x38 is not 0 and the difference
   +0x3C - +0x38 is 24 or more (the original divides it by 24; the test is "non-zero"), the role's byte +5 becomes 0x88 and
   the object gets the task 1 (RegisterForLogicUpdate); otherwise the role's base step (virtual slot 4) runs. Returns true. */
bool ISettlerRole::WalkCheck(game::simulation::ObjectBase *settler)
{
    const game::tasks::CEntityTask &record = MovingOf(settler).task->record;
    if (record.type != 7)
        return false;

    uint32_t oldWord26 = MovingOf(settler).gfxJob;
    uint32_t oldByte24 = MovingOf(settler).frame;
    SetCursor(settler, record);
    if (oldWord26 == MovingOf(settler).gfxJob && oldByte24 >= 1 && oldByte24 < (uint8_t)frames)
        MovingOf(settler).frame = (uint8_t)oldByte24;
    else
        MovingOf(settler).frame = 1;

    WalkSettler(settler, targetPos, 0);
    MovingOf(settler).action = game::EntityAction::Walk;
    state = 6;

    if (MovingOf(settler).events.Size() != 0) {    /* the original divides the byte span by 24 (imul 0x2AAAAAAB, sar 2) */
        goalFlags = (int8_t)0x88;
        settler->RegisterForLogicUpdate(1);
        return true;
    }
    BaseStep(settler);
    return true;
}

/* 0x459790 (thiscall, three arguments: the settler, the kind, the flag; ret 0xC). kind 0 does nothing. The role's
   virtual slot 21 (with the kind) gives an object id: 0 ends the release, 0xFFFF skips the object. Otherwise the object
   of the id gets 0x41A8C0 (flag set) or its slot 16 with the settler's word +8, and the role's slot 20 runs with
   (kind, 0). */
void ISettlerRole::ReleaseKind(game::simulation::ObjectBase *settler, int kind, int flag)
{
    if (kind == 0)
        return;
    uint32_t id = CallGetByKind(kind);
    if (id == 0)
        return;
    if (id != 0xFFFF) {
        game::simulation::ObjectBase *obj = CObjectList::Instance()[id];
        if (flag != 0)
            static_cast<game::simulation::CPile *>(obj)->QueueStep(settler->id);
        else
            obj->CallNotifyObjectReleased(settler->id);
    }
    CallSetByKind(kind, 0);
}

/* 0x459470 (thiscall, two arguments: the settler, the value; ret 8). The base release of the settler roles (the
   derived releases end in it). Steps:
   1. ReleaseKind for the kinds 1 to 4 (flag 0).
   2. The target object (word +0x20, when not 0): when it is a building (kind 8) its sub-object at +0x58 gets slot 20
      with the settler's word +8; then the object gets slot 16 with the same value, and the target word is cleared.
   3. The role's position (+0x18, when not 0): its cell's flag byte loses the 0x20 mark.
   4. When the settler's low flag nibble (+0x14) is 0: the cell's record kind must match the settler's high nibble
      (+0x20). A match pushes the settler into its eco sector's slot (unless flag 0x40 is set) and the settler's call
      0x454010 runs (returns 0). A mismatch makes the settler a flee role (returns 1).
   The value is never read. The original's EH frame is not reproduced: its catch handler (0x5B3B33) is missing, so an
   exception from a nested call is not caught here. */
uint8_t ISettlerRole::ReleaseBase(game::simulation::ObjectBase *settler, int value)
{
    (void)value; /* the original never reads it */

    ReleaseKind(settler, 1, 0);
    ReleaseKind(settler, 2, 0);
    ReleaseKind(settler, 3, 0);
    ReleaseKind(settler, 4, 0);

    if (targetId != 0) {
        if (CObjectList::Instance()[targetId]->kind == game::simulation::ObjectKind::Building) {
            game::roles::IBuildingRole *sub = static_cast<game::simulation::CBuilding *>(CObjectList::Instance()[targetId])->role;
            sub->CallInit(static_cast<int>(settler->id));
        }
        game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
        obj->CallNotifyObjectReleased(settler->id);
        targetId = 0;
    }

    if (targetPos != 0) {
        /* the cell index: the signed y times the map width, plus x (the low word) */
        game::map::MapPosition at(targetPos);
        int cell = game::map::Landscape::Get().Index(at);
        game::map::Landscape::Get().CellFlags()[cell] &= 0xDF;
    }

    /* the original calls ObjectBase::CellIndex here and discards the result (a pure computation: left out) */
    if (settler->FlagClass() == game::simulation::ObjectClass::Civilian) {
        if (::game::map::TileRecord::At(game::map::Landscape::Get().TileIds()[settler->CellIndex()]).OwningPlayer() != (uint32_t)(settler->Player())) {
            /* mismatch: the settler becomes a flee role (the original's block is 0x2C bytes; the class has the base's 0x30) */
            void *mem = operator new(sizeof(game::roles::settlers::CFleeRole));
            auto *flee = mem != nullptr ? ::new (mem) game::roles::settlers::CFleeRole(game::roles::ISettlerRole::Created{}) : nullptr;
            reinterpret_cast<game::simulation::CSettler *>(settler)->AssignFleeRole(flee != nullptr ? 1 : 0, flee);
            return 1;
        }
        uint16_t cellId = game::map::Landscape::Get().TileIds()[settler->CellIndex()];
        if (settler->HasNoFlag(ObjectFlags::InCellList)) {
            game::ecosector::CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[::game::map::TileRecord::At(cellId).EcoSector()];
            sector->Push(settler->type, settler->id);
        }
    }

    GoalTable::SendOwnGoal(settler);
    return 0;
}

/* the map visibility object at 0x66063C: its slot 8 tests a cell (x low word, y high word); not rebuilt */
/* the sound manager (0xA32A20), the same object as IBuildingRole's sound */
/* the walk table: 8-byte records at 0x732F80 (see ISettlerRole::WalkRecord) */
/* 0x479FF0 (thiscall, the entity, one argument; ret 4): the entity's move/speed (MovingEntity, not rebuilt) */

/* the case of each state (state - 1) of WalkStep: the byte table at 0x458EF4 */
#define WALK_CASE_A        0   /* the walk byte advance (A) and the record tail */
#define WALK_CASE_B        1   /* the walk byte, the speed with byte +6 */
#define WALK_CASE_C        2   /* the walk byte, the speed with byte +7 - 1 */
#define WALK_CASE_DEFAULT  3   /* the role's virtual slot 8 */
static const uint8_t kWalkStateCase[31] = {
    0, 3, 0, 3, 3, 1, 3, 3, 3, 3, 3, 3, 0, 3, 3, 0,
    2, 3, 3, 3, 3, 3, 3, 3, 0, 3, 3, 0, 0, 0, 0,
};

/* 0x474310 (cdecl, two arguments: the index, the output record; ret 0): copies the walk record at the index. The original
   writes the dword, then the byte at +5 and the byte at +4; the copy is the same. Only WalkStep calls it. */
void ISettlerRole::LookupWalkRecord(unsigned index, WalkRecord *out)
{
    const WalkRecord *entry = &WalkTable()[index];
    out->value = entry->value;
    out->flag = entry->flag;
    out->kind = entry->kind;
}

/* 0x458CE0 (thiscall, the settler; ret 4): the base step of the walk of the settler roles. Steps:
   1. The role's word +8 becomes the game ticks since the settler's last step (the settler's dword at +0x2C, which then
      becomes now). Zero ticks: nothing else happens.
   2. The role's state (byte +4, 1 to 31) selects a case through the byte table (kWalkStateCase). The default (and a state
      out of range) calls the role's virtual slot 8 with the settler and returns.
   Case A: the settler's walk byte (+0x24) is advanced (a remainder, see below), then the record tail: the walk record of
      the settler's word +0x26 (its value above 0, its flag equal to the walk byte, the chance roll of its kind, and the
      map cell (x, y) of the settler's position) plays its sound at the position. The flags check follows: when the
      settler's flag nibble (+0x14) is 2 to 5 (mask 0x3C), the logic object (0xA32A28) gets its dword +0x34 set to 1.
   Case B and C: the role's flag byte +5 with 0x08 sets the walk byte to 0 and returns. Else the walk byte becomes the
      remainder of (elapsedTicks + walk byte) / frames (1 when it is 0), and the settler's move/speed (0x479FF0) gets
      (elapsedTicks << 8) / divisor, with the divisor byte +6 (B) or byte +7 - 1, at least 1 (C). Both return after that.
   Bug of the original fixed: the divisors (byte +7 in every case, byte +6 in B) were not checked; a zero now skips the
   step. */
void ISettlerRole::WalkStep(game::simulation::ObjectBase *settler)
{
    uint32_t now = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    uint32_t lastStep = MovingOf(settler).lastStepTick;
    elapsedTicks = (uint16_t)(now - lastStep);
    MovingOf(settler).lastStepTick = now;
    if (elapsedTicks == 0)
        return;

    uint8_t &walkByte = MovingOf(settler).frame;                   /* the settler's animation frame (+0x24) */
    uint16_t walkIndex = MovingOf(settler).gfxJob;  /* the walk record index (the settler's word +0x26) */

    int index = (int)state - 1;
    if ((unsigned)index > 0x1E) {
        VirtualWalkAdvance(settler);
        return;
    }
    switch (kWalkStateCase[index]) {
    case WALK_CASE_A:
        if ((uint8_t)frames == 0)
            return;
        if (forward != 0) {
            walkByte = (uint8_t)(((unsigned)elapsedTicks + walkByte) % (uint8_t)frames);
        } else {
            unsigned divisor = (uint8_t)frames;
            unsigned rem = elapsedTicks % divisor;
            if (walkByte >= rem)
                walkByte = (uint8_t)(walkByte - rem);
            else
                walkByte = (uint8_t)(((uint32_t)walkByte - rem + divisor) % divisor);
        }
        break;
    case WALK_CASE_B: {
        if ((goalFlags & 8) != 0) {
            walkByte = 0;
            return;
        }
        if ((uint8_t)frames == 0 || duration == 0)
            return;
        unsigned rem = ((unsigned)elapsedTicks + walkByte) % (uint8_t)frames;
        walkByte = (uint8_t)rem;
        if (rem == 0)
            walkByte = 1;
        int speed = (int)((uint32_t)elapsedTicks << 8) / (int)duration;
        MovingOf(settler).ReduceStepRemaining(speed);
        return;
    }
    case WALK_CASE_C: {
        if ((goalFlags & 8) != 0) {
            walkByte = 0;
            return;
        }
        if ((uint8_t)frames == 0)
            return;
        unsigned rem = ((unsigned)elapsedTicks + walkByte) % (uint8_t)frames;
        walkByte = (uint8_t)rem;
        if (rem == 0)
            walkByte = 1;
        int divisor = (uint8_t)frames > 1 ? (int)(uint8_t)frames - 1 : 1;
        int speed = (int)((uint32_t)elapsedTicks << 8) / divisor;
        MovingOf(settler).ReduceStepRemaining(speed);
        return;
    }
    default:
        VirtualWalkAdvance(settler);
        return;
    }

    /* the record tail of case A (0x458E27) */
    WalkRecord rec;
    LookupWalkRecord(walkIndex, &rec);
    if (rec.value > 0 && rec.flag == walkByte) {
        /* the chance: 100 always, else the roll must not be above the chance (IBuildingRole's ChanceHit) */
        if (rec.kind == 100 || !((int)rec.kind < crt_rand() % 100)) {
            game::map::MapPosition at(settler->pos);
            int x = at.X();
            int y = at.Y();
            if (game::map::CFogging::Current()->IsCellVisible(x, y))
                resources::CSoundManager::Current()->PlaySoundFXAt((unsigned)rec.value, x, y, 0); /* 0x4F35F0 */
        }
    }

    /* 0x458EAD: the flag nibble of the settler selects the logic flag (CLogic +0x34) */
    if ((1u << static_cast<uint32_t>(settler->FlagClass())) & 0x3C) {
        game::simulation::CLogic *logic = game::simulation::CLogic::Current();
        logic->unknown34 = 1;
    }
}


}
}

CC_THISCALL void S4R_ISettlerRole_Construct(game::roles::ISettlerRole *self)
{
    self->Construct();
}

/* hook entry: 0x458710 (thiscall, one argument: the stream; ret 4); returns the role */
void *CC_THISCALL S4R_ISettlerRole_Load(game::roles::ISettlerRole *self, void *stream)
{
    self->Load(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

game::simulation::ObjectBase *CC_STDCALL S4R_ISettlerRole_SetAreaWatchFlags(game::simulation::ObjectBase *settler)
{
    game::simulation::ObjectBase *result = game::roles::ISettlerRole::SetAreaWatchFlags(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4530E0: thunk to ISettlerRole::ClearAreaWatchFlags (stdcall, one argument, ret 4; eax = the settler) */
game::simulation::ObjectBase *CC_STDCALL S4R_ISettlerRole_ClearAreaWatchFlags(game::simulation::ObjectBase *settler)
{
    game::simulation::ObjectBase *result = game::roles::ISettlerRole::ClearAreaWatchFlags(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

int32_t CC_THISCALL S4R_ISettlerRole_WatchAreaInterval(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler)
{
    const int32_t result = self->WatchAreaInterval(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_ISettlerRole_SetTargetPos(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int x, int y, int unused)
{
    (void)unused; /* the original pushes a flag and never reads it */
    self->SetTargetPos(settler, x, y);
}

CC_THISCALL void S4R_ISettlerRole_SetCursor(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, const game::tasks::CEntityTask *record)
{
    self->SetCursor(settler, *record);
}

CC_THISCALL void S4R_ISettlerRole_SetTarget(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int value, int unused)
{
    (void)unused; /* the third argument is pushed by the callers but the original never reads it */
    self->SetTarget(settler, value);
}

CC_THISCALL void S4R_ISettlerRole_SetTaskObject(game::roles::ISettlerRole *self, int value)
{
    self->SetTask((uint16_t)value);
}

CC_THISCALL uint8_t S4R_ISettlerRole_FindCellNear(game::roles::ISettlerRole *self, const game::simulation::ObjectBase *from, int index)
{
    const uint8_t found = self->FindCellNear(from, index) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return found;
}

CC_THISCALL uint8_t S4R_ISettlerRole_CheckGoal(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler)
{
    return self->CheckGoal(settler) ? 1 : 0;
}

CC_THISCALL uint8_t S4R_ISettlerRole_WalkCheck(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler)
{
    return self->WalkCheck(settler) ? 1 : 0;
}

CC_THISCALL void S4R_ISettlerRole_ReleaseKind(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int kind, int flag)
{
    self->ReleaseKind(settler, kind, flag);
}

CC_THISCALL uint8_t S4R_ISettlerRole_ReleaseBase(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, int value)
{
    return self->ReleaseBase(settler, value);
}

CC_THISCALL void S4R_ISettlerRole_WalkStep(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler)
{
    self->WalkStep(settler);
}

CC_CDECL void S4R_ISettlerRole_LookupWalkRecord(unsigned index, game::roles::ISettlerRole::WalkRecord *out)
{
    game::roles::ISettlerRole::LookupWalkRecord(index, out);
}

namespace game {
namespace roles {

/* 0x459260 (thiscall, five stack arguments: the settler, the walk list, two words, the flags; ret 0x14; void).
   Puts two walk tasks in front of the list's head: type 7 and then type 0x11, both with the first job of the settler's
   Gfx sequence and its frame count (the record bytes are the original's, see the offsets below). The settler's walk chain
   becomes the list (+0x58) and +0x48 becomes 0xFFFF. When the list then holds exactly two tasks, the settler's cursor
   (+0x5C) is the list's first node and the role's slot 10 runs with the settler.
   The original's Gfx sequence is read from the settler (byte +0x20 low nibble = race, word +0xC = the sequence); the two
   words of the arguments and the flags go into the records (the second record gets flags & 1 in its first word).
   Two things of the original are not reproduced: the EH frame (it guards the stack records only), and the uninitialised
   bytes 0x16 and 0x17 of the records (zeroed here). The original's `esi == 0` branch cannot run (the list was read before),
   and so it is not reproduced. */
void ISettlerRole::StartWalkTasks(game::simulation::ObjectBase *settler, game::tasks::EntityTaskList *walk,
                                  unsigned wordA, unsigned wordB, unsigned flags)
{
    auto headOf = [walk]() { return walk->sentinel; };
    auto nextOf = [](game::tasks::EntityTaskNode *n) { return n->next; };
    auto prevOf = [](game::tasks::EntityTaskNode *n) { return n->prev; };
    auto typeOf = [](game::tasks::EntityTaskNode *n) { return n->record.type; };

    /* the list is not empty: the cursor is the first task, or the last one is the walk's own (type 0x11) */
    if (walk->size != 0)
    {
        game::tasks::EntityTaskNode *cursor = MovingOf(settler).task;
        if (typeOf(cursor) == 0x11 || !(flags & 2))
            walk->EraseRange(nextOf(headOf()), headOf());
        else if (typeOf(prevOf(headOf())) == 0x11)
            walk->Erase(prevOf(headOf()));
    }

    /* the Gfx sequence: the first job of the settler's race and sequence word, then its frame count */
    resources::CGfxManager *gfx = resources::CGfxManager::Current();
    const int race = static_cast<int>(MovingOf(settler).Race());
    unsigned firstJob = S4R_GfxSettlerFirstJob(gfx, race, MovingOf(settler).type);
    unsigned frames = S4R_GfxSettlerFrames(gfx, race, static_cast<int>(firstJob), 2);

    /* the first record (type 7), the rest of it zero */
    game::tasks::CEntityTask rec = {};
    rec.type = 7;
    rec.dir = 0xFF;
    rec.duration = 0xFF;
    rec.frames = static_cast<uint8_t>(frames);
    rec.x = static_cast<uint16_t>(wordA);
    rec.y = static_cast<uint16_t>(wordB);
    rec.gfxJob = static_cast<uint16_t>(firstJob);
    rec.visible = 1;
    rec.forward = 1;
    walk->InsertBefore(headOf(), &rec);

    /* the second record (type 0x11): the same record, with flags & 1 as x and 0 as y */
    rec.type = 0x11;
    rec.x = static_cast<uint16_t>(flags & 1);
    rec.y = 0;
    walk->InsertBefore(headOf(), &rec);

    /* the settler's task list and its word */
    MovingOf(settler).taskList = walk;
    MovingOf(settler).word48 = 0xFFFF;

    /* a list of exactly two tasks: the cursor is its first task and the role's slot 10 runs with the settler */
    if (walk->size == 2)
    {
        MovingOf(settler).task = nextOf(headOf());
        LogicStep(settler);
    }
}

}
}

CC_THISCALL void S4R_ISettlerRole_StartWalkTasks(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler,
                                                 game::tasks::EntityTaskList *walk, unsigned wordA, unsigned wordB, unsigned flags)
{
    self->StartWalkTasks(settler, walk, wordA, wordB, flags);
}

namespace game {
namespace roles {

/* 0x459890 (thiscall, one argument; ret 4) */
game::simulation::SelectionMark ISettlerRole::BaseSelectionMark(int unused)
{
    (void)unused;
    return game::simulation::SelectionMark::Settler;
}

/* 0x459870 (thiscall, no arguments; ret 0) */
int ISettlerRole::BaseReturnZero()
{
    return 0;
}

/* 0x459860 (thiscall, one argument; ret 4) */
bool ISettlerRole::BaseReturnFalse(int unused)
{
    (void)unused;
    return false;
}

/* 0x444AE0 (thiscall, no arguments; ret 0) */
uint32_t ISettlerRole::BaseReturnZero23()
{
    return 0;
}

/* 0x444AF0 (thiscall, one argument; ret 4) */
uint32_t ISettlerRole::BaseReturnZero24(int unused)
{
    (void)unused;
    return 0;
}

/* 0x444B00 (thiscall, one argument; ret 4) */
uint32_t ISettlerRole::BaseReturnZero25(int unused)
{
    (void)unused;
    return 0;
}

/* 0x444B10 (thiscall, one argument; ret 4) */
uint32_t ISettlerRole::BaseReturnZero26(int unused)
{
    (void)unused;
    return 0;
}

}
}

CC_THISCALL int S4R_ISettlerRole_BaseSelectionMark(game::roles::ISettlerRole *self, int unused)
{
    int result = static_cast<int>(self->BaseSelectionMark(unused));
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL int S4R_ISettlerRole_BaseReturnZero(game::roles::ISettlerRole *self)
{
    int result = self->BaseReturnZero();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint8_t S4R_ISettlerRole_BaseReturnFalse(game::roles::ISettlerRole *self, int unused)
{
    bool result = self->BaseReturnFalse(unused);
    S4R_NO_TAIL_JUMP();
    return result ? 1 : 0;
}

CC_THISCALL uint32_t S4R_ISettlerRole_BaseReturnZero23(game::roles::ISettlerRole *self)
{
    uint32_t result = self->BaseReturnZero23();
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_ISettlerRole_BaseReturnZero24(game::roles::ISettlerRole *self, int unused)
{
    uint32_t result = self->BaseReturnZero24(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_ISettlerRole_BaseReturnZero25(game::roles::ISettlerRole *self, int unused)
{
    uint32_t result = self->BaseReturnZero25(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL uint32_t S4R_ISettlerRole_BaseReturnZero26(game::roles::ISettlerRole *self, int unused)
{
    uint32_t result = self->BaseReturnZero26(unused);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace game {
namespace roles {

/* 0x444AB0 (thiscall, one argument; ret 4) */
int ISettlerRole::BaseReturnArg(int value)
{
    return value;
}

/* 0x444B70 (thiscall, one argument: the flags; ret 4) */
ISettlerRole *ISettlerRole::ScalarDeleting(unsigned flags)
{
    this->ISettlerRole::~ISettlerRole();
    if (flags & 1)
        game_delete(this);
    return this;
}

/* the cell flag bytes of the walk jobs (one per cell; the low 3 bits are tested) */
#define STEP_FLAG_RELEASE_STEP  0x20   /* slot 9 */
#define STEP_FLAG_RELEASE       0x40   /* slot 16 with -1 */

void ISettlerRole::BaseStep(game::simulation::ObjectBase *settler)
{
    /* not in the original: the walk to a foundation cart ends some cells away from it (CCart::kMountRange) */
    if (targetId != 0) {
        const auto *const cart = static_cast<const game::simulation::CCart *>(
            game::simulation::CastEntity(CObjectList::Instance()[targetId], game::simulation::CastTarget::Cart));
        /* targetPos: the cell of the cart that the settler was given, not a pile it fetches a good from first */
        if (cart != nullptr && MovingOf(settler).IsWalkingTo(targetPos)
            && cart->IsWithinMountRange(settler->pos, game::map::MapPosition(targetPos))) {
            goalFlags = STEP_FLAG_RELEASE_STEP;
            ReleaseStep(settler);
            return;
        }
    }
    const uint8_t answer = static_cast<uint8_t>(static_cast<game::simulation::MovingEntity *>(settler)->GoalCheck());
    goalFlags = (int8_t)answer;
    if (answer & STEP_FLAG_RELEASE_STEP) {
        ReleaseStep(settler);
        return;
    }
    if (answer & STEP_FLAG_RELEASE) {
        ReleaseVirtual(settler, -1);
        return;
    }
    if ((answer & 0xF) >= 6) {
        settler->RegisterForLogicUpdate(1);
        return;
    }
    MovingOf(settler).stepRemaining = 0xFF;
#if S4R_NON_ORIGINAL_CHEATS
    if (game::cheats::Menuman::IsMenuman(*settler)) { /* not in the original */
        duration = game::cheats::Menuman::NextStepDuration(duration);
        settler->RegisterForLogicUpdate(duration);
        return;
    }
#endif
    duration = 9;
    if (settler->settlerKind == SettlerKind::Carrier || settler->settlerKind == SettlerKind::Donkey) {
        const game::map::MapPosition at(settler->pos);
        const int cell = at.Y() * game::map::Landscape::Get().Size() + (uint16_t)at.X();
        const unsigned kind = game::map::Landscape::Get().StepFlags()[cell] & 7;
        if (kind == 1) {
            duration = 8;
            settler->RegisterForLogicUpdate(8);
            return;
        }
        if (kind == 0)
            duration = 7;
    }
    settler->RegisterForLogicUpdate(duration);
}

}
}

CC_THISCALL int S4R_ISettlerRole_BaseReturnArg(game::roles::ISettlerRole *self, int value)
{
    int result = self->BaseReturnArg(value);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL game::roles::ISettlerRole *S4R_ISettlerRole_ScalarDeleting(game::roles::ISettlerRole *self, unsigned flags)
{
    return self->ScalarDeleting(flags);
}

CC_THISCALL void S4R_ISettlerRole_BaseStepBody(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler)
{
    self->BaseStep(settler);
}

/* 0x444B60, 0x447620 and 0x448100 (thiscall, no arguments; ret 0): the base-part store, the same code at all three.
   The vtable pointer is the compiler's now, so nothing is left to store. */
void game::roles::ISettlerRole::SetVtableOnly()
{
}

io::stream::TextWriter &game::roles::ISettlerRole::DumpBase(void *self, io::stream::TextWriter &stream)
{
    /* 0x458920 (thiscall, one argument: the stream; ret 4; returns eax, the stream). Slot 1 of ISettlerRole, the debug dump of the
       base fields; the derived dumps run it first. Every value is written as ' ' value ' ' with the operator of its listing slot:
       the stamp first (0x408740 = ObjectBase::WriteStamp, which calls slot 0 of the object), then the constant 2 (unsigned), then the
       fields in the listing's order. Signed bytes are movsx (+0x04, +0x06), the others zero-extend; the words +0x0E and +0x10 are
       signed shorts, the rest unsigned. The two floats go through OutFloatBits (the _fpclass check and the precision 0x12). */
    auto *role = reinterpret_cast<ISettlerRole *>(self);
    reinterpret_cast<game::simulation::ObjectBase *>(role)->WriteStamp(stream);
    stream << ' ' << 2u << ' ';
    stream << ' ' << static_cast<int>(role->state) << ' ';                                   /* +0x04 */
    stream << ' ' << static_cast<int>(static_cast<uint8_t>(role->goalFlags)) << ' ';         /* +0x05 */
    stream << ' ' << static_cast<int>(role->duration) << ' ';                                /* +0x06 */
    stream << ' ' << static_cast<int>(static_cast<uint8_t>(role->frames)) << ' ';            /* +0x07 */
    stream << ' ' << static_cast<uint16_t>(role->elapsedTicks) << ' ';                       /* +0x08 */
    stream << ' ' << static_cast<int>(role->forward) << ' ';                                 /* +0x0A */
    stream << ' ' << static_cast<int>(role->entity) << ' ';                                  /* +0x0B */
    stream << ' ' << role->stepX << ' ';                                                     /* +0x0E */
    stream << ' ' << role->stepY << ' ';                                                     /* +0x10 */
    stream << ' ' << static_cast<uint16_t>(role->settlerId) << ' ';                         /* +0x12 */
    stream << ' ' << static_cast<int>(role->targetPos) << ' ';                              /* +0x18 */
    stream << ' ' << role->prevPos << ' ';                                                   /* +0x1C */
    stream << ' ' << static_cast<uint16_t>(role->targetId) << ' ';                          /* +0x20 */
    stream << ' ' << static_cast<uint16_t>(role->taskObjectId) << ' ';                      /* +0x22 */
    stream.PutFloatBits(__builtin_bit_cast(uint32_t, role->walkX));                          /* +0x24 */
    stream.PutFloatBits(__builtin_bit_cast(uint32_t, role->walkY));                          /* +0x28 */
    stream << ' ' << static_cast<uint16_t>(role->linkedObjectId) << ' ';                            /* +0x14 */
    stream << ' ' << static_cast<int>(role->queueSkipCount) << ' ';                         /* +0x0C */
    return stream;
}

CC_THISCALL io::stream::TextWriter *S4R_ISettlerRole_DumpBase(void *self, io::stream::TextWriter *stream)
{
    io::stream::TextWriter *result = &game::roles::ISettlerRole::DumpBase(self, *stream);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_ISettlerRole_SetVtableOnly(game::roles::ISettlerRole *self)
{
    self->SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL int S4R_ISettlerRole_TaskObjectPos(game::roles::ISettlerRole *self)
{
    int result = static_cast<int>(self->TaskObjectPos());
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x459880 (static: the settler is the one stack argument, ecx is not read; ret 4): the settler's goal check 0x454550 (thiscall on the
   settler, no arguments, ret 0; not rebuilt). The whole eax of 0x454550 is returned (the callers read the low byte). */
uint32_t game::roles::ISettlerRole::SettlerGoalCheck(game::simulation::ObjectBase *settler)
{
    return static_cast<game::simulation::MovingEntity *>(settler)->GoalCheck();
}

/* 0x45CC70 (thiscall, two arguments: the settler, the value; ret 8): see ISettlerRole.hpp. The settler's step byte (+0x45) and action
   (+0x46) are the moving entity's fields; the logic update goes through ObjectBase::RegisterForLogicUpdate (0x470C70). */
void game::roles::ISettlerRole::StartSettlerStep(game::simulation::ObjectBase *settler, uint32_t value)
{
    goalFlags = static_cast<int8_t>(value);
    game::simulation::MovingEntity &mover = MovingOf(settler);
    if ((value & 0x0F) < 6)
    {
        duration = 9;
        if (settler->FlagClass() == game::simulation::ObjectClass::Swordsman)
            duration = 7;
        settler->RegisterForLogicUpdate(duration);
        mover.stepRemaining = 0xFF;
    }
    else
    {
        settler->RegisterForLogicUpdate(1);
    }
    mover.action = static_cast<game::EntityAction>((value & 0x10) ? 0 : 5);
}

CC_THISCALL uint32_t S4R_ISettlerRole_SettlerGoalCheck(void *unusedEcx, game::simulation::ObjectBase *settler)
{
    uint32_t result = game::roles::ISettlerRole::SettlerGoalCheck(settler);
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_ISettlerRole_StartSettlerStep(game::roles::ISettlerRole *self, game::simulation::ObjectBase *settler, uint32_t value)
{
    self->StartSettlerStep(settler, value);
    S4R_NO_TAIL_JUMP();
}
