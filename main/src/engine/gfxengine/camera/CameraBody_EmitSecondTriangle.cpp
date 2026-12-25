/*
 * CameraBody_EmitSecondTriangle.cpp - the camera window draw body blocks of EmitSecondTriangle, 0x18C2DD80 up to the final ret at 0x18C2E80C
 * (see CameraBody.hpp). Entered at any label of the range (the entry switch below); a jump to an address
 * outside the range is returned to the dispatcher. The error exit of this range (0x18C2E79F) is inlined here: it
 * reports CamUnlockLandscapeSurfaceForSoftwareRendering and returns false.
 *
 * Registers: the locals eax..esi, cl, al, dl are copied from st on entry and back into st on every exit. The
 * stack is st.S (S[N / 4] is [esp+N]); the byte views are B[N]. The x87 stack is the small array fp (fp[fpn - 1] is
 * st0); fild and the float loads and stores are single precision, the float values are kept as float between the
 * instructions (the original keeps them in 80-bit registers between them, a difference only in the last bit).
 *
 * Calls (see the blocks for the stack layout of each):
 *   - 0x18C2E8CB: cdecl, five uint32 arguments (SoftwareTriangle.cpp; caller cleans with add esp,0x14).
 *   - 0x18C0FC80: ReportError(hr, what), cdecl.
 *   - the surface vtable at [0x18C664F4]+0x14: slot 0x64 stdcall with the object as first argument (no add esp
 *     after the call), slot 0x8C stdcall with the object as first argument; slot 0x18 stdcall with the object as first
 *     argument (Release-like, its result is tested); the DrawPrimitive call of slot 0x64 is Triangles.hpp (DrawTriangles).
 *   - the object at [0x18C664F4]+0x38 and the object at [...+0x48+ebp*4]: thiscall, ecx = the object, no arguments.
 *   - the IAT slot 0x18C31000 (BBSupportTracePrintF) with level 0 (cdecl, caller cleans).
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block. A label is only defined
 * where a jump or the entry switch uses it. All variables are declared at the top, so no goto jumps over an
 * initialisation.
 */
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/camera/CameraBody.hpp"
#include "engine/gfxengine/landscape/TextureEntry.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/TextureBatch.hpp"
#include "engine/gfxengine/landscape/SoftwareTriangle.hpp"
#include "engine/gfxengine/landscape/Triangles.hpp"
#include "engine/gfxengine/GfxDrawBuffers.hpp"
#include "engine/gfxengine/GfxViewState.hpp"

namespace engine::gfxengine::camera {

using namespace engine::gfxengine::landscape;


namespace {

/* memory at a 32-bit address (a record, a surface or a stack-independent object) */
inline uint32_t &Mem32(uint32_t addr) { return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(addr)); }
inline float &MemF(uint32_t addr) { return *reinterpret_cast<float *>(static_cast<uintptr_t>(addr)); }
/* the address base + off, computed in 32 bits */
inline uint32_t EA(int32_t base, int32_t off) { return (uint32_t)base + (uint32_t)off; }
/* a string literal of the original image (the format and the messages at these addresses) */

/* a float stored in a stack slot (fst/fstp dword [esp+N]) and read back (fld dword [esp+N]) */
inline void StoreFloatBits(uint32_t &slot, float f)
{
    union { float f; uint32_t u; } c;
    c.f = f;
    slot = c.u;
}
inline float FloatFromBits(uint32_t bits)
{
    union { float f; uint32_t u; } c;
    c.u = bits;
    return c.f;
}

/* the COM and vtable calls of this range; the object is the first argument, as the original pushes it */
typedef uint32_t(CC_STDCALL *Stdcall1Fn)(void *self);
typedef void(CC_STDCALL *Stdcall3Fn)(void *self, uint32_t a, uint32_t b);
typedef uint32_t(CC_THISCALL *Thiscall0Fn)(void *self);

/* 0x18C2E4A5..0x18C2E544 and 0x18C2E6D7..0x18C2E776: the hardware flush when bit 0 of [0x18C38FCC] is set. The view
 * origin is added to x and y of the three vertices of every triangle of the batch, then the batch is drawn. Unlike
 * TextureBatch::Flush(device, true) there is no VerticesNeedOrigin test here (the listing has none). esi is the
 * caller's value: the test before the loop uses it; the loop and the draw use VertexEnd(), which the loop reloads.
 * Returns the esi the original leaves: the draw's count (sub esi,ecx; sar esi,5), or the caller's esi when nothing is drawn. */
uint32_t FlushHardwareWithOrigin(uint32_t device, uint32_t esi)
{
    uint32_t start = Mem32(device);                               /* mov eax,[ebx] */
    if (static_cast<int32_t>((esi - start) & 0xFFFFFFE0u) <= 0)   /* mov edx,esi; sub edx,eax; test edx,0xffffffe0; jle */
        return esi;
    if (start < esi) {                                            /* cmp eax,esi; jae (unsigned) */
        uint32_t triangle = start;
        do {
            triangle += 0x60;                                     /* add eax,0x60 */
            const float ox = static_cast<float>(GfxViewState::OriginX());   /* fild [0x18c38ff0] */
            const float oy = static_cast<float>(GfxViewState::OriginY());   /* fild [0x18c38ff4] */
            MemF(triangle - 0x60) = ox + MemF(triangle - 0x60);   /* fadd [eax-0x60]; fstp [eax-0x60] */
            MemF(triangle - 0x5C) = oy + MemF(triangle - 0x5C);
            MemF(triangle - 0x40) = ox + MemF(triangle - 0x40);
            MemF(triangle - 0x3C) = oy + MemF(triangle - 0x3C);
            MemF(triangle - 0x20) = ox + MemF(triangle - 0x20);
            MemF(triangle - 0x1C) = oy + MemF(triangle - 0x1C);
            esi = VertexEnd();                                    /* mov esi,[0x18ca11d8] */
        } while (triangle < esi);                                 /* cmp eax,esi; jb (unsigned) */
    }
    /* 0x18C2E510: the draw of [start, VertexEnd) with the count (end - start) >> 5 */
    start = Mem32(device);                                        /* mov ecx,[ebx] */
    const int32_t count = static_cast<int32_t>(esi - start) >> 5; /* sub esi,ecx; sar esi,5 */
    const uint32_t hr = DrawTriangles(Mem32(EA(device, 0x14)), start, static_cast<uint32_t>(count));
    if (hr != 0) {                                                /* test eax,eax; je */
        ReportError(hr, "DrawPrimitive");                       /* 'DrawPrimitive' */
        DrawOk() = 0;                                             /* mov byte [0x18c3a504],0 */
    }
    return static_cast<uint32_t>(count);                          /* esi is still the count (stdcall keeps esi) */
}

} // namespace

