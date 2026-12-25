/*
 * CameraBody_SelectFirstTexture.cpp - the camera window draw body blocks of SelectFirstTexture, 0x18C2CF1E..0x18C2D362 (see CameraBody.hpp).
 *
 * Ported: every instruction of 0x18C2CF1E..0x18C2D362. The entry is 0x18C2CF1E (the fall-through of SampleCorners). The other
 * block starts are targets of jumps inside the range, so the switch at the top accepts them as addr too.
 *
 * Exits: a jump or fall-through out of the range returns its target: 0x18C2DAAA, 0x18C2D762, 0x18C2D48C, 0x18C2D3DE,
 * 0x18C2D496, and 0x18C2D362 (the fall-through into EmitFirstTriangle). The range has no ret.
 *
 * Calls (both verified from the callee's own ret, in the callee's file):
 *   TextureBatch::SelectFirst(self, index): thiscall, one stack argument, `ret 4` (ends at 0x18C27ADD). self is
 *     [0x18C664F4] (ecx), index is eax (0x18C2D10B) or 0x1D (0x18C2D170). Callers push and never add esp.
 *   TileTriple::Resolve(p1, p2, p3, p4, sel, out): cdecl, six arguments, plain ret (ret at 0x18C2C1D8 and others).
 *     The caller's add esp,0x18 at 0x18C2D2EF matches. Arguments: p1 = [esp+0x30], p2 = [esp+0x40], p3 = [esp+0x3C],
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
#include "engine/gfxengine/camera/CameraBody.hpp"
#include "engine/gfxengine/camera/CameraGlobals.hpp"
#include "engine/gfxengine/landscape/TextureEntry.hpp"
#include "engine/gfxengine/landscape/CornerSample.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/gfxengine/landscape/TileTriple.hpp"

namespace engine::gfxengine::camera {

using namespace engine::gfxengine::landscape;


/* 0x18C2CF1E..0x18C2D362. Returns the address to run next (a block of another range), or 0 when the draw returns. */
uint32_t CameraBody::SelectFirstTexture(uint32_t addr)
{
    CameraBodyState &st = state_;
    /* the registers and the byte flags of the original at the entry of the block */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t al = st.al, cl = st.cl, dl = st.dl;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* byte view: B[N] is [esp+N] */

    /* temporaries, declared up front for the gotos */
    int32_t e0 = 0;                                        /* [esp+0xE0] at 0x18C2D06D */
    uint32_t ret = 0;                                      /* the return of TileTriple::Resolve */

/* copies the registers back into st and returns the address to run next */
#define EXIT_TO(target)                                                                 \
    do {                                                                                \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;           \
        st.edi = edi; st.esi = esi; st.al = al; st.cl = cl; st.dl = dl;                 \
        return (uint32_t)(target);                                                      \
    } while (0)

    /* the block starts of this range; the entry is 0x18C2CF1E, the others are the targets of the jumps inside it */
    switch (addr) {
    case 0x18C2CF1E: goto L18C2CF1E;
    case 0x18C2D03D: goto L18C2D03D;
    case 0x18C2D06D: goto L18C2D06D;
    case 0x18C2D09F: goto L18C2D09F;
    case 0x18C2D115: goto L18C2D115;
    case 0x18C2D17A: goto L18C2D17A;
    case 0x18C2D194: goto L18C2D194;
    case 0x18C2D1A6: goto L18C2D1A6;
    case 0x18C2D1B6: goto L18C2D1B6;
    case 0x18C2D1BA: goto L18C2D1BA;
    case 0x18C2D208: goto L18C2D208;
    case 0x18C2D21F: goto L18C2D21F;
    case 0x18C2D273: goto L18C2D273;
    case 0x18C2D2CA: goto L18C2D2CA;
    case 0x18C2D358: goto L18C2D358;
    default:
        /* no other address starts a block of this range: no jump from another range enters it elsewhere */
        st.result = false;
        return 0;
    }

    /* 0x18C2CF1E..0x18C2CF4E: the row offset of the tile (ebp - [esp+0x14]); the flags at [esp+0x1B] and [esp+0x13] */
L18C2CF1E:
    ecx = (int32_t)S[0x90 / 4];                            /* 0x18C2CF1E mov ecx,[esp+9c] */
    al = B[0x1B];                                          /* 0x18C2CF25 mov al,[esp+1b] */
    eax = SetLow8(eax, al);
    CornerPhase() = ecx;                   /* 0x18C2CF29 mov [0x18ca11f8],ecx */
    ecx = (int32_t)S[0x14 / 4];                            /* 0x18C2CF2F mov ecx,[esp+14] */
    ebp = (int32_t)((uint32_t)ebp - (uint32_t)ecx);        /* 0x18C2CF33 sub ebp,ecx */
    S[0xA8 / 4] = (uint32_t)edi;                           /* 0x18C2CF35 mov [esp+a8],edi */
    S[0x6C / 4] = (uint32_t)ebp;                           /* 0x18C2CF3E mov [esp+70],ebp */
    if (al == 0)
        goto L18C2D03D;                                    /* 0x18C2CF3C test al,al; 0x18C2CF42 je */
    al = B[0x13];                                          /* 0x18C2CF48 mov al,[esp+13] */
    eax = SetLow8(eax, al);
    if (al == 0)
        goto L18C2D03D;                                    /* 0x18C2CF4C test al,al; 0x18C2CF4E je */

    /* 0x18C2CF54..0x18C2D03B: the fourth corner; its drawn kind stays in eax */
    {
        const CornerSample c = CornerSample::At(ebp, (int32_t)S[0x90 / 4]);
        S[0x94 / 4] = (uint32_t)c.lift;
        S[0x7C / 4] = c.diffuse;
        S[0x78 / 4] = c.specular;
        S[0x68 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xD0] = c.flagged;
        eax = static_cast<int32_t>(c.drawnKind);
    }
    goto L18C2D06D;

L18C2D03D:
    /* 0x18C2D03D..0x18C2D065: the corner outside the map */
    {
        const CornerSample c = CornerSample::Outside();
        S[0x94 / 4] = (uint32_t)c.lift;
        S[0x7C / 4] = c.diffuse;
        S[0x78 / 4] = c.specular;
        S[0x68 / 4] = static_cast<uint32_t>(c.drawnKind);
        B[0xD0] = c.flagged;
        eax = static_cast<int32_t>(c.drawnKind);
    }

L18C2D06D:
    ecx = (int32_t)S[0x4C / 4];                            /* 0x18C2D06D mov ecx,[esp+48] */
    e0 = (int32_t)S[0xE0 / 4];                             /* 0x18C2D071 mov edx,[esp+e0] (compared below) */
    ebp = (int32_t)S[0xC4 / 4];                            /* 0x18C2D078 mov ebp,[esp+bc] */
    edx = (int32_t)S[0xA0 / 4];                            /* 0x18C2D081 mov edx,[esp+8c] */
    S[0xE8 / 4] = (uint32_t)eax;                           /* 0x18C2D088 mov [esp+e8],eax */
    if (ecx != e0)
        goto L18C2D09F;                                    /* 0x18C2D07F cmp ecx,edx; 0x18C2D08F jne */

    /* 0x18C2D091..0x18C2D099: the flag at 0x18CA11F1 must be set, else the draw leaves for 0x18C2DAAA */
    cl = OddColumn();                    /* 0x18C2D091 mov cl,[0x18ca11f1] */
    ecx = SetLow8(ecx, cl);
    if (cl == 0)
        EXIT_TO(0x18C2DAAA);                               /* 0x18C2D097 test cl,cl; 0x18C2D099 je */

    /* 0x18C2D09F..0x18C2D0B0: the view row (sar of [esp+38], less [esp+64]) against the row limit */
L18C2D09F:
    ecx = (int32_t)S[0x38 / 4] >> 16;                      /* 0x18C2D09F mov ecx,[esp+38]; 0x18C2D0A3 sar ecx,16 */
    ecx = (int32_t)((uint32_t)ecx - S[0x60 / 4]);          /* 0x18C2D0A6 sub ecx,[esp+64] */
    if (ecx > CameraHeight())
        EXIT_TO(0x18C2DAAA);                               /* 0x18C2D0B0 cmp ecx,[0x18c38fdc]; 0x18C2D0B0 jg */

    /* 0x18C2D0B6..0x18C2D0E7: the combined flag bits (of [esp+0xBC], [esp+0xA0], [esp+0xCC]) times 22 into 0x18CA11D4 */
    ecx = (int32_t)S[0xBC / 4];                            /* 0x18C2D0B6 mov ecx,[esp+c4] */
    eax = edx;                                             /* 0x18C2D0BD mov eax,edx */
    edx = (int32_t)S[0xCC / 4];                            /* 0x18C2D0BF mov edx,[esp+cc] */
    eax &= 0xFF;                                           /* 0x18C2D0C6 and eax,0xff */
    edx &= 0xFF;                                           /* 0x18C2D0CB and edx,0xff */
    ecx &= 0xFF;                                           /* 0x18C2D0D1 and ecx,0xff */
    eax |= edx;                                            /* 0x18C2D0D7 or eax,edx */
    eax |= ecx;                                            /* 0x18C2D0D9 or eax,ecx */
    ecx = (int32_t)S[0x30 / 4];                            /* 0x18C2D0DB mov ecx,[esp+30] */
    edx = (int32_t)((uint32_t)eax * 5u);                   /* 0x18C2D0DF lea edx,[eax+eax*4] */
    eax = (int32_t)((uint32_t)eax + (uint32_t)edx * 2u);   /* 0x18C2D0E2 lea eax,[eax+edx*2] */
    eax = (int32_t)((uint32_t)eax << 1);                   /* 0x18C2D0E5 shl eax,1 */
    TextureSlotBias() = eax;                   /* 0x18C2D0E7 mov [0x18ca11d4],eax */
    eax = (int32_t)S[0x40 / 4];                            /* 0x18C2D0EC mov eax,[esp+40] */

    /* 0x18C2D0F0..0x18C2D0FE: the grid-cell test; the 278C0 call when the entry of 0x18C3398C is not negative */
    if (ecx != eax)
        goto L18C2D115;                                    /* 0x18C2D0F0 cmp ecx,eax; 0x18C2D0F2 jne */
    if (eax != edi)
        goto L18C2D115;                                    /* 0x18C2D0F4 cmp eax,edi; 0x18C2D0F6 jne */
    dl = landscape::TextureSelectByte((uint32_t)ecx);      /* 0x18C2D0F8 mov dl,[ecx+0x18c3398c] */
    edx = SetLow8(edx, dl);
    if ((int8_t)dl < 0)
        goto L18C2D115;                                    /* 0x18C2D0FE test dl,dl; 0x18C2D0FE jl */
    eax = ecx;                                             /* 0x18C2D102 mov eax,ecx */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();         /* 0x18C2D104 mov ecx,[0x18c664f4] */
    TextureBatch::SelectFirst(reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>(ecx)), eax);   /* 0x18C2D10A push eax; 0x18C2D10B call */
    EXIT_TO(0x18C2D762);                                   /* 0x18C2D110 jmp */

    /* 0x18C2D115..0x18C2D163: the number of the cells in the 3-set of the tile kind 0x1C/0x1D around this cell */
