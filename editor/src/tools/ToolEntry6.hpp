/* ToolEntry6.hpp - one record of ToolEntryList6 (6 bytes). Same first four fields as ToolEntry8; x and y are the cell
 * position, kind and value are guesses. */
#ifndef EDITOR_TOOLS_TOOLENTRY6_HPP
#define EDITOR_TOOLS_TOOLENTRY6_HPP

#include <stddef.h>
#include <stdint.h>

namespace editor {
namespace tools {

struct ToolEntry6 {
    uint16_t x;     /* +0 */
    uint16_t y;     /* +2 */
    uint8_t kind;   /* +4 */
    uint8_t value;  /* +5 */
};

static_assert(sizeof(ToolEntry6) == 6, "ToolEntry6 is a 6-byte record");
static_assert(offsetof(ToolEntry6, kind) == 4, "ToolEntry6::kind");
static_assert(offsetof(ToolEntry6, value) == 5, "ToolEntry6::value");

} // namespace tools
} // namespace editor

#endif