uint32_t CameraBody::EmitSecondTriangle(uint32_t addr)
{
    CameraBodyState &st = state_;
    /* the registers of the original, as locals (the body's values on entry) */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t cl = st.cl, al = st.al, dl = st.dl;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* B[N] is the byte [esp+N] */

    /* the x87 stack: fp[fpn - 1] is st0 */
    float fp[8];
    int fpn = 0;
    float ftmp = 0.0f;
    uint32_t fn = 0;
    uint32_t c0 = 0;
    float fv = 0.0f;

#define C3_SAVE_REGS()                                                                             \
    do {                                                                                           \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp; st.edi = edi;        \
        st.esi = esi; st.cl = cl; st.al = al; st.dl = dl;                                          \
    } while (0)
#define C3_EXIT_TO(target)                                                                         \
    do {                                                                                           \
        C3_SAVE_REGS();                                                                            \
        return (uint32_t)(target);                                                                 \
    } while (0)
#define FPUSH(v) (fp[fpn++] = (v))
#define FPOP() (fp[--fpn])
#define ST0() (fp[fpn - 1])

    /* the entry: the dispatcher calls this with the address of a label of the range */
    switch (addr) {
    case 0x18C2DD80u: goto L18C2DD80;
    case 0x18C2DD8Au: goto L18C2DD8A;
    case 0x18C2DDF0u: goto L18C2DDF0;
    case 0x18C2DE47u: goto L18C2DE47;
    case 0x18C2DE98u: goto L18C2DE98;
    case 0x18C2DEA2u: goto L18C2DEA2;
    case 0x18C2E0D9u: goto L18C2E0D9;
    case 0x18C2E149u: goto L18C2E149;
    case 0x18C2E14Du: goto L18C2E14D;
    case 0x18C2E442u: goto L18C2E442;
    case 0x18C2E44Du: goto L18C2E44D;
    case 0x18C2E453u: goto L18C2E453;
    case 0x18C2E54Cu: goto L18C2E54C;
    case 0x18C2E5A1u: goto L18C2E5A1;
    case 0x18C2E654u: goto L18C2E654;
    case 0x18C2E679u: goto L18C2E679;
    /* CameraBody_BeginColumn.cpp hands off the jmp at 0x18C2C772 to 0x18C2E679 (formerly 0x18C2E680), the instruction after the listing's
     * target 0x18C2E679 (mov ecx,[esp+0xc8]). The entry is taken here as 0x18C2E679, the right behaviour; that file
     * should hand off to 0x18C2E679 */
    case 0x18C2E680u: goto L18C2E679;
    case 0x18C2E690u: goto L18C2E690;
    case 0x18C2E77Fu: goto L18C2E77F;
    case 0x18C2E7BAu: goto L18C2E7BA;
    case 0x18C2E7DCu: goto L18C2E7DC;
    case 0x18C2E7F7u: goto L18C2E7F7;
    case 0x18C2E7FDu: goto L18C2E7FD;
    default:
        /* not a label of this range: nothing to run; the draw is reported as failed */
        st.result = false;
        C3_EXIT_TO(0);
    }

/* ---- 0x18C2DD80..0x18C2DDBD: the first tile test of the row ---- */
L18C2DD80:
    esi = (int32_t)VertexEnd();
    S[0x24 / 4] = (uint32_t)ecx;                           /* mov [esp+0x24],ecx */

/* 0x18C2DD8A: the same block entered from C2 at 0x18C2DC3A (je after the test of [0x18CA11F0]); esi and the stack copy of ecx are set by C2 */
L18C2DD8A:
    edx = 0;
    edi = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();         /* the GfxDevice object */
    edx = TileByte(eax, 2);                                /* mov dl,[eax+2] (edx zeroed first) */
    eax = (int32_t)landscape::TextureSlotBits();
    ebp = edx;
    edx = (int32_t)landscape::TextureSlotBiasBits();
    ebp = Add32(ebp, edx);
    if (ebp == eax)
        goto L18C2E0D9;                                    /* 0x18C2DDA6 je */
    TextureBatch::Switch(GfxDevice::Current(), ebp);       /* 0x18C2DDAC..0x18C2E0D5 */
    esi = (int32_t)VertexEnd();
    ecx = (int32_t)S[0x24 / 4];
    goto L18C2E0D9;

L18C2DDF0:
    if ((uint32_t)edx != S[0x3C / 4])                      /* cmp edx,[esp+0x3C]; jne */
        goto L18C2DE47;
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);                /* and ebp,0xff */
    {
        const TextureEntry t = TextureEntry::Find(edx, ecx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x78));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto L18C2DD80;                                        /* 0x18C2DE42 jmp */

