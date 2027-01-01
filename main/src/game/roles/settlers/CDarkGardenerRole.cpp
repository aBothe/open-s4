/* CDarkGardenerRole.cpp - CDarkGardenerRole (CDarkGardenerRole.hpp): 0x446FD0 (QueueStep, slot 9), 0x446BA0 (ResetQueue,
   slot 3), 0x446C00 (Start, slot 11), 0x446C50 (NewTask, slot 5), 0x446880 (TypeId, slot 18) */
#include "game/CDarkTribe.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/roles/SettlerRoleId.hpp"
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/net/CNetGame.hpp"
#include "util/Traces.hpp"
#include "game/GoalFinder.hpp"
#include "game/EntityConstants.hpp"
#include "game/roles/settlers/CDarkGardenerRole.hpp"
#include "game/roles/ISettlerRole.hpp"
#include "game/roles/RoleConstants.hpp"
#include "game/objects/ObjectBase.hpp"
#include "game/movement/CWalking.hpp"
#include "game/tasks/EntityTaskList.hpp"
#include "game/tasks/CEntityEvent.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/HexDistance.hpp"
#include "game/map/MapPosition.hpp"
#include "game/roles/GoalTable.hpp"
#include "game/map/TileRecord.hpp"
#include "game/CGameType.hpp"
#include "game/EntityAction.hpp"
#include "game/objects/ObjectFlags.hpp"
#include "game/simulation/CObjectList.hpp"
#include "io/stream/TextReader.hpp"
#include "io/stream/TextWriter.hpp"
#include "UnwindGuard.hpp"
#include "game/simulation/CDecoObjects.hpp"

using game::simulation::ObjectFlags;


/* the settler's fields the functions use (the settler object is larger than ObjectBase) */

/* original functions still called (their stack cleanup as in the disassembly) */

