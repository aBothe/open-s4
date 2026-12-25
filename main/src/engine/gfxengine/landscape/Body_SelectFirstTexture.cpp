/*
 * Body_SelectFirstTexture.cpp - the landscape draw body blocks of SelectFirstTexture, 0x18C23DB9..0x18C24203 (see Body.hpp).
 *
 * Ported: every instruction of 0x18C23DB9..0x18C24202. The entry is 0x18C23DB9 (the fall-through of SampleCorners). The other
 * block starts are targets of jumps inside the range, so the switch at the top accepts them as addr too.
 *
 * Exits: a jump or fall-through out of the range returns its target: 0x18C2494B, 0x18C24603, 0x18C2432D, 0x18C2427F,
 * 0x18C24337, and 0x18C24203 (the fall-through into EmitFirstTriangle). The range has no ret.
 *
 * Calls (both verified from the callee's own ret, in the callee's file):
 *   TextureBatch::SelectFirst(self, index): thiscall, one stack argument, `ret 4` (ends at 0x18C27ADD). self is
 *     [0x18C664F4] (ecx), index is eax (0x18C23FAC) or 0x1D (0x18C24011). Callers push and never add esp.
 *   TileTriple::Resolve(p1, p2, p3, p4, sel, out): cdecl, six arguments, plain ret (ret at 0x18C2C1D8 and others).
 *     The caller's add esp,0x18 at 0x18C24190 matches. Arguments: p1 = [esp+0x30], p2 = [esp+0x40], p3 = [esp+0x3C],
 *     p4 = byte 0x18CA11F0, sel = 0, out = [esp+0x20].
 *   Registers the callees clobber (eax, ecx, edx) are not modelled: after 278C0 the port keeps the values it had; after
 *     BE80 eax is the callee's return value with its low byte replaced by the flag byte, as the original leaves it,
 *     and ecx and edx keep their values from before the call (the path reloads ecx before any use).
 *
 * Byte registers: al, cl and dl are mirrored into the low byte of eax, ecx and edx (SetLow8), so the state the
 * dispatcher receives is the original's register state.
 *
 * Labels: each `L18Cxxxxx:` is the original address of the block that follows it; the gotos are the original jumps.
 * Every local is declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/Body.hpp"
#include "engine/gfxengine/landscape/TextureEntry.hpp"
#include "engine/gfxengine/landscape/CornerSample.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/gfxengine/landscape/TileTriple.hpp"

namespace engine::gfxengine::landscape {

/* 0x18C23DB9..0x18C24202. Returns the address to run next (a block of another range), or 0 when the draw returns. */
uint32_t Body::SelectFirstTexture(uint32_t addr)
{
    BodyState &st = state_;
    /* the registers and the byte flags of the original at the entry of the block */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t al = st.al, cl = st.cl, dl = st.dl;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* byte view: B[N] is [esp+N] */

    /* temporaries, declared up front for the gotos */
    int32_t e0 = 0;                                        /* [esp+0xE0] at 0x18C23F0E */
    uint32_t ret = 0;                                      /* the return of TileTriple::Resolve */

/* copies the registers back into st and returns the address to run next */
#define EXIT_TO(target)                                                                 \
    do {                                                                                \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;           \
        st.edi = edi; st.esi = esi; st.al = al; st.cl = cl; st.dl = dl;                 \
        return (uint32_t)(target);                                                      \
    } while (0)

    /* the block starts of this range; the entry is 0x18C23DB9, the others are the targets of the jumps inside it */
    switch (addr) {
    case 0x18C23DB9: goto L18C23DB9;
    case 0x18C23EDB: goto L18C23EDB;
    case 0x18C23F0E: goto L18C23F0E;
    case 0x18C23F40: goto L18C23F40;
    case 0x18C23FB6: goto L18C23FB6;
    case 0x18C2401B: goto L18C2401B;
    case 0x18C24035: goto L18C24035;
    case 0x18C24047: goto L18C24047;
    case 0x18C24057: goto L18C24057;
    case 0x18C2405B: goto L18C2405B;
    case 0x18C240A9: goto L18C240A9;
    case 0x18C240C0: goto L18C240C0;
    case 0x18C24114: goto L18C24114;
    case 0x18C2416B: goto L18C2416B;
    case 0x18C241F9: goto L18C241F9;
    default:
        /* no other address starts a block of this range: no jump from another range enters it elsewhere */
        st.result = false;
        return 0;
    }

    /* 0x18C23DB9..0x18C23DE9: the row offset of the tile (ebp - [esp+0x14]); the flags at [esp+0x1B] and [esp+0x13] */
L18C23DB9:
    ecx = (int32_t)S[0x9C / 4];                            /* 0x18C23DB9 mov ecx,[esp+9c] */
    al = B[0x1B];                                          /* 0x18C23DC0 mov al,[esp+1b] */
    eax = SetLow8(eax, al);
    CornerPhase() = ecx;                   /* 0x18C23DC4 mov [0x18ca11f8],ecx */
    ecx = (int32_t)S[0x14 / 4];                            /* 0x18C23DCA mov ecx,[esp+14] */
    ebp = (int32_t)((uint32_t)ebp - (uint32_t)ecx);        /* 0x18C23DCE sub ebp,ecx */
    S[0xA8 / 4] = (uint32_t)edi;                           /* 0x18C23DD0 mov [esp+a8],edi */
    S[0x70 / 4] = (uint32_t)ebp;                           /* 0x18C23DD9 mov [esp+70],ebp */
    if (al == 0)
        goto L18C23EDB;                                    /* 0x18C23DD7 test al,al; 0x18C23DDD je */
    al = B[0x13];                                          /* 0x18C23DE3 mov al,[esp+13] */
    eax = SetLow8(eax, al);
    if (al == 0)
        goto L18C23EDB;                                    /* 0x18C23DE7 test al,al; 0x18C23DE9 je */

    /* 0x18C23DEF..0x18C23ED9: the fourth corner; its drawn kind stays in eax */
    {
        const CornerSample c = CornerSample::At(ebp, (int32_t)S[0x9C / 4]);
        S[0x90 / 4] = (uint32_t)c.lift;
        S[0x80 / 4] = c.diffuse;
        S[0x7C / 4] = c.specular;
        S[0x6C / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xC8] = c.flagged;
        eax = static_cast<int32_t>(c.drawnKind);
    }
    goto L18C23F0E;

L18C23EDB:
    /* 0x18C23EDB..0x18C23F06: the corner outside the map */
    {
        const CornerSample c = CornerSample::Outside();
        S[0x90 / 4] = (uint32_t)c.lift;
        S[0x80 / 4] = c.diffuse;
        S[0x7C / 4] = c.specular;
        S[0x6C / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xC8] = c.flagged;
        eax = static_cast<int32_t>(c.drawnKind);
    }

L18C23F0E:
    ecx = (int32_t)S[0x48 / 4];                            /* 0x18C23F0E mov ecx,[esp+48] */
    e0 = (int32_t)S[0xE0 / 4];                             /* 0x18C23F12 mov edx,[esp+e0] (compared below) */
    ebp = (int32_t)S[0xBC / 4];                            /* 0x18C23F19 mov ebp,[esp+bc] */
    edx = (int32_t)S[0x8C / 4];                            /* 0x18C23F22 mov edx,[esp+8c] */
    S[0xE8 / 4] = (uint32_t)eax;                           /* 0x18C23F29 mov [esp+e8],eax */
    if (ecx != e0)
        goto L18C23F40;                                    /* 0x18C23F20 cmp ecx,edx; 0x18C23F30 jne */

    /* 0x18C23F32..0x18C23F3A: the flag at 0x18CA11F1 must be set, else the draw leaves for 0x18C2494B */
    cl = OddColumn();                    /* 0x18C23F32 mov cl,[0x18ca11f1] */
    ecx = SetLow8(ecx, cl);
    if (cl == 0)
        EXIT_TO(0x18C2494B);                               /* 0x18C23F38 test cl,cl; 0x18C23F3A je */

    /* 0x18C23F40..0x18C23F51: the view row (sar of [esp+38], less [esp+64]) against the row limit */
L18C23F40:
    ecx = (int32_t)S[0x38 / 4] >> 16;                      /* 0x18C23F40 mov ecx,[esp+38]; 0x18C23F44 sar ecx,16 */
    ecx = (int32_t)((uint32_t)ecx - S[0x64 / 4]);          /* 0x18C23F47 sub ecx,[esp+64] */
    if (ecx > (int32_t)RenderConfig().height)
        EXIT_TO(0x18C2494B);                               /* 0x18C23F4B cmp ecx,[0x18c38fdc]; 0x18C23F51 jg */

    /* 0x18C23F57..0x18C23F88: the combined flag bits (of [esp+0xC4], [esp+0x8C], [esp+0xCC]) times 22 into 0x18CA11D4 */
    ecx = (int32_t)S[0xC4 / 4];                            /* 0x18C23F57 mov ecx,[esp+c4] */
    eax = edx;                                             /* 0x18C23F5E mov eax,edx */
    edx = (int32_t)S[0xCC / 4];                            /* 0x18C23F60 mov edx,[esp+cc] */
    eax &= 0xFF;                                           /* 0x18C23F67 and eax,0xff */
    edx &= 0xFF;                                           /* 0x18C23F6C and edx,0xff */
    ecx &= 0xFF;                                           /* 0x18C23F72 and ecx,0xff */
    eax |= edx;                                            /* 0x18C23F78 or eax,edx */
    eax |= ecx;                                            /* 0x18C23F7A or eax,ecx */
    ecx = (int32_t)S[0x30 / 4];                            /* 0x18C23F7C mov ecx,[esp+30] */
    edx = (int32_t)((uint32_t)eax * 5u);                   /* 0x18C23F80 lea edx,[eax+eax*4] */
    eax = (int32_t)((uint32_t)eax + (uint32_t)edx * 2u);   /* 0x18C23F83 lea eax,[eax+edx*2] */
    eax = (int32_t)((uint32_t)eax << 1);                   /* 0x18C23F86 shl eax,1 */
    TextureSlotBias() = eax;                   /* 0x18C23F88 mov [0x18ca11d4],eax */
    eax = (int32_t)S[0x40 / 4];                            /* 0x18C23F8D mov eax,[esp+40] */

    /* 0x18C23F91..0x18C23F9F: the grid-cell test; the 278C0 call when the entry of 0x18C3398C is not negative */
    if (ecx != eax)
        goto L18C23FB6;                                    /* 0x18C23F91 cmp ecx,eax; 0x18C23F93 jne */
    if (eax != edi)
        goto L18C23FB6;                                    /* 0x18C23F95 cmp eax,edi; 0x18C23F97 jne */
    dl = TextureSelectByte((uint32_t)ecx);    /* 0x18C23F99 mov dl,[ecx+0x18c3398c] */
    edx = SetLow8(edx, dl);
    if ((int8_t)dl < 0)
        goto L18C23FB6;                                    /* 0x18C23F9B test dl,dl; 0x18C23F9F jl */
    eax = ecx;                                             /* 0x18C23FA3 mov eax,ecx */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();         /* 0x18C23FA5 mov ecx,[0x18c664f4] */
    TextureBatch::SelectFirst(reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>(ecx)), eax);   /* 0x18C23FAB push eax; 0x18C23FAC call */
    EXIT_TO(0x18C24603);                                   /* 0x18C23FB1 jmp */

    /* 0x18C23FB6..0x18C24004: the number of the cells in the 3-set of the tile kind 0x1C/0x1D around this cell */
