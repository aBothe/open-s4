/**
 * @file CCarrierRole.cpp
 * @brief CCarrierRole (RTTI)
 * @details
 *   `src/game/roles/CCarrierRole.cpp` (class CCarrierRole, vtable 0x5C6904, role id 1 = CARRIER)
 *   the carrier role, partly rebuilt. Rebuilt and hooked: QueueStep (0x445DC0, slot 9), LogicUpdate (0x445880, slot 10: states 10 to 39, with the walk, the random task, the object goals, the release and the pile search of state 39 (0x445B61)), Release16 (0x445E80, slot 16: statistics 0x4A16C0, cell marks 0x41B6F0, the eco sector via 0x49C370 / 0x49BF00, then the base release 0x459470), CarryOrRelease (0x4466C0), Construct (0x4450E0, the factory's case 1 of CSettlers::CreateRole: the base constructor, vtable 0x5C6904, cleared fields and the random word +0x36 from the generator at 0xA32A04; the bytes +0x2D and +0x2E are base padding, kept as bytes). Also rebuilt (hooked): the deleting destructor (0x445160, slot 2), Assign (0x445450, slot 11), RandomGoal (0x445510, slot 6), AdvanceFrame (0x445800, slot 8), SetWordByIndex (0x4465E0, slot 20) and GetWordByIndex (0x446640, slot 21). Boundary (original): the handler (0x445FE0, slot 14: dispatch rebuilt in the notes only; cases 24, 25 and 27 not read), the dump (0x445320), and the vtable slots 7 (0x4455F0), 18 (0x445140), 28 (0x4466B0), 29 (0x4466A0). The callees 0x459020, 0x479FD0, 0x459790, 0x458FE0, 0x4742F0, 0x459470 and the statistics are the same boundaries as the other roles. Checked: 902 hooks, 0 mismatches; hunt map 60 s with the carrier hooks on and off: 361 of 361 trace lines identical, no crashes. States 6, 16, 17, 18, 19, 21 and 22 ran on that map; the other states are verified only by reading the code. The release's last assumption: the object release (vt16) uses the settler's id from a stack slot (not verified by a run).
 */

/* CCarrierRole.cpp - CCarrierRole (CCarrierRole.hpp): 0x445DC0 (QueueStep, slot 9), 0x445880 (LogicUpdate, slot 10) */
#include "engine/ExeImage.hpp"
#include "game/objects/CSettler.hpp"
#include "game/map/TileRecord.hpp"
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/settlers/CCarrierRole.hpp"
#include "game/movement/CWalking.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/CellOffsetTable.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/ecosector/CEcoSectorManager.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/simulation/CPileManager.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/objects/CPile.hpp"
#include "game/CGameType.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/RoleEvent.hpp"
#include "game/simulation/CSettlers.hpp"
#include "game/EntityAction.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/roles/piles/PileConstants.hpp"
#include "game/objects/CBuilding.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/roles/settlers/CShamanRole.hpp"
#include "game/ecosector/CEcoSector.hpp"
#include "msvc6_stream.h"
#include "UnwindGuard.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/ai/CAIMain.hpp"

using game::simulation::ObjectFlags;

/* operator delete (cdecl, one argument: the block) */
#define CARRIER_OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

/* the carrier's goal word of slot 6: 0x9A plus a draw of 0 to 2 */
#define CARRIER_GOAL_WORD_BASE 0x9A

using game::simulation::CObjectList;

/* the task of a carry: vtable 0x5C2524 (guess: CEntityTask), type 0x11, sub-type 0xD (the pile search) or 0 (the object) */
#define CARRIER_TASK_VTABLE  ((void *)EXE_ADDRESS(0x005C2524))
#define CARRIER_TASK_KIND    0x11
#define CARRIER_TASK_SUB     0xD

/* settler flag bits (ObjectBase::field14) */

/* original functions still called (their stack cleanup as in the disassembly) */
#define CallSettlerWithFlag(s, newType, sendGoal, addToSector) SettlerCallWithFlag(s, newType, sendGoal, addToSector) /* ret 0xC: the settler; new type, sendGoal, addToSector */