/* ---- 0x18C2DE47: the table lookup when edx differs from the row limit ---- */
L18C2DE47:
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    {
        const TextureEntry t = TextureEntry::Find(ecx, edx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x18));
        eax = (int32_t)t.address;
        ecx = (int32_t)t.uv;
    }
    goto L18C2DD80;                                        /* 0x18C2DE93 jmp */

/* ---- 0x18C2DE98: the entry of the path with the flag at [0x18C38FCC] ---- */
L18C2DE98:
    esi = (int32_t)VertexEnd();
    ecx = S[0x24 / 4];                                     /* mov ecx,[esp+0x24] */

/* 0x18C2DEA2: the same block entered from C2 at 0x18C2DC40 (esi and ecx are set by C2) */
L18C2DEA2:
    eax = (int32_t)landscape::TextureSlotBiasBits();
    edi = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    TextureFlagByte() = 0;                     /* mov byte [0x18ca11f0],0 */
    ebp = Add32(eax, 5);                                   /* lea ebp,[eax+5] */
    eax = (int32_t)landscape::TextureSlotBits();
    if (ebp == eax)                                        /* cmp ebp,eax; je 0x18c2e0d9 */
        goto L18C2E0D9;
    TextureBatch::Switch(GfxDevice::Current(), ebp);       /* 0x18C2DEC4..0x18C2E0D5 */
    esi = (int32_t)VertexEnd();
    ecx = (int32_t)S[0x24 / 4];
    /* falls into L18C2E0D9 */

/* ---- 0x18C2E0D9: store the four records of the row (and the frame values) and the stack pointer update ---- */
L18C2E0D9:
    edx = (int32_t)Mem32((uint32_t)ecx);                   /* mov edx,[ecx] */
    Mem32(EA(esi, 0x18)) = (uint32_t)edx;                  /* mov [esi+0x18],edx */
    eax = S[0x24 / 4];
    edx = (int32_t)VertexEnd();
    ecx = (int32_t)Mem32(EA(eax, 4));                      /* mov ecx,[eax+4] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;                  /* mov [edx+0x1c],ecx */
    eax = (int32_t)VertexEnd();
    ecx = S[0x24 / 4];
    eax = Add32(eax, 0x20);
    VertexEnd() = (uint32_t)eax;
    edx = (int32_t)Mem32(EA(ecx, 8));                      /* mov edx,[ecx+8] */
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;                  /* mov [eax+0x18],edx */
    eax = S[0x24 / 4];
    edx = (int32_t)VertexEnd();
    ecx = (int32_t)Mem32(EA(eax, 0xC));                    /* mov ecx,[eax+0xc] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;
    eax = (int32_t)VertexEnd();
    ecx = S[0x24 / 4];
    eax = Add32(eax, 0x20);
    VertexEnd() = (uint32_t)eax;
    edx = (int32_t)Mem32(EA(ecx, 0x10));                   /* mov edx,[ecx+0x10] */
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;
    eax = S[0x24 / 4];
    edx = (int32_t)VertexEnd();
    ecx = (int32_t)Mem32(EA(eax, 0x14));                   /* mov ecx,[eax+0x14] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;
    eax = (int32_t)VertexEnd();
    eax = Sub32(eax, 0x40);
    VertexEnd() = (uint32_t)eax;
/* 0x18C2E149: the tail of the row copy (entered from C2 at 0x18C2DBA3) */
L18C2E149:
    ebx = (int32_t)S[0x70 / 4];                            /* mov ebx,[esp+0x70] */
