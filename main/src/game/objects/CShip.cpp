/**
 * @file CShip.cpp
 * @brief CShip: the shared ship step (0x467600).
 *
 * Calls the helpers 0x470E50 (when one of the two flags is set) and 0x46A020, both at their original addresses (not rebuilt).
 * Then, by the byte at +0x65 of the ship: a non-zero byte calls virtual slot 46 (the byte at +0xB8 of the vtable); a zero
 * byte draws the ship's sprite through the graphics object (rebuilt GfxGetImage30, the type data of the ship at +0x60 gives the
 * job and the second job) and sets the globals. The type data is read without a null check, as in the original.
 */
#include "game/objects/CShip.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CGameClock.hpp"
#include "game/objects/DrawRecord.hpp"
#include "resources/CGfxManager.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/persistence/EntityLoad.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/movement/ship/CShipSearch.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/movement/CWalking.hpp"
#include "CInputProcessor.hpp"
#include "game/movement/WalkTables.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/movement/WalkRegistry.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CTextMsgHandler.hpp"
#include "game/objects/DrawRecord.hpp"
#include "game/CPlayerManager.hpp"
#include "game/map/Landscape.hpp"

using game::tasks::EntityTaskType;
using game::simulation::ObjectFlags;
using game::tasks::CEntityEvent;
using game::tasks::CEntityTask;

namespace game::simulation {

/* the two flags of the step (bytes): either one runs the helper 0x470E50 (their names are not known) */
/* the globals that the step sets */
/* the fields of the ship */
#define SHIP_VSLOT_SPRITE         46            /* virtual slot of the speed branch (vtable +0xB8) */

/* the base destructor is CVehicle::DestroyBase (0x469250, S4R_CVehicle_DestroyBase) */
/* the ship's vtable (CShip) and the one int of the save at +0xA4 */

void CShip::DestroyShip() noexcept(false)
{
    DestroyBase(); /* 0x469250 */
}

/* 0x467510: the load constructor (see CShip.hpp). The vtable is stored after the base load, as the original does. */
CShip::CShip(io::stream::TextReader &stream) : CVehicle(stream)
{
    unsigned version = 0;
    stream >> (&version);
    if (version != 1)
        game::persistence::ThrowInvalidEntityVersion();
    stream >> (reinterpret_cast<int *>(&timerA4));
}

/* 0x4675A0: the save side (see CShip.hpp). The base writer is called at its original address (a CVehicle function). */
void CShip::Write(io::stream::TextWriter &stream)
{
    S4R_CVehicle_Write(this, &stream); /* 0x469610 */
    /* each value is ' ' value ' ': two spaces between the 1 and the int, as the original writes them */
    stream << ' ' << 1u << ' ' << ' ' << static_cast<int>(timerA4) << ' ';
}

game::simulation::DrawRecord *CShip::StepAndDraw()
{
    BeginDraw();

    DrawRecord &record = DrawRecord::Instance();
    if (turnDistance != 0) {
        VirtualDrawSprite();
    } else {
        const game::RaceKind race = Race();
        const uint32_t typeJob18 = typeData->job18;
        const uint32_t typeJob1C = typeData->job1C;
        const int32_t direction = static_cast<int8_t>(heading);
        resources::CGfxManager *gfx = resources::CGfxManager::Current();
        uintptr_t *out = reinterpret_cast<uintptr_t *>(&record);

        if (flags64 & 8) {
            /* the second path: the job is the type's +0x1C when the word at +0x26 equals the type's +0x18 */
            const uint32_t job = (gfxJob == typeJob18) ? typeJob1C : gfxJob;
            S4R_GfxGetImage30(gfx, out, static_cast<unsigned>(race), job, direction, 0, 0, 0);
        } else {
            S4R_GfxGetImage30(gfx, out, static_cast<unsigned>(race), typeJob1C, direction, 0, typeJob18, frame);
        }
    }

    StoreMoverRecord(record, 2);
    MarkSelection(record, game::simulation::SelectionMark::Ship, game::simulation::SelectionMark::ShipAuxiliary);
    record.frame = 0;
    if (!HasFlag(ObjectFlags::Bit25))
        StoreProgress(record);
    return &record;
}

}

