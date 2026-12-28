/*
 * VertexTemplates.cpp - the landscape vertex templates (0x18C27780) and the texture slot reset (0x18C27890) of
 * GfxEngine.dll (image base 0x18C00000).
 *
 * Floating point: the original adds with x87 under the game's control word 0x0C7F (single precision, toward zero);
 * ChopToFloat cuts the exact sum the same way.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxDrawBuffers.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/VertexTemplates.hpp"

namespace engine::gfxengine::landscape {

namespace {

/* a float of a vertex template record (the stores of Build are at the record's start minus 4 and plus 0, 4, 8, 0xC, 0x10) */
float &VertexTemplateFloatAt(uint32_t address) { return GAME_VAR(float, address); }

} /* namespace */

/*
 * 0x18C2BB80 (cdecl, four stack arguments; the caller pops them with add esp,0x10, plain ret). It writes the three
 * corners of a template record into out: 0x60 bytes (three vertices of 32 bytes), of which the u and v values at
 * +0x18/0x1C, +0x38/0x3C and +0x58/0x5C are read back by Build. The switch on c (0..5, unsigned: any other value
 * returns at once) uses x = a and y = b; the constants are 0.25, 0.125, 0.0625 and 1.0 and every value is exact in
 * single precision for the integer grid inputs of Build, so plain float arithmetic gives the x87 results.
 * Element index = byte offset / 4 (out[6] is +0x18, out[7] +0x1C, out[14] +0x38, out[15] +0x3C, out[22] +0x58,
 * out[23] +0x5C).
 */
void CC_CDECL VertexTemplates::BuildCorner(float *out, float b, float a, int32_t c)
{
    const float x = a;
    const float y = b;
    const float qx = 0.25f * x;
    const float qy = 0.25f * y;
    const float qx1 = 0.25f * (x + 1.0f); /* 0.25 * (a + 1) */
    const float qy1 = 0.25f * (y + 1.0f); /* 0.25 * (b + 1) */

    switch (static_cast<uint32_t>(c)) {
    case 0:
        out[6] = qy + 0.1875f;
        out[7] = qx1;
        out[14] = qy + 0.0625f;
        out[15] = qx1;
        out[22] = qy + 0.125f;
        out[23] = qx1 - 0.125f;
        return;

    case 1:
        out[6] = qy + 0.125f;
        out[7] = qx + 0.125f;
        out[14] = qy + 0.0625f;
        out[15] = qx1;
        out[22] = qy;
        out[23] = qx + 0.125f;
        return;

    case 2:
        out[6] = qy + 0.125f;
        out[7] = qx + 0.125f;
        out[14] = qy;
        out[15] = qx + 0.125f;
        out[22] = qy + 0.0625f;
        out[23] = qx;
        return;

    case 3:
        out[6] = qy + 0.1875f;
        out[7] = qx;
        out[14] = qy + 0.125f;
        out[15] = qx + 0.125f;
        out[22] = qy + 0.0625f;
        out[23] = qx;
        return;

    case 4:
        out[6] = qy1;
        out[7] = qx + 0.125f;
        out[14] = qy + 0.125f;
        out[15] = qx + 0.125f;
        out[22] = qy + 0.1875f;
        out[23] = qx;
        return;

    case 5:
        out[6] = qy1;
        out[7] = qx + 0.125f;
        out[14] = qy + 0.1875f;
        out[15] = qx1;
        out[22] = qy + 0.125f;
        out[23] = qx + 0.125f;
        return;

    default:
        return;
    }
}

/*
 * 0x18C27780 (thiscall in the listing, ecx unused, one stack argument, ret 4): the template table of 4 blocks of
 * 4 x 6 records. The block pointer p runs from 0x18CA08CC in steps of 0x90 (a = 0..3, while p < 0x18CA0B0C); the
 * row pointer q runs from p in steps of 0x240 (b = 0..3); the record c = 0..5 writes six floats at q + 0x18 * c:
 * the sums of the output of 0x18C2BB80 and k, where k = 2^-9 (0x3B000000) when the landscape hardware bit is set,
 * else 0.
 */
void VertexTemplates::Build(uint32_t arg)
{
    (void)arg; /* the listing never reads the stack argument; ret 4 only pops it */

    const float k = LandscapeHardwareActive() ? 0.001953125f : 0.0f; /* 0x3B000000 = 2^-9 */

    /* the 0x60 bytes of the frame above the locals: the output of 0x18C2BB80 */
    float out[0x60 / sizeof(float)];

    uint32_t p = (GFX_ADDR(S4R_vertexTemplates) + 0x4); /* the block pointer, from the prologue */
    for (int32_t a = 0; p < (GFX_ADDR(S4R_vertexTemplates) + 0x244); ++a, p += 0x90u) {
        uint32_t q = p; /* the row pointer */
        for (int32_t b = 0; b < 4; ++b, q += 0x240u) {
            for (int32_t c = 0; c < 6; ++c) {
                BuildCorner(out, static_cast<float>(b), static_cast<float>(a), c);

                /* the record starts at r; the six stores are at r - 4, r, r + 4, r + 8, r + 0xC and r + 0x10 */
                const uint32_t r = q + 0x18u * static_cast<uint32_t>(c);
                VertexTemplateFloatAt(r - 4u) = static_cast<float>(ChopToFloat(static_cast<double>(out[0x18 / 4]) + k));
                VertexTemplateFloatAt(r + 0u) = static_cast<float>(ChopToFloat(static_cast<double>(out[0x1C / 4]) + k));
                VertexTemplateFloatAt(r + 4u) = static_cast<float>(ChopToFloat(static_cast<double>(out[0x38 / 4]) + k));
                VertexTemplateFloatAt(r + 8u) = static_cast<float>(ChopToFloat(static_cast<double>(out[0x3C / 4]) + k));
                VertexTemplateFloatAt(r + 0xCu) = static_cast<float>(ChopToFloat(static_cast<double>(out[0x58 / 4]) + k));
                VertexTemplateFloatAt(r + 0x10u) = static_cast<float>(ChopToFloat(static_cast<double>(out[0x5C / 4]) + k));
            }
        }
    }
}

/*
 * 0x18C27890 (no stack arguments, plain ret): the texture slot is 0, the texel base of the software triangle routine
 * is the entry 0x18CA0804 of the slot table, and the slot-address global 0x18CA155C takes the base 0x18CA11EC
 * (TextureBatch::Bind computes it as (slot << 11) + that base for the other slots).
 */
void VertexTemplates::ResetTextureSlot()
{
    const uint32_t slotZeroPixels = TexturePixelTable(0);
    const uint32_t slotBase = GfxDrawBuffers::LuminanceTables();

    TextureSlot() = 0;
    TexturePixels() = slotZeroPixels;
    TemplateWord() = slotBase;
}

} /* namespace engine::gfxengine::landscape */

namespace engine::gfxengine {

void CC_CDECL S4R_VertexTemplates_BuildCorner(float *out, float b, float a, int32_t c)
{
    landscape::VertexTemplates::BuildCorner(out, b, a, c);
}

} /* namespace engine::gfxengine */
