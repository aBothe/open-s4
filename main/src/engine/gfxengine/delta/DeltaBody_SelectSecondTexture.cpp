/*
 * DeltaBody_SelectSecondTexture.cpp - the delta draw blocks of SelectSecondTexture, 0x18C26AAA..0x18C26DB0 (see DeltaBody.hpp).
 *
 * Entries: 0x18C26AAA (the start of the range, from the dispatcher) and 0x18C26AC3 (the jump target of the EmitFirstTriangle
 * block at 0x18C26AA8 and of the jumps at 0x18C260C1, 0x18C260DB and 0x18C260F1). Any other address is not an entry and ends
 * the draw.
 *
 * Exits: a jump or a fall-through that leaves the range returns its target address: 0x18C27477, 0x18C2717D, 0x18C27179,
 * 0x18C26DBA, 0x18C26ED2, 0x18C26EC8, 0x18C26E20 and 0x18C26DB0 (the fall-through at the end of the range). The registers
 * and the stack are written back to the state.
 *
 * Stack model: S[N / 4] is [esp+N] at the level after the prologue. Inside the push sequence of the TileTriple::Resolve
 * call (0x18C26D20..0x18C26D3B) an [esp+N] written with k bytes pushed is S[(N - k) / 4]; the lea forms are taken at the
 * level where they are written.
 *
 * Calls:
 *   TextureBatch::SelectSecond(device, index): `mov ecx,[0x18C664F4]; push index; call 0x18C27AE0`. Thiscall with one stack
 *     argument; the callee ends with `ret 4`, so the caller does not pop. The device is GfxDevice::Current().
 *   TileTriple::Resolve(p1, p2, p3, p4, sel, out): cdecl with six stack arguments; the caller pops 0x18 (`add esp,0x18`
 *     at 0x18C26D45). Pushes at 0x18C26D28..0x18C26D3A: p1 = &S[0x30], p2 = &S[0x2C], p3 = &S[0x48], p4 = &byte 0x18CA11F0,
 *     sel = 1, out = &S[0x20].
 *
 * Registers after a call: the callees' register effects are not modelled, except that eax after the Resolve call takes its
 * return value with its low byte replaced by the flag at 0x18CA11F0 (`mov al,[...]`). ecx and edx are reloaded from the
 * stack after Resolve. After the SelectSecond calls ecx is the device and the other registers keep their values (not verified).
 *
 * Byte flags: the byte register writes (mov al/cl/dl, byte) replace the low byte of the 32-bit register and keep the rest.
 *
 * Labels: each `L18C2xxxx:` is the original address of the first instruction of that block.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/delta/DeltaBody.hpp"
#include "engine/gfxengine/landscape/TextureEntry.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/gfxengine/landscape/TileTriple.hpp"

namespace engine::gfxengine::delta {

/* the state write-back before a return to the dispatcher */
#define DELTA_C2_EXIT(target)                                                      \
    do {                                                                           \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx;                    \
        st.ebp = ebp; st.edi = edi; st.esi = esi;                                  \
        return (target);                                                 \
    } while (0)

DeltaBlock DeltaBody::SelectSecondTexture(DeltaBlock addr)
{
    using namespace landscape;

    DeltaBodyState &st = state_;
    uint32_t *S = st.S;
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);   /* byte view of the stack: B[N] is [esp+N] */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx;
    int32_t ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint32_t callRet = 0;                             /* the eax returned by the Resolve call */

    /* the entries of the range: the start, and the one jump target of the range that code outside it jumps to */
    switch (addr) {
    case DeltaBlock::SelectSecondTexture: goto selectSecondTexture;
    case DeltaBlock::SecondTextureFromFirstTriangle: goto fromFirstTriangle;
    default:
        st.result = false;
        return DeltaBlock::Done;
    }

