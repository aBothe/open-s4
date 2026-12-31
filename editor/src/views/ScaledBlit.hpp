/* ScaledBlit.hpp - the scaled, clipped 16-bit copies of the editing records 0x426810, 0x426AF0, 0x426DD0, 0x4270E0,
 * 0x4273F0 and 0x427A00 of S4Editor.exe (the virtual slots of editing::EditingTwoByteRecord and its three kinds). The
 * originals are hand-written assembly that differs only in the pixel conversion. Display only. */
#pragma once

#include <stdint.h>

#include "views/BlitRequest.hpp"

namespace editor {
namespace views {

/* 0x426810 and 0x426AF0 (same instructions, other scratch globals): copies the pixels */
void BlitCopy(BlitRequest request);
/* 0x426DD0: greys a 555 picture */
void BlitGrey555(BlitRequest request);
/* 0x4270E0: greys a 565 picture */
void BlitGrey565(BlitRequest request);
/* 0x4273F0: 4444 to 555 when use555, else to 565 */
void Blit4444(bool use555, BlitRequest request);
/* 0x427A00: 4444 to grey 555 when use555, else grey 565 */
void Blit4444Grey(bool use555, BlitRequest request);

} // namespace views
} // namespace editor