/* 0x18C2E14D: the same tail from C2 at 0x18C2DB4A, after the ebx load */
L18C2E14D:
    ecx = (int32_t)VertexEnd();
    eax = (int32_t)S[0x7C / 4];
    esi = (int32_t)S[0x94 / 4];
    ebp = (int32_t)S[0x9C / 4];
    Mem32(EA(ecx, 0x10)) = (uint32_t)eax;                  /* mov [ecx+0x10],eax */
    edx = (int32_t)VertexEnd();
    eax = (int32_t)S[0x78 / 4];
    ecx = (int32_t)S[0xC0 / 4];
    Mem32(EA(edx, 0x14)) = (uint32_t)eax;                  /* mov [edx+0x14],eax */
    edx = (int32_t)S[0x4C / 4];
    edi = (int32_t)S[0x98 / 4];
    eax = Add32(edx, ecx);                                 /* lea eax,[edx+ecx] */
    ecx = (int32_t)VertexEnd();
    eax = (int32_t)((int32_t)eax >> 16);                   /* sar eax,0x10 */
    S[0x28 / 4] = (uint32_t)eax;
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    FPUSH(ST0());                                          /* fld st(0) */
    MemF((uint32_t)ecx) = FPOP();                          /* fstp [ecx] */

    /* 0x18C2E19F..0x18C2E1D2: the second frame value, stored at [G+4] and the next record */
    ecx = (int32_t)S[0x38 / 4];
    eax = ecx;
    eax = Sub32(eax, esi);
    esi = (int32_t)S[0x34 / 4];
    eax = (int32_t)((int32_t)eax >> 16);
    S[0x28 / 4] = (uint32_t)eax;
    eax = (int32_t)VertexEnd();
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    StoreFloatBits(S[0x14 / 4], ST0());                    /* fst dword [esp+0x14] */
    MemF(EA(eax, 4)) = FPOP();                             /* fstp [eax+4] */
    eax = (int32_t)VertexEnd();
    eax = Add32(eax, 0x20);
    VertexEnd() = (uint32_t)eax;
    Mem32(EA(eax, 0x10)) = (uint32_t)esi;                  /* mov [eax+0x10],esi */
    eax = (int32_t)VertexEnd();
    esi = (int32_t)S[0x64 / 4];
    Mem32(EA(eax, 0x14)) = (uint32_t)esi;                  /* mov [eax+0x14],esi */

    /* 0x18C2E1DE..0x18C2E23D: the third and fourth record values */
    eax = (int32_t)S[0x74 / 4];
    eax = Add32(eax, edx);
    esi = (int32_t)S[0x80 / 4];
    eax = (int32_t)((int32_t)eax >> 16);
    S[0x28 / 4] = (uint32_t)eax;
    eax = (int32_t)VertexEnd();
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    edx = (int32_t)((int32_t)edx >> 16);                   /* sar edx,0x10 */
    StoreFloatBits(S[0x44 / 4], ST0());                    /* fst dword [esp+0x44] */
    MemF((uint32_t)eax) = FPOP();                          /* fstp [eax] */
    eax = ecx;
    eax = Sub32(eax, ebp);
    eax = Add32(eax, edi);
    eax = (int32_t)((int32_t)eax >> 16);
    S[0x28 / 4] = (uint32_t)eax;
    eax = (int32_t)VertexEnd();
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    S[0x28 / 4] = (uint32_t)edx;                           /* mov [esp+0x28],edx */
    MemF(EA(eax, 4)) = FPOP();                             /* fstp [eax+4] */
    eax = (int32_t)VertexEnd();
    eax = Add32(eax, 0x20);
    VertexEnd() = (uint32_t)eax;
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] (edx) */
    Mem32(EA(eax, 0x10)) = (uint32_t)ebx;                  /* mov [eax+0x10],ebx */
    eax = (int32_t)VertexEnd();
    Mem32(EA(eax, 0x14)) = (uint32_t)esi;                  /* mov [eax+0x14],esi */
    esi = (int32_t)S[0x60 / 4];                            /* mov esi,[esp+0x60] */
    edx = (int32_t)VertexEnd();
    ecx = Sub32(ecx, esi);
    ecx = (int32_t)((int32_t)ecx >> 16);
    MemF((uint32_t)edx) = FPOP();                          /* fstp [edx] */
    eax = (int32_t)VertexEnd();
    S[0x28 / 4] = (uint32_t)ecx;
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    MemF(EA(eax, 4)) = FPOP();                             /* fstp [eax+4] */
    al = UvWrapped();                    /* mov al,[0x18ca11f2] */
    if (al == 0)                                           /* test al,al; je */
        goto L18C2E442;

    /* 0x18C2E26B..0x18C2E440: the flagged path (the byte at [0x18CA11F2] set): the tile index and the records */
    /* The byte loads go into eax/ecx/edx, not al/cl/dl: the colour sums below read the full registers. */
    eax = 0;
    ecx = 0;
    eax = B[0x7E];                                         /* mov al,[esp+0x7E] */
    ecx = B[0x72];                                         /* mov cl,[esp+0x72] */
    eax = Add32(eax, ecx);
    ecx = (int32_t)S[0x7C / 4];
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    FPUSH(FloatFromBits(S[0x44 / 4]));                     /* fld dword [esp+0x44] */
    eax = Sub32(eax, edx);
    edx = 0;
    edi = eax;
    eax = 0;
    eax = (int32_t)(((uint32_t)ecx >> 8) & 0xFFu);         /* mov al,ch */
    edx = (int32_t)(((uint32_t)ebx >> 8) & 0xFFu);         /* mov dl,bh */
    eax = Add32(eax, edx);
    ebx = (int32_t)((uint32_t)ebx & 0xFFu);                /* and ebx,0xff */
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    eax = Sub32(eax, edx);
    esi = (int32_t)VertexEnd();
    edi = (int32_t)((int32_t)edi >> 1);                    /* sar edi,1 */
    edi = Shl32(edi, 8);
    eax = (int32_t)((int32_t)eax >> 1);                    /* sar eax,1 */
    edi = Add32(edi, eax);
    eax = (int32_t)((uint32_t)ecx & 0xFFu);                /* mov eax,ecx; and eax,0xff */
    ecx = 0;
    eax = Add32(eax, ebx);
    ecx = B[0x82];                                         /* mov cl,[esp+0x82] */
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    eax = Sub32(eax, edx);
    ebx = (int32_t)S[0x78 / 4];
    edi = Shl32(edi, 8);
    eax = (int32_t)((int32_t)eax >> 1);
    esi = Sub32(esi, 0x40);
    UvWrapped() = 0;                     /* mov byte [0x18ca11f2],0 */
    ebp = Add32(edi, eax);                                 /* lea ebp,[edi+eax] */
    eax = 0;
    eax = B[0x7A];                                         /* mov al,[esp+0x7A] */
    VertexEnd() = (uint32_t)esi;
    eax = Add32(eax, ecx);
    ecx = (int32_t)S[0x80 / 4];
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    eax = Sub32(eax, edx);
    Mem32(EA(esi, 0x10)) = (uint32_t)ebp;                  /* mov [esi+0x10],ebp */
    esi = eax;
    eax = 0;
    edx = 0;
    eax = (int32_t)(((uint32_t)ebx >> 8) & 0xFFu);         /* mov al,bh */
    edx = (int32_t)(((uint32_t)ecx >> 8) & 0xFFu);         /* mov dl,ch */
    ecx = (int32_t)((uint32_t)ecx & 0xFFu);                /* and ecx,0xff */
    eax = Add32(eax, edx);
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    esi = (int32_t)((int32_t)esi >> 1);                    /* sar esi,1 */
    eax = Sub32(eax, edx);
    esi = Shl32(esi, 8);
    eax = (int32_t)((int32_t)eax >> 1);
    esi = Add32(esi, eax);
    eax = (int32_t)((uint32_t)ebx & 0xFFu);                /* mov eax,ebx; and eax,0xff */
    eax = Add32(eax, ecx);
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    eax = Sub32(eax, edx);
    edx = (int32_t)S[0x94 / 4];
    esi = Shl32(esi, 8);
    eax = (int32_t)((int32_t)eax >> 1);
    ebx = Add32(esi, eax);                                 /* lea ebx,[esi+eax] */
    eax = (int32_t)VertexEnd();
    Mem32(EA(eax, 0x14)) = (uint32_t)ebx;                  /* mov [eax+0x14],ebx */
    eax = (int32_t)S[0x60 / 4];
    ecx = (int32_t)VertexEnd();
    eax = Add32(eax, edx);
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    MemF((uint32_t)ecx) = FPOP();                          /* fstp [ecx] */
    ecx = (int32_t)S[0x38 / 4];
    eax = Sub32(eax, edx);
    eax = (int32_t)((int32_t)eax >> 1);
    ecx = Sub32(ecx, eax);
    ecx = (int32_t)((int32_t)ecx >> 16);
    S[0x28 / 4] = (uint32_t)ecx;
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    FPUSH(ST0());                                          /* fld st(0) */
    edx = (int32_t)VertexEnd();
    ecx = 8;
    MemF(EA(edx, 4)) = FPOP();                             /* fstp [edx+4] */
    esi = (int32_t)VertexEnd();
    /* fxch st(1) */
    ftmp = fp[fpn - 1];
    fp[fpn - 1] = fp[fpn - 2];
    fp[fpn - 2] = ftmp;
    edi = Add32(esi, 0x60);                                /* lea edi,[esi+0x60] */
    /* rep movsd: 8 dwords from [esi] to [edi] */
    for (int i = 0; i < 8; i++)
        Mem32(EA(edi, 4 * i)) = Mem32(EA(esi, 4 * i));
    esi = Add32(esi, 0x20);
    edi = Add32(edi, 0x20);
    ecx = 0;
    /* 0x18C2E370..0x18C2E39A: copy G+0x20 to G+0x80, then G+0x40 to G+0xA0 (8 dwords each) */
    eax = (int32_t)VertexEnd();
    ecx = 8;
    esi = Add32(eax, 0x20);
    edi = Add32(eax, 0x80);
    for (int i = 0; i < 8; i++)
        Mem32(EA(edi, 4 * i)) = Mem32(EA(esi, 4 * i));
    ecx = 0;
    eax = (int32_t)VertexEnd();
    ecx = 8;
    esi = Add32(eax, 0x40);
    edi = Add32(eax, 0xA0);
    for (int i = 0; i < 8; i++)
        Mem32(EA(edi, 4 * i)) = Mem32(EA(esi, 4 * i));
    ecx = 0;
    eax = (int32_t)VertexEnd();
    ecx = (int32_t)S[0x7C / 4];
    eax = Add32(eax, 0x60);
    VertexEnd() = (uint32_t)eax;
    Mem32(EA(eax, 0x10)) = (uint32_t)ecx;                  /* mov [eax+0x10],ecx */
    edx = (int32_t)VertexEnd();
    eax = (int32_t)S[0x78 / 4];
    Mem32(EA(edx, 0x14)) = (uint32_t)eax;                  /* mov [edx+0x14],eax */
    ecx = (int32_t)VertexEnd();
    MemF((uint32_t)ecx) = FPOP();                          /* fstp [ecx] */
    FPUSH(FloatFromBits(S[0x14 / 4]));                     /* fld dword [esp+0x14] */
    edx = (int32_t)VertexEnd();
    MemF(EA(edx, 4)) = FPOP();                             /* fstp [edx+4] */
    eax = (int32_t)VertexEnd();
    eax = Add32(eax, 0x40);
    FPUSH(FloatFromBits(S[0x44 / 4]));                     /* fld dword [esp+0x44] */
    VertexEnd() = (uint32_t)eax;
    Mem32(EA(eax, 0x10)) = (uint32_t)ebp;                  /* mov [eax+0x10],ebp */
    eax = (int32_t)VertexEnd();
    Mem32(EA(eax, 0x14)) = (uint32_t)ebx;                  /* mov [eax+0x14],ebx */
    ecx = (int32_t)VertexEnd();
    MemF((uint32_t)ecx) = FPOP();                          /* fstp [ecx] */
    edx = (int32_t)VertexEnd();
    MemF(EA(edx, 4)) = FPOP();                             /* fstp [edx+4] */
    FPUSH(ColumnThreshold());                    /* fld dword [0x18c33978] */
    eax = (int32_t)VertexEnd();
    MemF(EA(eax, 0x18)) = FPOP();                          /* fstp [eax+0x18] */
    eax = (int32_t)VertexEnd();
    ecx = (int32_t)landscape::ColumnThresholdBits();         /* mov ecx,[0x18c33978]: the raw dword */
    eax = Sub32(eax, 0x20);
    VertexEnd() = (uint32_t)eax;
    Mem32(EA(eax, 0x18)) = (uint32_t)ecx;                  /* mov [eax+0x18],ecx */
    eax = (int32_t)VertexEnd();
    edx = (int32_t)landscape::ColumnBaseBits();         /* mov edx,[0x18c33970]: the raw dword */
    eax = Sub32(eax, 0x20);
    VertexEnd() = (uint32_t)eax;
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;                  /* mov [eax+0x18],edx */
    esi = (int32_t)VertexEnd();
    esi = Add32(esi, 0x60);
    goto L18C2E44D;                                        /* jmp */

