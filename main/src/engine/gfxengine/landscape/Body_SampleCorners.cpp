/*
 * Body_SampleCorners.cpp - the landscape draw body blocks of SampleCorners, [0x18C23ADB, 0x18C23DB9) of GfxEngine.dll
 * (see Body.hpp). Entered from the body's flag test at [esp+0x1B] (0x18C23ADB) and from the row
 * branch to 0x18C23BC9. Blocks outside the range return their address to the dispatcher; the draw's own ret does not
 * occur in this range.
 *
 * Stack model: S[N / 4] is [esp+N] of the body (see Body_BeginColumn.cpp). The byte view B is [esp+N] for byte access.
 * Registers: eax..esi are locals copied from st at the top and copied back before each return. al, cl and dl are the
 * flags of the tile tests, as in the body: a write to al/dl only sets the flag (the e-register is not changed, nothing
 * in this range reads the low byte of a register it has set as a flag).
 *
 * Calls: SampleCorners makes no calls (no call instruction in 0x18C23ADB..0x18C23DB9).
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block; the gotos are the
 * original jumps. All variables are declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/landscape/Body.hpp"
#include "engine/gfxengine/landscape/CornerSample.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine::landscape {

uint32_t Body::SampleCorners(uint32_t addr)
{
    BodyState &st = state_;
    uint32_t *S = st.S;                                   /* [esp+N] = S[N / 4] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);       /* byte view: [esp+N] = B[N] */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t cl = st.cl, al = st.al, dl = st.dl;

/* copies the registers back into st and leaves the range at target (the dispatcher runs the block there) */
#define LEAVE(target)                                                                   \
    do {                                                                                \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;          \
        st.edi = edi; st.esi = esi; st.cl = cl; st.al = al; st.dl = dl;                \
        return (uint32_t)(target);                                                      \
    } while (0)

    /* the entries of this range: the body's entries and the jump targets inside the range */
    switch (addr) {
    case 0x18C23ADB: goto L18C23ADB;
    case 0x18C23BC9: goto L18C23BC9;
    case 0x18C23BFA: goto L18C23BFA;
    case 0x18C23C28: goto L18C23C28;
    case 0x18C23C42: goto L18C23C42;
    case 0x18C23C47: goto L18C23C47;
    case 0x18C23C5C: goto L18C23C5C;
    case 0x18C23C92: goto L18C23C92;
    case 0x18C23D8A: goto L18C23D8A;
    default:
        /* not an entry of this range: nothing to run; the draw is reported as not drawn */
        st.result = false;
        return 0;
    }

L18C23ADB:
    /* 0x18C23ADB..0x18C23AE1: al = [esp+0x1B]; when clear, the draw goes to the column block at 0x18C23BC9 */
    al = B[0x1B];
    if (al == 0)
        goto L18C23BC9;

    /* 0x18C23AE7..0x18C23BC7: the second corner */
    {
        const CornerSample c = CornerSample::At(edi, GAME_VAR(int32_t, 0x18CA11F8));
        S[0x44 / 4] = (uint32_t)c.lift;
        S[0x98 / 4] = c.diffuse;
        S[0x94 / 4] = c.specular;
        S[0x40 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xCC] = c.flagged;
    }
    goto L18C23BFA;

L18C23BC9:
    /* 0x18C23BC9..0x18C23BF2: the corner outside the map */
    {
        const CornerSample c = CornerSample::Outside();
        S[0x44 / 4] = (uint32_t)c.lift;
        S[0x98 / 4] = c.diffuse;
        S[0x94 / 4] = c.specular;
        S[0x40 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xCC] = c.flagged;
    }

L18C23BFA:
    /* 0x18C23BFA..0x18C23C0B: the column is compared with the limit at [esp+0x88]; past it, the draw goes to 0x18C2549A */
    eax = (int32_t)S[0x34 / 4];
    ecx = (int32_t)S[0x88 / 4];
    S[0x4C / 4] = (uint32_t)eax;
    if (eax >= ecx)
        LEAVE(0x18C2549A);

    /* 0x18C23C11..0x18C23C3B: [esp+0xE0] = [esp+0xD8] + [esp+0xDC]; edi = [esp+0xB8]; the flag at [esp+0x13] is set for 0 <= edi < stride */
    ecx = (int32_t)S[0xD8 / 4];
    edx = (int32_t)S[0xDC / 4];
    ecx = ecx + edx;
    S[0xE0 / 4] = (uint32_t)ecx;