selectSecondTexture:
    /* 0x18C26AAA..0x18C26AC2: esi = [0x18CA11D8] + 0x20, stored back as the new cursor; edi = [esp+0x30]; ecx = [esp+0x48];
     * fstp st(0), the x87 stack pop, has no value to keep */
    esi = VertexEndSigned();
    edi = (int32_t)S[0x30 / 4];
    ecx = (int32_t)S[0x48 / 4];
    esi = Add32(esi, 0x20);
    VertexEndSigned() = esi;

fromFirstTriangle:
    /* 0x18C26AC3..0x18C26AD4: edx = [esp+0xA0] - 1; eax = [esp+0x88]; when they are equal, the flag at 0x18CA11F1 decides */
    edx = (int32_t)S[0xA0 / 4];
    eax = (int32_t)S[0x88 / 4];
    edx = Sub32(edx, 1);
    if (eax != edx)
        goto checkBottomClip;
    /* 0x18C26AD6..0x18C26ADD: al = the flag at 0x18CA11F1; a set flag leaves the draw path */
    eax = SetLow8(eax, OddColumn());
    if ((uint8_t)eax != 0)
        DELTA_C2_EXIT(DeltaBlock::FlushCheck);

checkBottomClip:
    /* 0x18C26AE3..0x18C26AF0: eax = [esp+0x3C] >> 16 (sar); edx = eax - [esp+0x50]; jle when edx <= [0x18C38FDC] */
    eax = (int32_t)S[0x3C / 4] >> 16;
    edx = Sub32(eax, (int32_t)S[0x50 / 4]);
    if (edx <= RenderConfig().height)
        goto classifyTiles;
    /* 0x18C26AF8..0x18C26B09: eax -= [esp+0x84]; jg leaves when eax > [0x18C38FDC] */
    edx = (int32_t)S[0x84 / 4];
    eax = Sub32(eax, edx);
    edx = RenderConfig().height;
    if (eax > edx)
        DELTA_C2_EXIT(DeltaBlock::FlushCheck);

classifyTiles:
    /* 0x18C26B0F..0x18C26B1F: al = [esp+0x13] | dl, with dl = [esp+0x11] and then [esp+0x27]; a zero result leaves the draw */
    eax = SetLow8(eax, B[0x13]);
    edx = SetLow8(edx, B[0x11]);
    eax = SetLow8(eax, (uint8_t)((uint32_t)eax | (uint32_t)edx));
    edx = SetLow8(edx, B[0x27]);
    eax = SetLow8(eax, (uint8_t)((uint32_t)eax | (uint32_t)edx));
    if ((uint8_t)eax == 0)
        DELTA_C2_EXIT(DeltaBlock::FlushCheck);

    /* 0x18C26B25..0x18C26B5D: eax = ((([esp+0xB0] & 0xFF) | ([esp+0x94] & 0xFF)) | ([esp+0x90] & 0xFF)) * 22;
     * edx = [esp+0x2C]; stored to 0x18CA11D4. The lea sequence: edx = x * 5; eax = x + 2 * edx = x * 11; shl 1 */
    eax = (int32_t)S[0xB0 / 4];
    edx = (int32_t)S[0x94 / 4];
    eax = (int32_t)((uint32_t)eax & 0xFFu);
    edx = (int32_t)((uint32_t)edx & 0xFFu);
    eax = (int32_t)((uint32_t)eax | (uint32_t)edx);
    edx = (int32_t)S[0x90 / 4];
    edx = (int32_t)((uint32_t)edx & 0xFFu);
    eax = (int32_t)((uint32_t)eax | (uint32_t)edx);
    edx = (int32_t)((uint32_t)eax * 5u);
    eax = (int32_t)((uint32_t)eax + (uint32_t)edx * 2u);
    edx = (int32_t)S[0x2C / 4];
    eax = (int32_t)((uint32_t)eax << 1);
    TextureSlotBias() = eax;
    /* 0x18C26B5B..0x18C26B66: edi == ecx and ecx == edx select the byte table at 0x18C3398C */
    if (edi != ecx)
        goto countTile1C;
    if (ecx != edx)
        goto countTile1C;
    /* 0x18C26B68..0x18C26B70: al = [edi + 0x18C3398C]; a negative byte (jl) goes to the counting */
    eax = SetLow8(eax, landscape::TextureSelectByte((uint32_t)edi));
    if ((int8_t)(uint8_t)eax < 0)
        goto countTile1C;
    /* 0x18C26B72..0x18C26B7E: the tile update of index edi on the device at 0x18C664F4 (ret 4 callee, no pop) */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    TextureBatch::SelectSecond(reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>((uint32_t)ecx)), (uint32_t)edi);
    DELTA_C2_EXIT(DeltaBlock::TailLoaded);