/* ---- 0x18C2E442: the flag at [0x18CA11F2] clear: the pending float is dropped ---- */
L18C2E442:
    esi = (int32_t)VertexEnd();
    fpn--;                                                 /* fstp st(0) */
    esi = Add32(esi, 0x20);
    /* falls into L18C2E44D */

L18C2E44D:
    VertexEnd() = (uint32_t)esi;        /* mov [0x18ca11d8],esi */

/* 0x18C2E453: the compare of the row end (entered from C2 at 0x18C2DAC0 and 0x18C2DAEE with the store done) */
L18C2E453:
    if ((uint32_t)esi < GfxDrawBuffers::VertexCursorLimit())    /* cmp esi,[0x18ca11dc]; jb */
        goto L18C2E54C;
    /* 0x18C2E45F: the flush at the end of the draw; the batch is [device->vertices, VertexEnd()) */
    al = LandscapeHwByte();                    /* mov al,[0x18c38fcc] */
    ebx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();   /* mov ebx,[0x18c664f4] */
    if (al & 1)                                            /* test al,1; jg 0x18c2e4a5 */
        goto L18C2E4A5;
    /* 0x18C2E46E: software: SoftwareTriangle on each triangle of the batch, no origin */
    edi = Mem32((uint32_t)ebx);                            /* mov edi,[ebx] */
    if ((uint32_t)edi >= (uint32_t)esi)                    /* cmp edi,esi; jae (unsigned) */
        goto L18C2E544;
    do {
        esi = Add32(edi, 0x20);                            /* lea esi,[edi+0x20] */
        ecx = (int32_t)TexturePixels();                    /* mov ecx,[0x18ca11e0] */
        edx = Add32(esi, 0x20);                            /* lea edx,[esi+0x20] */
        SoftwareTriangle::Draw((uint32_t)edi, (uint32_t)esi, (uint32_t)edx, TexturePixels(), 8u);   /* push 8 ... call */
        eax = (int32_t)VertexEnd();                        /* mov eax,[0x18ca11d8] */
        edi = Add32(edi, 0x60);                            /* add edi,0x60 */
        esi = Add32(esi, 0x60);                            /* add esi,0x60 */
    } while ((uint32_t)edi < (uint32_t)eax);               /* cmp edi,eax; jb (unsigned) */
    goto L18C2E544;

