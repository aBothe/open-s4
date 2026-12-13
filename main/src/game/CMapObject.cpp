/**
 * @file CMapObject.cpp
 * @brief CMapObject
 * @details
 *   CMapObject (CMapObject.hpp)
 */

/* CMapObject.cpp - CMapObject (CMapObject.hpp) */
#include "s4.h"
#include "game/CMapObject.hpp"
using game::simulation::CMapObject;

#define g_mapSize GAME_VAR(int, 0x006829A8)

/* the object of an id if it is a valid one (type byte at +0xA is 1), else NULL */
CMapObject *CMapObject::Valid(unsigned id)
{
    ObjectBase *o = g_objects[id];
    return (CMapObject *)((o && o->kind == ObjectKind::Settler) ? o : NULL);
}