namespace game {
namespace roles {
namespace settlers {

/* 0x446FD0 (thiscall, one argument: the settler; ret 4). The queue step: the current node moves to its next node; at the
   end of the list the node becomes the last one's next (or 0 without a list), then the logic step runs in both cases. */
void CDarkGardenerRole::QueueStep(game::simulation::ObjectBase *settler)
{

    game::simulation::MovingEntity &mover = MovingOf(settler);
    game::tasks::EntityTaskNode *next = mover.task->next;
    mover.task = next;

    game::tasks::EntityTaskList *queue = mover.taskList;
    game::tasks::EntityTaskNode *tail = queue->sentinel; /* the list sentinel */
    if (next == tail) {
        /* bug of the original kept: the queue pointer is dereferenced above (queue->sentinel), so the null test below can never
           be false: a settler without a queue crashes in the read of queue->sentinel */
        if (queue != nullptr)
            mover.task = tail->next;
        else
            mover.task = nullptr;
    }
    LogicStep(settler);
}

/* 0x446BA0 (thiscall, one argument: the settler; ret 4). Starts the settler's queue at this role's struct and skips the
   entries counted by the role's byte +0x0C. */
void CDarkGardenerRole::ResetQueue(game::simulation::ObjectBase *settler)
{
    settler->Reregister();

    if (fields.queueCount != 0) {
        static_cast<game::simulation::MovingEntity *>(settler)->word48 = 0xFFFF;
        MovingOf(settler).taskList = reinterpret_cast<game::tasks::EntityTaskList *>(
            &byte2C);
    }

    game::tasks::EntityTaskList *ref = MovingOf(settler).taskList;
    if (ref != nullptr) {
        MovingOf(settler).task = ref->sentinel->next;
    } else {
        MovingOf(settler).task = nullptr;
    }

    uint8_t *skip = &queueSkipCount;
    while (*skip != 0) {
        MovingOf(settler).task = MovingOf(settler).task->next;
        *skip = static_cast<uint8_t>(*skip - 1);
    }
}

/* 0x446C00 (thiscall, one argument: the settler; ret 4). Virtual slot 11. The job reset comes first here (unlike the
   gardener's Start), then the settler's flags, the role's cell marks and counters, the target word and the settler id. */
void CDarkGardenerRole::Start(game::simulation::ObjectBase *settler)
{
    settler->Reregister();
    settler->AddFlag(ObjectFlags::SettlerGoal | ObjectFlags::Bit16 | ObjectFlags::Bit17);

    fields.targetX = -1;
    fields.targetY = -1;
    fields.spiralOriginX = 0;
    fields.spiralOriginY = 0;
    fields.roundCount = 0;
    fields.spiralBase = 0;
    taskObjectId = 0;
    settlerId = settler->id;
}

/* 0x446C50 (thiscall, one argument: the settler; ret 4). Virtual slot 5: the same as CGardenerRole::NewTask. */
void *CDarkGardenerRole::NewTask(game::simulation::ObjectBase *settler)
{
    int kind = static_cast<int>(settler->Player());
    game::movement::CWalking *task = S4R_CWalking_Create(0, kind);
    task->CallSetPosition(-1, 0);
    return task;
}

/* 0x446880 (thiscall, no arguments; ret 0). Virtual slot 18: the role id. */
int CDarkGardenerRole::TypeId()
{
    return static_cast<int>(game::roles::SettlerRoleId::DARK_GARDENER);
}

/* 0x446C80 (thiscall, one argument: the settler; ret 4). Virtual slot 7: the state switch. The manager at 0x64F0C0 gets
   slot 3 with (x, y, 0) of the settler's position in every path that reaches it; 0x40E730 and 0x40E8D0 are the cell calls
   of the deco manager 0x682A38 (both ret 0x14, five arguments; the sixth push of the original is the saved ebp). */
void CDarkGardenerRole::StateSwitch(game::simulation::ObjectBase *settler)
{
    if (state == 6) {
        MovingOf(settler).stepRemaining = 0;
        BaseStep(settler);
        return;
    }
    if (state == 0x1F) {
        ReleaseStep(settler);
        return;
    }
    if (state != 0x10) {
        /* the log line of the unknown state (cdecl: the format, then the state) */
        S4R_Trace("DarkGardenerRole.cpp: Wrong Task %d for logic update", static_cast<int>(state));
        return;
    }

    bool hit = false;
    if (fields.targetX != -1) {
        hit = game::simulation::CDecoObjects::Instance().TestKindCells(fields.targetX, fields.targetY, 0xD8, 0u, 0u);
        if (hit) {
            /* 0x40E8D0: S4R_CDecoObjects_MarkCell (thiscall on CDecoObjects; x, y, value, a4, a5) */
            S4R_CDecoObjects_MarkCell(&game::simulation::CDecoObjects::Instance(), fields.targetX, fields.targetY, 0xD8, 1, 1);
        }
    }

    game::GoalFinder::Current()->CallSlot3(settler->pos.X(), settler->pos.Y(), 0);
    if (hit) {
        fields.targetX = -1;
        fields.targetY = -1;
    }
    ReleaseStep(settler);
}

}
}
}

uint8_t CC_THISCALL S4R_CDarkGardenerRole_FindTargetCell(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    const uint8_t result = self->FindTargetCell(settler) ? 1 : 0;
    S4R_NO_TAIL_JUMP();
    return result;
}

CC_THISCALL void S4R_CDarkGardenerRole_QueueStep(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->QueueStep(settler);
    S4R_NO_TAIL_JUMP(); /* no tail jump: the thunk must end in its own ret N (checkrets) */
}

CC_THISCALL void S4R_CDarkGardenerRole_ResetQueue(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->ResetQueue(settler);
}

CC_THISCALL void S4R_CDarkGardenerRole_Start(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->Start(settler);
}

CC_THISCALL void *S4R_CDarkGardenerRole_NewTask(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    return self->NewTask(settler);
}

CC_THISCALL int S4R_CDarkGardenerRole_TypeId(game::roles::settlers::CDarkGardenerRole *self)
{
    return self->TypeId();
}

/* the six neighbour steps (dx, dy) of the logic step's search: the original's table at 0x66E6F0 (read at the byte before and at each
   4-byte entry) in the order of its loop */
