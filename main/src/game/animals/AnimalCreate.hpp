/* game/animals/AnimalCreate.hpp - the creation of an animal (free function), see s4.h */
#ifndef S4R_ANIMALCREATE_HPP
#define S4R_ANIMALCREATE_HPP

#include "msvc6.h"

namespace game {
namespace animals {

/* 0x417240 (cdecl, three arguments: x, y, the kind): a new object id, a block from the pool, the land animal's
   constructor, the kind's tasks and the kind's statistics; returns the id. The original calls the tasks and the
   statistics even when the block is NULL; that case is not reproduced (nothing is done then). */
int CreateAnimal(int x, int y, int kind);

}
}

/* the hook entry (cdecl) */
int CC_CDECL S4R_CreateAnimal(int x, int y, int kind);

#endif
