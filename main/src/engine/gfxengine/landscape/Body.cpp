/*
 * Body.cpp - Body::Run, the loop over the blocks of the landscape draw body: it runs the block method whose address
 * range holds the next address, until one returns 0 (the draw has returned). The column loop is this loop, not a
 * recursion.
 */
#include "engine/gfxengine/landscape/Body.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine::landscape {

bool Body::Run(uint32_t addr)
{
    while (addr != 0) {
        if (addr >= 0x18C23568u && addr < 0x18C23ADBu)
            addr = Body::BeginColumn(addr);
        else if (addr < 0x18C23DB9u)
            addr = Body::SampleCorners(addr);
        else if (addr < 0x18C24203u)
            addr = Body::SelectFirstTexture(addr);
        else if (addr < 0x18C2492Bu)
            addr = Body::EmitFirstTriangle(addr);
        else if (addr < 0x18C24C21u)
            addr = Body::SelectSecondTexture(addr);
        else
            addr = Body::EmitSecondTriangle(addr);
    }
    return state_.result;
}

} // namespace engine::gfxengine::landscape
