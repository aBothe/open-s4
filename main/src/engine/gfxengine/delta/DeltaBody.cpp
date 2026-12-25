/* DeltaBody.cpp - DeltaBody::Draw: the loop over the blocks of the delta draw. */
#include "engine/gfxengine/delta/DeltaBody.hpp"


namespace engine::gfxengine::delta {

bool DeltaBody::Draw(uint32_t arg1, uint32_t arg2)
{
    DeltaBody body;
    body.state_.S[0xE0 / 4] = arg1;
    body.state_.S[0xE4 / 4] = arg2;
    DeltaBlock addr = DeltaBlock::Draw;
    while (addr != DeltaBlock::Done) {
        if (addr < DeltaBlock::BeginCell)
            addr = body.Prologue(addr);
        else if (addr < DeltaBlock::SelectFirstTexture)
            addr = body.BeginCell(addr);
        else if (addr < DeltaBlock::EmitFirstTriangle)
            addr = body.SelectFirstTexture(addr);
        else if (addr < DeltaBlock::SelectSecondTexture)
            addr = body.EmitFirstTriangle(addr);
        else if (addr < DeltaBlock::EmitSecondTriangle)
            addr = body.SelectSecondTexture(addr);
        else if (addr < DeltaBlock::End)
            addr = body.EmitSecondTriangle(addr);
        else
            break;
    }
    return body.state_.result;
}

} // namespace engine::gfxengine::delta