L18C23C28:
    /* 0x18C23C28..0x18C23C3B: entered from EmitSecondTriangle (its return of 0x18C23C28); edi = [esp+0xB8] */
    edi = (int32_t)S[0xB8 / 4];
    ecx = MapStride();
    if (edi < 0)
        goto L18C23C42;                                   /* test edi,edi; jl */
    B[0x13] = 1;                                          /* mov byte [esp+0x13],1 (flags from the cmp below) */
    if (edi < ecx)
        goto L18C23C47;                                   /* cmp edi,ecx; jl */

L18C23C42:
    B[0x13] = 0;

L18C23C47:
    /* 0x18C23C47..0x18C23C5A: dl = 0 <= [esp+0xF8] < stride */
    eax = (int32_t)S[0xF8 / 4];
    if (eax < 0)
        goto L18C23C5A;
    if (eax >= ecx)
        goto L18C23C5A;
    dl = 1;
    goto L18C23C5C;

L18C23C5A:
    dl = 0;

L18C23C5C:
    /* 0x18C23C5C..0x18C23C79: al = 0 <= [0x18CA11F1] + [esp+0x4C] + 1 < stride; the row limit sets the flag 0x18CA11F8 to 15 */
    ebp = (int32_t)S[0x4C / 4];
    eax = OddColumn();                  /* xor eax; mov al,[0x18CA11F1] */
    eax = (int32_t)((uint32_t)eax + (uint32_t)ebp + 1u);  /* lea eax,[eax+ebp+1] */
    if (eax < 0)
        goto L18C23C77;
    if (eax >= ecx)
        goto L18C23C77;
    al = 1;
    goto L18C23C79;

L18C23C77:
    al = 0;

L18C23C79:
    ecx = GAME_VAR(int32_t, 0x18C3A510);
    B[0x1B] = al;
    ecx = (int32_t)((uint32_t)ecx - 1u);                  /* dec ecx */
    if (edi != ecx)
        goto L18C23C92;                                   /* cmp edi,ecx; jne */
    GAME_VAR(int32_t, 0x18CA11F8) = 0xF;

L18C23C92:
    /* 0x18C23C92..0x18C23C9B: ebp = [esp+0x70] + 4, the tile pointer of the column; al and dl must both be set */
    ebp = (int32_t)((uint32_t)S[0x70 / 4] + 4u);          /* mov ebp,[esp+0x70]; add ebp,4 */
    if (al == 0)
        goto L18C23D8A;                                   /* test al,al; je */
    if (dl == 0)
        goto L18C23D8A;                                   /* test dl,dl; je */

    /* 0x18C23CA9..0x18C23D88: the third corner; its drawn kind stays in edi */
    {
        const CornerSample c = CornerSample::At(ebp, GAME_VAR(int32_t, 0x18CA11F8));
        S[0xA4 / 4] = (uint32_t)c.lift;
        S[0x34 / 4] = c.diffuse;
        S[0x68 / 4] = c.specular;
        S[0x3C / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0x8C] = c.flagged;
        edi = static_cast<int32_t>(c.drawnKind);
    }
    LEAVE(0x18C23DB9);

L18C23D8A:
    /* 0x18C23D8A..0x18C23DB1: the corner outside the map */
    {
        const CornerSample c = CornerSample::Outside();
        S[0xA4 / 4] = (uint32_t)c.lift;
        S[0x34 / 4] = c.diffuse;
        S[0x68 / 4] = c.specular;
        S[0x3C / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0x8C] = c.flagged;
        edi = static_cast<int32_t>(c.drawnKind);
    }
    LEAVE(0x18C23DB9);

#undef LEAVE
}

} // namespace engine::gfxengine::landscape
