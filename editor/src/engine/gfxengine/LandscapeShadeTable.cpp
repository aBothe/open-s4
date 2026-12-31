/*
 * LandscapeShadeTable.cpp - the loop at the end of 0x18C27ED0 (rebuilt). The original computes in x87 with 53 bits and
 * rounds each channel to nearest with fistp (the control word at load time).
 */
#include <math.h>
#include "engine/gfxengine/LandscapeColourRamps.hpp"
#include "engine/gfxengine/LandscapeShadeTable.hpp"

namespace engine::gfxengine {

namespace {

/* 0x18C33BF0: the grey of each level */
const uint8_t kLevelGrey[16] = {0x19, 0x33, 0x4C, 0x66, 0x7F, 0x99, 0xB2, 0xCC,
                                0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

/* fistp under the current control word (lrint truncates in this build) */
inline uint32_t Round(double value)
{
    long long result;
    __asm__ volatile("fistpll %0" : "=m"(result) : "t"(value) : "st");
    return static_cast<uint32_t>(result);
}

/* the red, green and blue of a colour, each scaled */
uint32_t Scale(uint32_t colour, double factor)
{
    const uint32_t red = Round(((colour >> 16) & 0xFF) * factor);
    const uint32_t green = Round(((colour >> 8) & 0xFF) * factor);
    const uint32_t blue = Round((colour & 0xFF) * factor);
    return (((red << 8) + green) << 8) + blue;
}

} /* namespace */

void LandscapeShadeTable::Construct(const LandscapeColourRamps &ramps)
{
    const uint32_t *words = &ramps.colour00; /* the original indexes across colour00 and both ramps */
    for (int weight = 0; weight < 16; weight++)
        for (int level = 0; level < 16; level++)
            for (int first = 0; first < 8; first++)
                for (int second = 0; second < 8; second++) {
                    const int mix = first * (15 - weight) + second * weight; /* 0..105 */
                    const int position = mix * 16 / 15;
                    uint32_t diffuse = level == 0 ? ramps.colour00 : kLevelGrey[level] * 0x010101u;
                    uint32_t specular = words[16 + level];
                    if (position != 0) {
                        const int upper = 8 - (position >> 4);
                        const uint32_t part = position & 0xF;
                        const uint32_t upperByte = words[upper] & 0xFF, lowerByte = words[upper - 1] & 0xFF;
                        uint32_t value = (upperByte * (15 - part) + lowerByte * part) >> 4;
                        if (value >= (diffuse & 0xFF))
                            value = diffuse & 0xFF;
                        diffuse = Scale(diffuse, static_cast<double>(value) * (1.0f / 255.0f));
                        specular = Scale(specular, 1.0 - static_cast<double>(mix) * (1.0f / 105.0f));
                    }
                    entry[weight][level][first][second] = {diffuse, specular};
                }
}

} /* namespace engine::gfxengine */