/* 0x18C2E4A5: hardware with the view origin added to the batch (the flag bit set) */
L18C2E4A5:
    esi = (int32_t)FlushHardwareWithOrigin((uint32_t)ebx, (uint32_t)esi);
    /* falls into L18C2E544 */

/* 0x18C2E544: VertexEnd = the start of the device's batch (entered from the flushes and the jumps above) */
L18C2E544:
    esi = (int32_t)Mem32((uint32_t)ebx);                   /* mov esi,[ebx] */
    VertexEnd() = (uint32_t)esi;                           /* mov [0x18ca11d8],esi */
    /* falls into L18C2E54C */

/* ---- 0x18C2E54C: the float steps of the column, the flag byte at [esp+0xC4] and the compare with 0x18C3397C ---- */
L18C2E54C:
    FPUSH(ColumnTempB());                    /* fld dword [0x18c76788] */
    ST0() = ST0() + ColumnStep();           /* fadd dword [0x18c3396c] */
    eax = (int32_t)S[0xC0 / 4];                            /* mov eax,[esp+0xC0] */
    ecx = (int32_t)S[0x4C / 4];                            /* mov ecx,[esp+0x4C] */
    ecx = Add32(ecx, eax);
    al = B[0xC4];                                          /* mov al,[esp+0xC4] */
    /* test al,al: the flags of this test feed sete below (the x87 instructions do not change the flags) */
    fv = ST0();
    ColumnTempB() = fv;                      /* fst dword [0x18c76788] */
    c0 = (ST0() < ColumnScale()) ? 1u : 0u;  /* fcomp dword [0x18c3397c]: C0 = st0 < m */
    FPOP();
    S[0x4C / 4] = (uint32_t)ecx;                           /* mov [esp+0x4C],ecx */
    cl = (al == 0) ? 1 : 0;                                /* sete cl */
    B[0xC4] = cl;                                          /* mov [esp+0xC4],cl */
    eax = (int32_t)(((uint32_t)eax & 0xFFFF0000u) | (c0 ? 0x0100u : 0u));   /* fnstsw ax: C0 is bit 8 */
    ecx = (int32_t)(((uint32_t)ecx & 0xFFFFFF00u) | cl);
    if (eax & 0x100)                                       /* test ah,1; jne */
        goto L18C2E5A1;
    FPUSH(ColumnTempB());                    /* fld dword [0x18c76788] */
    ST0() = ST0() - ColumnScale();           /* fsub dword [0x18c3397c] */
    ColumnTempB() = FPOP();                  /* fstp dword [0x18c76788] */
    /* falls into L18C2E5A1 */

