/*
 * game/animals/CAnimal_Move.cpp - the move of an animal one cell (CAnimal::Move, 0x413A50), its two wrappers that
 * also tell the object manager (MoveTo 0x413B20, SetState2AndMoveTo 0x413B60, SetPendingAndTask 0x413B80), and the
 * byte +0x45 store of MovingEntity (0x47A030). Not rebuilt here: 0x526060 (the map's cell update of the object system,
 * cdecl: animal, old position) and 0x470C70 (the object manager, ObjectBase::RegisterForLogicUpdate, rebuilt).
 */
#include "game/map/Landscape.hpp"
#include "s4.h"
#include "game/animals/CAnimal.hpp"
#include "game/objects/MovingEntity.hpp"

namespace game {
namespace animals {

/* the six encoded direction deltas (dy << 16 | dx), the object id word of each cell, the map width */
#define MOVE_DIR_DELTA   ((uint32_t *)0x005F7FC8)
#define MOVE_CELL_OBJ    GAME_VAR(uint16_t *, 0x00681E08)

/* the map's cell update of the object system (cdecl, two arguments: the animal, the old position; ret 0; not rebuilt) */
#define MOVE_MAP_UPDATE(self, oldPos) (((void (CC_CDECL *)(void *, int))0x00526060)((self), (oldPos)))

/* the cell index of an encoded position (the same as CMapObject::CellIndex, 0x472930) */
static unsigned MoveCellOf(game::map::MapPosition p)
{
    return (unsigned)p.y * (unsigned)game::map::Landscape::Get().Size() + p.x;
}

/* 0x413A50 (thiscall, one argument; ret 4). The low four bits are the direction. A direction of six or more only stores the
   argument's low byte in +0x74. Otherwise the walker (+0x54) must accept the new cell (slot 5) and the one after it (slot 6):
   then the old cell's object word is cleared and the new cell gets the animal's id; the position, the direction (+0x44),
   byte +0x45 (0xFF) and the map update 0x526060 follow, and +0x74 gets the argument's low byte. When the walker refuses,
   +0x74 gets the low byte with 0x88 set. */
void CAnimal::Move(unsigned arg)
{
    unsigned dir = arg & 0xF;
    if (dir >= 6) {
        byte74 = (uint8_t)arg;
        return;
    }

    const game::map::MapPosition oldPos = pos;
    unsigned oldCell = MoveCellOf(oldPos);
    const game::map::MapPosition newPos = oldPos.Plus(MOVE_DIR_DELTA[dir]);
    unsigned newCell = MoveCellOf(newPos);

    void *walker = this->walker;
    bool free = ((uint8_t (CC_THISCALL *)(void *, int))VFUNC(walker, 5))(walker, (int)newCell) != 0;
    if (!free || ((uint8_t (CC_THISCALL *)(void *, int))VFUNC(walker, 6))(walker, (int)newCell) == 0) {
        byte74 = (uint8_t)(arg | 0x88);
        return;
    }

    MOVE_CELL_OBJ[oldCell] = 0;
    MOVE_CELL_OBJ[newCell] = id;
    pos = newPos;
    heading = static_cast<game::map::Heading>(dir);
    stepRemaining = 0xFF;                       /* 0x47A030 */
    MOVE_MAP_UPDATE(this, (int)oldPos);
    byte74 = (uint8_t)arg;
}

/* 0x413B20 (thiscall, one argument; ret 4): Move(arg); then the object manager gets byte +0x75 when the low four bits of
   byte +0x74 are below six, else 1 */
void CAnimal::MoveTo(unsigned arg)
{
    Move(arg);
    if ((byte74 & 0xF) < 6)
        RegisterForLogicUpdate((int)byte75);
    else
        RegisterForLogicUpdate(1);
}

/* 0x413B60 (thiscall, one argument; ret 4): SetState2(0), then MoveTo(arg) */
void CAnimal::SetState2AndMoveTo(unsigned arg)
{
    SetState2(0);
    MoveTo(arg);
}

/* 0x413B80 (thiscall, one argument; ret 4): SetPending(0), then the object manager with the argument */
void CAnimal::SetPendingAndTask(int arg)
{
    SetPending(0);
    RegisterForLogicUpdate(arg);
}

/* 0x47A030 (MovingEntity, thiscall, no arguments): byte +0x45 = 0xFF */
void CAnimal::ClearByte45()
{
    stepRemaining = 0xFF;
}

}
}

/* the hook entries (thiscall) */
void CC_THISCALL S4R_CAnimal_Move(game::animals::CAnimal *self, unsigned arg) { self->Move(arg); }
void CC_THISCALL S4R_CAnimal_MoveTo(game::animals::CAnimal *self, unsigned arg) { self->MoveTo(arg); }
void CC_THISCALL S4R_CAnimal_SetState2AndMoveTo(game::animals::CAnimal *self, unsigned arg) { self->SetState2AndMoveTo(arg); }
void CC_THISCALL S4R_CAnimal_SetPendingAndTask(game::animals::CAnimal *self, int arg) { self->SetPendingAndTask(arg); }
void CC_THISCALL S4R_MovingEntity_ClearByte45(game::simulation::MovingEntity *self) { self->stepRemaining = 0xFF; }
