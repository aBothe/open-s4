/*
 * CameraBody_SampleCorners.cpp - the camera window draw body blocks of SampleCorners, [0x18C2CC40, 0x18C2CF1E) of GfxEngine.dll
 * (see CameraBody.hpp). Entered from the body's flag test at [esp+0x1B] (0x18C2CC40) and from the row
 * branch to 0x18C2CD2E. Blocks outside the range return their address to the dispatcher; the draw's own ret does not
 * occur in this range.
 *
 * Stack model: S[N / 4] is [esp+N] of the body (see CameraBody_BeginColumn.cpp). The byte view B is [esp+N] for byte access.
 * Registers: eax..esi are locals copied from st at the top and copied back before each return. al, cl and dl are the
 * flags of the tile tests, as in the body: a write to al/dl only sets the flag (the e-register is not changed, nothing
 * in this range reads the low byte of a register it has set as a flag).
 *
 * Calls: SampleCorners makes no calls (no call instruction in 0x18C2CC40..0x18C2CF1E).
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block; the gotos are the
 * original jumps. All variables are declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/camera/CameraBody.hpp"
#include "engine/gfxengine/landscape/CornerSample.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"

namespace engine::gfxengine::camera {

using namespace engine::gfxengine::landscape;


uint32_t CameraBody::SampleCorners(uint32_t addr)
{
    CameraBodyState &st = state_;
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
    case 0x18C2CC40: goto L18C2CC40;
    case 0x18C2CD2E: goto L18C2CD2E;
    case 0x18C2CD5F: goto L18C2CD5F;
    case 0x18C2CD8D: goto L18C2CD8D;
    case 0x18C2CDA7: goto L18C2CDA7;
    case 0x18C2CDAC: goto L18C2CDAC;
    case 0x18C2CDC1: goto L18C2CDC1;
    case 0x18C2CDF7: goto L18C2CDF7;
    case 0x18C2CEEF: goto L18C2CEEF;
    default:
        /* not an entry of this range: nothing to run; the draw is reported as not drawn */
        st.result = false;
        return 0;
    }

L18C2CC40:
    /* 0x18C2CC40..0x18C2CC46: al = [esp+0x1B]; when clear, the draw goes to the column block at 0x18C2CD2E */
    al = B[0x1B];
    if (al == 0)
        goto L18C2CD2E;

    /* 0x18C2CC4C..0x18C2CD2C: the second corner */
    {
        const CornerSample c = CornerSample::At(edi, GAME_VAR(int32_t, 0x18CA11F8));
        S[0x44 / 4] = (uint32_t)c.lift;
        S[0x88 / 4] = c.diffuse;
        S[0xA4 / 4] = c.specular;
        S[0x40 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xCC] = c.flagged;
    }
    goto L18C2CD5F;

L18C2CD2E:
    /* 0x18C2CD2E..0x18C2CD57: the corner outside the map */
    {
        const CornerSample c = CornerSample::Outside();
        S[0x44 / 4] = (uint32_t)c.lift;
        S[0x88 / 4] = c.diffuse;
        S[0xA4 / 4] = c.specular;
        S[0x40 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xCC] = c.flagged;
    }

L18C2CD5F:
    /* 0x18C2CD5F..0x18C2CD70: the column is compared with the limit at [esp+0x84]; past it, the draw goes to 0x18C2E654 */
    eax = (int32_t)S[0x34 / 4];
    ecx = (int32_t)S[0x84 / 4];
    S[0x48 / 4] = (uint32_t)eax;
    if (eax >= ecx)
        LEAVE(0x18C2E654);

    /* 0x18C2CD76..0x18C2CDA0: [esp+0xE0] = [esp+0xD8] + [esp+0xD4]; edi = [esp+0xB8]; the flag at [esp+0x13] is set for 0 <= edi < stride */
    ecx = (int32_t)S[0xD8 / 4];
    edx = (int32_t)S[0xD4 / 4];
    ecx = ecx + edx;
    S[0xE0 / 4] = (uint32_t)ecx;

