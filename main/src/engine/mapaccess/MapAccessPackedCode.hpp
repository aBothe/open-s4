/*
 * MapAccessPackedCode.hpp - engine::mapaccess::MapAccessPackedCode, one entry of the encoder's code table (4 bytes, at
 * MapAccessPackedCodeTable::table + 4 * symbol): the code length (signed short, +0) and the code (ushort, +2). The table
 * data are in the DLL image (the listing's tables at 0x19C09...). Same layout as io::PackedCode.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDCODE_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDCODE_HPP

#include <stdint.h>
#include <stddef.h>

namespace engine {
namespace mapaccess {

struct MapAccessPackedCode {
    int16_t  length; /* +0: the number of bits of the code */
    uint16_t code;   /* +2: the code, its low bits are the last bits written */
};

static_assert(sizeof(MapAccessPackedCode) == 4, "MapAccessPackedCode is 4 bytes");
static_assert(offsetof(MapAccessPackedCode, code) == 2, "MapAccessPackedCode::code");

} /* namespace mapaccess */
} /* namespace engine */

#endif
