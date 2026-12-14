/* game/CObjectList.hpp - the shared object list at 0x738A4C: one ObjectBase pointer per object id (ids are 16-bit), 0 = no
   object (no class of its own in the original: a guess, named after its job). Settlers, buildings, animals, vehicles and
   piles all share it. The highest used ids are kept after it, at 0x778A50 and 0x778A54 (RegisterObject, ObjectIds.hpp).
   Code that reads a kind's fields past ObjectBase casts the element to the derived class or to a byte pointer. */
#ifndef S4R_COBJECTLIST_HPP
#define S4R_COBJECTLIST_HPP

#include "msvc6.h"
#include "game/objects/ObjectBase.hpp"

namespace game::simulation {

class CObjectList {
public:
    static constexpr unsigned CAPACITY = 0x10000;

    static CObjectList &Instance() { return *reinterpret_cast<CObjectList *>(0x00738A4C); }

    ObjectBase *&operator[](unsigned id) { return entries[id]; }

    ObjectBase *entries[CAPACITY];
};

static_assert(sizeof(CObjectList) == 0x40000, "one pointer per 16-bit id");

}

#endif
