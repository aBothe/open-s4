/* PlacePickRecord.hpp - 0x4182F0 (cdecl, nine stack arguments, the caller pops 0x24) for the key 0x1A0 (0x418727 to
 * 0x418795 and 0x41873E to 0x418789): after the setup, a radius 7 brush pattern is filled (BrushSpiralPattern::Fill(7, 0),
 * 0x418733), then the pairs of the stroke are walked without the random walk: each pair is tested at the point with
 * ObjectRecordList::FindRecordIndexAt (0x416930) until a record index is found. The function returns that index (eax), or
 * the last result when the pairs end; it does not return -1 like the other keys. Any other key returns 0 at once.
 * The shared tail does not run for this key (its exits 0x41AD83 and 0x418795 leave by the plain epilogue). */
#pragma once

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace placement {

int32_t CC_CDECL PlacePickRecord(int32_t mapX, int32_t mapY, int32_t toolKey, int32_t stateByteB, int32_t stateDword,
                                 int32_t stateByteA, int32_t controlFlag, int32_t leftButtonFlag, int32_t shiftFlag);

} // namespace placement
} // namespace editor