L18C23FB6:
    ecx = (edi == 0x1C) ? 1 : 0;                           /* 0x18C23FB6 xor ecx; 0x18C23FB8 cmp edi,0x1c; sete cl */
    edx = (eax == 0x1C) ? 1 : 0;                           /* 0x18C23FBE xor edx; 0x18C23FC0 cmp eax,0x1c; sete dl */
    ecx += edx;                                            /* 0x18C23FC6 add ecx,edx */
    edx = (int32_t)S[0x30 / 4];                            /* 0x18C23FC8 mov edx,[esp+30] */
    eax = (edx == 0x1C) ? 1 : 0;                           /* 0x18C23FCC xor eax; 0x18C23FCE cmp edx,0x1c; sete al */
    edx = (int32_t)S[0x40 / 4];                            /* 0x18C23FD1 mov edx,[esp+40] */
    ecx += eax;                                            /* 0x18C23FD8 add ecx,eax */
    eax = (edi == 0x1D) ? 1 : 0;                           /* 0x18C23FDA xor eax; 0x18C23FDC cmp edi,0x1d; sete al */
    S[0x1C / 4] = (uint32_t)ecx;                           /* 0x18C23FDF mov [esp+1c],ecx */
    ecx = (edx == 0x1D) ? 1 : 0;                           /* 0x18C23FE6 xor ecx; 0x18C23FE8 cmp edx,0x1d; sete cl (edx = [esp+40]) */
    edx = (int32_t)S[0x30 / 4];                            /* 0x18C23FEB mov edx,[esp+30] */
    eax += ecx;                                            /* 0x18C23FF2 add eax,ecx */
    ecx = (edx == 0x1D) ? 1 : 0;                           /* 0x18C23FF4 xor ecx; 0x18C23FF6 cmp edx,0x1d; sete cl */
    eax += ecx;                                            /* 0x18C23FFC add eax,ecx */
    ecx = (int32_t)((uint32_t)S[0x1C / 4] + (uint32_t)eax);   /* 0x18C23FFE mov ecx,[esp+1c]; 0x18C24002 add ecx,eax */
    if (ecx != 3)
        goto L18C2401B;                                    /* 0x18C24004 cmp ecx,3; 0x18C24007 jne */

    /* 0x18C24009..0x18C24016: exactly three of the flags are set; the 278C0 call with index 0x1D */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();         /* 0x18C24009 mov ecx,[0x18c664f4] */
    TextureBatch::SelectFirst(reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>(ecx)), 0x1D);   /* 0x18C2400F push 0x1d; 0x18C24011 call */
    EXIT_TO(0x18C24603);                                   /* 0x18C24016 jmp */

    /* 0x18C2401B..0x18C2405D: the 0x1C tiles of the row and the column are replaced by 0x1D where the count allows */
