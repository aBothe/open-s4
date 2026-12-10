/* game/Building.hpp - a shared-table object of kind ObjectKind::Building (the byte at +0x0A is 8), a subtype of ObjectBase.
   The class is a guess: the game has no such class. Its fields past ObjectBase are named from the code that reads them;
   +0x58 is a pointer to a job or manager object (the carrier and the house worker call it as a manager with the object,
   the state's settler-stop walk calls its virtual slot 8). */
#ifndef S4R_BUILDING_HPP
#define S4R_BUILDING_HPP

#include "msvc6.h"
#include "game/ObjectBase.hpp"

namespace game::simulation {

class Building : public ObjectBase {
public:
    uint8_t pad24[0x58 - 0x24];
    void   *job;        /* +0x58: the job or manager object (see above) */
};

static_assert(sizeof(Building) == 0x5C, "building size");
static_assert(offsetof(Building, job) == 0x58, "job");

}

#endif
