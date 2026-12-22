/*
 * Body_EmitFirstTriangle.cpp - the landscape draw body blocks of EmitFirstTriangle, 0x18C24203..0x18C2492B (see Body.hpp).
 *
 * Entry: the dispatcher calls Body::EmitFirstTriangle with the address of a block head of this range; the switch below
 * jumps to that label. Every label is the original address of the first instruction of its block (L18Cxxxxx). All
 * locals are declared at the top, so no goto jumps over an initialisation.
 *
 * Exits: 0x18C241F9 (jmp at 0x18C242D5 and 0x18C24328), 0x18C2492B (je at 0x18C2471F), 0x18C24944 (jmp at 0x18C24929).
 * The draw itself does not return in this range (no ret), so st.result is not set here.
 *
 * Stack model: S[N / 4] is [esp+N] of the body after its prologue. Inside a block that has pushed arguments for a call
 * (the pushes of 0x18C24251..0x18C2425A and the like), esp is lower by the pushed bytes; the original reads [esp+N]
 * there, which is S[(N - pushed) / 4]. The places are noted where they occur: after 0x18C2425A the original reads
 * [esp+0x30] before its `add esp,0x14`, which is S[0x1C / 4].
 *
 * Calls: TextureBatch::Switch for the steps that draw the batch and change the texture.
 *
 * Floating point. The fild/fadd/fstp/fld/fst/fxch sequences are emulated with float values in a small local stack fp[]
 * (the x87 stack of this range). The original's precision control is set once by the body; every operation stores into a
 * float, and a float sum of an int and a float is the same as the x87 result rounded once (the extended intermediate
 * has enough bits for one add), so single precision is the same here.
 * Leftover on the x87 stack: 0x18C24643 pushes one float (the value stored at [ecx]) that is popped only at 0x18C24800 (the
 * second epilogue). On the exit to 0x18C2492B (je at 0x18C2471F) that float is still on the FPU stack. The interface has no
 * slot for it, so it is lost at this boundary; the range that starts at 0x18C2492B must account for it.
 */
#include <string.h>

#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/landscape/Body.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"

namespace engine::gfxengine::landscape {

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

/* the blocks of 0x18C24203..0x18C2492B. Returns the next block's address when a jump leaves the range. */
uint32_t Body::EmitFirstTriangle(uint32_t addr)
{
    BodyState &st = state_;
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
    case 0x18C24203u: goto L18C24203;
    case 0x18C2427Fu: goto L18C2427F;
    case 0x18C242DAu: goto L18C242DA;
    case 0x18C2432Du: goto L18C2432D;
    case 0x18C24337u: goto L18C24337;
    case 0x18C24593u: goto L18C24593;
    case 0x18C24603u: goto L18C24603;
    case 0x18C24643u: goto L18C24643;
    default:
        /* not a block head of this range: nothing is run, the draw is reported as not drawn */
        C1_SAVE();
        st.result = false;
        return 0;
    }

L18C24203:
    /* 0x18C24203..0x18C24224: the row of the tile at eax (byte [eax+2]) plus the view offset; compared with the limit */
    edi = TextureSlotBias();
    edx = (int32_t)TileByte(eax, 2);                       /* mov dl,[eax+2]; eax is the record address */
    eax = edx;                                             /* mov eax,edx (zero-extended) */
    edx = TextureSlot();                   /* 0x18C24210 */
    eax = (int32_t)(U(eax) + U(edi));                      /* add eax,edi */
    edi = (int32_t)(uintptr_t)GfxDevice::Current();                   /* 0x18C24218: the pointer value, not the value at it */
    S[5] = U(eax);                                         /* 0x18C24220: mov [esp+0x14],eax */
    if (eax == edx)
        goto L18C24593;                                    /* 0x18C24224 je */

