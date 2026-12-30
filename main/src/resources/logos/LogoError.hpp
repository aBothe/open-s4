/* resources/logos/LogoError.hpp - the result codes of the logo compiler (RTComp.dll, compile 0x10002830) */
#ifndef S4R_LOGO_ERROR_HPP
#define S4R_LOGO_ERROR_HPP

#include "msvc6.h"

namespace resources::logos {

enum class LogoError : int32_t {
    None = 0,
    WorkingPathUnavailable = 1, /* SetCurrentDirectory failed (also: a null or empty path) */
    NoWorkingPath = 2,
    ImageMissing = 3,
    ImageUnreadable = 4,        /* not a PNG, or damaged */
    OutOfMemory = 5,
    PixelDepth = 6,             /* not 8 or 24 bits a pixel */
    ColorType = 7,              /* neither RGB nor palette */
    Channels = 8,
    PaletteSize = 9,            /* a palette image without exactly 256 entries */
    ImageSize = 10,             /* not 20 x 20 */
    EmptyShape = 11,            /* the shape is one column or one row */
    OutputFile = 12,
    LogoCount = 13              /* the count is not 1 to 8 */
};

}

#endif