countTile1C:
    /* 0x18C26B83..0x18C26BBD: eax = how many of ecx, edx, edi are 0x1C; [esp+0x14] = that count; then eax = how many are
     * 0x1D, and ebx = [esp+0x14] + eax */
    eax = (ecx == 0x1C) ? 1 : 0;
    ebx = (edx == 0x1C) ? 1 : 0;
    eax = Add32(eax, ebx);
    ebx = (edi == 0x1C) ? 1 : 0;
    eax = Add32(eax, ebx);
    S[0x14 / 4] = (uint32_t)eax;
    eax = (ecx == 0x1D) ? 1 : 0;
    ebx = (edx == 0x1D) ? 1 : 0;
    eax = Add32(eax, ebx);
    ebx = (edi == 0x1D) ? 1 : 0;
    eax = Add32(eax, ebx);
    ebx = (int32_t)S[0x14 / 4];
    ebx = Add32(ebx, eax);
    /* 0x18C26BC5..0x18C26BD7: when the total is 3, the tile update of index 0x1D on the device (ret 4 callee, no pop) */
    if (ebx != 3)
        goto splitTile1C;
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    TextureBatch::SelectSecond(reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>((uint32_t)ecx)), 0x1Du);
    DELTA_C2_EXIT(DeltaBlock::Tail);

splitTile1C:
    /* 0x18C26BDC..0x18C26BE6: ebx = [esp+0x14]; when ebx <= 0 or eax <= 0 the replacements are skipped */
    ebx = (int32_t)S[0x14 / 4];
    if (ebx <= 0)
        goto matchFirstSecond;
    if (eax <= 0)
        goto matchFirstSecond;
    /* 0x18C26BE8..0x18C26BF2: an edi of 0x1C becomes 0x1D, stored to [esp+0x30] */
    if (edi != 0x1C)
        goto splitSecondTile;
    edi = 0x1D;
    S[0x30 / 4] = (uint32_t)edi;

splitSecondTile:
    /* 0x18C26BF6..0x18C26C00: an ecx of 0x1C becomes 0x1D, stored to [esp+0x48] */
    if (ecx != 0x1C)
        goto splitThirdTile;
    ecx = 0x1D;
    S[0x48 / 4] = (uint32_t)ecx;

splitThirdTile:
    /* 0x18C26C04..0x18C26C0E: an edx of 0x1C becomes 0x1D, stored to [esp+0x2C] */
    if (edx != 0x1C)
        goto matchFirstSecond;
    edx = 0x1D;
    S[0x2C / 4] = (uint32_t)edx;

matchFirstSecond:
    /* 0x18C26C12..0x18C26C14: edi == ecx selects the first table path */
    if (edi != ecx)
        goto matchSecondThird;

    /* 0x18C26C16..0x18C26C60: pair = [edi + 0x18C33868] * 39 + [edx + 0x18C33868]; the entry is in the table at 0x18CA0910 */
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(edi, edx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x48));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
        edx = (int32_t)TextureEntry::EntryByte(t.address, 0);
    }