    /* 0x18C2422A..0x18C2456D: draw the batch and switch the texture */
    TextureBatch::Switch(GfxDevice::Current(), eax);
    esi = VertexEndSigned();
    ecx = (int32_t)S[8];                                   /* [esp+0x20] */
    goto L18C24593;

L18C2427F:
    /* 0x18C2427F..0x18C242D5: ecx against the saved value; the table lookups for the tile of ecx and edi */
    esi = (int32_t)S[0x30 / 4];                            /* mov esi,[esp+0x30] */
    if (ecx != esi)
        goto L18C242DA;                                    /* 0x18C24283 cmp; 0x18C24285 jne */
    eax = 0;
    eax = GAME_VAR(uint8_t, 0x18C33868 + U(ecx));          /* 0x18C24289 mov al,[ecx+0x18c33868] */
    ecx = 0;                                               /* 0x18C2428F xor ecx,ecx */
    edx = (int32_t)(U(eax) * 39u);                         /* lea edx,[eax+eax*4]; shl edx,3; sub edx,eax: 40*eax - eax */
    eax = 0;
    eax = GAME_VAR(uint8_t, 0x18C33868 + U(edi));          /* 0x18C2429B mov al,[edi+0x18c33868] */
    edx = (int32_t)(U(edx) + U(eax));                      /* add edx,eax */
    ecx = (int32_t)((U(ecx) & 0xFFFFFF00u) | GAME_VAR(uint8_t, 0x18C76C1B + U(edx) * 4u)); /* mov cl,[edx*4+0x18c76c1b] */
    eax = (int32_t)(U(edx) * 4u + 0x18C76C18u);            /* lea eax,[edx*4+0x18c76c18] */
    edx = ebp & 0xff;                                      /* mov edx,ebp; and edx,0xff */
    ecx = ecx & edx;                                       /* and ecx,edx */
    edx = 0;
    edx = GAME_VAR(uint8_t, U(eax));                       /* mov dl,[eax] */
    esi = (int32_t)(U(ecx) + U(edx) * 4u);                 /* lea esi,[ecx+edx*4] */
    ecx = 0;
    ecx = GAME_VAR(uint8_t, U(eax) + 1u);                  /* mov cl,[eax+1] */
    esi = (int32_t)(U(esi) + U(ecx));                      /* add esi,ecx */
    ecx = (int32_t)((U(esi) * 9u) << 4);                   /* lea ecx,[esi+esi*8]; shl ecx,4 */
    ecx = (int32_t)(U(ecx) + 0x18CA08F8u);                 /* add ecx,0x18ca08f8 */
    C1_LEAVE(0x18C241F9);                                  /* 0x18C242D5 jmp 0x18c241f9: the block before this range */

L18C242DA:
    /* 0x18C242DA..0x18C2432B: the same lookup with the table of esi and the second table base */
    eax = 0;
    eax = GAME_VAR(uint8_t, 0x18C33868 + U(esi));          /* mov al,[esi+0x18c33868] */
    edx = (int32_t)(U(eax) * 39u);                         /* lea; shl; sub: 39*eax */
    eax = 0;
    eax = GAME_VAR(uint8_t, 0x18C33868 + U(ecx));          /* mov al,[ecx+0x18c33868] */
    ecx = 0;                                               /* 0x18C242F2 xor ecx,ecx */
    edx = (int32_t)(U(edx) + U(eax));                      /* add edx,eax */
    ecx = (int32_t)((U(ecx) & 0xFFFFFF00u) | GAME_VAR(uint8_t, 0x18C76C1B + U(edx) * 4u)); /* mov cl,[edx*4+0x18c76c1b] */
    eax = (int32_t)(U(edx) * 4u + 0x18C76C18u);            /* lea eax,[edx*4+0x18c76c18] */
    edx = ebp & 0xff;                                      /* mov edx,ebp; and edx,0xff */
    ecx = ecx & edx;                                       /* and ecx,edx */
    edx = 0;
    edx = GAME_VAR(uint8_t, U(eax));                       /* mov dl,[eax] */
    esi = (int32_t)(U(ecx) + U(edx) * 4u);                 /* lea esi,[ecx+edx*4] */
    ecx = 0;
    ecx = GAME_VAR(uint8_t, U(eax) + 1u);                  /* mov cl,[eax+1] */
    esi = (int32_t)(U(esi) + U(ecx));                      /* add esi,ecx */
    ecx = (int32_t)((U(esi) * 9u) << 4);                   /* lea ecx,[esi+esi*8]; shl ecx,4 */
    ecx = (int32_t)(U(ecx) + 0x18CA0928u);                 /* add ecx,0x18ca0928 */
    C1_LEAVE(0x18C241F9);                                  /* 0x18C24328 jmp 0x18c241f9 (the other path) */

L18C2432D:
    /* 0x18C2432D..0x18C24336: esi = [0x18ca11d8]; ecx = the argument at [esp+0x20] */
    esi = VertexEndSigned();                   /* 0x18C2432D */
    ecx = (int32_t)S[8];                                   /* 0x18C24333 mov ecx,[esp+0x20] */

L18C24337:
    /* 0x18C24337..0x18C243AC: the second copy of the block above, for the flag of the row before; the entry of
     * SelectFirstTexture (0x18C240BB jmp) starts here with esi and ecx already set */
    edx = TextureSlotBias();                   /* 0x18C24337 */
    edi = (int32_t)(uintptr_t)GfxDevice::Current();                   /* 0x18C2433D */
    GAME_VAR(uint8_t, 0x18CA11F0) = 0;                     /* 0x18C24343 mov byte [0x18ca11f0],0 */
    eax = (int32_t)(U(edx) + 5u);                          /* lea eax,[edx+5] */
    edx = TextureSlot();                   /* 0x18C2434D */
    S[5] = U(eax);                                         /* 0x18C24355 */
    if (eax == edx)
        goto L18C24593;                                    /* 0x18C24359 je */
    TextureBatch::Switch(GfxDevice::Current(), eax);
    esi = VertexEndSigned();
    ecx = (int32_t)S[8];                                   /* [esp+0x20] */

L18C24593:
    /* 0x18C24593..0x18C24642: the stores of the frame's rows into the table at [0x18ca11d8] */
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

L18C24603:
    /* 0x18C24603..0x18C24642: the entry of SelectFirstTexture (jmp at 0x18C23FB1 and 0x18C24016); the stores go on into 0x18C24643 */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    eax = (int32_t)S[0x34 / 4];                            /* mov eax,[esp+0x34] */
    esi = (int32_t)S[0xA4 / 4];                            /* mov esi,[esp+0xa4] */
    edi = (int32_t)S[0x98 / 4];                            /* mov edi,[esp+0x98] */
    Wr32(U(ecx) + 0x10u, U(eax));                          /* mov [ecx+0x10],eax */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    eax = (int32_t)S[0x68 / 4];                            /* mov eax,[esp+0x68] */
    ecx = (int32_t)S[0x50 / 4];                            /* mov ecx,[esp+0x50] */
    Wr32(U(edx) + 0x14u, U(eax));                          /* mov [edx+0x14],eax */
    edx = (int32_t)S[0x48 / 4];                            /* mov edx,[esp+0x48] */
    eax = (int32_t)(U(edx) + U(ecx));                      /* lea eax,[edx+ecx] */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[5] = U(eax);                                         /* mov [esp+0x14],eax */

L18C24643:
    /* 0x18C24643..0x18C2471D: the frame's float stores; one float stays on the x87 stack (see the top of the file) */
    fa = (float)(int32_t)S[5];                             /* fild [esp+0x14]: S[5] is still an int here */
    FPush(fp, fn, fa);
    FPush(fp, fn, fp[fn - 1]);                             /* fld st(0) */
    WrF(U(ecx), FPop(fp, fn));                             /* fstp [ecx] */
    ecx = (int32_t)S[0x38 / 4];                            /* mov ecx,[esp+0x38] */
    eax = ecx;                                             /* mov eax,ecx */
    eax = (int32_t)(U(eax) - U(esi));                      /* sub eax,esi */
    esi = (int32_t)S[0xA0 / 4];                            /* mov esi,[esp+0xa0] */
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
    edi = (int32_t)S[0x94 / 4];                            /* mov edi,[esp+0x94] */
    Wr32(U(eax) + 0x14u, U(edi));                          /* mov [eax+0x14],edi */
    edi = (int32_t)S[0x50 / 4];                            /* mov edi,[esp+0x50] */
    eax = (int32_t)(U(edx) - U(edi));                      /* mov eax,edx; sub eax,edi */
    edi = (int32_t)S[0x44 / 4];                            /* mov edi,[esp+0x44] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[7] = U(eax);                                         /* mov [esp+0x1c],eax */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    FPush(fp, fn, (float)(int32_t)S[7]);                   /* fild [esp+0x1c] */
    edx = edx >> 16;                                       /* sar edx,0x10 */
    WrF(U(eax), FPop(fp, fn));                             /* fstp [eax] */
    eax = (int32_t)(U(ecx) - U(edi));                      /* mov eax,ecx; sub eax,edi */
    eax = (int32_t)(U(eax) + U(esi));                      /* add eax,esi */
    esi = (int32_t)S[0x84 / 4];                            /* mov esi,[esp+0x84] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[7] = U(eax);                                         /* mov [esp+0x1c],eax */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    FPush(fp, fn, (float)(int32_t)S[7]);                   /* fild [esp+0x1c] */
    S[7] = U(edx);                                         /* mov [esp+0x1c],edx: an int store */
    WrF(U(eax) + 4u, FPop(fp, fn));                        /* fstp [eax+4] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    FPush(fp, fn, (float)(int32_t)S[7]);                   /* fild [esp+0x1c]: the int edx stored above */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x10u, U(ebx));                          /* mov [eax+0x10],ebx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    S[7] = FBits(fp[fn - 1]);                              /* fst [esp+0x1c]: float bits, keeps st(0) */
    Wr32(U(eax) + 0x14u, U(esi));                          /* mov [eax+0x14],esi */
    esi = (int32_t)S[0x64 / 4];                            /* mov esi,[esp+0x64] */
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
        C1_LEAVE(0x18C2492B);                              /* test al,al; je 0x18c2492b (one float is left on the x87 stack) */

    /* 0x18C24725..0x18C24928: the second epilogue, the stores of the frame's other rows */
    eax = 0;
    ecx = 0;
    eax = (int32_t)B[0x36];                                /* mov al,[esp+0x36] */
    ecx = (int32_t)B[0x9A];                                /* mov cl,[esp+0x9a] */
    eax = (int32_t)(U(eax) + U(ecx));                      /* add eax,ecx */
    ecx = (int32_t)S[0x34 / 4];                            /* mov ecx,[esp+0x34] */
    ebx = (int32_t)S[0x98 / 4];                            /* mov ebx,[esp+0x98] */
    esi = VertexEndSigned();                   /* mov esi,[0x18ca11d8] */
    edx = Cdq(eax);                                        /* cdq */
    FPush(fp, fn, BitsF(S[7]));                            /* fld dword [esp+0x1c] */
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
    ecx = (int32_t)((U(ecx) & 0xFFFFFF00u) | B[0x96]);     /* mov cl,[esp+0x96] */
    edx = Cdq(eax);                                        /* cdq */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    ebx = (int32_t)S[0x68 / 4];                            /* mov ebx,[esp+0x68] */
    edi = (int32_t)(U(edi) << 8);                          /* shl edi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    UvWrapped() = 0;                     /* mov byte [0x18ca11f2],0 */
    VertexEndSigned() = esi;                   /* mov [0x18ca11d8],esi */
    ebp = (int32_t)(U(edi) + U(eax));                      /* lea ebp,[edi+eax] */
    eax = 0;
    eax = (int32_t)B[0x6A];                                /* mov al,[esp+0x6a] */
    Wr32(U(esi) + 0x10u, U(ebp));                          /* mov [esi+0x10],ebp */
    eax = (int32_t)(U(eax) + U(ecx));                      /* add eax,ecx */
    ecx = (int32_t)S[0x94 / 4];                            /* mov ecx,[esp+0x94] */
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
    edx = (int32_t)S[0xA4 / 4];                            /* mov edx,[esp+0xa4] */
    esi = (int32_t)(U(esi) << 8);                          /* shl esi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    ebx = (int32_t)(U(esi) + U(eax));                      /* lea ebx,[esi+eax] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    Wr32(U(eax) + 0x14u, U(ebx));                          /* mov [eax+0x14],ebx */
    eax = (int32_t)S[0x44 / 4];                            /* mov eax,[esp+0x44] */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    eax = (int32_t)(U(eax) + U(edx));                      /* add eax,edx */
    edx = Cdq(eax);                                        /* cdq */
    WrF(U(ecx), FPop(fp, fn));                             /* fstp [ecx]: the float of [esp+0x1c] */
    ecx = (int32_t)S[0x38 / 4];                            /* mov ecx,[esp+0x38] */
    eax = (int32_t)(U(eax) - U(edx));                      /* sub eax,edx */
    edx = (int32_t)S[0xA0 / 4];                            /* mov edx,[esp+0xa0] */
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
    /* fxch st(1): the two values swap, the float of [esp+0x1c] is now on top */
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
    eax = (int32_t)S[0x68 / 4];                            /* mov eax,[esp+0x68] */
    Wr32(U(edx) + 0x14u, U(eax));                          /* mov [edx+0x14],eax */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    WrF(U(ecx), FPop(fp, fn));                             /* fstp [ecx]: the float of the first fxch */
    FPush(fp, fn, BitsF(S[5]));                            /* fld dword [esp+0x14] */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    WrF(U(edx) + 4u, FPop(fp, fn));                        /* fstp [edx+4] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    FPush(fp, fn, BitsF(S[7]));                            /* fld dword [esp+0x1c] */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x10u, U(ebp));                          /* mov [eax+0x10],ebp */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ebp = (int32_t)S[0xBC / 4];                            /* mov ebp,[esp+0xbc] */
    Wr32(U(eax) + 0x14u, U(ebx));                          /* mov [eax+0x14],ebx */
    ecx = VertexEndSigned();                   /* mov ecx,[0x18ca11d8] */
    ebx = (int32_t)S[0x74 / 4];                            /* mov ebx,[esp+0x74] */
    WrF(U(ecx), FPop(fp, fn));                             /* fstp [ecx] */
    edx = VertexEndSigned();                   /* mov edx,[0x18ca11d8] */
    WrF(U(edx) + 4u, FPop(fp, fn));                        /* fstp [edx+4] */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = GAME_VAR(int32_t, 0x18C33970);                   /* mov ecx,[0x18c33970] */
    eax = (int32_t)(U(eax) - 0x20u);                       /* sub eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x18u, U(ecx));                          /* mov [eax+0x18],ecx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    edx = GAME_VAR(int32_t, 0x18C33978);                   /* mov edx,[0x18c33978] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x18u, U(edx));                          /* mov [eax+0x18],edx */
    eax = VertexEndSigned();                   /* mov eax,[0x18ca11d8] */
    ecx = GAME_VAR(int32_t, 0x18C33978);                   /* mov ecx,[0x18c33978] */
    eax = (int32_t)(U(eax) + 0x20u);                       /* add eax,0x20 */
    VertexEndSigned() = eax;                   /* mov [0x18ca11d8],eax */
    Wr32(U(eax) + 0x18u, U(ecx));                          /* mov [eax+0x18],ecx */
    esi = VertexEndSigned();                   /* mov esi,[0x18ca11d8] */
    edi = (int32_t)S[0x3C / 4];                            /* mov edi,[esp+0x3c] */
    eax = (int32_t)S[0x6C / 4];                            /* mov eax,[esp+0x6c] */
    esi = (int32_t)(U(esi) + 0x80u);                       /* add esi,0x80 */
    VertexEndSigned() = esi;                   /* mov [0x18ca11d8],esi */
    C1_LEAVE(0x18C24944);                                  /* 0x18C24929 jmp 0x18c24944 */
}

} // namespace engine::gfxengine::landscape