/* 0x467400 (thiscall, seven stack arguments; ret 0x1C; returns this): Construct, the ship constructor (see CShip.hpp). The original's
   EH frame is left out. The packed position is read after the base call, and again after the CWalking registration. */
game::simulation::CShip::CShip(int32_t x, int32_t y, uint32_t player, uint32_t id, uint32_t type, int32_t heading,
                               uint32_t finished)
    : CVehicle(x, y, player, id, type, heading, finished)
{
    timerA4 = 0;
    RegisterCellAndSetId(static_cast<uint32_t>(static_cast<int>(pos)));
    if ((finished & 0xFFu) == 0) {
        S4R_CWalking_Reregister(reinterpret_cast<game::movement::CWalking *>(this)); /* the CWalking registration, cdecl: this */
        const uint32_t packed = static_cast<uint32_t>(static_cast<int>(pos));
        /* QueueWalkTasks (0x46A520, thiscall, three arguments: the low word, the signed high word, 0) */
        QueueWalkTasks(packed & 0xFFFFu, static_cast<uint32_t>(static_cast<int32_t>(packed) >> 16), 0u);
        ApplyCurrentRecord();
    }
}

/* 0x4677B0 (see CShip.hpp): the record at the index byte +0x6C (1-based, in the 24-byte table whose first entry is at +0x8C)
   goes to ApplyRecord; then, by the kind byte +0x67 (6..36), the record is walked to its position or the flag is cleared. */
void game::simulation::CShip::ApplyCurrentRecord()
{
    CEntityTask *first = tasks.first;
    CEntityTask *rec = nullptr;
    if (taskCursor != 0) {
        rec = first + taskCursor - 1;
    }
    ApplyRecord(rec);
    if (rec == nullptr) {
        /* no record: only the virtual slot 36 of this runs (0x46787D) */
        VirtualStepWalk();
        return;
    }

    /* the switch on the kind byte minus 6 (0x467801..0x467889); kinds outside 6..36 take the default */
    static const uint8_t kKindCase[31] = {0, 0, 1, 4, 4, 4, 4, 4, 4, 4, 4, 2, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 3};
    const uint32_t index = static_cast<uint32_t>(currentTask) - 6u;
    const uint8_t kase = index <= 0x1E ? kKindCase[index] : 4;
    switch (kase) {
    case 1: {
        /* 0x467801 (kind 8): when a word of the record's position is negative, the position of this (low word x, high word
           y) goes into the record, then the walk below */
        int16_t &wx = *reinterpret_cast<int16_t *>(&rec->x);
        int16_t &wy = *reinterpret_cast<int16_t *>(&rec->y);
        if (wx < 0 || wy < 0) {
            const int32_t p = static_cast<uint32_t>(static_cast<int>(pos));
            wx = static_cast<int16_t>(p & 0xFFFF);
            wy = static_cast<int16_t>(p >> 16);
        }
        [[fallthrough]];
    }
    case 0: {
        /* 0x467829 (kinds 6 and 7, and the fall-through of kind 8): the kind byte from the type's +0x24, the walker's slot 2
           is given the packed position (y << 16) + x and flags 0, then slot 36 */
        const int16_t wx = *reinterpret_cast<int16_t *>(&rec->x);
        const int16_t wy = *reinterpret_cast<int16_t *>(&rec->y);
        const int32_t pos = (static_cast<int32_t>(wy) << 16) + static_cast<int32_t>(wx);
        currentTask = typeData->taskAfterWalk;
        game::movement::CWalking *w = walker;
        w->CallSetPosition(pos, 0);
        VirtualStepWalk();
        return;
    }
    case 2:
        /* 0x46787D (kind 17): only slot 36 */
        VirtualStepWalk();
        return;
    case 3: {
        /* 0x467857 (kind 36): clears the flag 0x100 of field14, then 0x46C350 with the id, its object at 0x731EF8 (the address) */
        this->RemoveFlag(ObjectFlags::Visible);
        S4R_CInputProcessor_RemoveAndKill46C350(static_cast<unsigned>(id));
        return;
    }
    default:
        /* 0x467874: the record is applied as none, then slot 36 */
        ApplyRecord(nullptr);
        VirtualStepWalk();
        return;
    }
}