L18C2401B:
    ecx = (int32_t)S[0x1C / 4];                            /* 0x18C2401B mov ecx,[esp+1c] */
    if (ecx <= 0)
        goto L18C24057;                                    /* 0x18C2401F test ecx,ecx; 0x18C24021 jle */
    if (eax <= 0)
        goto L18C24057;                                    /* 0x18C24023 test eax,eax; 0x18C24025 jle */
    if (edx != 0x1C)
        goto L18C24035;                                    /* 0x18C24027 cmp edx,0x1c; 0x18C2402A jne */
    edx = 0x1D;                                            /* 0x18C2402C mov edx,0x1d */
    S[0x30 / 4] = (uint32_t)edx;                           /* 0x18C24031 mov [esp+30],edx */

L18C24035:
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C24035 mov ecx,[esp+40] */
    if (ecx != 0x1C)
        goto L18C24047;                                    /* 0x18C24039 cmp ecx,0x1c; 0x18C2403C jne */
    ecx = 0x1D;                                            /* 0x18C2403E mov ecx,0x1d */
    S[0x40 / 4] = (uint32_t)ecx;                           /* 0x18C24043 mov [esp+40],ecx */

L18C24047:
    if (edi != 0x1C)
        goto L18C2405B;                                    /* 0x18C24047 cmp edi,0x1c; 0x18C2404A jne */
    edi = 0x1D;                                            /* 0x18C2404C mov edi,0x1d */
    S[0x3C / 4] = (uint32_t)edi;                           /* 0x18C24051 mov [esp+3c],edi */
    goto L18C2405B;                                        /* 0x18C24055 jmp */