static const int8_t kGardenerNeighbour[6][2] = {{1, 0}, {1, 1}, {0, 1}, {-1, 0}, {-1, -1}, {0, -1}};

/* 0x446D80 (thiscall, one argument: the settler; ret 4; virtual slot 10): the logic step. The settler's cursor is set from its
   task record (0x459020). The state byte +4 (7, 16, 17 and 31 are handled, the others log "TakeJob unknown task"):
   7 walks the settler by the task's step (the target advances by stepX and stepY) and makes the role's state 6; 16 looks for a
   free neighbour cell of the target (the six neighbours of the table at 0x66E6F0) and turns the settler to it; 17 registers a
   random delay of 1 to 16; 31 counts the job steps and releases (the counter at +0x48 above 0x38 runs 0x447160). */
void game::roles::settlers::CDarkGardenerRole::LogicUpdate(game::simulation::ObjectBase *settler)
{
    ISettlerRole::SetCursor(settler, MovingOf(settler).task->record);

    switch ((int)(int8_t)state) {
    case 7: {                                                     /* 0x446ED2 */
        MovingOf(settler).frame = 1;
        if (stepX > 0 || stepY > 0)
            SetTargetPos(settler, stepX, stepY);
        uint32_t delta = (static_cast<uint32_t>(static_cast<int32_t>(stepY)) << 16)
                       + static_cast<uint32_t>(static_cast<int32_t>(stepX));
        targetPos = targetPos.Plus(delta);
        WalkSettler(settler, static_cast<int>(targetPos), 0);
        state = 6;
        MovingOf(settler).action = game::EntityAction::Walk;
        BaseStep(settler);
        return;
    }

    case 16: {                                                    /* 0x446DEC */
        ClearTargetCell();
        bool found = false;
        int tx = 0;
        int ty = 0;
        for (int i = 0; i < 6 && !found; ++i) {
            int x = settler->pos.X() + kGardenerNeighbour[i][0];
            int y = settler->pos.Y() + kGardenerNeighbour[i][1];
            /* the cell probe ProbeCell (0x447190) and the cell test TestKindCells (0x40E730, on the deco manager 0x682A38) */
            if (ProbeCell(x, y, false) &&
                game::simulation::CDecoObjects::Instance().TestKindCells(x, y, 0xD8, 0u, 0u)) {
                found = true;
                tx = x;
                ty = y;
            }
        }
        if (!found) {
            settler->RegisterForLogicUpdate(1);
            return;
        }
        fields.targetY = ty;
        fields.targetX = tx;
        uint32_t spos = static_cast<uint32_t>(static_cast<int>(settler->pos));
        uint32_t target = (static_cast<uint32_t>(ty) << 16) + static_cast<uint32_t>(tx);
        int sx = static_cast<int>(spos & 0xFFFFu);
        int sy = static_cast<int>(static_cast<int32_t>(spos) >> 16);
        int dx = static_cast<int>(target & 0xFFFFu) - sx;
        int dy = static_cast<int>(static_cast<int32_t>(target) >> 16) - sy;
        MovingOf(settler).heading = game::map::HexDirection(dx, dy);
        MovingOf(settler).action = game::EntityAction::InPlace;
        settler->RegisterForLogicUpdate((int)duration);
        return;
    }

    case 17:                                                      /* 0x446DB6: a random delay of 1 to 16 */
        MovingOf(settler).action = game::EntityAction::None;
        settler->RegisterForLogicUpdate((int)(game::CGameType::Running().random.Next() & 0xF) + 1);
        return;

    case 31: {                                                    /* 0x446F3B */
        if (FindTargetCell(settler)) {
            settler->RegisterForLogicUpdate(1);
            return;
        }
        fields.spiralBase += 0x40;
        int count = fields.roundCount + 1;
        fields.roundCount = count;
        if (count > 0x38) {
            game::roles::GoalTable::SendOwnGoal(settler);
            return;
        }
        MovingOf(settler).frame = 0;
        ReleaseStep(settler);
        return;
    }

    default:
        S4R_Trace("DarkGardenerRole - TakeJob unknown task");
        return;
    }
}

