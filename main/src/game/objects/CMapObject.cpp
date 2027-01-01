/**
 * @file CMapObject.cpp
 * @brief CMapObject
 * @details
 *   CMapObject (CMapObject.hpp)
 */

/* CMapObject.cpp - CMapObject (CMapObject.hpp) */
#include "game/objects/CMapObject.hpp"
#include "game/objects/ObjectKind.hpp"
#include "game/simulation/CObjectList.hpp"
#include "game/objects/CSettler.hpp"

using game::simulation::CObjectList;
using game::simulation::CMapObject;


/* the object of an id if it is a valid one (type byte at +0xA is 1), else NULL */
CMapObject *CMapObject::Valid(unsigned id)
{
    return (CMapObject *)CObjectList::Instance().Get<CSettler>(id);
}