textureChosen:
    /* 0x18C26C62..0x18C26C74: dl = the flag at 0x18CA11F0; [esp+0x20] = ecx; a clear flag leaves to 0x18C26DBA, a set one to
     * 0x18C26ED2 */
    edx = SetLow8(edx, landscape::TextureFlagByte());
    S[0x20 / 4] = (uint32_t)ecx;
    if ((uint8_t)edx == 0)
        DELTA_C2_EXIT(DeltaBlock::SecondTriangleLoaded);
    DELTA_C2_EXIT(DeltaBlock::SecondTriangleNewSlotLoaded);

matchSecondThird:
    /* 0x18C26C79..0x18C26C7B: ecx == edx (and edi != ecx) selects the second table path */
    if (ecx != edx)
        goto matchThirdFirst;
    /* 0x18C26C7D..0x18C26CC9: pair = [ecx + 0x18C33868] * 39 + [edi + 0x18C33868]; the entry is in the table at 0x18CA0940 */
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(ecx, edi, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x78));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
        edx = (int32_t)TextureEntry::EntryByte(t.address, 0);
    }
    goto textureChosen;

matchThirdFirst:
    /* 0x18C26CCB..0x18C26CCD: edi == edx (ecx != edx) selects the third table path */
    if (edi != edx)
        goto resolveTriple;
    /* 0x18C26CCF..0x18C26D1B: pair = [edi + 0x18C33868] * 39 + [ecx + 0x18C33868]; the entry is in the table at 0x18CA08E0 */
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(edi, ecx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x18));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
        edx = (int32_t)TextureEntry::EntryByte(t.address, 0);
    }
    goto textureChosen;

resolveTriple:
    /* 0x18C26D20..0x18C26D3B: the cdecl call of TileTriple::Resolve, pushed last to first:
     * out = &[esp+0x20] (lea at level 0), sel = 1, p4 = 0x18CA11F0, p3 = &[esp+0x48] (lea at level 0, pushed third),
     * p2 = &[esp+0x2C] (lea at level 12 of [esp+0x38]), p1 = &[esp+0x30] (lea at level 16 of [esp+0x40]) */
    callRet = TileTriple::Resolve(reinterpret_cast<int32_t *>(&S[0x30 / 4]),
                                  reinterpret_cast<int32_t *>(&S[0x2C / 4]),
                                  reinterpret_cast<int32_t *>(&S[0x48 / 4]),
                                  reinterpret_cast<uint8_t *>(uintptr_t((GFX_ADDR(S4R_landscapeState) + 0x28))),
                                  1u,
                                  &S[0x20 / 4]);

    /* 0x18C26D40..0x18C26D48: al = the flag at 0x18CA11F0 (the low byte of the returned eax); the caller pops 0x18;
     * a set flag goes to 0x18C26EC8 */
    eax = SetLow8((int32_t)callRet, landscape::TextureFlagByte());
    if ((uint8_t)eax != 0)
        DELTA_C2_EXIT(DeltaBlock::SecondTriangleNewSlot);
    /* 0x18C26D50..0x18C26D5A: ecx = [esp+0x30], edx = [esp+0x48]; a difference goes to 0x18C26E20 */
    ecx = (int32_t)S[0x30 / 4];
    edx = (int32_t)S[0x48 / 4];
    if (ecx != edx)
        DELTA_C2_EXIT(DeltaBlock::SecondTriangleCheckSlot);

    /* 0x18C26D60..0x18C26DAA: pair = [ecx + 0x18C33868] * 39 + [[esp+0x2C] + 0x18C33868]; the entry is in the table at
     * 0x18CA0910; the block falls through to the next one at 0x18C26DB0 */
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(ecx, (int32_t)S[0x2C / 4], ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x48));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
        edx = (int32_t)TextureEntry::EntryByte(t.address, 0);
    }
    /* 0x18C26DB0: the next block (the start of EmitSecondTriangle) */
    DELTA_C2_EXIT(DeltaBlock::EmitSecondTriangle);
}

#undef DELTA_C2_EXIT

} // namespace engine::gfxengine::delta
