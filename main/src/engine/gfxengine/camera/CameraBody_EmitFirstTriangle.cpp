/*
 * CameraBody_EmitFirstTriangle.cpp - the camera window draw body blocks of EmitFirstTriangle, 0x18C2D362..0x18C2DA8A (see CameraBody.hpp).
 *
 * Entry: the dispatcher calls CameraBody::EmitFirstTriangle with the address of a block head of this range; the switch below
 * jumps to that label. Every label is the original address of the first instruction of its block (L18Cxxxxx). All
 * locals are declared at the top, so no goto jumps over an initialisation.
 *
 * Exits: 0x18C2D358 (jmp at 0x18C2D434 and 0x18C2D487), 0x18C2DA8A (je at 0x18C2D87E), 0x18C2DAA3 (jmp at 0x18C2DA88).
 * The draw itself does not return in this range (no ret), so st.result is not set here.
 *
 * Stack model: S[N / 4] is [esp+N] of the body after its prologue. Inside a block that has pushed arguments for a call
 * (the pushes of 0x18C2D3B0..0x18C2D3B9 and the like), esp is lower by the pushed bytes; the original reads [esp+N]
 * there, which is S[(N - pushed) / 4]. The places are noted where they occur: after 0x18C2D3B9 the original reads
 * [esp+0x30] before its `add esp,0x14`, which is S[0x1C / 4].
 *
 * Calls: TextureBatch::Switch for the steps that draw the batch and change the texture.
 *
 * Floating point. The fild/fadd/fstp/fld/fst/fxch sequences are emulated with float values in a small local stack fp[]
 * (the x87 stack of this range). The original's precision control is set once by the body; every operation stores into a
 * float, and a float sum of an int and a float is the same as the x87 result rounded once (the extended intermediate
 * has enough bits for one add), so single precision is the same here.
 * Leftover on the x87 stack: 0x18C2D7A2 pushes one float (the value stored at [ecx]) that is popped only at 0x18C2D95F (the
 * second epilogue). On the exit to 0x18C2DA8A (je at 0x18C2D87E) that float is still on the FPU stack. The interface has no
 * slot for it, so it is lost at this boundary; the range that starts at 0x18C2DA8A must account for it.
 */
#include <string.h>

#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/camera/CameraBody.hpp"
#include "engine/gfxengine/landscape/TextureEntry.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"

