/* resources/logos/ShadeFormat.hpp - the 16 bit pixel format of a ShadeTable (the mode of RTComp.dll's 0x1005 byte
   table object) */
#ifndef S4R_SHADE_FORMAT_HPP
#define S4R_SHADE_FORMAT_HPP

#include "msvc6.h"

namespace resources::logos {

enum class ShadeFormat : int32_t { Rgb565 = 0, Rgb555 = 1, Argb4444 = 2 };

}

#endif
