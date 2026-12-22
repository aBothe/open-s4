/* game/objects/CMapObject.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMAPOBJECT_HPP
#define S4R_CMAPOBJECT_HPP

#include "msvc6.h"

/* CMapObject.cpp */

/* An object of the game's object table (settlers, buildings, animals; the table is CObjectList, index =
   object id). Only the members the rebuilt code uses are named; the class name is a guess. */
namespace game::simulation {
class CMapObject {
public:
    static CMapObject *Valid(unsigned id); /* the object of an id if it is a valid one (type byte at +0xA is 1), else NULL */
};
}
#endif
