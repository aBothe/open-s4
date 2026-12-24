/*
 * HicolColour.cpp - see HicolColour.hpp.
 */
#include "engine/gfxengine/HicolColour.hpp"
#include "engine/gfxengine/DeviceQueries.hpp"

namespace engine::gfxengine {

/* one channel: fild v; fmul k; fistp qword; the low word of the result (mov ax, word ptr [esp]). The fistp rounds with
 * the control word of the process, as the original does. */
uint32_t HicolColour::ScaleChannel(int32_t v, float k)
{
    int64_t prod;
    __asm__ volatile("fildl  %[v]\n\t"
                     "fmuls  %[k]\n\t"
                     "fistpll %[prod]\n\t"
                     : [prod] "=m"(prod)
                     : [v] "m"(v), [k] "m"(k)
                     : "st", "memory");
    return static_cast<uint16_t>(static_cast<uint64_t>(prod));
}

uint16_t HicolColour::FromRgb(int32_t r, int32_t g, int32_t b)
{
    const float five = FiveBitScale();
    const float six = SixBitScale();
    const uint32_t wr = ScaleChannel(r, five);
    uint32_t value;
    if (DeviceQueries::ColourClass() == 1) {
        const uint32_t wg = ScaleChannel(g, five);
        const uint32_t wb = ScaleChannel(b, five);
        value = (((wr << 5) + wg) << 5) + wb;
    } else {
        const uint32_t wg = ScaleChannel(g, six);
        const uint32_t wb = ScaleChannel(b, five);
        value = (((wr << 6) + wg) << 5) + wb;
    }
    return static_cast<uint16_t>(value);
}

} /* namespace engine::gfxengine */