void CC_THISCALL S4R_CShip_ApplyCurrentRecord(game::simulation::CShip *self)
{
    self->ApplyCurrentRecord();
    S4R_NO_TAIL_JUMP();
}

game::simulation::CShip *CC_THISCALL S4R_CShip_Construct(game::simulation::CShip *self, int32_t x, int32_t y, uint32_t player, uint32_t id,
                                                         uint32_t type, int32_t heading, uint32_t finished)
{
    new (self) game::simulation::CShip(x, y, player, id, type, heading, finished);
    S4R_NO_TAIL_JUMP();
    return self;
}

CC_THISCALL game::simulation::DrawRecord *S4R_CShip_StepAndDraw(game::simulation::CShip *self)
{
    game::simulation::DrawRecord *record = self->StepAndDraw();
    S4R_NO_TAIL_JUMP();
    return record;
}

game::simulation::CShip *CC_THISCALL S4R_CShip_ConstructForLoad(game::simulation::CShip *self, io::stream::TextReader *stream)
{
    new (self) game::simulation::CShip(*stream);
    S4R_NO_TAIL_JUMP();
    return self;
}

void CC_THISCALL S4R_CShip_Write(game::simulation::CShip *self, io::stream::TextWriter *stream)
{
    self->Write(*stream);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CShip_Dtor(game::simulation::CShip *self)
{
    self->DestroyShip();
    S4R_NO_TAIL_JUMP();
}

game::simulation::CShip *CC_THISCALL S4R_CShip_DeletingDtor(game::simulation::CShip *self, int flags)
{
    self->DestroyShip();
    if (flags & 1) {
        operator delete(self);
    }
    return self;
}

/* 0x467730 (thiscall, no arguments; ret 0; CShip vtable slot 36). The clock is the dword at +0x20 of the object at 0xA32A04.
   When the timer (the int at +0xA4) plus 20 is below the clock (unsigned), the vehicle's FindNearbyMarkedObject runs, a found id
   goes to AddHealthStep (the original pushes it to 0x467D00), and the timer becomes the clock. Then the kind byte (+0x67):
   6 calls the walker's slot 3 with the position (+0x18) and AdvanceWalkResult(result, 0); 0x11 calls the walker's slot 4 with the
   position and 0, then AdvanceWalkResult(result, 0); 0x1B runs StepRecordRing; other kinds do nothing. The walker is the
   MovingEntity field at +0x54 and is used without a null check, as in the original. */
void game::simulation::CShip::StepTimerAndWalker()
{
    const uint32_t clock = static_cast<uint32_t>(game::CGameClock::Instance().GetTick());
    const uint32_t timer = timerA4;
    if (timer + 0x14u < clock) {
        const uint32_t id = FindNearbyMarkedObject();
        if (id != 0) {
            AddHealthStep(id);
        }
        timerA4 = clock;
    }
    const uint32_t pos = static_cast<uint32_t>(static_cast<int>(this->pos));
    const EntityTaskType task = currentTask;
    if (task == EntityTaskType::Go) {
        const uint32_t result = static_cast<uint32_t>(walker->CallWalk(static_cast<int>(pos)));
        AdvanceWalkResult(result, 0);
    } else if (task == EntityTaskType::Wait) {
        const uint32_t result = static_cast<uint32_t>(walker->CallScan(static_cast<int>(pos), 0));
        AdvanceWalkResult(result, 0);
    } else if (task == EntityTaskType::Idle) {
        StepRecordRing();
    }
}

void CC_THISCALL S4R_CShip_StepTimerAndWalker(game::simulation::CShip *self)
{
    self->StepTimerAndWalker();
    S4R_NO_TAIL_JUMP();
}

/* 0x4674C0 (slot 37): ret 4, the argument is dropped */
void game::simulation::CShip::NoOp37(uint32_t arg)
{
    (void)arg;
}

/* 0x4674D0 (slot 38): a bare ret */
void game::simulation::CShip::NoOp38()
{
}

void CC_THISCALL S4R_CShip_NoOp37(game::simulation::CShip *self, uint32_t arg)
{
    self->NoOp37(arg);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CShip_NoOp38(game::simulation::CShip *self)
{
    self->NoOp38();
    S4R_NO_TAIL_JUMP();
}

/* the global bool 0x731EF4, the same byte CVehicle reads after its events (VEHICLE_GLOBAL_WRITE_BOOL in CVehicle.cpp) */

/* 0x46A8F0 (slot 27): see CShip.hpp. Event 0xD passes (data1, data2, data0); event 0x11 of type 0xD passes (x, y, data0). */
void game::simulation::CShip::HandleEvent(const CEntityEvent *ev)
{
    if (ev->event == 0xD) {
        const uint8_t r = QueueWalkTasks(static_cast<uint32_t>(ev->data1), static_cast<uint32_t>(ev->data2),
                                            static_cast<uint32_t>(ev->data0));
        EventFlag() |= r;
        return;
    }
    if (ev->event == 0x11 && ev->type == 0xD) {
        const uint32_t x = static_cast<uint32_t>(ev->data1) & 0xFFFFu;
        const uint32_t y = static_cast<uint32_t>(ev->data1 >> 16); /* sar: the high word is signed */
        const uint8_t r = QueueWalkTasks(x, y, static_cast<uint32_t>(ev->data0));
        EventFlag() |= r;
    }
}

void CC_THISCALL S4R_CShip_HandleEvent(game::simulation::CShip *self, const game::tasks::CEntityEvent *ev)
{
    self->HandleEvent(ev);
    S4R_NO_TAIL_JUMP();
}

/* the map width in cells (the row stride of the cell index) and the cell's id table (one word per cell, indexed y * width + x) */
/* the six packed steps (y << 16 | x) of the directions, read by MoveToNeighbour */

/* 0x467BC0 (slot 49): see CShip.hpp. The index and the id word are taken before the registration, as the original does. */
void game::simulation::CShip::RegisterCellAndSetId(uint32_t pos)
{
    const uint16_t objectId = id;
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    const int32_t index = y * game::map::Landscape::Get().Size() + static_cast<int32_t>(pos & 0xFFFFu);
    game::movement::ship::CShipSearch::RegisterAndMark(game::map::MapPosition(static_cast<int>(pos)));
    game::map::Landscape::Get().CellWords()[index] = objectId;
}

void CC_THISCALL S4R_CShip_RegisterCellAndSetId(game::simulation::CShip *self, uint32_t pos)
{
    self->RegisterCellAndSetId(pos);
    S4R_NO_TAIL_JUMP();
}

/* the local player's number (the global at 0x7D2080, the same as ROLE_PLAYER) and the text message shown when the object is removed */
#define SHIP_REMOVED_TEXT 0x9A7

/* 0x467C00 (slot 50): see CShip.hpp. The index is taken before the removal; the message uses the object's own position (+0x18). */
void game::simulation::CShip::UnregisterCellAndClearId(uint32_t pos)
{
    const int32_t y = static_cast<int32_t>(pos) >> 16;
    const int32_t index = y * game::map::Landscape::Get().Size() + static_cast<int32_t>(pos & 0xFFFFu);
    game::movement::ship::CShipSearch::RemoveAndRecompute(game::map::MapPosition(static_cast<int>(pos)));
    game::map::Landscape::Get().CellWords()[index] = 0;
    const int player = Player();
    if (player == game::CPlayerManager::LocalPlayer()) {
        const int packed = static_cast<int>(this->pos);
        game::CTextMsgHandler::ShowMessageAt(SHIP_REMOVED_TEXT, player, packed & 0xFFFF, packed >> 16);
    }
}

/* 0x4678C0 (thiscall, one argument; ret 4): see the header. The order of the writes is the original's: the old cell id is
   cleared, the new one set, the heading turned, the position stored, the step byte cleared (MovingEntity::ClearByte, 0x47A030,
   sets stepRemaining to 0xFF), then the registry is updated with the old position. */
void game::simulation::CShip::MoveToNeighbour(uint32_t arg)
{
    const int dir = static_cast<int>(arg & 0xFu);
    if (dir >= 6) {
        flags64 = static_cast<uint8_t>(arg);
        return;
    }
    const game::map::MapPosition oldPos = pos;
    const unsigned oldCell = this->CellIndex();
    const int32_t target = game::movement::WalkTables::GoalSteps()[dir] + static_cast<int32_t>(static_cast<int>(oldPos));
    const unsigned newCell = static_cast<unsigned>(((target >> 16) * game::map::Landscape::Get().Size()) + (target & 0xFFFF));

    game::movement::CWalking *w = walker;
    if (!w->CallCellFlagClear(static_cast<int>(newCell))) {
        flags64 = static_cast<uint8_t>(arg);
        return;
    }
    if (!static_cast<uint8_t>(w->CallCellClosed(static_cast<int>(newCell)))) {
        flags64 = static_cast<uint8_t>(arg);
        return;
    }
    if (!game::movement::ship::CShipSearch::RemoveAndRegister(game::map::MapPosition(target), oldPos)) {
        flags64 = static_cast<uint8_t>((arg | 0x88u) & 0xFFu);
        return;
    }
    game::map::Landscape::Get().CellWords()[oldCell] = 0;
    game::map::Landscape::Get().CellWords()[newCell] = id;
    if (dir != static_cast<int8_t>(heading))
        TurnToHeading(dir);
    pos = game::map::MapPosition(target);
    stepRemaining = 0xFF;
    game::movement::WalkRegistry::UpdateRegistration(Properties(), oldPos);
    flags64 = static_cast<uint8_t>(arg);
}

void CC_THISCALL S4R_CShip_MoveToNeighbour(game::simulation::CShip *self, uint32_t arg)
{
    self->MoveToNeighbour(arg);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_CShip_UnregisterCellAndClearId(game::simulation::CShip *self, uint32_t pos)
{
    self->UnregisterCellAndClearId(pos);
    S4R_NO_TAIL_JUMP();
}

namespace game::simulation {

void CShip::WriteSaveRecord(io::stream::TextWriter &stream) { CShip::Write(stream); }
DrawRecord *CShip::UpdateImage() { return CShip::StepAndDraw(); }
void CShip::VirtualStepWalk() { StepTimerAndWalker(); }
void CShip::VirtualSlot37(uint32_t argument) { NoOp37(argument); }
void CShip::VirtualSlot38() { NoOp38(); }
void CShip::VirtualApplyCurrentRecord() { CShip::ApplyCurrentRecord(); }
void CShip::VirtualRegisterCell(uint32_t position) { RegisterCellAndSetId(position); }
void CShip::VirtualUnregisterCell(uint32_t position) { UnregisterCellAndClearId(position); }
void CShip::VirtualMove(uint32_t argument) { MoveToNeighbour(argument); }

} /* namespace game::simulation */