L18C2D115:
    ecx = (edi == 0x1C) ? 1 : 0;                           /* 0x18C2D115 xor ecx; 0x18C2D117 cmp edi,0x1c; sete cl */
    edx = (eax == 0x1C) ? 1 : 0;                           /* 0x18C2D11D xor edx; 0x18C2D11F cmp eax,0x1c; sete dl */
    ecx += edx;                                            /* 0x18C2D125 add ecx,edx */
    edx = (int32_t)S[0x30 / 4];                            /* 0x18C2D127 mov edx,[esp+30] */
    eax = (edx == 0x1C) ? 1 : 0;                           /* 0x18C2D12B xor eax; 0x18C2D12D cmp edx,0x1c; sete al */
    edx = (int32_t)S[0x40 / 4];                            /* 0x18C2D130 mov edx,[esp+40] */
    ecx += eax;                                            /* 0x18C2D137 add ecx,eax */
    eax = (edi == 0x1D) ? 1 : 0;                           /* 0x18C2D139 xor eax; 0x18C2D13B cmp edi,0x1d; sete al */
    S[0x1C / 4] = (uint32_t)ecx;                           /* 0x18C2D13E mov [esp+1c],ecx */
    ecx = (edx == 0x1D) ? 1 : 0;                           /* 0x18C2D145 xor ecx; 0x18C2D147 cmp edx,0x1d; sete cl (edx = [esp+40]) */
    edx = (int32_t)S[0x30 / 4];                            /* 0x18C2D14A mov edx,[esp+30] */
    eax += ecx;                                            /* 0x18C2D151 add eax,ecx */
    ecx = (edx == 0x1D) ? 1 : 0;                           /* 0x18C2D153 xor ecx; 0x18C2D155 cmp edx,0x1d; sete cl */
    eax += ecx;                                            /* 0x18C2D15B add eax,ecx */
    ecx = (int32_t)((uint32_t)S[0x1C / 4] + (uint32_t)eax);   /* 0x18C2D15D mov ecx,[esp+1c]; 0x18C2D161 add ecx,eax */
    if (ecx != 3)
        goto L18C2D17A;                                    /* 0x18C2D163 cmp ecx,3; 0x18C2D166 jne */

    /* 0x18C2D168..0x18C2D175: exactly three of the flags are set; the 278C0 call with index 0x1D */
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();         /* 0x18C2D168 mov ecx,[0x18c664f4] */
    TextureBatch::SelectFirst(reinterpret_cast<GfxDevice *>(static_cast<uintptr_t>(ecx)), 0x1D);   /* 0x18C2D16E push 0x1d; 0x18C2D170 call */
    EXIT_TO(0x18C2D762);                                   /* 0x18C2D175 jmp */

    /* 0x18C2D17A..0x18C2D1BC: the 0x1C tiles of the row and the column are replaced by 0x1D where the count allows */