namespace game {
namespace roles {
namespace settlers {

namespace {

/* the signed division by 2, rounded toward zero, of the role's byte +6 (the task of states 20/22, 21 and 23) */
int HalfOfByte6(int v)
{
    return (v - (v >> 31)) >> 1;
}

}

/* 0x4450E0 (thiscall, no arguments; ret 0; returns this): the base constructor (ISettlerRole::Construct, 0x4586C0), then
   the carrier's vtable (0x5C6904) at +0, the bytes +0x2C and +0x2D and the words +0x2E, +0x30, +0x32 and +0x34 cleared, and
   the word +0x36 set to 300 + a draw % 300 from the running game's generator. */
CCarrierRole *CCarrierRole::Construct()
{
    ISettlerRole::Construct();
    vtable = (void *)EXE_ADDRESS(0x005C6904);
    byte2C = 0;
    byte2D = 0;
    word2E = 0;
    firstTargetId = 0;
    secondTargetId = 0;
    randomGoalCounter = 0;
    randomGoalLimit = (uint16_t)(300 + game::CGameType::Running().random.Next() % 300);
    return this;
}

/* 0x445190 (thiscall, one argument: the stream; ret 4; returns this): the load constructor, see CCarrierRole.hpp. The state-0
   unwind action of the original is ISettlerRole::SetVtableOnly (0x444C30). The version check throws before any field is read. */
CCarrierRole *CCarrierRole::ConstructForLoad(msvc6::IStream &stream)
{
    ISettlerRole::Load(stream);
    msvc6::UnwindGuard onThrow([this] { ISettlerRole::SetVtableOnly(); });
    vtable = (void *)EXE_ADDRESS(0x005C6904);
    unsigned version = 0;
    stream >> &version;
    if (version != 1 && version != 2 && version != 3)
        game::persistence::ThrowInvalidEntityVersion();
    byte2C = ReadByteField(stream);
    byte2D = ReadByteField(stream);
    stream >> &linkedObjectId;
    stream >> &word2E;
    if (version >= 2) {
        stream >> &firstTargetId;
        stream >> &secondTargetId;
    }
    if (version == 3) {
        stream >> &randomGoalCounter;
        stream >> &randomGoalLimit;
    }
    onThrow.Dismiss();
    return this;
}

/* 0x445DC0 (thiscall, one argument: the settler; ret 4) */
void CCarrierRole::QueueStep(game::simulation::ObjectBase *settler)
{
    game::simulation::MovingEntity &mover = MovingOf(settler);
    mover.task = mover.task->next;
    if (mover.task != mover.taskList->sentinel) {
        LogicStep(settler);
    } else {
        Release(settler);
    }
}

/* the release: the role's slot 16 with -1 (0x445D3B / 0x44597A) */
void CCarrierRole::Release(game::simulation::ObjectBase *settler)
{
    ReleaseVirtual(settler, -1);
}

/* 0x445E80 (thiscall, two arguments: the settler, the value; ret 8): the carrier's release. Records the settler in the
   statistics (0x4A16C0, object 0x779890), clears the cell mark of the walk (0x41B6F0) when the role's byte +0x2C is set,
   and, when the role's byte +0x2D is set, releases the work place: the settler's flag 0x20 gives the manager's slot 20 (and
   the object's slot 16); the eco sector of the group (table 0x7798A4) gets 0x49C370 (kinds 2, 3) or 0x49BF00 (kinds 0x2F,
   0x31, 0x32). Then the role's word +0x20 object is released (slot 16) and the base release (0x459470) runs. */
void CCarrierRole::Release16(game::simulation::ObjectBase *settler, int releaseSector)
{
    unsigned id = settler->id;
    unsigned player = (unsigned)(MovingOf(settler).Player());
    S4R_CEcoSectorManager_RemoveId(reinterpret_cast<game::ecosector::CEcoSectorManager *>(&game::ecosector::CEcoSectorManager::Instance()), player, (int)id);

    int ecoSectorIndex;
    if (releaseSector > 0) {
        ecoSectorIndex = releaseSector;
    } else {
        unsigned cell = S4R_ObjectBase_CellIndex(reinterpret_cast<game::simulation::ObjectBase *>(settler));
        unsigned oid = game::map::Landscape::Get().TileIds()[cell];
        ecoSectorIndex = ::game::map::TileRecord::At(oid).EcoSector();
    }

    uint8_t walkMark = byte2C;
    if (walkMark != 0) {
        int settlerPosition = settler->pos;
        game::simulation::CPileManager::Instance()->DepositNear(settlerPosition & 0xFFFF, settlerPosition >> 16, (int)walkMark, 1);
    }
    byte2C = 0;

    if (byte2D != 0) {
        if (settler->HasFlag(ObjectFlags::Bit5)) {
            game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
            void *mgr = static_cast<game::simulation::CBuilding *>(obj)->role;
            ((void (CC_THISCALL *)(void *, int))VFUNC(mgr, 20))(mgr, (int)id);
            if (settler->HasFlag(ObjectFlags::Bit5))
                obj->CallNotifyObjectReleased((int)id);
            targetId = 0;
        }
        void *sector = reinterpret_cast<void **>(game::ecosector::CEcoSectorManager::Instance().slots)[ecoSectorIndex];
        if (sector != NULL) {
            uint8_t workPlaceKind = byte2D;
            if (workPlaceKind == 2 || workPlaceKind == 3)
                reinterpret_cast<game::ecosector::CEcoSector *>(sector)->StepMode((int)workPlaceKind, 1);
            else if (workPlaceKind == 0x32 || workPlaceKind == 0x2F || workPlaceKind == 0x31)
                reinterpret_cast<game::ecosector::CEcoSector *>(sector)->KeyedSectorByte((int)workPlaceKind, 1);
        }
    }

    byte2D = 0;
    if (targetId != 0) {
        game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
        obj->CallNotifyObjectReleased((int)id);
    }
    ReleaseBase(settler, releaseSector);
    /* no tail jump: the hook thunk keeps its own ret 8 (checkrets cannot follow a jump through eax) */
    S4R_NO_TAIL_JUMP();
}

/* states 10 and 37 (0x445A9A): one walk step by the stored offsets; the flag 0x2000 when the state is 0x25 */
void CCarrierRole::WalkStep(game::simulation::ObjectBase *settler)
{
    if (byte2C != 0)
        MovingOf(settler).gfxJob = (uint16_t)(MovingOf(settler).gfxJob + byte2C);
    MovingOf(settler).frame = 1;
    int oldTargetPos = targetPos;
    int newTargetPos = (oldTargetPos & 0xFFFF) + ((((oldTargetPos >> 16) + (int)stepY) << 16) + (int)stepX);
    int walkFlags = (state == 0x25) ? 0x2000 : 0;
    targetPos = newTargetPos;
    game::roles::ISettlerRole::WalkSettler(settler, newTargetPos, walkFlags);
    state = 6;
    MovingOf(settler).action = game::EntityAction::Walk;
    BaseStep(settler);
}

/* state 38 (0x445B61): the pile search. The settler's cell gives a kind; a spiral around the target object's position
   (its +0x50) looks for a neighbour cell of the same kind; the carry task (type 0x11, sub-type 0xD, at that cell) goes to
   the settler's slot 20. */
void CCarrierRole::PileSearch(game::simulation::ObjectBase *settler)
{
    if (byte2D == 0 || targetId == 0 || linkedObjectId == 0 ||
        firstTargetId == 0 || secondTargetId == 0) {
        Release(settler);
        return;
    }
    game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
    obj->CallNotifyObjectReleased((int)settler->id);
    settlerId = settler->id;
    reinterpret_cast<game::roles::ISettlerRole *>(this)->ReleaseKind(settler, 2, 1);
    reinterpret_cast<game::roles::ISettlerRole *>(this)->ReleaseKind(settler, 3, 1);
    reinterpret_cast<game::roles::ISettlerRole *>(this)->ReleaseKind(settler, 4, 1);
    CarryOrRelease(settler, 1, 0);

    /* an event is waiting (the original divides the byte span of the event vector by 24: imul 0x2AAAAAAB, sar 2) */
    if (MovingOf(settler).events.Size() != 0)
        return;

    /* the start kind: the object on the settler's cell (table at 0x9A4124, kind of the record) */
    unsigned cell = (unsigned)settler->pos;
    unsigned startCell = ((unsigned)(cell >> 16) * (unsigned)game::map::Landscape::Get().Size()) + (cell & 0xFFFF);
    unsigned startTileId = game::map::Landscape::Get().TerritoryIndex()[startCell];
    unsigned startSector = ::game::map::TileRecord::At(startTileId).Sector();

    int x0 = (int)((uint32_t)static_cast<game::simulation::CBuilding *>(obj)->point50 & 0xFFFF);
    int y0 = (int)((uint32_t)static_cast<game::simulation::CBuilding *>(obj)->point50 >> 16);
    int lastSearchIndex = (int)CCarrierRole::SearchCount();
    int mapSize = game::map::Landscape::Get().Size();
    for (int i = 0; i <= lastSearchIndex; ++i) {
        int dx = CellOffsetTable::Steps()[4 * i - 1]; /* (dx, dy) pairs, 4 bytes per step */
        int dy = CellOffsetTable::Steps()[4 * i];
        int cx = x0 + dx;
        int cy = y0 + dy;
        if ((unsigned)cx >= (unsigned)mapSize || (unsigned)cy >= (unsigned)mapSize)
            continue;
        unsigned candidateTileId = game::map::Landscape::Get().TileIds()[(unsigned)cy * (unsigned)mapSize + (unsigned)cx];
        unsigned candidateSector = ::game::map::TileRecord::At(candidateTileId).Sector();
        if (candidateSector != startSector)
            continue;

        /* found: the carry task at this cell goes to the settler */
        struct {
            void *vtbl;
            uint32_t kindOfTask;
            uint32_t sub;
            uint32_t zero0;
            uint32_t where;
            uint32_t zero1;
        } task = { CARRIER_TASK_VTABLE, CARRIER_TASK_KIND, CARRIER_TASK_SUB, 0, (uint32_t)(((unsigned)cy << 16) + (unsigned)cx), 0 };
        settler->CallPostEvent(&task);
        return;
    }
}

/* 0x4466C0 (thiscall, three arguments: the settler, sendGoal, addToSector; ret 0xC; no return value used by the callers). Reads the
   byte +0x2D first. The settler's cell (x low word, y high word signed) gives its tile record (TileIds), whose eco sector
   (the high word of the record's dword at +4) indexes the sector table 0x7798A4; that sector gets 0x49A8D0 with the
   settler's id (no null check in the original). Then byte +0x2D is cleared and 0x453C50 runs on the settler with the
   byte as the new type, then sendGoal and addToSector. */
void CCarrierRole::CarryOrRelease(game::simulation::ObjectBase *settler, int sendGoal, int addToSector)
{
    uint8_t newType = byte2D;
    int width = game::map::Landscape::Get().Size();
    int cell = settler->pos.Y() * width + settler->pos.X();
    uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
    uint16_t eco = game::map::TileRecord::At(tile).EcoSector();
    game::ecosector::CEcoSector *sector = static_cast<game::ecosector::CEcoSector *>(game::ecosector::CEcoSectorManager::Instance().slots[eco]);
    sector->LeaveSlot(settler->id);
    byte2D = 0;
    CallSettlerWithFlag(settler, (int)newType, sendGoal, addToSector);
}

/* the states of the carrier's logic step (the role's state byte); the names are from what each case does */
enum class CarrierState : int {
    Walk = 10,                  /* walk step (WalkStep) */
    TaskFromByte6 = 16,         /* the task from byte +6 */
    RandomTask = 17,            /* a random task of 1 to 4 */
    WalkToWord14 = 18,          /* walk to the object of word +0x14, or release */
    WalkToWord2E = 19,          /* walk to the object of word +0x2E */
    HalfByte6Minus1 = 20,       /* half of byte +6, minus 1 */
    Byte7MinusOneTask = 21,     /* task half of byte +6; +0x24 is byte +7 minus 1 */
    HalfByte6MinusOne = 22,     /* the same as 20 */
    Byte6Task = 23,             /* the task is byte +6 */
    CarryToObject = 24,         /* the object of word +0x20 gets the settler (kinds 8 and 4) */
    CarryOrRelease = 26,        /* byte +0x2D: carry (0x4466C0) or release */
    CarryTaskSubType0 = 39,     /* the object's carry task, sub-type 0 (0x445A30) */
    PileSearch = 38,            /* pile search (PileSearch, 0x445B61) */
    WalkAlt = 37,               /* walk step (WalkStep), the second state of it */
};
/* 0x445880 (thiscall, one argument: the settler; ret 4) */
void CCarrierRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    MovingOf(settler).RemoveFlag(ObjectFlags::SettlerTask);   /* clears the 0x100000 flag */
    game::roles::ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    int stateNumber = (int8_t)state;
    if ((unsigned)(stateNumber - 10) > 0x1D)
        return;