L18C2CD8D:
    /* 0x18C2CD8D..0x18C2CDA0: entered from EmitSecondTriangle (its return of 0x18C2CD8D); edi = [esp+0xB8] */
    edi = (int32_t)S[0xB8 / 4];
    ecx = MapStride();
    if (edi < 0)
        goto L18C2CDA7;                                   /* test edi,edi; jl */
    B[0x13] = 1;                                          /* mov byte [esp+0x13],1 (flags from the cmp below) */
    if (edi < ecx)
        goto L18C2CDAC;                                   /* cmp edi,ecx; jl */

L18C2CDA7:
    B[0x13] = 0;

L18C2CDAC:
    /* 0x18C2CDAC..0x18C2CDBF: dl = 0 <= [esp+0xF8] < stride */
    eax = (int32_t)S[0xF8 / 4];
    if (eax < 0)
        goto L18C2CDBF;
    if (eax >= ecx)
        goto L18C2CDBF;
    dl = 1;
    goto L18C2CDC1;

L18C2CDBF:
    dl = 0;

L18C2CDC1:
    /* 0x18C2CDC1..0x18C2CDDE: al = 0 <= [0x18CA11F1] + [esp+0x48] + 1 < stride; the row limit sets the flag 0x18CA11F8 to 15 */
    ebp = (int32_t)S[0x48 / 4];
    eax = OddColumn();                  /* xor eax; mov al,[0x18CA11F1] */
    eax = (int32_t)((uint32_t)eax + (uint32_t)ebp + 1u);  /* lea eax,[eax+ebp+1] */
    if (eax < 0)
        goto L18C2CDDC;
    if (eax >= ecx)
        goto L18C2CDDC;
    al = 1;
    goto L18C2CDDE;

L18C2CDDC:
    al = 0;

L18C2CDDE:
    ecx = GAME_VAR(int32_t, 0x18C3A510);
    B[0x1B] = al;
    ecx = (int32_t)((uint32_t)ecx - 1u);                  /* dec ecx */
    if (edi != ecx)
        goto L18C2CDF7;                                   /* cmp edi,ecx; jne */
    GAME_VAR(int32_t, 0x18CA11F8) = 0xF;

L18C2CDF7:
    /* 0x18C2CDF7..0x18C2CE00: ebp = [esp+0x6C] + 4, the tile pointer of the column; al and dl must both be set */
    ebp = (int32_t)((uint32_t)S[0x6C / 4] + 4u);          /* mov ebp,[esp+0x6C]; add ebp,4 */
    if (al == 0)
        goto L18C2CEEF;                                   /* test al,al; je */
    if (dl == 0)
        goto L18C2CEEF;                                   /* test dl,dl; je */

    /* 0x18C2CE0E..0x18C2CEED: the third corner; its drawn kind stays in edi */
    {
        const CornerSample c = CornerSample::At(ebp, GAME_VAR(int32_t, 0x18CA11F8));
        S[0x9C / 4] = (uint32_t)c.lift;
        S[0x34 / 4] = c.diffuse;
        S[0x64 / 4] = c.specular;
        S[0x3C / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xA0] = c.flagged;
        edi = static_cast<int32_t>(c.drawnKind);
    }
    LEAVE(0x18C2CF1E);

L18C2CEEF:
    /* 0x18C2CEEF..0x18C2CF16: the corner outside the map */
    {
        const CornerSample c = CornerSample::Outside();
        S[0x9C / 4] = (uint32_t)c.lift;
        S[0x34 / 4] = c.diffuse;
        S[0x64 / 4] = c.specular;
        S[0x3C / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xA0] = c.flagged;
        edi = static_cast<int32_t>(c.drawnKind);
    }
    LEAVE(0x18C2CF1E);

#undef LEAVE
}

} // namespace engine::gfxengine::camera
