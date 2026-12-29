/*
 * MapAccessPackedSymbol.hpp - the symbols of the packed format as MapAccess.dll (image base 0x19C00000) codes them: the
 * literal bytes are 0..0xFF, the match lengths follow (0x100 + length - 4 for the short ones), then the control symbols.
 * The numbers are the values of the listings (0x19C04DB0, 0x19C053A0). Shared by the encoder and the decoder.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDSYMBOL_HPP
#define S4R_ENGINE_MAPACCESS_MAPACCESSPACKEDSYMBOL_HPP

#include <stdint.h>

namespace engine {
namespace mapaccess {

enum MapAccessPackedSymbol : uint16_t {
    /* the first match-length symbol; a symbol below this one is a literal byte */
    kPackedMatchLengthBase = 0x100,
    /* the length symbols from here on carry extra bits (the listing's 0x108) */
    kPackedLongLengthBase = 0x108,
    /* starts a new code table: the symbols are sorted again and the 16 groups are read (the listing's 0x110) */
    kPackedNewTable = 0x110,
    /* ends the block (the listing's 0x111, index 273 of the counts) */
    kPackedEnd = 0x111,
    /* the number of symbols of a table (the listing's 0x112, 274) */
    kPackedSymbolCount = 0x112
};

} /* namespace mapaccess */
} /* namespace engine */

#endif