/* ---- 0x18C2E5A1: the next column: the pointers and the stack copies of the loop ---- */
L18C2E5A1:
    edx = (int32_t)landscape::MapStrideBits();
    ebx = (int32_t)S[0x6C / 4];
    ecx = (int32_t)S[0x9C / 4];
    eax = (int32_t)((uint32_t)edx * 4u);                   /* lea eax,[edx*4] */
    edx = (int32_t)S[0xE8 / 4];
    S[0x14 / 4] = (uint32_t)eax;
    ebx = Add32(ebx, eax);
    eax = (int32_t)S[0x94 / 4];
    S[0x30 / 4] = (uint32_t)edx;
    edx = (int32_t)S[0x78 / 4];
    S[0x60 / 4] = (uint32_t)eax;
    eax = (int32_t)S[0xA8 / 4];
    S[0x44 / 4] = (uint32_t)ecx;
    ecx = (int32_t)S[0x34 / 4];
    S[0x40 / 4] = (uint32_t)eax;
    eax = (int32_t)S[0x64 / 4];
    S[0x80 / 4] = (uint32_t)edx;
    dl = B[0xA0];                                          /* mov dl,[esp+0xA0] */
    S[0x88 / 4] = (uint32_t)ecx;
    cl = B[0xD0];                                          /* mov cl,[esp+0xD0] */
    S[0xA4 / 4] = (uint32_t)eax;
    eax = (int32_t)S[0x48 / 4];
    B[0xCC] = dl;                                          /* mov [esp+0xCC],dl */
    edx = (int32_t)S[0xDC / 4];
    B[0xBC] = cl;                                          /* mov [esp+0xBC],cl */
    ecx = (int32_t)S[0x84 / 4];
    S[0x6C / 4] = (uint32_t)ebx;
    ebx = (int32_t)S[0x7C / 4];
    eax = Add32(eax, 1);                                   /* inc eax */
    edx = Add32(edx, 1);                                   /* inc edx */
    S[0x70 / 4] = (uint32_t)ebx;
    S[0x48 / 4] = (uint32_t)eax;
    S[0xDC / 4] = (uint32_t)edx;
    if (eax < ecx)                                         /* cmp eax,ecx; jl: signed */
        C3_EXIT_TO(0x18C2CD8Du);

/* 0x18C2E654: the column past the limit (entered from A at 0x18C2CD70); the column loop's end */
L18C2E654:
    eax = (int32_t)S[0x98 / 4];
    ecx = (int32_t)S[0x38 / 4];
    ebx = (int32_t)S[0xB8 / 4];
    ebp = (int32_t)S[0xD8 / 4];
    ecx = Add32(ecx, eax);
    S[0x38 / 4] = (uint32_t)ecx;
    edi = ecx;                                             /* mov edi,ecx */
    eax = (int32_t)S[0x74 / 4];                            /* mov eax,[esp+0x74] */
    /* falls into L18C2E679 */

/* ---- 0x18C2E679: the row epilogue of the column loop: the column counter against [esp+0xC8] (entered from C2 at
 * 0x18C2C772 with eax and edi set) ---- */
L18C2E679:
    ecx = (int32_t)S[0xC8 / 4];                            /* mov ecx,[esp+0xc8] */
    ebx = Add32(ebx, 1);                                   /* 0x18C2E680: inc ebx */
    S[0xB8 / 4] = (uint32_t)ebx;                           /* mov [esp+0xb8],ebx */
    if (ebx < ecx)                                         /* cmp ebx,ecx; jl: signed */
        /* the listing's target is 0x18C2C72F (mov ecx,[esp+0x50]); 0x18C2C72B (mov eax,[esp+0x74]) is returned instead:
         * BeginColumn has no entry at 0x18C2C72F, and eax already holds [esp+0x74] here, so the two are the same */
        C3_EXIT_TO(0x18C2C72Bu);
    /* falls into L18C2E690 */

