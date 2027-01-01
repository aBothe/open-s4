/**
 * @file MapCells.cpp
 * @brief game::map
 * @details
 *   queries of the map cells: S4R_CellObjectInRange (0x40FC80, stdcall): the object on a cell (through the object store and the
 *   object table) is a deco object (kind 0x20) with its word at +0x0C in 0xC1..0xD0; the meaning of that range is not known.
 *   Checked: Romans 1 seed trace identical.
 */

/*
 * MapCells.cpp - queries of the map cells (the object store and the object table)
 */
#include "msvc6.h"
#include "game/map/MapCells.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/map/Landscape.hpp"
#include "game/map/CellIndex.hpp"
#include "game/objects/ObjectKind.hpp"

using game::simulation::DecoKind;

namespace game::map {

simulation::ObjectBase *ObjectOnCell(CellIndex cell)
{
    uint16_t id = Landscape::Get().ObjectStore()[static_cast<uint32_t>(cell)];
    if (id == 0)
        return nullptr;
    return simulation::CObjectList::Instance()[id];
}

/* 0x40fc80 */
bool CC_STDCALL S4R_CellObjectInRange(int cell)
{
    simulation::ObjectBase *obj = ObjectOnCell(CellIndex(static_cast<uint32_t>(cell)));
    if (obj == nullptr)
        return false;
    if (obj->kind != simulation::ObjectKind::DecoObject)
        return false;
    return obj->decoKind >= DecoKind::Shield_empty && obj->decoKind <= DecoKind::Shield_sulfur3;
}

}
