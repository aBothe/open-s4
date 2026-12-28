/*
 * ListDraw.hpp - an entry of the list drawn after the map (stack array at ebp-0x3498, count ebp-0x14).
 */
#ifndef S4R_ENGINE_GFXENGINE_DRAWOBJECTS_LISTDRAW_HPP
#define S4R_ENGINE_GFXENGINE_DRAWOBJECTS_LISTDRAW_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::drawobjects {

/* GUESS: the names. The slot 3 draw gets a pointer to the next free entry and to the count and may write entries. */
struct ListDraw {
    uint32_t id;      /* +0 */
    int32_t x;        /* +4 */
    int32_t y;        /* +8 */
    int32_t imageKey; /* +0xC: the key of the image header (HeaderOf: AddressOf of this value, the cols and rows words, then the stream at +0xC) */
    int32_t palette;  /* +0x10: the palette key (AddressOf); the shade rows are read from it at shade + 8 (DrawByteEntry) */
    uint32_t shadeFactor; /* +0x14 */
};
static_assert(sizeof(ListDraw) == 24, "ListDraw size");

} /* namespace engine::gfxengine::drawobjects */

#endif