/* ---- 0x18C2E690: the final batch flush (flag bit 0 at [0x18C38FCC] picks the hardware path) ---- */
L18C2E690:
    al = LandscapeHwByte();                    /* mov al,[0x18c38fcc] */
    edi = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();   /* mov edi,[0x18c664f4] */
    if (al & 1) {                                          /* test al,1; jg 0x18c2e6d7 */
        esi = (int32_t)FlushHardwareWithOrigin((uint32_t)edi, (uint32_t)esi);
        goto L18C2E776;
    }
    /* 0x18C2E69F: software: SoftwareTriangle on each triangle, no origin */
    ebx = (int32_t)Mem32((uint32_t)edi);                   /* mov ebx,[edi] */
    if ((uint32_t)ebx >= (uint32_t)esi)                    /* cmp ebx,esi; jae (unsigned) */
        goto L18C2E776;
    do {
        esi = Add32(ebx, 0x20);                            /* lea esi,[ebx+0x20] */
        ecx = (int32_t)TexturePixels();                    /* mov ecx,[0x18ca11e0] */
        edx = Add32(esi, 0x20);                            /* lea edx,[esi+0x20] */
        SoftwareTriangle::Draw((uint32_t)ebx, (uint32_t)esi, (uint32_t)edx, TexturePixels(), 8u);   /* push 8 ... call */
        eax = (int32_t)VertexEnd();                        /* mov eax,[0x18ca11d8] */
        ebx = Add32(ebx, 0x60);                            /* add ebx,0x60 */
        esi = Add32(esi, 0x60);                            /* add esi,0x60 */
    } while ((uint32_t)ebx < (uint32_t)eax);               /* cmp ebx,eax; jb (unsigned) */
    goto L18C2E776;

/* 0x18C2E776: the batch is empty again: the origin flag is cleared, VertexEnd = device->vertices */
L18C2E776:
    eax = (int32_t)Mem32((uint32_t)edi);                   /* mov eax,[edi] */
    VerticesNeedOrigin() = 0;                              /* mov byte [0x18ca11fc],0 */
    /* falls into L18C2E77F */

/* ---- 0x18C2E77F: the screen's record pointer and the final flag test ---- */
L18C2E77F:
    VertexEnd() = (uint32_t)eax;                           /* mov [0x18ca11d8],eax */
    al = LandscapeHwByte();
    if (al & 1)                                            /* test al,1; jg */
        goto L18C2E7BA;
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    ecx = (int32_t)Mem32(EA(ecx, 0x38));                   /* mov ecx,[ecx+0x38] */
    edx = (int32_t)Mem32((uint32_t)ecx);
    /* call [edx+0x20]: thiscall, ecx = the object, no arguments; the result is tested */
    fn = Mem32(EA(edx, 0x20));
    eax = (int32_t)((Thiscall0Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)ecx);
    if (eax == 0)                                          /* test eax,eax; je 0x18C2E7FD */
        goto L18C2E7FD;
    /* 0x18C2E79F: push 0x18c3a674; push eax; call ReportError; add esp,8; xor al,al; pop x4; add esp,0xf0; ret */
    ReportError((uint32_t)eax, "CamUnlockLandscapeSurfaceForSoftwareRendering");
    st.result = false;
    C3_EXIT_TO(0);

/* ---- 0x18C2E7BA: the trace of the count and the release of the object ---- */
L18C2E7BA:
    esi = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    eax = (int32_t)Mem32(EA(esi, 0x708));
    if (eax <= 1)                                          /* cmp eax,1; jle */
        goto L18C2E7DC;
    /* push eax; push 0x18c3a348; push 0; call [0x18c31000]: cdecl, level 0, caller cleans */
    engine::gfxengine::GfxImports::trace(0u, "GFX ENGINE: WARNING: LandscapeScene Lockcounter is %d instead of 1", eax);
    /* falls into L18C2E7DC */

L18C2E7DC:
    eax = (int32_t)Mem32(EA(esi, 0x14));                   /* mov eax,[esi+0x14] */
    /* push eax; mov ecx,[eax]; call [ecx+0x18]: stdcall, the object is the first argument */
    ecx = (int32_t)Mem32((uint32_t)eax);
    fn = Mem32(EA(ecx, 0x18));
    eax = (int32_t)((Stdcall1Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)eax);
    if (eax == 0)                                          /* test eax,eax; je */
        goto L18C2E7F7;
    ReportError((uint32_t)eax, "EndLandscapeScene");         /* push 0x18c3a518; push eax; call ReportError */
    /* falls into L18C2E7F7 */

L18C2E7F7:
    Mem32(EA(esi, 0x708)) = Mem32(EA(esi, 0x708)) - 1u;    /* dec dword [esi+0x708] */
    /* falls into L18C2E7FD */

/* ---- 0x18C2E7FD: the final value of al and the return of the draw ---- */
L18C2E7FD:
    al = DrawOk();                    /* mov al,[0x18c3a504] */
    st.result = (al != 0);
    C3_EXIT_TO(0);

#undef C3_SAVE_REGS
#undef C3_EXIT_TO
#undef FPUSH
#undef FPOP
#undef ST0
}

} // namespace engine::gfxengine::camera
