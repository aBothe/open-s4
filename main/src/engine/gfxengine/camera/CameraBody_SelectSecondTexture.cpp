/*
 * CameraBody_SelectSecondTexture.cpp - the camera window draw body blocks of SelectSecondTexture, 0x18C2DA8A..0x18C2DD80 (see CameraBody.hpp).
 *
 * Entry: 0x18C2DA8A (the fall-through from EmitFirstTriangle). Every other label of the range is also accepted as an entry, so the
 * dispatcher can start at any jump target of the range; any other address is not an entry and ends the draw.
 *
 * Exits: a jump or a fall-through that leaves the range returns its target address (0x18C2E453, 0x18C2E14D, 0x18C2E149,
 * 0x18C2DEA2, 0x18C2DD8A, 0x18C2DDF0, 0x18C2DE98, 0x18C2DD80). The registers and the stack are written back to the state.
 *
 * Stack model: S[N / 4] is [esp+N] of the camera window draw body (see CameraBody_BeginColumn.cpp). Pushed call arguments are
 * modelled as the addresses they were computed from (the body's own stack slots), so the callees write into the state.
 *
 * Calls:
 *   TextureBatch::SelectSecond(device, index): `mov ecx,[0x18C664F4]; push eax; call 0x18C27AE0`. Thiscall with one stack
 *     argument; the callee ends with `ret 4`, so the caller does not pop. Verified from the callee's own ret (TextureBatch_Second.cpp).
 *     Called with index in eax (0x18C2DB45) or the constant 0x1D (0x18C2DB9E); the device is the dword at 0x18C664F4.
 *   TileTriple::Resolve(p1, p2, p3, p4, sel, out): cdecl with six stack arguments; the caller pops 0x18 (`add esp,0x18`
 *     at 0x18C2DD15). Verified from the callee's own ret (TileTriple.cpp) and from the pushes at 0x18C2DCF0..0x18C2DD0B:
 *       p1 = &[esp+0x30], p2 = &[esp+0x3C], p3 = &[esp+0x68], p4 = &byte 0x18CA11F0, sel = 1, out = &[esp+0x24].
 *     The pointer values were derived from the esp offsets of each push (the lea forms are computed between pushes).
 *
 * Registers after a call: the callees' register effects are not modelled. eax after the BE80 call takes its return value
 * (its low byte is then replaced by the flag at 0x18CA11F0, as the original's `mov al,[...]` does). ecx, edx and the other
 * caller-saved registers (ecx, edx) keep their values from before the call. The blocks after the BE80 call overwrite ecx and
 * edx before they read them; the exits 0x18C2DE98 and 0x18C2DDF0 pass them on as they were, which is not verified.
 *
 * x87: the only x87 instruction of the range is `fstp st(0)` at 0x18C2DA9B, which pops the stack top; no value is kept.
 *
 * Byte flags: the byte register writes (mov cl/al/dl, byte) replace the low byte of the 32-bit register and keep the rest,
 * as the hardware does. On the exit the state's cl, al and dl are set to the low bytes of ecx, eax and edx.
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/camera/CameraBody.hpp"
#include "engine/gfxengine/camera/CameraGlobals.hpp"
#include "engine/gfxengine/landscape/TextureEntry.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/gfxengine/landscape/TileTriple.hpp"

namespace engine::gfxengine::camera {

using namespace engine::gfxengine::landscape;


/* the state write-back before a return to the dispatcher (the byte flags are the low bytes of their registers) */
#define RANGE_C2_EXIT(target)                                                      \
    do {                                                                           \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx;                    \
        st.ebp = ebp; st.edi = edi; st.esi = esi;                                  \
        st.cl = (uint8_t)ecx; st.al = (uint8_t)eax; st.dl = (uint8_t)edx;          \
        return (target);                                                 \
    } while (0)

