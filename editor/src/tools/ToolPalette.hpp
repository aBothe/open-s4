/* ToolPalette.hpp - 256 colours as 16-bit words and as three bytes each (guess: the colours of the ground types in the
 * editor's overview; the object is built by 0x411620). */
#ifndef EDITOR_TOOLS_TOOLPALETTE_HPP
#define EDITOR_TOOLS_TOOLPALETTE_HPP

#include <stddef.h>
#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace tools {

class ToolPalette {
public:
    /* 0x411620 (thiscall, no arguments; ret; returns this): writes 35 of the colours, then every colour word from the
     * bytes. The other byte colours are left as they are. */
    ToolPalette *Construct();

    uint16_t colors[256];  /* +0: 5 bits per part, the first byte in the high bits */
    uint8_t parts[256][3]; /* +0x200: each 0 to 255 */
};

static_assert(offsetof(ToolPalette, parts) == 0x200, "ToolPalette::parts");
static_assert(sizeof(ToolPalette) == 0x500, "ToolPalette size");

ToolPalette *CC_THISCALL S4R_ToolPalette_Construct(ToolPalette *self); /* 0x411620 */

} // namespace tools
} // namespace editor

#endif