L18C2D17A:
    ecx = (int32_t)S[0x1C / 4];                            /* 0x18C2D17A mov ecx,[esp+1c] */
    if (ecx <= 0)
        goto L18C2D1B6;                                    /* 0x18C2D17E test ecx,ecx; 0x18C2D180 jle */
    if (eax <= 0)
        goto L18C2D1B6;                                    /* 0x18C2D182 test eax,eax; 0x18C2D184 jle */
    if (edx != 0x1C)
        goto L18C2D194;                                    /* 0x18C2D186 cmp edx,0x1c; 0x18C2D189 jne */
    edx = 0x1D;                                            /* 0x18C2D18B mov edx,0x1d */
    S[0x30 / 4] = (uint32_t)edx;                           /* 0x18C2D190 mov [esp+30],edx */

L18C2D194:
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C2D194 mov ecx,[esp+40] */
    if (ecx != 0x1C)
        goto L18C2D1A6;                                    /* 0x18C2D198 cmp ecx,0x1c; 0x18C2D19B jne */
    ecx = 0x1D;                                            /* 0x18C2D19D mov ecx,0x1d */
    S[0x40 / 4] = (uint32_t)ecx;                           /* 0x18C2D1A2 mov [esp+40],ecx */

L18C2D1A6:
    if (edi != 0x1C)
        goto L18C2D1BA;                                    /* 0x18C2D1A6 cmp edi,0x1c; 0x18C2D1A9 jne */
    edi = 0x1D;                                            /* 0x18C2D1AB mov edi,0x1d */
    S[0x3C / 4] = (uint32_t)edi;                           /* 0x18C2D1B0 mov [esp+3c],edi */
    goto L18C2D1BA;                                        /* 0x18C2D1B4 jmp */