    switch (static_cast<CarrierState>(stateNumber)) {
    case CarrierState::Walk:
    case CarrierState::WalkAlt:
        WalkStep(settler);
        return;

    case CarrierState::TaskFromByte6:                             /* 0x445906: the task from the role's byte +6, the settler's +0x24 zeroed */
        MovingOf(settler).action = game::EntityAction::InPlace;
        MovingOf(settler).frame = 0;
        settler->RegisterForLogicUpdate((int)(int8_t)duration);
        return;

    case CarrierState::RandomTask: {                           /* 0x4458D9: a random task of 1 to 4 */
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate((int)((game::CGameType::Running().random.Next() & 3) + 1));
        return;
    }

    case CarrierState::WalkToWord14: {                           /* 0x445971: walk to the object of the role's word +0x14, or release */
        uint16_t linkedObjectIdCopy = linkedObjectId;
        if (linkedObjectIdCopy == 0) {
            Release(settler);
            return;
        }
        game::simulation::ObjectBase *target = CObjectList::Instance()[linkedObjectIdCopy];
        prevPos = settler->pos;
        game::roles::ISettlerRole::WalkSettler(settler, target->pos, 0x1000);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case CarrierState::WalkToWord2E: {                           /* 0x4459C0: walk to the object of the role's word +0x2E, the counter +0x2C is added */
        uint16_t word2EId = word2E;
        if (word2EId == 0 || CObjectList::Instance()[word2EId] == NULL) {
            Release(settler);
            return;
        }
        MovingOf(settler).gfxJob = (uint16_t)(MovingOf(settler).gfxJob + byte2C);
        game::simulation::ObjectBase *target = CObjectList::Instance()[word2EId];
        game::roles::ISettlerRole::WalkSettler(settler, target->pos, 0x1000);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case CarrierState::HalfByte6Minus1:
    case CarrierState::HalfByte6MinusOne:                             /* 0x44595D: half of the byte +6, minus 1 */
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate(HalfOfByte6((int)(int8_t)duration) - 1);
        return;

    case CarrierState::Byte7MinusOneTask: {                           /* 0x445918: the settler's +0x24 is byte +7 minus 1 (0 when byte +7 is 0) */
        MovingOf(settler).action = game::EntityAction::InPlace;
        uint8_t frameCount = (uint8_t)frames;
        MovingOf(settler).frame = (frameCount != 0) ? (uint8_t)(frameCount - 1) : 0;
        settler->RegisterForLogicUpdate(HalfOfByte6((int)(int8_t)duration));
        return;
    }

    case CarrierState::Byte6Task:                             /* 0x44594F: the task is byte +6 */
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate((int)(int8_t)duration);
        return;

    case CarrierState::CarryToObject: {                           /* 0x445AFE: the object of the role's word +0x20 gets the settler (kinds 8 and 4) */
        if (targetId == 0)
            return;
        MovingOf(settler).RemoveFlag(ObjectFlags::Visible);
        MovingOf(settler).action = game::EntityAction::InPlace;
        game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
        if (obj == NULL)
            return;
        if (obj->kind == game::simulation::ObjectKind::Building) {
            void *mgr = static_cast<game::simulation::CBuilding *>(obj)->role;
            ((void (CC_THISCALL *)(void *, void *, int))VFUNC(mgr, 19))(mgr, obj, (int)settler->id);
        }
        if (obj->kind == game::simulation::ObjectKind::VehicleAlt)
            ((void (CC_THISCALL *)(void *, int))VFUNC(obj, 32))(obj, (int)settler->id);
        return;
    }

    case CarrierState::CarryOrRelease:                             /* 0x445A14: when byte +0x2D is set, 0x4466C0(settler, 1, 1), else the release */
        if (byte2D != 0)
            CarryOrRelease(settler, 1, 1);
        else
            Release(settler);
        return;

    case CarrierState::CarryTaskSubType0: {                           /* 0x445A30: the object's carry task (sub-type 0), by the manager of the settler */
        if (byte2D == 0 || targetId == 0) {
            Release(settler);
            return;
        }
        CarryOrRelease(settler, 1, 0);
        game::roles::ISettlerRole *settlerRole = static_cast<game::simulation::CSettler *>(settler)->role;
        settlerRole->CallSetWord20(static_cast<uint32_t>(targetId));
        struct {
            void *vtbl;
            uint32_t one;
            uint32_t zero0;
            uint32_t object;
            uint32_t zero1;
            uint32_t zero2;
        } task = { CARRIER_TASK_VTABLE, 1, 0, targetId, 0, 0 };
        settler->CallPostEvent(&task);
        return;
    }

    case CarrierState::PileSearch:
        PileSearch(settler);
        return;

    default:
        return;
    }
}

/* 0x4455F0 (thiscall, one argument: the settler; ret 4; virtual slot 7): the state switch of the carrier, run by the role's
   handlers. States 6, 16 and 20 to 23 are handled (the jump table of the original: state 6 is index 0, 16 index 1, 20 to 23
   indexes 2 to 5; every other state returns at once). The duration +0x06 drops by half the frames +0x07 in states 20 to 22. */
void CCarrierRole::StateSwitch(game::simulation::ObjectBase *settler)
{
    unsigned stateOffset = (unsigned)((int)(int8_t)state - 6);
    if (stateOffset > 0x11)
        return;

    switch ((int)(int8_t)state) {
    case 6:                                                    /* 0x445614: the settler's step remaining (+0x45) is 0, then the base step */
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;

    case 16:                                                   /* 0x44562A: the release step (slot 9) */
        ReleaseStep(settler);
        return;

    case 20: {                                                 /* 0x445796 */
        int half = (uint8_t)frames >> 1;
        duration = (int8_t)(duration - half);
        if ((int)duration < half) {
            if (byte2D == 0)
                Release(settler);
            return;
        }
        if (byte2D == 0)
            Release(settler);
        else
            WordTargetStep(settler, half);
        return;
    }

    case 21: {                                                 /* 0x445695 */
        if (word2E == 0) {
            Release(settler);
            return;
        }
        int half = (uint8_t)frames >> 1;
        duration = (int8_t)(duration - half);
        if ((int)duration < half) {
            Release(settler);
            ReturnToPrevPos(settler);
            return;
        }
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[word2E];
        if (obj != NULL && obj->kind == game::simulation::ObjectKind::Pile)
            static_cast<game::simulation::CPile *>(obj)->QueueStep((int)settler->id);
        byte2C = 0;
        settler->RegisterForLogicUpdate(half - 1);
        return;
    }

    case 22: {                                                 /* 0x44571F */
        int half = (uint8_t)frames >> 1;
        duration = (int8_t)(duration - half);
        if ((int)duration < half) {
            ReleaseStep(settler);
            return;
        }
        WordTargetStep(settler, half);
        return;
    }

    case 23: {                                                 /* 0x44563C: the object of word +0x20 takes the settler */
        if (targetId == 0) {
            Release(settler);
            return;
        }
        game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[targetId];
        ((void (CC_THISCALL *)(void *, int, int))VFUNC(obj, 33))(obj, (int)byte2C, 1);
        obj->CallNotifyObjectReleased((int)settler->id);
        byte2C = 0;
        ReleaseVirtual(settler, -1);
        ReturnToPrevPos(settler);
        return;
    }

    default:
        return;
    }
}

/* 0x445735 (thiscall, the settler and the half of the frames as the second argument; the tail of states 20 and 22): the object
   of word +0x14 (a pile, kind 0x10) gives its slot 15 answer to byte +0x2C and gets the settler's id; the settler is registered
   for the half. Without a word +0x14 the release runs. The original calls slot 15 on null when the object is not a pile. */
void CCarrierRole::WordTargetStep(game::simulation::ObjectBase *settler, int half)
{
    if (linkedObjectId == 0) {
        Release(settler);
        return;
    }
    game::simulation::ObjectBase *obj = game::simulation::CObjectList::Instance()[linkedObjectId];
    game::simulation::ObjectBase *pile = NULL;
    if (obj != NULL && obj->kind == game::simulation::ObjectKind::Pile)
        pile = obj;
    byte2C = static_cast<uint8_t>(pile->CallSlot15());
    static_cast<game::simulation::CPile *>(pile)->QueueStep((int)settler->id);
    settler->RegisterForLogicUpdate(half);
}

/* 0x445DF0 (thiscall, one argument: the settler; ret 4): the walk back to the settler's previous position (prevPos, +0x1C).
   When the tile records of the previous cell and of the settler's cell have different eco sectors (the high word of +4, read
   as the record at 0x9040FC + 20 * tile word) nothing happens. Otherwise the settler's frame is 1, its walk runs (WalkSettler
   with prevPos and 0), the role's state becomes 6, the settler's action Walk (5), and the role's base step runs. The name is a
   guess from the use. */
void CCarrierRole::ReturnToPrevPos(game::simulation::ObjectBase *settler)
{
    const uint32_t prev = static_cast<uint32_t>(prevPos);
    const int prevX = static_cast<int>(prev & 0xFFFFu);
    const int prevY = static_cast<int>(static_cast<int32_t>(prev) >> 16);
    const int width = static_cast<int>(game::map::Landscape::Get().Size());
    const uint16_t *tiles = game::map::Landscape::Get().TileIds();
    const uint16_t prevTile = tiles[prevY * width + prevX];
    const uint16_t settlerTile = tiles[settler->CellIndex()];
    if (game::map::TileRecord::At(prevTile).EcoSector() != game::map::TileRecord::At(settlerTile).EcoSector())
        return;

    MovingOf(settler).frame = 1;
    WalkSettler(settler, prevPos, 0);
    state = 6;
    MovingOf(settler).action = game::EntityAction::Walk;
    BaseStep(settler);
}


/* 0x445160 (thiscall, one argument: the flags; ret 4; returns this; virtual slot 2): the scalar deleting destructor. The base body
   (0x445180 in the original) stores the ISettlerRole vtable; then bit 0 of the flags frees the block. */
CCarrierRole *CCarrierRole::DeletingDestructor(uint32_t flags)
{
    vtable = (void *)EXE_ADDRESS(0x005C67A8);
    if ((flags & 1u) != 0) {
        CARRIER_OPERATOR_DELETE(this);
    }
    return this;
}

/* 0x445450 (thiscall, one argument: the settler; ret 4; virtual slot 11). Order as in the original: the fields, the re-registration
   (0x526010, ObjectBase::Reregister), the flags mask, then the eco sector of the settler's cell. The mask 0xFFFCDDFF is applied
   without OR-ing any bit (the donkey's Assign adds 0x4000; this one does not). */
void CCarrierRole::Assign(game::simulation::ObjectBase *settler)
{
    settlerId = settler->id;
    byte2C = 0;
    byte2D = 0;
    word2E = 0;
    firstTargetId = 0;
    secondTargetId = 0;
    targetId = 0;
    linkedObjectId = 0;
    settler->Reregister();
    settler->RemoveFlag(ObjectFlags::Selected | ObjectFlags::SettlerGoal | ObjectFlags::Bit16 | ObjectFlags::Bit17);

    unsigned cell = settler->CellIndex();
    uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
    uint16_t eco = ::game::map::TileRecord::At(tile).EcoSector();
    if (eco != 0) {
        /* no null check, as in the original: an empty slot is read through */
        game::ecosector::CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[eco];
        if (sector->owner == (uint8_t)(settler->Player())) {
            sector->Push((int)settler->type, (unsigned)settler->id);
        }
    }
}

/* 0x445510 (thiscall, one argument: the settler; ret 4; virtual slot 6). Two draws of the running game's generator: the first one
   (after the bit 3 and gfxJob tests and the counter) gives word +0x36, the second one (mod 3) the goal word. The goal is sent with
   GoalTable::Send, which calls the settler's slot 28 with the lookup result and the word, as the original does. */
void CCarrierRole::RandomGoal(game::simulation::ObjectBase *settler)
{
    if (state != 0x11) {
        StateSwitch(settler);
        return;
    }
    reinterpret_cast<game::roles::settlers::CShamanRole *>(this)->StepTarget(settler); /* 0x458C10: the base step */
    if ((goalFlags & 8) == 0) {
        return;
    }
    uint16_t gfxJob = MovingOf(settler).gfxJob;
    if (gfxJob == 0x30 || gfxJob == 0x31) {
        return;
    }
    randomGoalCounter = (uint16_t)(randomGoalCounter + 1);
    if (randomGoalCounter < randomGoalLimit) {
        return;
    }
    randomGoalCounter = 0;
    randomGoalLimit = (uint16_t)(300 + game::CGameType::Running().random.Next() % 300);
    uint32_t goalWord = CARRIER_GOAL_WORD_BASE + game::CGameType::Running().random.Next() % 3;
    game::roles::GoalTable::Send(settler, settler->Race(), (uint16_t)goalWord);
}

/* 0x445800 (thiscall, one argument: the settler; ret 4; virtual slot 8). The state index is state - 20; the table of the original is
   [20: B, 21: A, 22: B, 23: B] with A = drop by word +8 (floor 0) and B = add word +8, else byte +7 minus 1 (0 when byte +7 is 0). */
void CCarrierRole::AdvanceFrame(game::simulation::ObjectBase *settler)
{
    int stateOffset = (int)state - 0x14;
    if ((unsigned)stateOffset > 3) {
        return;
    }
    uint8_t &walkFrame = MovingOf(settler).frame;
    if (stateOffset == 1) {
        if (walkFrame > elapsedTicks) {
            walkFrame = (uint8_t)(walkFrame - elapsedTicks);
        } else {
            walkFrame = 0;
        }
        return;
    }
    int advancedFrame = (int)elapsedTicks + (int)walkFrame;
    int frameLimit = (int)(uint8_t)frames;
    if (advancedFrame < frameLimit) {
        walkFrame = (uint8_t)advancedFrame;
    } else if (frameLimit <= 0) {
        walkFrame = 0;
    } else {
        walkFrame = (uint8_t)(frameLimit - 1);
    }
}

/* 0x4465E0 (thiscall, two arguments: the index, the value; ret 8; virtual slot 20). */
void CCarrierRole::SetWordByIndex(uint32_t index, uint32_t value)
{
    uint16_t storedWord = (uint16_t)value;
    switch (index) {
    case 0: targetId = storedWord; break;
    case 1: word2E = storedWord; break;
    case 2: linkedObjectId = storedWord; break;
    case 3: firstTargetId = storedWord; break;
    case 4: secondTargetId = storedWord; break;
    default: break;
    }
}

/* 0x446640 (thiscall, one argument: the index; ret 4; virtual slot 21). */
int32_t CCarrierRole::GetWordByIndex(uint32_t index)
{
    switch (index) {
    case 0: return targetId;
    case 1: return word2E;
    case 2: return linkedObjectId;
    case 3: return firstTargetId;
    case 4: return secondTargetId;
    default: return 0;
    }
}

/* 0x445320 (thiscall, one argument: the stream; ret 4; virtual slot 1). The base dump runs first; then the fields, each as
   ' ' value ' ': 3 (unsigned), the byte +0x2C and the byte +0x2D (int), the words +0x14, +0x2E, +0x30, +0x32, +0x34 and +0x36. */
void CCarrierRole::Dump(msvc6::OStream &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 3u << ' ';
    stream << ' ' << static_cast<int>(byte2C) << ' ';
    stream << ' ' << static_cast<int>(byte2D) << ' ';
    stream << ' ' << static_cast<uint16_t>(linkedObjectId) << ' ';
    stream << ' ' << static_cast<uint16_t>(word2E) << ' ';
    stream << ' ' << static_cast<uint16_t>(firstTargetId) << ' ';
    stream << ' ' << static_cast<uint16_t>(secondTargetId) << ' ';
    stream << ' ' << static_cast<uint16_t>(randomGoalCounter) << ' ';
    stream << ' ' << static_cast<uint16_t>(randomGoalLimit) << ' ';
}

}
}
}

void CC_THISCALL S4R_CCarrierRole_ReturnToPrevPos(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->ReturnToPrevPos(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CCarrierRole_QueueStep(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
}

CC_THISCALL void S4R_CCarrierRole_LogicUpdate(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
}

CC_THISCALL void S4R_CCarrierRole_StateSwitch(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->StateSwitch(settler);
    S4R_NO_TAIL_JUMP();
}

/* the default of the goal handler (0x446561): the settler is registered for the logic step unless its flags have 0x20000000 */
static void RegisterUnlessFlagged(game::simulation::ObjectBase *settler)
{
    if (settler->HasNoFlag(ObjectFlags::EventHandled))
        settler->RegisterForLogicUpdate(1);
}

/* the AI manager (0x65F01C) gets the notification (slot 11): the kind, the settler's player and id, and the word (the same
   call as NotifyManager in CGardenerRole.cpp) */
static void NotifyCarrierManager(int kind, const game::simulation::ObjectBase *settler, int word)
{
    game::ai::CAIMain::Current()->CallEvent(static_cast<uint32_t>(kind), static_cast<int32_t>(settler->Player()),
                                            static_cast<int32_t>(settler->id), word);
}

/* the role object of the settler (its CSettler::role at +0x64) */
static game::roles::ISettlerRole *RoleOf(game::simulation::ObjectBase *settler)
{
    return static_cast<game::simulation::CSettler *>(settler)->role;
}

/* the dword at +0x48 of an object (not named yet; the original takes it as the target of the goal) */
static int ObjectField48(const game::simulation::ObjectBase *obj)
{
    return *reinterpret_cast<const int *>(reinterpret_cast<const uint8_t *>(obj) + 0x48);
}

/* the tail of the cases that wait for the objects: the object a gets its slot 15 (with 1), the object b its slot 34 (with that value) */
static void SlotTail(game::simulation::ObjectBase *entityObject, game::simulation::ObjectBase *flagsObject)
{
    int answer = ((int (CC_THISCALL *)(void *, int))VFUNC(entityObject, 15))(entityObject, 1);
    ((void (CC_THISCALL *)(void *, int))VFUNC(flagsObject, 34))(flagsObject, answer);
}

/* 0x445FE0 (thiscall, two arguments: the settler, the event; ret 8; virtual slot 14): the goal handler of the carrier. The
   event's type (1 to 27) selects the case through the original's jump tables (the byte table 0x4465C0, the dword table
   0x44658C); the other types take the default. Event fields: the objectId (+0x0C), the entity (+0x10) and the flags (+0x14).
   The EH frame of the original (the CRT scope 0x60F758) is not reproduced: the body constructs no object, so it has no cleanup
   to keep. The calls by address: 0x4466C0 (CarryOrRelease, own member), 0x49A790 (a call on the eco sector with 1 and the
   settler's id; not named). */
void game::roles::settlers::CCarrierRole::HandleEvent(game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    switch (ev->type) {
    case 1: {                                   /* 0x4462A2: the object of word +0x20 must be the event's object; its +0x48 is the target */
        if (static_cast<uint32_t>(targetId) != ev->objectId) {
            Release16(settler, -1);
            return;
        }
        game::simulation::ObjectBase *obj = CObjectList::Instance()[targetId];
        SetTarget(settler, ObjectField48(obj));
        game::roles::GoalTable::SendIndexed(settler, 0);
        return;
    }

    case 7:                                     /* 0x446020 (and 9): a type 7 event with word +0x20 waits; the others release */
    case 9:
        if (targetId != 0 && ev->type == 7) {
            settler->RegisterForLogicUpdate(1);
            return;
        }
        Release16(settler, static_cast<int>(ev->entity));
        return;

    case 10:                                    /* 0x44604C: word +0x14 or word +0x2E matches the event: the goal 0x98, else release */
        if (static_cast<uint32_t>(linkedObjectId) == ev->entity || static_cast<uint32_t>(word2E) == ev->flags) {
            game::roles::GoalTable::Send(settler, settler->Race(), 0x98);
            return;
        }
        Release16(settler, -1);
        return;

    case 11: {                                  /* 0x446095: the objects of the entity and the flags are waited for */
        game::simulation::ObjectBase *entityObject = CObjectList::Instance()[ev->entity];
        game::simulation::ObjectBase *flagsObject = CObjectList::Instance()[ev->flags];
        if (targetId == 0) {
            Release16(settler, -1);
            SlotTail(entityObject, flagsObject);
            return;
        }
        if (linkedObjectId == 0) {
            Release16(settler, -1);
            return;
        }
        const int foundTarget = ((int (CC_THISCALL *)(void *, unsigned, unsigned))VFUNC(flagsObject, 35))(
            flagsObject, static_cast<unsigned>(settler->kind), static_cast<unsigned>(settler->id));
        if (foundTarget == 0) {
            Release16(settler, -1);
            SlotTail(entityObject, flagsObject);
            return;
        }
        SetTarget(settler, foundTarget);
        game::roles::GoalTable::Send(settler, settler->Race(), 0x99);
        int answer = ((int (CC_THISCALL *)(void *, int))VFUNC(entityObject, 15))(entityObject, 1);
        ((void (CC_THISCALL *)(void *, int))VFUNC(flagsObject, 30))(flagsObject, answer);
        return;
    }

    case 20:                                    /* 0x44617B: byte +0x2D set: carry (CarryOrRelease), else release */
        if (byte2D == 0)
            Release16(settler, -1);
        else
            CarryOrRelease(settler, 1, 0);
        return;

    case 21:                                    /* 0x44619B: byte +0x2D and word +0x14 set: the goal 0x97, else release */
        if (byte2D == 0 || linkedObjectId == 0)
            Release16(settler, -1);
        else
            game::roles::GoalTable::Send(settler, settler->Race(), 0x97);
        return;

    case 22: {                                  /* 0x4461CD: byte +0x2D and word +0x20 match the event: carry, the role's slot 12, a task */
        if (static_cast<uint32_t>(byte2D) != ev->objectId || static_cast<uint32_t>(targetId) != ev->entity) {
            Release16(settler, -1);
            return;
        }
        const uint16_t target = targetId; /* read before the carry, which may change it */
        CarryOrRelease(settler, 1, 0);
        game::roles::ISettlerRole *role = RoleOf(settler);
        role->CallSetWord20(target);
        struct {
            void *vtable;
            uint32_t type;
            uint32_t subType;
            uint32_t objectId;
            uint32_t entity;
            uint32_t flags;
        } task = { CARRIER_TASK_VTABLE, 1, 0, static_cast<uint32_t>(target), 0, 0 };
        settler->CallPostEvent(&task);
        return;
    }

    case 23:                                    /* 0x4462DA: byte +0x2D, word +0x14 and word +0x20 match the event: the goal 0xF0 */
        if (static_cast<uint32_t>(byte2D) != ev->objectId || static_cast<uint32_t>(linkedObjectId) != ev->entity
            || static_cast<uint32_t>(targetId) != ev->flags) {
            Release16(settler, -1);
            return;
        }
        game::roles::GoalTable::Send(settler, settler->Race(), 0xF0);
        return;

    case 24: {                                  /* 0x446328: the goal of the object of the event, when its checks pass */
        game::simulation::ObjectBase *obj = CObjectList::Instance()[ev->objectId];
        uint8_t *goalEntry = game::roles::GoalTable::Entry(settler->Race(), settler->type);
        const int foundTarget = ((int (CC_THISCALL *)(void *, unsigned, unsigned))VFUNC(obj, 35))(
            obj, static_cast<unsigned>(settler->kind), static_cast<unsigned>(settler->id));
        if (foundTarget != 0 && obj->HasFlag(ObjectFlags::UnderConstruction | ObjectFlags::Bit25)) {
            SetTarget(settler, foundTarget);
            settler->AddFlag(ObjectFlags::SettlerTask);
            game::roles::GoalTable::Send(settler, settler->Race(), game::roles::GoalTable::Word(goalEntry, 0));
            ((void (CC_THISCALL *)(void *, unsigned))VFUNC(obj, 41))(obj, static_cast<unsigned>(settler->id));
            settler->RemoveFlag(ObjectFlags::Selected | ObjectFlags::SettlerGoal);
            NotifyCarrierManager(0x12, settler, targetId);
            return;
        }
        settler->AddFlag(ObjectFlags::SettlerGoal);
        game::roles::GoalTable::Send(settler, settler->Race(), settler->type);
        return;
    }

    case 25: {                                  /* 0x44642B: the entity's position is reported, the settler's goal and the cell checks */
        const uint32_t entity = ev->entity;
        const int lo = static_cast<int>(entity & 0xFFFFu);
        const int hi = static_cast<int>(entity) >> 16;
        game::simulation::CSettlers::Instance().Report(static_cast<unsigned>(settler->id), lo, hi);
        settler->Reregister();
        settler->RemoveFlag(ObjectFlags::Held);
        settler->AddFlag(ObjectFlags::Visible);
        game::roles::GoalTable::SendOwnGoal(settler);
        NotifyCarrierManager(0x15, settler, targetId);

        const unsigned cell = settler->CellIndex();
        const uint16_t tile = game::map::Landscape::Get().TileIds()[cell];
        const uint16_t eco = game::map::TileRecord::At(tile).EcoSector();
        if (eco != 0) {
            game::ecosector::CEcoSector *sector = game::ecosector::CEcoSectorManager::Instance().slots[eco];
            if (sector == nullptr)
                return;
            if (sector->owner == static_cast<uint8_t>(settler->Player()))
                sector->PushCounted(1, static_cast<unsigned>(settler->id));
        }

        const int entityCellIndex = hi * static_cast<int>(game::map::Landscape::Get().Size()) + lo;
        const uint16_t entityTile = game::map::Landscape::Get().TileIds()[entityCellIndex];
        if (game::map::TileRecord::At(entityTile).OwningPlayer() != settler->Player()) {
            game::roles::ISettlerRole *role = RoleOf(settler);
            ((void (CC_THISCALL *)(void *, game::simulation::ObjectBase *, int))VFUNC(role, 16))(role, settler, -1);
        }
        return;
    }

    case 26:                                    /* 0x44623D: byte +0x2D and the words +0x20, +0x14, +0x30 and +0x32 set: the target, goal 3 */
        if (byte2D == 0 || targetId == 0 || linkedObjectId == 0 || firstTargetId == 0 || secondTargetId == 0) {
            Release16(settler, -1);
            return;
        }
        SetTarget(settler, ObjectField48(CObjectList::Instance()[targetId]));
        game::roles::GoalTable::SendIndexed(settler, 3);
        return;

    case 27:                                    /* 0x44651D: the goal 0xEF without an object id, 0xEE with one */
        game::roles::GoalTable::Send(settler, settler->Race(), ev->objectId == 0 ? 0xEF : 0xEE);
        return;

    default:                                    /* 0x446561: types 2 to 6, 8, 12 to 19 and the others */
        RegisterUnlessFlagged(settler);
        return;
    }
}

CC_THISCALL void S4R_CCarrierRole_HandleEvent(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler, game::roles::RoleEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CCarrierRole_Release16(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler, int releaseSector)
{
    self->Release16(settler, releaseSector);
}

CC_THISCALL void S4R_CCarrierRole_CarryOrRelease(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler, int sendGoal, int addToSector)
{
    self->CarryOrRelease(settler, sendGoal, addToSector);
    S4R_NO_TAIL_JUMP();
}

game::roles::settlers::CCarrierRole *CC_THISCALL S4R_CCarrierRole_Construct(game::roles::settlers::CCarrierRole *self)
{
    return self->Construct();
}

game::roles::settlers::CCarrierRole *CC_THISCALL S4R_CCarrierRole_ConstructForLoad(game::roles::settlers::CCarrierRole *self, void *stream)
{
    game::roles::settlers::CCarrierRole *result = self->ConstructForLoad(*(msvc6::IStream *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}

/* 0x445140 (thiscall, no arguments; ret 0): virtual slot 18, returns 1 */
int32_t game::roles::settlers::CCarrierRole::ReturnOne()
{
    return 1;
}

int32_t CC_THISCALL S4R_CCarrierRole_ReturnOne(game::roles::settlers::CCarrierRole *self)
{
    const int32_t result = self->ReturnOne();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x445150 (thiscall, no arguments; ret 0): virtual slot 0, returns the global at 0x6294BC */
int32_t game::roles::settlers::CCarrierRole::ReturnGlobal()
{
    return game::roles::settlers::CCarrierRole::GlobalReturned();
}

int32_t CC_THISCALL S4R_CCarrierRole_ReturnGlobal(game::roles::settlers::CCarrierRole *self)
{
    const int32_t result = self->ReturnGlobal();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4466B0 (thiscall, no arguments; ret 0; virtual slot 28): the byte at +0x2D, the role's flag */
uint8_t game::roles::settlers::CCarrierRole::ReturnByte2D()
{
    return byte2D;
}

int32_t CC_THISCALL S4R_CCarrierRole_ReturnByte2D(game::roles::settlers::CCarrierRole *self)
{
    const int32_t result = self->ReturnByte2D();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x4466A0 (thiscall, one argument: the value; ret 4; virtual slot 29): stores the low byte at +0x2D, returns true */
uint8_t game::roles::settlers::CCarrierRole::SetByte2D(uint8_t value)
{
    byte2D = value;
    return 1;
}

int32_t CC_THISCALL S4R_CCarrierRole_SetByte2D(game::roles::settlers::CCarrierRole *self, int32_t value)
{
    const int32_t result = self->SetByte2D(static_cast<uint8_t>(value));
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x445440 (virtual slot 3; thiscall, one argument; ret 4): the cdecl registration of CWalking (0x526010) */
void game::roles::settlers::CCarrierRole::ReregisterWalker(void *walker)
{
    reinterpret_cast<game::movement::CWalking *>(walker)->Reregister(); /* 0x526010 */
}

void CC_THISCALL S4R_CCarrierRole_ReregisterWalker(game::roles::settlers::CCarrierRole *self, void *walker)
{
    self->ReregisterWalker(walker);
    S4R_NO_TAIL_JUMP();
}

/* 0x446730 (thiscall, one argument: the value; ret 4; not virtual): the carrier's settler id (word +0x12) names an object of the
   CObjectList; when that object is of kind 1 (its kind byte +0xA), ISettlerRole::SetTarget gets it with the value.
   The original reads the table without an id check (the word is 16 bit, the table holds 0x10000 ids). */
void game::roles::settlers::CCarrierRole::SetSettlerTarget(int value)
{
    game::simulation::ObjectBase *settler = game::simulation::CObjectList::Instance()[settlerId];
    if (settler == nullptr || settler->kind != game::simulation::ObjectKind::Settler) {
        return;
    }
    SetTarget(settler, value);
}

void CC_THISCALL S4R_CCarrierRole_SetSettlerTarget(game::roles::settlers::CCarrierRole *self, int value)
{
    self->SetSettlerTarget(value);
    S4R_NO_TAIL_JUMP();
}

/* walker type of the carrier (the first argument of 0x5257F0) */
#define CARRIER_WALKER_TYPE 1

/* 0x4454E0 (thiscall, one argument: the settler; ret 4). The this pointer is not read. */
void *game::roles::settlers::CCarrierRole::MakeWalker(game::simulation::ObjectBase *settler)
{
    unsigned player = settler->Player();
    void *walker = S4R_CWalking_Create(CARRIER_WALKER_TYPE, (int)player);
    static_cast<game::movement::CWalking *>(walker)->SetPosition(-1, 0); /* slot 2 (0x523A20), a direct call */
    return walker;
}

CC_THISCALL void *S4R_CCarrierRole_MakeWalker(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    void *walker = self->MakeWalker(settler);
    S4R_NO_TAIL_JUMP();
    return walker;
}

game::roles::settlers::CCarrierRole *CC_THISCALL S4R_CCarrierRole_DeletingDestructor(game::roles::settlers::CCarrierRole *self, uint32_t flags)
{
    game::roles::settlers::CCarrierRole *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();   /* keeps the ret 4 of this function */
    return result;
}

void CC_THISCALL S4R_CCarrierRole_Assign(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->Assign(settler);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CCarrierRole_RandomGoal(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->RandomGoal(settler);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CCarrierRole_AdvanceFrame(game::roles::settlers::CCarrierRole *self, game::simulation::ObjectBase *settler)
{
    self->AdvanceFrame(settler);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CCarrierRole_SetWordByIndex(game::roles::settlers::CCarrierRole *self, uint32_t index, uint32_t value)
{
    self->SetWordByIndex(index, value);
    S4R_NO_TAIL_JUMP();
}

int32_t CC_THISCALL S4R_CCarrierRole_GetWordByIndex(game::roles::settlers::CCarrierRole *self, uint32_t index)
{
    const int32_t result = self->GetWordByIndex(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CCarrierRole_Dump(game::roles::settlers::CCarrierRole *self, void *stream)
{
    self->Dump(*(msvc6::OStream *)stream);
    S4R_NO_TAIL_JUMP();
}
