/* DeltaBody.cpp - DeltaBody::Draw: the loop over the blocks of the delta draw. */
#include "engine/gfxengine/delta/DeltaBody.hpp"


namespace engine::gfxengine::delta {

bool DeltaBody::Draw(uint32_t arg1, uint32_t arg2)
{
    DeltaBody body;
    body.state_.S[0xE0 / 4] = arg1;
    body.state_.S[0xE4 / 4] = arg2;
    uint32_t addr = 0x18C25610u;
    while (addr != 0) {
        if (addr < 0x18C258C0u)
            addr = body.Prologue(addr);
        else if (addr < 0x18C25D38u)
            addr = body.BeginCell(addr);
        else if (addr < 0x18C263A4u)
            addr = body.SelectFirstTexture(addr);
        else if (addr < 0x18C26AAAu)
            addr = body.EmitFirstTriangle(addr);
        else if (addr < 0x18C26DB0u)
            addr = body.SelectSecondTexture(addr);
        else if (addr < 0x18C2774Au)
            addr = body.EmitSecondTriangle(addr);
        else
            break;
    }
    return body.state_.result;
}

} // namespace engine::gfxengine::delta
