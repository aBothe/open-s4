/* game/CObjectView.hpp - read-only view of the shared object table (0x738A4C) by kind (own helper, no original class) */
#ifndef S4R_COBJECTVIEW_HPP
#define S4R_COBJECTVIEW_HPP

#include "msvc6.h"

/* CObjectView.cpp */

/* The kinds of the shared object table. Every object's kind is the byte at +0xA (its flag). The values are exact
   matches, not bits: 0x0A is a building, 0x02 a vehicle. The flags are the ones the save writers select by
   (SaveGameWriter_Objects.cpp). The class is a guess: the game has no such class.
   The view only reads the table. The walk goes from index 0 up to the last index (0x778A50), as the writers do;
   a callback must not add or remove objects. */
namespace game {

enum class ObjectKind {
    Settler,       /* flag 0x01 */
    Vehicle,       /* flags 0x02, 0x04 */
    Building,      /* flags 0x08, 0x0A */
    Pile,          /* flag 0x10 */
    DecoObject,    /* flag 0x20 */
    FlyingEntity,  /* flag 0x40 */
    Animal,        /* flag 0x80 */
};

class CObjectView {
public:
    static bool     Matches(uint8_t flag, ObjectKind kind);
    /* Count and ForEach walk from index `first` (0 by default) up to the last index */
    static unsigned Count(ObjectKind kind, int first = 0);
    /* calls fn(object, ctx) for each object of the kind, in table order */
    static void     ForEach(ObjectKind kind, void (*fn)(void *object, void *ctx), void *ctx, int first = 0);
};

}

#endif
