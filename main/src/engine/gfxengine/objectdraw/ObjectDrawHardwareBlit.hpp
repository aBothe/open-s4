/*
 * ObjectDrawHardwareBlit.hpp - GfxEngine.dll 0x18C0B5C0, the helper of the hardware object draws (names are GUESSES).
 *
 * It draws one record into an entry of the texture cache: the entry is a 9-slice (a body of bodyWidth x bodyHeight
 * pixels with left, right, top and bottom strips). With the flag set it adds the entry (AddEntry, Flush when the
 * cache is full), blits its strips (BltStrips) and records the draw (GfxRecordTable::Append). Then it locks the
 * cache surface, blits the record's rows into the locked surface and unlocks it. The blit writes 0 for the
 * transparent columns and 0x7000 for the checkerboard fill when the flag is set; without the flag it shades the
 * pixels that are already there.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWAREBLIT_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_OBJECTDRAWHARDWAREBLIT_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw {

class ObjectDrawHardwareBlit {
public:
    /* 0x18C0B5C0: cdecl, fourteen stack arguments (the caller pops them, add esp,0x38), no result. The first argument
     * is pushed by every caller (a word) and never read. x and y are floats (their bits go to Append with the flag
     * set). The body is bodyWidth x bodyHeight; left, right, top and bottom are the strips around it. The record is
     * drawn at (entry x + left, entry y + top). */
    static void Draw(uint32_t unusedArgument, uint16_t *rowBuf, const uint8_t *stream, int32_t bodyWidth,
                     int32_t bodyHeight, float x, float y, uint32_t recordFlag, uint32_t key, int32_t left,
                     int32_t right, int32_t top, int32_t bottom, uint8_t flag);

private:
    /* the position of the last entry added (0x18C40EB4, 0x18C40E64). They outlive the call: without the flag no entry
     * is added and the draw goes to the position of the last one. */
    static inline uint32_t s_entryX = 0;
    static inline uint32_t s_entryY = 0;
};

} /* namespace engine::gfxengine::objectdraw */

#endif
