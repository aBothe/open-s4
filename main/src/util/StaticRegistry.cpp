/**
 * @file StaticRegistry.cpp
 * @brief util (RegistryHolder, PtrVector: guesses)
 * @details
 *   `src/util/StaticRegistry.cpp` / `.hpp`
 *   the function-local static of the object registry (getter 0x59B3D0): the first call allocates the vector, sets the guard bit and registers the original exit routine (0x59B430). The shutdown sort of the vector (0x59B4C0, VC6 std::sort with its helpers) stays original. Checked: build and checkrets only.
 */

/*
 * StaticRegistry.cpp - the function-local static of the object registry (util/StaticRegistry.hpp): 0x59B3D0.
 * The guard byte (bit 0) makes the creation run once; the exit routine 0x59B430 (original) destroys the vector.
 */
#include "s4.h"
#include "util/GameHeap.hpp"
#include "util/StaticRegistry.hpp"

using util::PtrVector;
using util::RegistryHolder;

namespace util {

#define REGISTRY_HOLDER    ((RegistryHolder *)0x00A32CF8)
#define REGISTRY_GUARD     GAME_VAR(uint8_t, 0x00A32D00)
#define REGISTRY_EXIT      ((void (CC_CDECL *)(void))0x0059B430) /* the original exit routine (sort, delete, flag) */

/* 0x59B3D0 - the static's address; the first call creates the vector (game_new of 0x10 bytes) and registers REGISTRY_EXIT.
 * The original writes the vector's allocator byte from an unset stack slot: it has no meaning and is zero here. */
void *CC_CDECL S4R_RegistryHolder_Get()
{
    RegistryHolder *h = REGISTRY_HOLDER;
    if (!(REGISTRY_GUARD & 1)) {
        REGISTRY_GUARD |= 1;
        PtrVector *v = util::Alloc<PtrVector>();
        if (v) {
            v->alloc = 0;
            v->first = NULL;
            v->last  = NULL;
            v->end   = NULL;
        }
        h->built = (v != NULL);
        h->vec   = v;
        game_atexit(REGISTRY_EXIT);
    }
    return h;
}

}