CameraBlock CameraBody::SelectSecondTexture(CameraBlock addr)
{
    CameraBodyState &st = state_;
    uint32_t *S = st.S;
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx;
    int32_t ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint32_t callRet = 0;                       /* the eax returned by the BE80 call */

    /* the entries of the range: the start, and every jump target of the range */
    switch (addr) {
    case CameraBlock::SelectSecondTexture: goto selectSecondTexture;
    case CameraBlock::SecondTextureFromFirstTriangle: goto fromFirstTriangle;
    case CameraBlock::SecondTextureFromFirstSelect: goto fromFirstSelect;
    default:
        st.result = false;
        return CameraBlock::Done;
    }

selectSecondTexture:
    /* 0x18C2DA8A..0x18C2DA9D: esi = [0x18CA11D8] + 0x20, stored back as the new cursor; edi = [esp+0x3C]; eax = [esp+0x68] */
    esi = VertexEndSigned();
    edi = (int32_t)S[0x3C / 4];
    eax = (int32_t)S[0x68 / 4];
    esi = Add32(esi, 0x20);
    /* 0x18C2DA9B: fstp st(0), the x87 stack pop, has no value to keep */
    VertexEndSigned() = esi;

fromFirstTriangle:
    /* 0x18C2DAA3..0x18C2DAAA: edx = [esp+0xA0] (the entry of EmitFirstTriangle, jmp at 0x18C2DA88) */
    edx = (int32_t)S[0xA0 / 4];

fromFirstSelect:
    /* 0x18C2DAAA..0x18C2DAB1: ecx = [esp+0x84] - 1 (the entry of SelectFirstTexture, je at 0x18C2D099 and jg at 0x18C2D0B0) */
    ecx = (int32_t)S[0x84 / 4];
    ecx = Sub32(ecx, 1);

    /* 0x18C2DAB2..0x18C2DAC0: when [esp+0x48] equals ecx, the flag at 0x18CA11F1 is tested; a set flag leaves the draw path */
    if ((int32_t)S[0x48 / 4] != ecx)
        goto checkBottomClip;
    ecx = SetLow8(ecx, OddColumn());
    if ((uint8_t)ecx != 0)
        RANGE_C2_EXIT(CameraBlock::FlushCheck);

checkBottomClip:
    /* 0x18C2DAC6..0x18C2DADB: ecx = [esp+0x38] >> 16 (sar), saved to [esp+0x28]; ecx -= [esp+0x60]; jle when ecx <= [0x18C3904C] */
    ecx = (int32_t)S[0x38 / 4] >> 16;
    S[0x28 / 4] = (uint32_t)ecx;
    ecx = Sub32(ecx, (int32_t)S[0x60 / 4]);
    if (ecx <= CameraHeight())
        goto classifyTiles;

    /* 0x18C2DADD..0x18C2DAEE: ecx = [esp+0x28] - [esp+0x94]; jg when ecx > [0x18C3904C] */
    ecx = (int32_t)S[0x28 / 4];
    ecx = Sub32(ecx, (int32_t)S[0x94 / 4]);
    if (ecx > CameraHeight())
        RANGE_C2_EXIT(CameraBlock::FlushCheck);

classifyTiles:
    /* 0x18C2DAF4..0x18C2DB20: ecx = ((([esp+0xD0] & 0xFF) | (edx & 0xFF) | ([esp+0xBC] & 0xFF)) * 22); stored to 0x18CA11D4.
     * The lea/shl sequence: edx = x * 5; ecx = x + 2 * edx = x * 11; shl 1 */
    ecx = (int32_t)S[0xD0 / 4];
    edx = (int32_t)((uint32_t)edx & 0xFFu);
    ecx = (int32_t)(((uint32_t)ecx & 0xFFu) | (uint32_t)edx);
    edx = (int32_t)S[0xBC / 4];
    edx = (int32_t)((uint32_t)edx & 0xFFu);
    ecx = (int32_t)((uint32_t)ecx | (uint32_t)edx);
    edx = (int32_t)((uint32_t)ecx * 5u);
    ecx = (int32_t)((uint32_t)ecx + (uint32_t)edx * 2u);
    ecx = (int32_t)((uint32_t)ecx << 1);
    TextureSlotBias() = ecx;

    /* 0x18C2DB26..0x18C2DB3A: ecx = [esp+0x30]; when ecx == eax and eax == edi, the table byte at ecx+0x18C3398C decides */
    ecx = (int32_t)S[0x30 / 4];
    if (ecx != eax)
        goto countTile1C;
    if (eax != edi)
        goto countTile1C;
    edx = SetLow8(edx, landscape::TextureSelectByte((uint32_t)ecx));
    if ((int8_t)(uint8_t)edx < 0)
        goto countTile1C;

    /* 0x18C2DB3C..0x18C2DB4A: the tile update of index eax on the device at 0x18C664F4 (ret 4 callee, no pop) */
    eax = ecx;
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    TextureBatch::SelectSecond(reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>(ecx)), (uint32_t)eax);
    RANGE_C2_EXIT(CameraBlock::TailLoaded);

countTile1C:
    /* 0x18C2DB4F..0x18C2DB6B: edx = (eax == 0x1C) + (edi == 0x1C) + (ecx == 0x1C); saved to [esp+0x14] */
    edx = (eax == 0x1C) ? 1 : 0;
    ebx = (edi == 0x1C) ? 1 : 0;
    edx = Add32(edx, ebx);
    ebx = (ecx == 0x1C) ? 1 : 0;
    edx = Add32(edx, ebx);
    S[0x14 / 4] = (uint32_t)edx;

    /* 0x18C2DB6F..0x18C2DB89: edx = (eax == 0x1D) + (edi == 0x1D) + (ecx == 0x1D) */
    edx = (eax == 0x1D) ? 1 : 0;
    ebx = (edi == 0x1D) ? 1 : 0;
    edx = Add32(edx, ebx);
    ebx = (ecx == 0x1D) ? 1 : 0;
    edx = Add32(edx, ebx);

    /* 0x18C2DB8B..0x18C2DB94: ebx = [esp+0x14] + edx; when that is 3, all three values are the 0x1C/0x1D pair */
    ebx = (int32_t)S[0x14 / 4];
    ebx = Add32(ebx, edx);
    if (ebx != 3)
        goto splitTile1C;

    /* 0x18C2DB96..0x18C2DBA3: the tile update of index 0x1D on the device at 0x18C664F4 */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    TextureBatch::SelectSecond(reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>(ecx)), 0x1Du);
    RANGE_C2_EXIT(CameraBlock::Tail);