/* 0x447020 (thiscall, two arguments: the settler, the event; ret 8; virtual slot 14): the goal handler. Event 0xD: the event's
   data go to the role's slot 32 (with the role's byte +0x2C). Event 0x11: the target cell mark is cleared; with type 0xD and
   data0 without the bits 0 and 1 the target is set (data1 as the position; bit 2 gives word 0xF1, else 0xA0 and the target
   words are set), and GoalTable::Send goes with the settler's race index. Other events: unless the settler has EventHandled,
   they are logged and the settler is registered for one step. */
void game::roles::settlers::CDarkGardenerRole::HandleEvent(game::simulation::ObjectBase *settler, game::tasks::CEntityEvent *ev)
{
    if (ev->event == 0xD) {                                       /* 0x447126 */
        S4R_Trace("CDarkGardenerRole - NewDestinationEx called from ConvertEventIntoGoal-GO_TO_POS");
        CallStartWalkTasks(settler, reinterpret_cast<game::tasks::EntityTaskList *>(&byte2C),
                           static_cast<unsigned>(ev->data1), static_cast<unsigned>(ev->data2), static_cast<unsigned>(ev->data0));
        return;
    }

    if (ev->event == 0x11) {                                      /* 0x44706A */
        if (fields.targetX != -1)        /* here the two -1 stores are skipped too */
            ClearTargetCell();
        if (ev->type != 0xD)
            return;
        int data0 = ev->data0;
        int data1 = ev->data1;
        if ((data0 & 3) != 0) {                                   /* 0x447112: queue and patrol flags are not handled */
            S4R_Trace("CGardenerRole - Either COMMAND_FLAG_QUEUE or COMMAND_FLAG_PATROUILLE got...!");
            return;
        }
        uint16_t word;
        if ((data0 & 4) != 0) {                                   /* 0x4470AD */
            SetTarget(settler, data1);
            word = 0xF1;
        } else {                                                  /* 0x4470C3 */
            SetTarget(settler, data1);
            fields.spiralOriginX = data1 & 0xFFFF;
            fields.spiralOriginY = data1 >> 16;
            fields.spiralBase = 0;
            fields.roundCount = 0;
            word = 0xA0;
        }
        game::roles::GoalTable::Send(settler, settler->Race(), word);   /* 0x4470EF */
        return;
    }

    if (settler->HasFlag(game::simulation::ObjectFlags::EventHandled))   /* 0x447152 */
        return;
    S4R_Trace("ConvertEventIntoGoal DarkGardenerRole - unknown event %u", (unsigned)ev->event);
    settler->RegisterForLogicUpdate(1);
}

/* 0x447230 (thiscall, one argument: the settler; ret 4; returns a byte: 1 when a target cell was set, else 0). The search for the
   next target cell. The key is the sector (TileRecord::Sector) of the tile of the settler's own cell. The neighbour offsets at
   0x66E6EC + 4i (signed dx, dy), for i from spiralBase up to spiralBase + 0x40, give the candidate (X, Y) = the settler's cell + (dx, dy).
   A candidate counts when X and Y are below the map width (unsigned), its tile has the key sector, and the cell probe 0x447190
   (X, Y, 0) is nonzero. The count stops the loop after 32 candidates (the count is tested after each one). The candidate with
   the lowest metric wins (the first one on a tie is kept): M = (87 dyA)^2 + (50 (2 dxA - dyA))^2 + 4 ((87 dY)^2 + (50 (2 dX - dY))^2),
   with (dxA, dyA) the candidate's offset from the settler and (dX, dY) its offset from (spiralOriginX, spiralOriginY). When one won, the old
   target's cell loses bit 0x20 (when targetX is not -1), the winner's cell gets bit 0x20, targetY and targetX become the winner,
   roundCount and spiralBase become 0, and the target position is set (ISettlerRole::SetTargetPos, 0x459000). The original has no
   exception frame. The caller reads only al, so the upper bits of eax are not reproduced. */