L18C24057:
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C24057 mov ecx,[esp+40] */

L18C2405B:
    if (ecx != edi)
        goto L18C240C0;                                    /* 0x18C2405B cmp ecx,edi; 0x18C2405D jne */

    /* 0x18C2405F..0x18C240A3: the tile-table entry of the cell (ecx = 39 * byte[ecx] + byte[edx]) and its record */
    {
        const TextureEntry t = TextureEntry::Find(ecx, edx, ebp, GFX_ADDR(S4R_vertexTemplates));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }

    /* 0x18C240A9..0x18C240BB: the flag at 0x18CA11F0 picks the exit; [esp+0x20] takes the record address */
L18C240A9:
    dl = TextureFlagByte();                    /* 0x18C240A9 mov dl,[0x18ca11f0] */
    edx = SetLow8(edx, dl);
    S[0x20 / 4] = (uint32_t)ecx;                           /* 0x18C240AF mov [esp+20],ecx */
    if (dl == 0)
        EXIT_TO(0x18C24203);                               /* 0x18C240B3 test dl,dl; 0x18C240B5 je */
    EXIT_TO(0x18C24337);                                   /* 0x18C240BB jmp */

    /* 0x18C240C0..0x18C24112: the same tile-table entry with the second cell (ecx, edi) when ecx != edx */
