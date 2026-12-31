/*
 * TextureBatch_First.cpp - TextureBatch::SelectFirst, 0x18C278C0..0x18C27ADD of GfxEngine.dll (no hook: the body calls it).
 *
 * Convention (from the prologue and the ret): thiscall. ecx = the device object (the caller loads it from
 * GAME_VAR(0x18C664F4)); one stack argument, the table index at [esp+4] on entry (the caller pushes eax); the callee
 * pops it with `ret 4`. The function returns nothing: eax is not a result.
 *
 * The batch and its texture slot are TextureBatch::Switch; this function writes the u/v (+0x18, +0x1C) of the three
 * vertices at VertexEnd(). Globals read: 0x18C3398C (int8 table by index), 0x18C76788, 0x18C3396C, 0x18C3397C,
 * 0x18C33970, 0x18C3A514 and 0x18C76784 (floats, zero at load, read at run time).
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"

namespace engine::gfxengine::landscape {

namespace {

/* the texture u and v of the vertex at vertex (the vertex record: u at +0x18, v at +0x1C) */
float &VertexTextureU(uint32_t vertex) { return GAME_VAR(float, vertex + 0x18u); }
float &VertexTextureV(uint32_t vertex) { return GAME_VAR(float, vertex + 0x1Cu); }

} /* namespace */

/*
 * 0x18C278C0 (thiscall, one stack argument `index`, ret 4). `self` is the device object (ecx).
 */
void TextureBatch::SelectFirst(GfxDevice *self, int32_t index)
{
    /* 0x18C278C0..0x18C278D5: ebp = (int8)[index + 0x18C3398C] + [0x18CA11D4] */
    int32_t ebp = (int32_t)(int8_t)TextureSelectByte((uint32_t)index);
    ebp = (int32_t)((uint32_t)ebp + (uint32_t)TextureSlotBias());

    /* 0x18C278DB..0x18C27A27: draw the batch and switch the texture when the slot changes */
    Switch(self, ebp);

    /* 0x18C27A2A..0x18C27A30: ecx = [0x18CA11D8], the cursor; every path reaches here with ecx equal to it */
    uint32_t P = VertexEnd();

    /* 0x18C27A30..0x18C27ADA: the u and v of the three vertices at P, P+0x20 and P+0x40 (+0x18 u, +0x1C v).
     * fld A; fld B; fadd st(1) leaves st0 = A + B and st1 = A, so the first store takes the sum and later ones take A. */
    float A = ColumnTempB();
    float B = ColumnStep();
    float S = A + B;
    float C = ColumnScale();

    /* 0x18C27A41..0x18C27A71: past the texture edge (S > C) with [0x18CA11F1] set, the first u is E + C and the split
     * flag [0x18CA11F2] is set; otherwise the first u is S */
    bool wrap = S > C && OddColumn() != 0;
    VertexTextureU(P) = wrap ? ColumnOffset() + C : S;
    if (wrap)
        UvWrapped() = 1;

    /* 0x18C27A74..0x18C27AD3: the other u and v values */
    float D = ColumnTempA();
    float G = ColumnBase();
    VertexTextureV(P) = D + B;
    VertexTextureU(P + 0x20u) = A;
    VertexTextureV(P + 0x20u) = D + B;
    VertexTextureU(P + 0x40u) = A + G;
    VertexTextureV(P + 0x40u) = D;
    VertexEnd() = P + 0x40u;

    /* 0x18C27AD6: cursor -= 0x40 (back to P) */
    VertexEnd() = VertexEnd() - 0x40u;

    /* 0x18C27ADD: ret 4 */
}

/* hook entry of 0x18C278C0 (thiscall on the device, one stack argument, ret 4) */
void CC_THISCALL S4R_TextureBatch_SelectFirst(GfxDevice *self, int32_t index)
{
    TextureBatch::SelectFirst(self, index);
}

} /* namespace engine::gfxengine::landscape */
