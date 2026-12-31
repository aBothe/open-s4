/* ScaledBlit.hpp - the six scaled, clipped 16-bit copies 0x426810, 0x426AF0, 0x426DD0, 0x4270E0, 0x4273F0 and 0x427A00
 * (all thiscall with the fourteen arguments of BlitRequest, ret 0x38). The originals are hand-written assembly that
 * differs only in the pixel conversion. Free functions: the record objects they are slots of are still made by
 * S4Editor.exe. Display only. */
#ifndef S4E_VIEWS_SCALEDBLIT_HPP
#define S4E_VIEWS_SCALEDBLIT_HPP

#include <stdint.h>

#include "msvc6.h"
#include "views/BlitRequest.hpp"

namespace editor {
namespace views {

/* 0x426810 and 0x426AF0 (same instructions, other scratch globals): copies the pixels */
void CC_THISCALL S4R_BlitCopy(void *self, BlitRequest request);
/* 0x426DD0: greys a 555 picture */
void CC_THISCALL S4R_BlitGrey555(void *self, BlitRequest request);
/* 0x4270E0: greys a 565 picture */
void CC_THISCALL S4R_BlitGrey565(void *self, BlitRequest request);
/* 0x4273F0: 4444 to 555 or 565, by the byte at self + 5 */
void CC_THISCALL S4R_Blit4444(void *self, BlitRequest request);
/* 0x427A00: 4444 to grey 555 or 565, by the byte at self + 5 */
void CC_THISCALL S4R_Blit4444Grey(void *self, BlitRequest request);

} // namespace views
} // namespace editor

#endif