namespace engine::gfxengine::camera {

using namespace engine::gfxengine::landscape;


namespace {

/* memory at a 32-bit address held in a register (the original's [reg+N]) */
static inline uint32_t Rd32(uint32_t a) { return *(const uint32_t *)(uintptr_t)a; }
static inline void Wr32(uint32_t a, uint32_t v) { *(uint32_t *)(uintptr_t)a = v; }
static inline void WrF(uint32_t a, float v) { *(float *)(uintptr_t)a = v; }

/* a dword of the stack as a float (fld/fst dword) and back */
static inline float BitsF(uint32_t b) { float f; memcpy(&f, &b, sizeof f); return f; }
static inline uint32_t FBits(float f) { uint32_t b; memcpy(&b, &f, sizeof b); return b; }

/* the x87 stack of this range: fp[fn - 1] is st(0) */
static inline void FPush(float *fp, int &fn, float v) { fp[fn++] = v; }
static inline float FPop(float *fp, int &fn) { return fp[--fn]; }

/* cdq: edx = the sign of eax */
static inline int32_t Cdq(int32_t a) { return a < 0 ? -1 : 0; }

/* rep movsd of eight dwords from [esi] to [edi]; afterwards esi and edi have advanced by 0x20 */
static inline void RepMovsd8(uint32_t &esi, uint32_t &edi)
{
    for (unsigned i = 0; i < 8; i++)
        Wr32(edi + 4 * i, Rd32(esi + 4 * i));
    esi += 0x20;
    edi += 0x20;
}

#define U(x) ((uint32_t)(x))

} // namespace

/* the blocks of 0x18C2D362..0x18C2DA8A. Returns the next block's address when a jump leaves the range. */
CameraBlock CameraBody::EmitFirstTriangle(CameraBlock addr)
{
    CameraBodyState &st = state_;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* byte view of the stack: [esp+N] as a byte */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    float fp[8];                                           /* the x87 stack of this range */
    int fn = 0;
    float fa = 0.0f;                                       /* scratch for the x87 sums */

/* the registers back into st, before a return to the dispatcher */
#define C1_SAVE()                                                                  \
    do {                                                                           \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;      \
        st.edi = edi; st.esi = esi;                                                \
        st.cl = (uint8_t)ecx; st.al = (uint8_t)eax; st.dl = (uint8_t)edx;          \
    } while (0)
#define C1_LEAVE(target)                                                           \
    do {                                                                           \
        C1_SAVE();                                                                 \
        return (target);                                                           \
    } while (0)

    switch (addr) {
    case CameraBlock::EmitFirstTriangle: goto emitFirstTriangle;
    case CameraBlock::FirstTriangleCheckTile: goto checkTile;
    case CameraBlock::FirstTriangleReload: goto reload;
    case CameraBlock::FirstTriangleSecondCopy: goto secondCopy;
    case CameraBlock::FirstTriangleStore: goto storeVertices;
    default:
        /* not a block head of this range: nothing is run, the draw is reported as not drawn */
        C1_SAVE();
        st.result = false;
        return CameraBlock::Done;
    }

emitFirstTriangle:
    /* 0x18C2D362..0x18C2D383: the row of the tile at eax (byte [eax+2]) plus the view offset; compared with the limit */
    edi = TextureSlotBias();
    edx = (int32_t)TileByte(eax, 2);                       /* mov dl,[eax+2]; eax is the record address */
    eax = edx;                                             /* mov eax,edx (zero-extended) */
    edx = TextureSlot();                   /* 0x18C2D36F */
    eax = (int32_t)(U(eax) + U(edi));                      /* add eax,edi */
    edi = (int32_t)(uintptr_t)GfxDevice::Current();                   /* 0x18C2D377: the pointer value, not the value at it */
    S[5] = U(eax);                                         /* 0x18C2D37F: mov [esp+0x14],eax */
    if (eax == edx)
        goto writeTextureCoords;                                    /* 0x18C2D383 je */

    /* 0x18C2D389..0x18C2D6CD: draw the batch and switch the texture */
    TextureBatch::Switch(GfxDevice::Current(), eax);
    esi = VertexEndSigned();
    ecx = (int32_t)S[8];                                   /* [esp+0x20] */
    goto writeTextureCoords;

checkTile:
    /* 0x18C2D3DE..0x18C2D434: ecx against the saved value; the table lookups for the tile of ecx and edi */
    esi = (int32_t)S[0x30 / 4];                            /* mov esi,[esp+0x30] */
    if (ecx != esi)
        goto findTexture;                                    /* 0x18C2D3E2 cmp; 0x18C2D3E4 jne */
    {
        const TextureEntry t = TextureEntry::Find(ecx, edi, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x30));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    C1_LEAVE(CameraBlock::FirstTextureCursor);                                  /* 0x18C2D434 jmp 0x18C2D358: the block before this range */

findTexture:
    /* 0x18C2D439..0x18C2D48C: the same lookup with the table of esi and the second table base */
    {
        const TextureEntry t = TextureEntry::Find(esi, ecx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x60));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    C1_LEAVE(CameraBlock::FirstTextureCursor);                                  /* 0x18C2D487 jmp 0x18C2D358 (the other path) */

reload:
    /* 0x18C2D48C..0x18C2D496: esi = [0x18ca11d8]; ecx = the argument at [esp+0x20] */
    esi = VertexEndSigned();                   /* 0x18C2D48C */
    ecx = (int32_t)S[8];                                   /* 0x18C2D492 mov ecx,[esp+0x20] */

secondCopy:
    /* 0x18C2D496..0x18C2D50B: the second copy of the block above, for the flag of the row before; the entry of
     * SelectFirstTexture (0x18C2D21A jmp) starts here with esi and ecx already set */
    edx = TextureSlotBias();                   /* 0x18C2D496 */
    edi = (int32_t)(uintptr_t)GfxDevice::Current();                   /* 0x18C2D49C */
    TextureFlagByte() = 0;                     /* 0x18C2D4A2 mov byte [0x18ca11f0],0 */
    eax = (int32_t)(U(edx) + 5u);                          /* lea eax,[edx+5] */
    edx = TextureSlot();                   /* 0x18C2D4AC */
    S[5] = U(eax);                                         /* 0x18C2D4B4 */
    if (eax == edx)
        goto writeTextureCoords;                                    /* 0x18C2D4B8 je */
    TextureBatch::Switch(GfxDevice::Current(), eax);
    esi = VertexEndSigned();
    ecx = (int32_t)S[8];                                   /* [esp+0x20] */

writeTextureCoords:
    /* 0x18C2D6F2..0x18C2D7A2: the stores of the frame's rows into the table at [0x18ca11d8] */
    edx = (int32_t)Rd32(U(ecx));                           /* mov edx,[ecx] */
    Wr32(U(esi) + 0x18u, U(edx));                          /* mov [esi+0x18],edx */
    eax = (int32_t)S[8];                                   /* mov eax,[esp+0x20] */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Rd32(U(eax) + 4u);                      /* mov ecx,[eax+4] */
    Wr32(U(edx) + 0x1Cu, U(ecx));                          /* mov [edx+0x1c],ecx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[8];                                   /* mov ecx,[esp+0x20] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    edx = (int32_t)Rd32(U(ecx) + 8u);                      /* mov edx,[ecx+8] */
    Wr32(U(eax) + 0x18u, U(edx));                          /* mov [eax+0x18],edx */
    eax = (int32_t)S[8];                                   /* mov eax,[esp+0x20] */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Rd32(U(eax) + 0xCu);                    /* mov ecx,[eax+0xc] */
    Wr32(U(edx) + 0x1Cu, U(ecx));                          /* mov [edx+0x1c],ecx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[8];                                   /* mov ecx,[esp+0x20] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    edx = (int32_t)Rd32(U(ecx) + 0x10u);                   /* mov edx,[ecx+0x10] */
    Wr32(U(eax) + 0x18u, U(edx));                          /* mov [eax+0x18],edx */
    eax = (int32_t)S[8];                                   /* mov eax,[esp+0x20] */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Rd32(U(eax) + 0x14u);                   /* mov ecx,[eax+0x14] */
    Wr32(U(edx) + 0x1Cu, U(ecx));                          /* mov [edx+0x1c],ecx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    eax = (int32_t)(U(eax) - 0x40u);                       /* sub eax,0x40 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */

storeVertices:
    /* 0x18C2D762..0x18C2D7A2: the entry of SelectFirstTexture (jmp at 0x18C2D110 and 0x18C2D175); the stores go on into 0x18C2D7A2 */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    eax = (int32_t)S[0x34 / 4];                            /* mov eax,[esp+0x34] */
    esi = (int32_t)S[0x9C / 4];                            /* mov esi,[esp+0x9C] */
    edi = (int32_t)S[0x88 / 4];                            /* mov edi,[esp+0x88] */
    Wr32(U(ecx) + 0x10u, U(eax));                          /* mov [ecx+0x10],eax */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    eax = (int32_t)S[0x64 / 4];                            /* mov eax,[esp+0x64] */
    ecx = (int32_t)S[0x74 / 4];                            /* mov ecx,[esp+0x74] */
    Wr32(U(edx) + 0x14u, U(eax));                          /* mov [edx+0x14],eax */
    edx = (int32_t)S[0x4C / 4];                            /* mov edx,[esp+0x4C] */
    eax = (int32_t)(U(edx) + U(ecx));                      /* lea eax,[edx+ecx] */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[5] = U(eax);                                         /* mov [esp+0x14],eax */

    /* 0x18C2D7A2..0x18C2D87C: the frame's float stores; one float stays on the x87 stack (see the top of the file) */
    fa = (float)(int32_t)S[5];                             /* fild [esp+0x14]: S[5] is still an int here */
    FPush(fp, fn, fa);
    FPush(fp, fn, fp[fn - 1]);                             /* fld st(0) */
    WrF(U(ecx), FPop(fp, fn));                             /* fstp [ecx] */
    ecx = (int32_t)S[0x38 / 4];                            /* mov ecx,[esp+0x38] */
    eax = ecx;                                             /* mov eax,ecx */
    eax = (int32_t)(U(eax) - U(esi));                      /* sub eax,esi */
    esi = (int32_t)S[0x98 / 4];                            /* mov esi,[esp+0x98] */
    eax = (int32_t)(U(eax) + U(esi));                      /* add eax,esi */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[5] = U(eax);                                         /* mov [esp+0x14],eax */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    FPush(fp, fn, (float)(int32_t)S[5]);                   /* fild [esp+0x14] */
    S[5] = FBits(fp[fn - 1]);                              /* fst [esp+0x14]: stores the float bits, keeps st(0) */
    WrF(U(eax) + 4u, FPop(fp, fn));                        /* fstp [eax+4] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x10u, U(edi));                          /* mov [eax+0x10],edi */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    edi = (int32_t)S[0xA4 / 4];                            /* mov edi,[esp+0xA4] */
    Wr32(U(eax) + 0x14u, U(edi));                          /* mov [eax+0x14],edi */
    edi = (int32_t)S[0x74 / 4];                            /* mov edi,[esp+0x74] */
    eax = (int32_t)(U(edx) - U(edi));                      /* mov eax,edx; sub eax,edi */
    edi = (int32_t)S[0x44 / 4];                            /* mov edi,[esp+0x44] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[7] = U(eax);                                         /* mov [esp+0x1C],eax */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    FPush(fp, fn, (float)(int32_t)S[7]);                   /* fild [esp+0x1C] */
    edx = edx >> 16;                                       /* sar edx,0x10 */
    WrF(U(eax), FPop(fp, fn));                             /* fstp [eax] */
    eax = (int32_t)(U(ecx) - U(edi));                      /* mov eax,ecx; sub eax,edi */
    eax = (int32_t)(U(eax) + U(esi));                      /* add eax,esi */
    esi = (int32_t)S[0x80 / 4];                            /* mov esi,[esp+0x80] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[7] = U(eax);                                         /* mov [esp+0x1C],eax */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    FPush(fp, fn, (float)(int32_t)S[7]);                   /* fild [esp+0x1C] */
    S[7] = U(edx);                                         /* mov [esp+0x1C],edx: an int store */
    WrF(U(eax) + 4u, FPop(fp, fn));                        /* fstp [eax+4] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    FPush(fp, fn, (float)(int32_t)S[7]);                   /* fild [esp+0x1C]: the int edx stored above */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x10u, U(ebx));                          /* mov [eax+0x10],ebx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    S[7] = FBits(fp[fn - 1]);                              /* fst [esp+0x1C]: float bits, keeps st(0) */
    Wr32(U(eax) + 0x14u, U(esi));                          /* mov [eax+0x14],esi */
    esi = (int32_t)S[0x60 / 4];                            /* mov esi,[esp+0x60] */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)(U(ecx) - U(esi));                      /* sub ecx,esi */
    ecx = ecx >> 16;                                       /* sar ecx,0x10 */
    WrF(U(edx), FPop(fp, fn));                             /* fstp [edx] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    S[0x28 / 4] = U(ecx);                                  /* mov [esp+0x28],ecx */
    FPush(fp, fn, (float)(int32_t)S[0x28 / 4]);            /* fild [esp+0x28] */
    WrF(U(eax) + 4u, FPop(fp, fn));                        /* fstp [eax+4] */
    eax = (eax & (int32_t)0xFFFFFF00) | UvWrapped(); /* mov al,[0x18ca11f2] */
    if ((eax & 0xff) == 0)
        C1_LEAVE(CameraBlock::SelectSecondTexture);                              /* test al,al; je 0x18C2DA8A (one float is left on the x87 stack) */

    /* 0x18C2D884..0x18C2DA88: the second epilogue, the stores of the frame's other rows */
    eax = 0;
    ecx = 0;
    eax = (int32_t)B[0x36];                                /* mov al,[esp+0x36] */
    ecx = (int32_t)B[0x8A];                                /* mov cl,[esp+0x8A] */
    eax = (int32_t)(U(eax) + U(ecx));                      /* add eax,ecx */
    ecx = (int32_t)S[0x34 / 4];                            /* mov ecx,[esp+0x34] */
    ebx = (int32_t)S[0x88 / 4];                            /* mov ebx,[esp+0x88] */
    esi = VertexEndSigned();                   /* mov esi,[0x18ca11d8] */
    edx = Cdq(eax);                                        /* cdq */
    FPush(fp, fn, BitsF(S[7]));                            /* fld dword [esp+0x1C] */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    edx = 0;                                               /* xor edx,edx */
    edi = eax;                                             /* mov edi,eax */
    eax = 0;
    eax = (int32_t)(((uint32_t)ecx >> 8) & 0xff);          /* mov al,ch */
    edx = (int32_t)(((uint32_t)ebx >> 8) & 0xff);          /* mov dl,bh */
    eax = (int32_t)(U(eax) + U(edx));                      /* add eax,edx */
    ebx = (int32_t)(U(ebx) & 0xff);                        /* and ebx,0xff */
    edx = Cdq(eax);                                        /* cdq */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    esi = (int32_t)(U(esi) - 0x40u);                       /* sub esi,0x40 */
    edi = edi >> 1;                                        /* sar edi,1 */
    edi = (int32_t)(U(edi) << 8);                          /* shl edi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    edi = (int32_t)(U(edi) + U(eax));                      /* add edi,eax */
    eax = (int32_t)(U(ecx) & 0xff);                        /* mov eax,ecx; and eax,0xff */
    ecx = 0;                                               /* xor ecx,ecx */
    eax = (int32_t)(U(eax) + U(ebx));                      /* add eax,ebx */
    ecx = (int32_t)((U(ecx) & 0xFFFFFF00u) | B[0xA6]);     /* mov cl,[esp+0xA6] */
    edx = Cdq(eax);                                        /* cdq */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    ebx = (int32_t)S[0x64 / 4];                            /* mov ebx,[esp+0x64] */
    edi = (int32_t)(U(edi) << 8);                          /* shl edi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    UvWrapped() = 0;                     /* mov byte [0x18ca11f2],0 */
    VertexEndSigned() = esi;                   /* mov [0x18ca11d8],esi */
    ebp = (int32_t)(U(edi) + U(eax));                      /* lea ebp,[edi+eax] */
    eax = 0;
    eax = (int32_t)B[0x66];                                /* mov al,[esp+0x66] */
    Wr32(U(esi) + 0x10u, U(ebp));                          /* mov [esi+0x10],ebp */
    eax = (int32_t)(U(eax) + U(ecx));                      /* add eax,ecx */
    ecx = (int32_t)S[0xA4 / 4];                            /* mov ecx,[esp+0xA4] */
    edx = Cdq(eax);                                        /* cdq */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    edx = 0;                                               /* xor edx,edx */
    esi = eax;                                             /* mov esi,eax */
    eax = 0;
    eax = (int32_t)(((uint32_t)ebx >> 8) & 0xff);          /* mov al,bh */
    edx = (int32_t)(((uint32_t)ecx >> 8) & 0xff);          /* mov dl,ch */
    eax = (int32_t)(U(eax) + U(edx));                      /* add eax,edx */
    ecx = (int32_t)(U(ecx) & 0xff);                        /* and ecx,0xff */
    edx = Cdq(eax);                                        /* cdq */
    esi = esi >> 1;                                        /* sar esi,1 */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    esi = (int32_t)(U(esi) << 8);                          /* shl esi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    esi = (int32_t)(U(esi) + U(eax));                      /* add esi,eax */
    eax = (int32_t)(U(ebx) & 0xff);                        /* mov eax,ebx; and eax,0xff */
    eax = (int32_t)(U(eax) + U(ecx));                      /* add eax,ecx */
    edx = Cdq(eax);                                        /* cdq */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    edx = (int32_t)S[0x9C / 4];                            /* mov edx,[esp+0x9C] */
    esi = (int32_t)(U(esi) << 8);                          /* shl esi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    ebx = (int32_t)(U(esi) + U(eax));                      /* lea ebx,[esi+eax] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    Wr32(U(eax) + 0x14u, U(ebx));                          /* mov [eax+0x14],ebx */
    eax = (int32_t)S[0x44 / 4];                            /* mov eax,[esp+0x44] */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    eax = (int32_t)(U(eax) + U(edx));                      /* add eax,edx */
    edx = Cdq(eax);                                        /* cdq */
    WrF(U(ecx), FPop(fp, fn));                             /* fstp [ecx]: the float of [esp+0x1C] */
    ecx = (int32_t)S[0x38 / 4];                            /* mov ecx,[esp+0x38] */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    edx = (int32_t)S[0x98 / 4];                            /* mov edx,[esp+0x98] */
    eax = eax >> 1;                                        /* sar eax,1 */
    ecx = (int32_t)(U(ecx) - U(eax));                      /* sub ecx,eax */
    ecx = (int32_t)(U(ecx) + U(edx));                      /* add ecx,edx */
    ecx = ecx >> 16;                                       /* sar ecx,0x10 */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    S[0x28 / 4] = U(ecx);                                  /* mov [esp+0x28],ecx */
    FPush(fp, fn, (float)(int32_t)S[0x28 / 4]);            /* fild [esp+0x28] */
    ecx = 8;                                               /* mov ecx,8 */
    FPush(fp, fn, fp[fn - 1]);                             /* fld st(0) */
    WrF(U(edx) + 4u, FPop(fp, fn));                        /* fstp [edx+4] */
    esi = VertexEndSigned();                   /* mov esi,[0x18ca11d8] */
    /* fxch st(1): the two values swap, the float of [esp+0x1C] is now on top */
    fa = fp[fn - 1];
    fp[fn - 1] = fp[fn - 2];
    fp[fn - 2] = fa;
    edi = (int32_t)(U(esi) + 0x60u);                       /* lea edi,[esi+0x60] */
    ecx = 8;
    {
        uint32_t rs = U(esi), rd = U(edi);
        RepMovsd8(rs, rd);                                 /* rep movsd: esi and edi advance by 0x20 */
        esi = (int32_t)rs;
        edi = (int32_t)rd;
    }
    ecx = 0;                                               /* the rep leaves ecx = 0 */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = 8;
    esi = (int32_t)(U(eax) + 0x20u);                       /* lea esi,[eax+0x20] */
    edi = (int32_t)(U(eax) + 0x80u);                       /* lea edi,[eax+0x80] */
    {
        uint32_t rs = U(esi), rd = U(edi);
        RepMovsd8(rs, rd);
        esi = (int32_t)rs;
        edi = (int32_t)rd;
    }
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = 8;
    esi = (int32_t)(U(eax) + 0x40u);                       /* lea esi,[eax+0x40] */
    edi = (int32_t)(U(eax) + 0xA0u);                       /* lea edi,[eax+0xa0] */
    {
        uint32_t rs = U(esi), rd = U(edi);
        RepMovsd8(rs, rd);
        esi = (int32_t)rs;
        edi = (int32_t)rd;
    }
    ecx = 0;                                               /* ecx = 0 after the rep */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[0x34 / 4];                            /* mov ecx,[esp+0x34] */
    Wr32(U(eax) + 0x10u, U(ecx));                          /* mov [eax+0x10],ecx */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    eax = (int32_t)S[0x64 / 4];                            /* mov eax,[esp+0x64] */
    Wr32(U(edx) + 0x14u, U(eax));                          /* mov [edx+0x14],eax */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    WrF(U(ecx), FPop(fp, fn));                             /* fstp [ecx]: the float of the first fxch */
    FPush(fp, fn, BitsF(S[5]));                            /* fld dword [esp+0x14] */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    WrF(U(edx) + 4u, FPop(fp, fn));                        /* fstp [edx+4] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    FPush(fp, fn, BitsF(S[7]));                            /* fld dword [esp+0x1C] */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x10u, U(ebp));                          /* mov [eax+0x10],ebp */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ebp = (int32_t)S[0xC4 / 4];                            /* mov ebp,[esp+0xC4] */
    Wr32(U(eax) + 0x14u, U(ebx));                          /* mov [eax+0x14],ebx */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    ebx = (int32_t)S[0x70 / 4];                            /* mov ebx,[esp+0x70] */
    WrF(U(ecx), FPop(fp, fn));                             /* fstp [ecx] */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    WrF(U(edx) + 4u, FPop(fp, fn));                        /* fstp [edx+4] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = landscape::ColumnBaseSigned();                   /* mov ecx,[0x18c33970] */
    eax = (int32_t)(U(eax) - 0x20u);                       /* sub eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x18u, U(ecx));                          /* mov [eax+0x18],ecx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    edx = landscape::ColumnThresholdSigned();                   /* mov edx,[0x18c33978] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x18u, U(edx));                          /* mov [eax+0x18],edx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = landscape::ColumnThresholdSigned();                   /* mov ecx,[0x18c33978] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x18u, U(ecx));                          /* mov [eax+0x18],ecx */
    esi = VertexEndSigned();                   /* mov esi,[0x18ca11d8] */
    edi = (int32_t)S[0x3C / 4];                            /* mov edi,[esp+0x3C] */
    eax = (int32_t)S[0x68 / 4];                            /* mov eax,[esp+0x68] */
    esi = (int32_t)(U(esi) + 0x80u);                       /* add esi,0x80 */
    VertexEndSigned() = esi;                   /* mov [0x18ca11d8],esi */
    C1_LEAVE(CameraBlock::SecondTextureFromFirstTriangle);                                  /* 0x18C2DA88 jmp 0x18C2DAA3 */
}

} // namespace engine::gfxengine::camera
