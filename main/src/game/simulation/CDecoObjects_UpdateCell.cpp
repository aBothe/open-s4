/* game/simulation/CDecoObjects_UpdateCell.cpp - CDecoObjects::UpdateCell (0x40FCC0). Its EH frame (operator delete of a
   half-built object) is not reproduced. */
#include "s4.h"
#include "game/map/Landscape.hpp"
#include "game/simulation/CDecoObjects.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CDecoObject.hpp"

namespace game::simulation {

namespace {

/* 0x411D70 (cdecl, the size; a second copy of the pool allocation) and 0x411B20 (thiscall, the source object, the new id, x, y;
   ret 0x10): the object that grows out of another one */
void *AllocGrown(int size)
{
    return reinterpret_cast<void *(CC_CDECL *)(int)>(0x00411D70)(size);
}

/* virtual slot 9 (thiscall, one argument; ret 4) */
void RunSlot9(ObjectBase *obj, int value)
{
    reinterpret_cast<void (CC_THISCALL *)(ObjectBase *, int)>(VFUNC(obj, 9))(obj, value);
}

}

/* 0x40FCC0. A deco object with buildOver set: when its job (word26) is the last one of its type it is removed, else a new object
   grows at its cell. Any other deco object, when arg's low byte is set, gets the difference to the next job through slot 9. */
void CDecoObjects::UpdateCell(int cell, int arg)
{
    CObjectList &objects = CObjectList::Instance();
    const uint32_t id = game::map::Landscape::Get().ObjectStore()[cell];
    if (id == 0)
        return;
    CDecoObject *const obj = static_cast<CDecoObject *>(objects[id]);
    if (obj->kind != ObjectKind::DecoObject)
        return;

    if (static_cast<uint8_t>(obj->buildOver) != 0) {
        const int width = game::map::Landscape::Get().Size();
        const int x = cell % width;
        const int job = obj->word26;
        const int y = cell / width;
        int lastJob;
        int step;
        switch (obj->type) {
        case 0xA2: lastJob = 0x182; step = 1; break;
        case 0xD1: lastJob = 0x1B6; step = 2; break;
        case 0xD2: lastJob = 0x1BC; step = 2; break;
        case 0xD3: lastJob = 0x1C1; step = 1; break;
        case 0xFF: lastJob = 0x204; step = 2; break;
        default:   return;
        }
        if (job == lastJob) {
            RemoveCellObject(x, y, 0);
            return;
        }
        const int newId = objects.AllocId();
        if (newId == -1)
            return;
        void *grown = AllocGrown(0x50);
        if (grown != nullptr)
            reinterpret_cast<void *(CC_THISCALL *)(void *, CDecoObject *, int, int, int)>(0x00411B20)(grown, obj, newId, x, y);
        RunSlot9(objects[newId], step);
        return;
    }

    if (static_cast<uint8_t>(arg) == 0)
        return;
    const int job = obj->word26;
    int current;
    int next;
    switch (obj->type) {
    case 0xA2: current = 0x181; next = 0x182; break;
    case 0xD1: current = 0x1B4; next = 0x1B6; break;
    case 0xD2: current = 0x1BA; next = 0x1BC; break;
    case 0xD3: current = 0x1C0; next = 0x1C1; break;
    case 0xD9: current = 0x1D6; next = 0x1D8; break;
    case 0xFF: current = 0x202; next = 0x204; break;
    default:   return;
    }
    if (job != current)
        RunSlot9(obj, next - job);
}

}

void CC_THISCALL S4R_CDecoObjects_UpdateCell(game::simulation::CDecoObjects *self, int cell, int arg)
{
    self->UpdateCell(cell, arg);
    S4R_NO_TAIL_JUMP();
}
