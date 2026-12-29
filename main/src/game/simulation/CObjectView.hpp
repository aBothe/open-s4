/* game/simulation/CObjectView.hpp - read-only view of the shared object table (CObjectList) by kind (own helper, no original class) */
#ifndef S4R_COBJECTVIEW_HPP
#define S4R_COBJECTVIEW_HPP

#include <stdint.h>
#include "game/objects/ObjectBase.hpp"

/* CObjectView.cpp */

/* A read-only view of the shared object table by kind (the kinds are ObjectKind, ObjectBase.hpp). The kind is the byte at
   +0xA of each object; the save writers select by the same values (SaveGameWriter_Objects.cpp). The class is a guess: the
   game has no such class. The walk goes from index 0 up to the last index (0x778A50), as the writers do; a callback must
   not add or remove objects. */
namespace game::simulation {

class CObjectView {
public:
    static bool     Matches(uint8_t kindByte, ObjectKind kind);
    /* Count and ForEach walk from index `first` (0 by default) up to the last index */
    static unsigned Count(ObjectKind kind, int first = 0);
    /* calls fn(object, ctx) for each object of the kind, in table order */
    static void     ForEach(ObjectKind kind, void (*fn)(void *object, void *ctx), void *ctx, int first = 0);
};

}

#endif
