/* ToolEntry8.hpp - one record of ToolEntryList8 (8 bytes). x and y are the cell position (the grids are indexed
 * y * MapWidth + x, and the functions compare x and y with the arguments); kind and value are guesses. */
#ifndef EDITOR_TOOLS_TOOLENTRY8_HPP
#define EDITOR_TOOLS_TOOLENTRY8_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace tools {

struct ToolEntry8 {
    uint16_t x;         /* +0 */
    uint16_t y;         /* +2 */
    uint8_t kind;       /* +4 */
    uint8_t value;      /* +5 */
    uint8_t unknown6;   /* +6: not read by the functions ported so far */
    uint8_t unknown7;   /* +7 */
};

static_assert(sizeof(ToolEntry8) == 8, "ToolEntry8 is an 8-byte record");
static_assert(offsetof(ToolEntry8, kind) == 4, "ToolEntry8::kind");
static_assert(offsetof(ToolEntry8, value) == 5, "ToolEntry8::value");

} // namespace tools
} // namespace editor

#endif
