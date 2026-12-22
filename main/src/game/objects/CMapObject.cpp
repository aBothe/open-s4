/**
 * @file CMapObject.cpp
 * @brief CMapObject
 * @details
 *   CMapObject (CMapObject.hpp)
 */

/* CMapObject.cpp - CMapObject (CMapObject.hpp) */
#include "s4.h"
#include "game/objects/CMapObject.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"

using game::simulation::CObjectList;
using game::simulation::CMapObject;


/* the object of an id if it is a valid one (type byte at +0xA is 1), else NULL */
CMapObject *CMapObject::Valid(unsigned id)
{
    ObjectBase *o = CObjectList::Instance()[id];
    return (CMapObject *)((o && o->kind == ObjectKind::Settler) ? o : NULL);
}