bool game::roles::settlers::CDarkGardenerRole::FindTargetCell(game::simulation::ObjectBase *settler)
{
    game::map::Landscape land = game::map::Landscape::Get();
    const uint32_t width = static_cast<uint32_t>(land.Size());
    const uint32_t spos = static_cast<uint32_t>(static_cast<int>(settler->pos));
    const int32_t y0 = static_cast<int32_t>(spos) >> 16;
    const uint32_t x0 = spos & 0xFFFFu;
    const uint16_t key = game::map::TileRecord::At(land.TileIds()[static_cast<uint32_t>(y0) * width + x0]).Sector();

    const int32_t start = fields.spiralBase;
    const int32_t end = static_cast<int32_t>(static_cast<uint32_t>(start) + 0x40u);
    if (start >= end) {                       /* 0x447292: jge, reached only when start + 0x40 wraps */
        return false;
    }

    const int8_t *offsets = game::movement::WalkTables::Spiral();
    uint32_t bestMetric = 0xFFFFFFFFu;
    int32_t bestX = -1;
    int32_t bestY = -1;
    int32_t count = 0;
    for (int32_t i = start; i < end; ++i) {
        const int32_t X = static_cast<int32_t>(x0) + offsets[4 * i];
        const int32_t Y = y0 + offsets[4 * i + 1];
        if (static_cast<uint32_t>(Y) >= width || static_cast<uint32_t>(X) >= width) {
            continue;
        }
        const uint32_t cellIndex = static_cast<uint32_t>(Y) * width + static_cast<uint32_t>(X);
        if (game::map::TileRecord::At(land.TileIds()[cellIndex]).Sector() != key) {
            continue;
        }
        if (!ProbeCell(X, Y, false)) {
            continue;
        }

        count += 1;
        const int32_t dY = Y - fields.spiralOriginY;
        const int32_t dX = X - fields.spiralOriginX;
        const int32_t dyA = Y - y0;
        const int32_t dxA = X - static_cast<int32_t>(x0);
        const uint32_t t1 = 87u * static_cast<uint32_t>(dY);
        const uint32_t u = 50u * (2u * static_cast<uint32_t>(dX) - static_cast<uint32_t>(dY));
        const uint32_t t2 = 87u * static_cast<uint32_t>(dyA);
        const uint32_t v = 50u * (2u * static_cast<uint32_t>(dxA) - static_cast<uint32_t>(dyA));
        const uint32_t metric = t2 * t2 + 4u * (t1 * t1 + u * u) + v * v;
        if (metric < bestMetric) {
            bestMetric = metric;
            bestX = X;
            bestY = Y;
        }
        if (count > 0x1F) {
            break;
        }
    }

    if (bestX == -1) {
        return false;
    }

    const int32_t mapWidth = static_cast<int32_t>(width);
    if (fields.targetX != -1) {
        uint8_t *oldCell = land.CellFlags() + mapWidth * fields.targetY + fields.targetX;
        *oldCell &= 0xDF;
    }
    uint8_t *newCell = land.CellFlags() + mapWidth * bestY + bestX;
    *newCell |= 0x20;
    fields.targetY = bestY;
    fields.targetX = bestX;
    fields.spiralBase = 0;
    fields.roundCount = 0;
    SetTargetPos(settler, bestX, bestY);
    return true;
}

/* 0x447020 helper: the target cell mark (bit 5 of the cell's flags, at targetX and targetY) is cleared when set, then both
   words are -1 (the callers test them). */
void game::roles::settlers::CDarkGardenerRole::ClearTargetCell()
{
    if (fields.targetX != -1) {
        game::map::Landscape land = game::map::Landscape::Get();
        uint8_t *cell = land.CellFlags() + land.Size() * fields.targetY + fields.targetX;
        *cell &= 0xDF;
    }
    fields.targetX = -1;
    fields.targetY = -1;
}

