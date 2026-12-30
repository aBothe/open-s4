/* resources/logos/ColorQuad.hpp - a colour of the quantizer: four channels in the order of the image's planes */
#ifndef S4R_COLOR_QUAD_HPP
#define S4R_COLOR_QUAD_HPP

#include "msvc6.h"

namespace resources::logos {

struct ColorQuad {
    uint8_t channel[4];
};

}

#endif
