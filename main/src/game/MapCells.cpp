/**
 * @file MapCells.cpp
 * @brief game
 * @details
 *   queries of the map cells: S4R_CellObjectInRange (0x40FC80, stdcall): the object on a cell (through the object store and the
 *   object table) is a deco object (kind 0x20) with its word at +0x0C in 0xC1..0xD0; the meaning of that range is not known.
 *   Checked: Romans 1 seed trace identical.
 */

/*
 * MapCells.cpp - queries of the map cells (the object store and the object table)
 */
#include "s4.h"
#include "game/MapCells.hpp"
#include "game/CObjectList.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CellIndex.hpp"
#include "game/objects/ObjectKind.hpp"

namespace game::simulation {

ObjectBase *ObjectOnCell(map::CellIndex cell)
{
    uint16_t id = map::Landscape::Get().ObjectStore()[static_cast<uint32_t>(cell)];
    if (id == 0)
        return nullptr;
    return CObjectList::Instance()[id];
}

/* 0x40fc80 */
bool CC_STDCALL S4R_CellObjectInRange(int cell)
{
    ObjectBase *obj = ObjectOnCell(map::CellIndex(static_cast<uint32_t>(cell)));
    if (obj == nullptr)
        return false;
    if (obj->kind != ObjectKind::DecoObject)
        return false;
    return obj->word0C >= 0xC1 && obj->word0C <= 0xD0;
}

}