CC_THISCALL void S4R_CDarkGardenerRole_StateSwitch(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->StateSwitch(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkGardenerRole_LogicUpdate(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler)
{
    self->LogicUpdate(settler);
    S4R_NO_TAIL_JUMP();
}

CC_THISCALL void S4R_CDarkGardenerRole_HandleEvent(game::roles::settlers::CDarkGardenerRole *self, game::simulation::ObjectBase *settler, game::tasks::CEntityEvent *ev)
{
    self->HandleEvent(settler, ev);
    S4R_NO_TAIL_JUMP();
}

/* 0x446890 (thiscall, no arguments; ret 0; virtual slot 0): the global at 0x006294DC */
int32_t game::roles::settlers::CDarkGardenerRole::ReturnGlobal6294DC()
{
    return game::roles::settlers::CDarkGardenerRole::GlobalReturned();
}

int32_t CC_THISCALL S4R_CDarkGardenerRole_ReturnGlobal6294DC(game::roles::settlers::CDarkGardenerRole *self)
{
    const int32_t result = self->ReturnGlobal6294DC();
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x447190 (stdcall-like: x, y, flag; ret 0xC; returns al; ecx is not read): the cell probe of the target search. The order of the
   original: the cell (x, y) must be inside the map (unsigned compares with 0x6829A8); its flag byte at 0x681CF0 + index: with flag 0
   the mask is 0x3F, with flag 1 the cell needs bit 0x20 and the mask is 0x1F; a set mask bit fails. The word of 0x681E08 must be 0
   unless flag is set; the tile word of 0x6829A4 must be 0; the result is (byte +1 of the 4-byte record of 0x6829A0) & 0xF0 != 0x20. */
bool game::roles::settlers::CDarkGardenerRole::ProbeCell(int x, int y, bool flag)
{
    const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
    if (!(static_cast<uint32_t>(x) < width && static_cast<uint32_t>(y) < width))
        return false;
    const uint32_t index = width * static_cast<uint32_t>(y) + static_cast<uint32_t>(x);
    const uint8_t cell = game::map::Landscape::Get().CellFlags()[index];

    uint8_t mask = 0x3F;
    if (flag) {
        if ((cell & 0x20) == 0)
            return false;
        mask = 0x1F;
    }
    if ((cell & mask) != 0)
        return false;
    if (game::map::Landscape::Get().CellWords()[index] != 0 && !flag)
        return false;
    if (game::map::Landscape::Get().ObjectStore()[index] != 0)
        return false;
    const uint8_t *records = game::map::Landscape::Get().Bytes();
    return (records[index * 4 + 1] & 0xF0) != 0x20;
}

/* 0x4467E0 (thiscall, no arguments; ret 0): the destructor body. The order of the original: the vtable 0x5C6A60; when targetX is not
   -1 the cell (targetX, targetY) loses bit 0x20; the queue (the list struct at +0x2C) nodes are erased one by one (0x447500, the
   node after the erased one is taken first); the sentinel (+0x30) is freed (0x5AFEF6, also when it is the only node), the
   sentinel and the count (+0x34) become 0; the vtable 0x5C67A8 (ISettlerRole) is stored last. The EH frame of the original is
   not reproduced (it has no catch block). */
void game::roles::settlers::CDarkGardenerRole::DestroyBody()
{
    if (fields.targetX != -1) {
        const uint32_t width = static_cast<uint32_t>(game::map::Landscape::Get().Size());
        uint8_t *cellFlags = game::map::Landscape::Get().CellFlags();
        cellFlags[width * static_cast<uint32_t>(fields.targetY) + static_cast<uint32_t>(fields.targetX)] &= 0xDF;
    }

    game::tasks::EntityTaskList *queue = reinterpret_cast<game::tasks::EntityTaskList *>(&byte2C);
    game::tasks::EntityTaskNode *sentinel = static_cast<game::tasks::EntityTaskNode *>(fields.queueList);
    game::tasks::EntityTaskNode *node = sentinel->next;
    while (node != sentinel) {
        game::tasks::EntityTaskNode *const current = node;
        node = current->next;
        queue->Erase(current);
    }
    CALL_OPERATOR_DELETE(fields.queueList);
    fields.queueList = nullptr;
    fields.queueCount = 0;
}

/* the factory case DARK_GARDENER of CreateRole: the base constructor and an empty task list at +0x2C */
game::roles::settlers::CDarkGardenerRole::CDarkGardenerRole(Created)
{
    ISettlerRole::Construct();
    byte2C = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(this) >> 0x18); /* the original's byte store */
    fields.queueList = InitListSentinel(game_new(0x20));
    fields.queueCount = 0;
}

/* 0x4468A0 (thiscall, one argument: the flags; ret 4; returns this): virtual slot 2, the scalar deleting destructor. Runs DestroyBody;
   the object is freed only with bit 0. */
game::roles::settlers::CDarkGardenerRole *game::roles::settlers::CDarkGardenerRole::ScalarDeleting(unsigned flags)
{
    this->CDarkGardenerRole::~CDarkGardenerRole();
    if ((flags & 1) != 0)
        CALL_OPERATOR_DELETE(this);
    return this;
}

CC_THISCALL game::roles::settlers::CDarkGardenerRole *S4R_CDarkGardenerRole_ScalarDeleting(game::roles::settlers::CDarkGardenerRole *self, unsigned flags)
{
    game::roles::settlers::CDarkGardenerRole *result = self->ScalarDeleting(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {

/* the tasks of a queue, as the dump walks them (0x446A10, 0x44B880): each node's record gets its slot 1 (the dump) with the
   stream, in list order; the head is the list's sentinel */
void DumpQueueTasks(game::tasks::EntityTaskNode *head, io::stream::TextWriter &stream)
{
    for (game::tasks::EntityTaskNode *node = head->next; node != head; node = node->next) {
        node->record.Write(stream);
    }
}

/* the dump's index value: the number of nodes before the task of the object with the id (its +0x5C, read once, and only when the
   queue has entries and the count is not 0) as a byte; it is written when it is below the count, else 0 */
int DumpTaskIndex(game::tasks::EntityTaskNode *head, unsigned count, uint16_t objectId)
{
    uint8_t index = 0;
    if (count != 0 && head->next != head) {
        game::simulation::ObjectBase *object = game::simulation::CObjectList::Instance()[objectId];
        game::tasks::EntityTaskNode *want = game::roles::ISettlerRole::MovingOf(object).task;
        game::tasks::EntityTaskNode *node = head->next;
        while (node != want) {
            node = node->next;
            index = static_cast<uint8_t>(index + 1);
            if (node == head)
                break;
        }
    }
    return static_cast<unsigned>(index) < count ? static_cast<int>(index) : 0;
}

}

/* 0x446A10 (thiscall, one argument: the stream; ret 4; virtual slot 1). The base dump runs first; then the fields, each as
   ' ' value ' ': 1 (unsigned), the queue count (+0x34, unsigned), the queue's tasks, the index (int), and the dwords +0x38,
   +0x3C, +0x40, +0x44, +0x48 and +0x4C (int). */
void game::roles::settlers::CDarkGardenerRole::Dump(io::stream::TextWriter &stream)
{
    game::roles::ISettlerRole::DumpBase(this, stream);
    stream << ' ' << 1u << ' ';
    const unsigned count = static_cast<unsigned>(fields.queueCount);
    stream << ' ' << count << ' ';
    game::tasks::EntityTaskNode *head = static_cast<game::tasks::EntityTaskNode *>(fields.queueList);
    DumpQueueTasks(head, stream);
    stream << ' ' << DumpTaskIndex(head, count, settlerId) << ' ';
    stream << ' ' << fields.spiralOriginX << ' ';
    stream << ' ' << fields.spiralOriginY << ' ';
    stream << ' ' << fields.targetX << ' ';
    stream << ' ' << fields.targetY << ' ';
    stream << ' ' << fields.roundCount << ' ';
    stream << ' ' << fields.spiralBase << ' ';
}

void CC_THISCALL S4R_CDarkGardenerRole_Dump(game::roles::settlers::CDarkGardenerRole *self, void *stream)
{
    self->Dump(*(io::stream::TextWriter *)stream);
    S4R_NO_TAIL_JUMP();
}

bool CC_STDCALL S4R_CDarkGardenerRole_ProbeCell(int x, int y, uint8_t flag)
{
    return game::roles::settlers::CDarkGardenerRole::ProbeCell(x, y, flag != 0);
}

/* 0x4468C0 (thiscall, one argument: the stream; ret 4; returns this): the stream constructor. The order of the original:
   1. ISettlerRole::Load (0x458710) first. The base guard (the vtable 0x5C67A8 of 0x444C30) is armed after it.
   2. The byte +0x2C (byte2C) is copied from the stream argument's stack slot, which no instruction writes: the low byte of the
      stream pointer (BUGS.md row 140; the same value as CGardenerRole::Load).
   3. The queue: the sentinel of 0x20 bytes (0x4474D0 with two null arguments), the count +0x34 = 0. The queue guard is armed
      here: its unwind action (state 1 of the original, 0x413DE0) erases the nodes and frees the sentinel, as DestroyBody does.
   4. The vtable 0x5C6A60.
   5. The version (unsigned) must be 1, else the settler exception (ThrowSettlerLoadError).
   6. The count (unsigned): for each entry, ReadEntityObject (0x4088D0 and the cast 0x5B03B0) and PushBack (0x447470).
   7. queueSkipCount (the byte +0x0C, a 16-bit value: its low byte).
   8. The ints +0x38, +0x3C, +0x40, +0x44, +0x48 and +0x4C.
   The EH frame of the original is partly reproduced (the two guards above). */
game::roles::settlers::CDarkGardenerRole *game::roles::settlers::CDarkGardenerRole::ConstructForLoad(io::stream::TextReader &stream)
{
    ISettlerRole::Load(stream);
    byte2C = (uint8_t)(uintptr_t)&stream; /* bug of the original kept: the stale stream slot (BUGS.md row 140) */

    game::tasks::EntityTaskList *queue = reinterpret_cast<game::tasks::EntityTaskList *>(&byte2C);
    fields.queueList = InitListSentinel(game_new(0x20));
    fields.queueCount = 0;
    msvc6::UnwindGuard onQueue([this] {
        game::tasks::EntityTaskList *const list = reinterpret_cast<game::tasks::EntityTaskList *>(&byte2C);
        game::tasks::EntityTaskNode *const sentinel = static_cast<game::tasks::EntityTaskNode *>(fields.queueList);
        game::tasks::EntityTaskNode *node = sentinel->next;
        while (node != sentinel) {
            game::tasks::EntityTaskNode *const current = node;
            node = current->next;
            list->Erase(current);
        }
        CALL_OPERATOR_DELETE(fields.queueList);
        fields.queueList = nullptr;
        fields.queueCount = 0;
    });

    unsigned version = 0;
    stream >> &version;
    if (version != 1)
        game::roles::ThrowSettlerLoadError();

    unsigned count = 0;
    stream >> &count;
    for (unsigned i = 0; i < count; ++i) {
        game::tasks::CEntityTask *entity = game::roles::ReadEntityObject(stream);
        queue->PushBack(entity);
    }

    queueSkipCount = game::roles::ReadByteField(stream);
    stream >> &fields.spiralOriginX;
    stream >> &fields.spiralOriginY;
    stream >> &fields.targetX;
    stream >> &fields.targetY;
    stream >> &fields.roundCount;
    stream >> &fields.spiralBase;

    onQueue.Dismiss();
    return this;
}

void CC_THISCALL S4R_CDarkGardenerRole_DestroyBody(game::roles::settlers::CDarkGardenerRole *self)
{
    self->DestroyBody();
}

/* 0x4468C0 (thiscall, one argument: the stream; ret 4; returns this): thunk to CDarkGardenerRole::ConstructForLoad */
game::roles::settlers::CDarkGardenerRole *CC_THISCALL S4R_CDarkGardenerRole_ConstructForLoad(game::roles::settlers::CDarkGardenerRole *self, void *stream)
{
    game::roles::settlers::CDarkGardenerRole *result = (::new (self) game::roles::settlers::CDarkGardenerRole)->ConstructForLoad(*(io::stream::TextReader *)stream);
    S4R_NO_TAIL_JUMP(); /* keeps the ret 4 of this function */
    return result;
}