L18C240C0:
    if (ecx != edx)
        goto L18C24114;                                    /* 0x18C240C0 cmp ecx,edx; 0x18C240C2 jne */
    {
        const TextureEntry t = TextureEntry::Find(ecx, edi, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x30));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto L18C240A9;                                        /* 0x18C24112 jmp */

    /* 0x18C24114..0x18C2416A: the same with edx = [esp+0x30] and edi = [esp+0x3C] when they are equal */
L18C24114:
    if (edx != edi)
        goto L18C2416B;                                    /* 0x18C24114 cmp edx,edi; 0x18C24116 jne */
    {
        const TextureEntry t = TextureEntry::Find(edx, ecx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x60));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto L18C240A9;                                        /* 0x18C24166 jmp */

    /* 0x18C2416B..0x18C241A5: the tile-table call 0x18C2BE80 (cdecl, six arguments), then the flag test */
L18C2416B:
    ret = TileTriple::Resolve(reinterpret_cast<int32_t *>(&S[0x30 / 4]),   /* p1 = [esp+30] */
                                   reinterpret_cast<int32_t *>(&S[0x40 / 4]),   /* p2 = [esp+40] */
                                   reinterpret_cast<int32_t *>(&S[0x3C / 4]),   /* p3 = [esp+3c] */
                                   &TextureFlagByte(),              /* p4 = the flag byte */
                                   0u,                                          /* sel */
                                   &S[0x20 / 4]);                               /* out = [esp+20] */
    eax = (int32_t)ret;                                    /* the callee's eax at its ret */
    al = TextureFlagByte();                    /* 0x18C2418B mov al,[0x18ca11f0] */
    eax = SetLow8(eax, al);
    /* 0x18C24190 add esp,0x18: the cdecl cleanup */
    if (al != 0)
        EXIT_TO(0x18C2432D);                               /* 0x18C24193 test al,al; 0x18C24195 jne */
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C2419B mov ecx,[esp+40] */
    edi = (int32_t)S[0x3C / 4];                            /* 0x18C2419F mov edi,[esp+3c] */
    if (ecx != edi)
        EXIT_TO(0x18C2427F);                               /* 0x18C241A3 cmp ecx,edi; 0x18C241A5 jne */

    /* 0x18C241AB..0x18C24202: the last tile-table entry, with esi = [0x18CA11D8]; falls through to 0x18C24203 */
    {
        const TextureEntry t = TextureEntry::Find(ecx, (int32_t)S[0x30 / 4], ebp, GFX_ADDR(S4R_vertexTemplates));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
L18C241F9:
    esi = (int32_t)VertexEnd();         /* 0x18C241F9 mov esi,[0x18ca11d8] (C1 jumps here) */
    S[0x20 / 4] = (uint32_t)ecx;                           /* 0x18C241FF mov [esp+20],ecx */
    EXIT_TO(0x18C24203);                                   /* 0x18C24203: the next block, in EmitFirstTriangle */

#undef EXIT_TO
}

} // namespace engine::gfxengine::landscape