L18C2D1B6:
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C2D1B6 mov ecx,[esp+40] */

L18C2D1BA:
    if (ecx != edi)
        goto L18C2D21F;                                    /* 0x18C2D1BA cmp ecx,edi; 0x18C2D1BC jne */

    /* 0x18C2D1BE..0x18C2D202: the tile-table entry of the cell (ecx = 39 * byte[ecx] + byte[edx]) and its record */
    {
        const TextureEntry t = TextureEntry::Find(ecx, edx, ebp, GFX_ADDR(S4R_vertexTemplates));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }

    /* 0x18C2D208..0x18C2D21A: the flag at 0x18CA11F0 picks the exit; [esp+0x20] takes the record address */
L18C2D208:
    dl = TextureFlagByte();                    /* 0x18C2D208 mov dl,[0x18ca11f0] */
    edx = SetLow8(edx, dl);
    S[0x20 / 4] = (uint32_t)ecx;                           /* 0x18C2D20E mov [esp+20],ecx */
    if (dl == 0)
        EXIT_TO(0x18C2D362);                               /* 0x18C2D212 test dl,dl; 0x18C2D214 je */
    EXIT_TO(0x18C2D496);                                   /* 0x18C2D21A jmp */

    /* 0x18C2D21F..0x18C2D271: the same tile-table entry with the second cell (ecx, edi) when ecx != edx */
