/* resources/logos/ColorQuad.hpp - a colour of the quantizer: four channels in the order of the image's planes */
#pragma once

#include "msvc6.h"

namespace resources::logos {

struct ColorQuad {
    uint8_t channel[4];
};

}
