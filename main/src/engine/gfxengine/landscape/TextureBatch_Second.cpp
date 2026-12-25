/*
 * TextureBatch_Second.cpp - TextureBatch::SelectSecond, 0x18C27AE0 of GfxEngine.dll (no hook: the body calls it).
 *
 * Convention (from the prologue and the ret of 0x18C27AE0): thiscall. ECX is the device object (the 0x76C-byte object at
 * 0x18C664F4, `mov edi,ecx`), and there is one stack argument, the table index (`mov eax,[esp+4]` on entry), which the
 * callee pops: `ret 4`. The original returns nothing useful in eax.
 *
 * The float work uses double for the intermediate sums (x87 keeps 64-bit mantissas; a float store rounds the result),
 * so a stored value equals the original's up to the rounding of a double sum of two floats (exact in practice).
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxConstants.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"

namespace engine::gfxengine::landscape {

namespace {

inline float &FloatAt(uint32_t addr) { return GAME_VAR(float, addr); }

} // namespace

/*
 * 0x18C27AE0 (rebuilt): thiscall (device in the first argument here), one stack argument (index), ret 4.
 */
void TextureBatch::SelectSecond(GfxDevice *device, uint32_t index)
{
    /* 0x18C27AE7..0x18C27AF5: ebp = (int8)[index + 0x18C3398C] + [0x18CA11D4] */
    int32_t ebp = (int32_t)(int8_t)TextureSelectByte((uint32_t)index) + TextureSlotBias();

    /* 0x18C27AFB..0x18C27C47: draw the batch and switch the texture when the slot changes */
    Switch(device, ebp);

    /* 0x18C27C4A..0x18C27C5E: the float constants. V = [0x18C76788]; Q = V + [0x18C3396C] + [0x18C33970].
     * The stack argument slot (esp+4 after the pops) receives V here; later code reads and writes it again (argF). */
    float V = FloatAt((GFX_ADDR(S4R_previousScroll) + 0x10));
    float c1 = constants::kColumnStep;
    float c2 = constants::kColumnBase;
    float T = FloatAt((GFX_ADDR(S4R_previousScroll) + 0xC));
    float K = constants::kColumnScale;
    float argF = V;
    double Q = ((double)V + (double)c1) + (double)c2;

    /* 0x18C27C69..0x18C27C74: fcom [0x18C3397C]; the greater branch is taken only when Q > K (C0 and C3 clear) */
    float R1;
    if (Q > (double)K) {
        /* 0x18C27C76: flag 0x18CA11F1 chooses between the two results */
        if (OddColumn() == 0) {
            /* 0x18C27C7F..0x18C27C94: R1 = [0x18C3A514] + K; the flag 0x18CA11F2 is set */
            R1 = (float)((double)ColumnOffset() + (double)K);
            UvWrapped() = 1;
        } else {
            /* 0x18C27C96..0x18C27CA6: R1 = Q - K; the stack argument becomes argF - K */
            R1 = (float)(Q - (double)K);
            argF = (float)((double)argF - (double)K);
        }
    } else {
        /* 0x18C27C74 (jne taken): R1 = Q */
        R1 = (float)Q;
    }

    /* 0x18C27CAA..0x18C27CB2: [P0+0x18] = R1 and [P0+0x1C] = T, where P0 = [0x18CA11D8] */
    uint32_t p0 = VertexEnd();
    FloatAt(p0 + 0x18) = R1;
    FloatAt(p0 + 0x1C) = T;

    /* 0x18C27CC1..0x18C27CD3: P1 = P0 + 0x20; [P1+0x18] = c1 + argF; [0x18CA11D8] = P1 */
    uint32_t p1 = p0 + 0x20;
    VertexEnd() = p1;
    FloatAt(p1 + 0x18) = (float)((double)c1 + (double)argF);

    /* 0x18C27CDB..0x18C27CE7: [P1+0x1C] = T + c1 */
    FloatAt(p1 + 0x1C) = (float)((double)T + (double)c1);

    /* 0x18C27CF0..0x18C27D02: P2 = P1 + 0x20; [P2+0x18] = c2 + argF; [0x18CA11D8] = P2 */
    uint32_t p2 = p1 + 0x20;
    VertexEnd() = p2;
    FloatAt(p2 + 0x18) = (float)((double)c2 + (double)argF);

    /* 0x18C27D0A..0x18C27D15: [P2+0x1C] = T */
    FloatAt(p2 + 0x1C) = T;

    /* 0x18C27D18: [0x18CA11D8] -= 0x40 (back to P0); 0x18C27D1F: ret 4 */
    VertexEnd() = p2 - 0x40;
}

/* hook entry of 0x18C27AE0 (thiscall on the device, one stack argument, ret 4) */
void CC_THISCALL S4R_TextureBatch_SelectSecond(GfxDevice *self, uint32_t index)
{
    TextureBatch::SelectSecond(self, index);
}

} // namespace engine::gfxengine::landscape
