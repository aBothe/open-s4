/*
 * Body.cpp - Body::Run, the loop over the blocks of the landscape draw body: it runs the block method whose address
 * range holds the next address, until one returns 0 (the draw has returned). The column loop is this loop, not a
 * recursion.
 */
#include "engine/gfxengine/landscape/Body.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine::landscape {

bool Body::Run(BodyBlock addr)
{
    while (addr != BodyBlock::Done) {
        if (addr >= BodyBlock::Start && addr < BodyBlock::SampleCorners)
            addr = Body::BeginColumn(addr);
        else if (addr < BodyBlock::SelectFirstTexture)
            addr = Body::SampleCorners(addr);
        else if (addr < BodyBlock::EmitFirstTriangle)
            addr = Body::SelectFirstTexture(addr);
        else if (addr < BodyBlock::SelectSecondTexture)
            addr = Body::EmitFirstTriangle(addr);
        else if (addr < BodyBlock::EmitSecondTriangle)
            addr = Body::SelectSecondTexture(addr);
        else
            addr = Body::EmitSecondTriangle(addr);
    }
    return state_.result;
}

} // namespace engine::gfxengine::landscape