L18C2D21F:
    if (ecx != edx)
        goto L18C2D273;                                    /* 0x18C2D21F cmp ecx,edx; 0x18C2D221 jne */
    {
        const TextureEntry t = TextureEntry::Find(ecx, edi, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x30));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto L18C2D208;                                        /* 0x18C2D271 jmp */

    /* 0x18C2D273..0x18C2D2CA: the same with edx = [esp+0x30] and edi = [esp+0x3C] when they are equal */
L18C2D273:
    if (edx != edi)
        goto L18C2D2CA;                                    /* 0x18C2D273 cmp edx,edi; 0x18C2D275 jne */
    {
        const TextureEntry t = TextureEntry::Find(edx, ecx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x60));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto L18C2D208;                                        /* 0x18C2D2C5 jmp */

    /* 0x18C2D2CA..0x18C2D304: the tile-table call 0x18C2BE80 (cdecl, six arguments), then the flag test */
L18C2D2CA:
    ret = TileTriple::Resolve(reinterpret_cast<int32_t *>(&S[0x30 / 4]),   /* p1 = [esp+30] */
                                   reinterpret_cast<int32_t *>(&S[0x40 / 4]),   /* p2 = [esp+40] */
                                   reinterpret_cast<int32_t *>(&S[0x3C / 4]),   /* p3 = [esp+3c] */
                                   &TextureFlagByte(),              /* p4 = the flag byte */
                                   0u,                                          /* sel */
                                   &S[0x20 / 4]);                               /* out = [esp+20] */
    eax = (int32_t)ret;                                    /* the callee's eax at its ret */
    al = TextureFlagByte();                    /* 0x18C2D2EA mov al,[0x18ca11f0] */
    eax = SetLow8(eax, al);
    /* 0x18C2D2EF add esp,0x18: the cdecl cleanup */
    if (al != 0)
        EXIT_TO(0x18C2D48C);                               /* 0x18C2D2F2 test al,al; 0x18C2D2F4 jne */
    ecx = (int32_t)S[0x40 / 4];                            /* 0x18C2D2FA mov ecx,[esp+40] */
    edi = (int32_t)S[0x3C / 4];                            /* 0x18C2D2FE mov edi,[esp+3c] */
    if (ecx != edi)
        EXIT_TO(0x18C2D3DE);                               /* 0x18C2D302 cmp ecx,edi; 0x18C2D304 jne */

    /* 0x18C2D30A..0x18C2D362: the last tile-table entry, with esi = [0x18CA11D8]; falls through to 0x18C2D362 */
    {
        const TextureEntry t = TextureEntry::Find(ecx, (int32_t)S[0x30 / 4], ebp, GFX_ADDR(S4R_vertexTemplates));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
L18C2D358:
    esi = (int32_t)VertexEnd();         /* 0x18C2D358 mov esi,[0x18ca11d8] (C1 jumps here) */
    S[0x20 / 4] = (uint32_t)ecx;                           /* 0x18C2D35E mov [esp+20],ecx */
    EXIT_TO(0x18C2D362);                                   /* 0x18C2D362: the next block, in EmitFirstTriangle */

#undef EXIT_TO
}

} // namespace engine::gfxengine::camera