splitTile1C:
    /* 0x18C2DBA8..0x18C2DBB2: ebx = [esp+0x14]; when ebx <= 0 or edx <= 0 the replacements are skipped */
    ebx = (int32_t)S[0x14 / 4];
    if (ebx <= 0)
        goto matchFirstSecond;
    if (edx <= 0)
        goto matchFirstSecond;

    /* 0x18C2DBB4..0x18C2DBBE: a 0x1C in ecx becomes 0x1D, stored to [esp+0x30] */
    if (ecx != 0x1C)
        goto splitSecondTile;
    ecx = 0x1D;
    S[0x30 / 4] = (uint32_t)ecx;

splitSecondTile:
    /* 0x18C2DBC2..0x18C2DBCC: a 0x1C in eax becomes 0x1D, stored to [esp+0x68] */
    if (eax != 0x1C)
        goto splitThirdTile;
    eax = 0x1D;
    S[0x68 / 4] = (uint32_t)eax;

splitThirdTile:
    /* 0x18C2DBD0..0x18C2DBDA: a 0x1C in edi becomes 0x1D, stored to [esp+0x3C] */
    if (edi != 0x1C)
        goto matchFirstSecond;
    edi = 0x1D;
    S[0x3C / 4] = (uint32_t)edi;

matchFirstSecond:
    /* 0x18C2DBDE..0x18C2DBE0: ecx == eax selects the table path with the byte table at 0x18C33868 */
    if (ecx != eax)
        goto matchSecondThird;

    /* 0x18C2DBE2..0x18C2DC28: al = [ecx+0x18C33868], dl = [edi+0x18C33868]; ecx = 39 * al + dl; then the table entry */
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(ecx, edi, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x48));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto textureChosen;

matchSecondThird:
    /* 0x18C2DC45..0x18C2DC97: eax == edi (the second table path); the entry is at 0x18CA0940 */
    if (eax != edi)
        goto matchThirdFirst;
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(eax, ecx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x78));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto textureChosen;

matchThirdFirst:
    /* 0x18C2DC99..0x18C2DCEB: ecx == edi (the third table path); the entry is at 0x18CA08E0 */
    if (ecx != edi)
        goto resolveTriple;
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(ecx, eax, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x18));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto textureChosen;

resolveTriple:
    /* 0x18C2DCF0..0x18C2DD0B: the cdecl call of BE80 with its six arguments, pushed last to first:
     * p1 = &[esp+0x30], p2 = &[esp+0x3C], p3 = &[esp+0x68], p4 = &byte 0x18CA11F0, sel = 1, out = &[esp+0x24] */
    callRet = TileTriple::Resolve(reinterpret_cast<int32_t *>(&S[0x30 / 4]),
                                       reinterpret_cast<int32_t *>(&S[0x3C / 4]),
                                       reinterpret_cast<int32_t *>(&S[0x68 / 4]),
                                       reinterpret_cast<uint8_t *>(uintptr_t((GFX_ADDR(S4R_landscapeState) + 0x28))),
                                       1u,
                                       &S[0x24 / 4]);

    /* 0x18C2DD10..0x18C2DD1A: the call's caller pops 0x18; al = the flag at 0x18CA11F0 (the low byte of the returned eax);
     * a set flag leaves the draw path */
    eax = SetLow8((int32_t)callRet, TextureFlagByte());
    if ((uint8_t)eax != 0)
        RANGE_C2_EXIT(CameraBlock::SecondTriangleNewSlot);

    /* 0x18C2DD20..0x18C2DD2A: ecx = [esp+0x30] (set by BE80), edx = [esp+0x68]; a difference leaves the range */
    ecx = (int32_t)S[0x30 / 4];
    edx = (int32_t)S[0x68 / 4];
    if (ecx != edx)
        RANGE_C2_EXIT(CameraBlock::SecondTriangleCheckSlot);

    /* 0x18C2DD30..0x18C2DD7A: the table entry from al = [ecx+0x18C33868] and dl = [[esp+0x3C]+0x18C33868] */
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(ecx, (int32_t)S[0x3C / 4], ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x48));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    /* 0x18C2DD80: the next block (the start of EmitSecondTriangle) */
    RANGE_C2_EXIT(CameraBlock::EmitSecondTriangle);

textureChosen:
    /* 0x18C2DC2E..0x18C2DC38: dl = the flag at 0x18CA11F0; [esp+0x24] = ecx; a clear flag goes to 0x18C2DD8A */
    edx = SetLow8(edx, TextureFlagByte());
    S[0x24 / 4] = (uint32_t)ecx;
    if ((uint8_t)edx == 0)
        RANGE_C2_EXIT(CameraBlock::SecondTriangleLoaded);

    /* 0x18C2DC3A..0x18C2DC40: a set flag goes to 0x18C2DEA2 */
    RANGE_C2_EXIT(CameraBlock::SecondTriangleNewSlotLoaded);
}

#undef RANGE_C2_EXIT

} // namespace engine::gfxengine::camera
