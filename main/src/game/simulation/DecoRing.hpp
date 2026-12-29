/* game/simulation/DecoRing.hpp - DecoRing: the ids of the pooled deco objects of one kind (0x84 bytes; CDecoObjects holds one per
   kind from +0x20). Names are guesses from 0x40EFD0. */
#ifndef S4R_DECORING_HPP
#define S4R_DECORING_HPP

#include <stdint.h>

namespace game::simulation {

struct DecoRing {
    int8_t   capacity;  /* +0: how many objects the kind keeps */
    int8_t   cursor;    /* +1: the entry reused last */
    int8_t   used;      /* +2: the entries filled */
    uint8_t  pad3;
    uint32_t ids[32];   /* +4 */
};
static_assert(sizeof(DecoRing) == 0x84, "DecoRing is 0x84 bytes");

}

#endif
