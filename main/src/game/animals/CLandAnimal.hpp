/* game/animals/CLandAnimal.hpp - the land animal (RTTI CLandAnimal, vtable 0x5C3558): the same 0xAC bytes as CAnimal,
   its constructor 0x417F30 (thiscall, four arguments: x, y, the kind's index, the object id). See s4.h. */
#ifndef S4R_CLANDANIMAL_HPP
#define S4R_CLANDANIMAL_HPP

#include "msvc6.h"
#include "game/animals/CAnimal.hpp"

namespace game {
namespace animals {

class CLandAnimal : public CAnimal {
public:
    /* 0x417F30 (thiscall, four arguments): the animal's constructor, then the land animal's fields; the ring list of
       the animal is emptied (it is empty for a new object) */
    CLandAnimal *Construct(int x, int y, int kind, int id);
    /* 0x419240 (thiscall, one argument, unused): virtual slot 9 of the land animal: the animal (its id, the word at +8)
       leaves the animal manager (CAnimalManager::Remove) */
    void RemoveFromManager(int unused);
};

static_assert(sizeof(CLandAnimal) == 0xAC, "land animal size");

}
}

/* the hook entry */
game::animals::CLandAnimal *CC_THISCALL S4R_CLandAnimal_Construct(game::animals::CLandAnimal *self, int x, int y, int kind, int id);
void CC_THISCALL S4R_CLandAnimal_RemoveFromManager(game::animals::CLandAnimal *self, int unused);

#endif
