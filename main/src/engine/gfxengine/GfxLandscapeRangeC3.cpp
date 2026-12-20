/*
 * GfxLandscapeRangeC3.cpp - the landscape draw body blocks of range C3, 0x18C24C21 up to the final ret at 0x18C255D0
 * (see LandscapeBodyRanges.hpp). Entered at any label of the range (the entry switch below); a jump to an address
 * outside the range is returned to the dispatcher, except the common error exit 0x18C23552 of the body, which is
 * inlined here (it reports the error and returns false).
 *
 * Registers: the locals eax..esi, cl, al, dl are copied from st on entry and back into st on every exit. The
 * stack is st.S (S[N / 4] is [esp+N]); the byte views are B[N]. The x87 stack is the small array fp (fp[fpn - 1] is
 * st0); fild and the float loads and stores are single precision, the float values are kept as float between the
 * instructions (the original keeps them in 80-bit registers between them, a difference only in the last bit).
 *
 * Calls (see the blocks for the stack layout of each):
 *   - 0x18C2E8CB: cdecl, five uint32 arguments (GfxLandscapeTriangleE8CB.cpp; caller cleans with add esp,0x14).
 *   - 0x18C0FC80: ReportError(hr, what), cdecl.
 *   - the surface vtable at [0x18C664F4]+0x14: slot 0x64 stdcall with the object as first argument (no add esp
 *     after the call), slot 0x8C stdcall with the object as first argument; slot 0x18 stdcall with the object as first
 *     argument (Release-like, its result is tested); see SurfaceMethod6Fn and the typedefs below.
 *   - the object at [0x18C664F4]+0x38 and the object at [...+0x48+ebp*4]: thiscall, ecx = the object, no arguments.
 *   - the IAT slot 0x18C31000 (BBSupportTracePrintF) with level 0 (cdecl, caller cleans).
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block. A label is only defined
 * where a jump or the entry switch uses it. All variables are declared at the top, so no goto jumps over an
 * initialisation.
 *
 * Owner: none of the classes of the rebuild (a function of GfxEngine's own globals); a free function in the engine namespace.
 */
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/LandscapeBodyRanges.hpp"

namespace engine::gfxengine {

/* 0x18C2E8CB, cdecl, five arguments (GfxLandscapeTriangleE8CB.cpp) */
void S4R_GfxLandscapeTriangleE8CB(uint32_t arg1, uint32_t arg2, uint32_t arg3, uint32_t arg4, uint32_t arg5);

namespace {

/* a byte of a tile record: the record's address is a 32-bit pointer in the original (the helper of GfxLandscapeBody.cpp) */
inline uint8_t TileByte(int32_t record, int offset)
{
    return ((const uint8_t *)(uintptr_t)(uint32_t)record)[offset];
}

/* 32-bit wrapping arithmetic (add, sub, shl), as the original's add/sub/shl */
inline int32_t Add32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a + (uint32_t)b); }
inline int32_t Sub32(int32_t a, int32_t b) { return (int32_t)((uint32_t)a - (uint32_t)b); }
inline int32_t Shl32(int32_t a, unsigned n) { return (int32_t)((uint32_t)a << n); }

/* memory at a 32-bit address (a record, a surface or a stack-independent object) */
inline uint32_t &Mem32(uint32_t addr) { return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(addr)); }
inline float &MemF(uint32_t addr) { return *reinterpret_cast<float *>(static_cast<uintptr_t>(addr)); }
/* the address base + off, computed in 32 bits */
inline uint32_t EA(int32_t base, int32_t off) { return (uint32_t)base + (uint32_t)off; }
/* a string literal of the original image (the format and the messages at these addresses) */
inline const char *StrAt(uint32_t addr) { return reinterpret_cast<const char *>(static_cast<uintptr_t>(addr)); }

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
typedef uint32_t(CC_STDCALL *SurfaceMethod6Fn)(void *self, uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e);
typedef uint32_t(CC_STDCALL *Stdcall1Fn)(void *self);
typedef void(CC_STDCALL *Stdcall3Fn)(void *self, uint32_t a, uint32_t b);
typedef uint32_t(CC_THISCALL *Thiscall0Fn)(void *self);

} // namespace

uint32_t S4R_LandscapeRangeC3(uint32_t addr, LandscapeBodyState &st)
{
    /* the registers of the original, as locals (the body's values on entry) */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint8_t cl = st.cl, al = st.al, dl = st.dl;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* B[N] is the byte [esp+N] */

    /* the x87 stack: fp[fpn - 1] is st0 */
    float fp[8];
    int fpn = 0;
    float ftmp = 0.0f;
    uint32_t hr = 0;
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
    case 0x18C24C21u: goto L18C24C21;
    case 0x18C24C2Bu: goto L18C24C2B;
    case 0x18C24C67u: goto L18C24C67;
    case 0x18C24C91u: goto L18C24C91;
    case 0x18C24CE8u: goto L18C24CE8;
    case 0x18C24D39u: goto L18C24D39;
    case 0x18C24D43u: goto L18C24D43;
    case 0x18C24D7Bu: goto L18C24D7B;
    case 0x18C24DA6u: goto L18C24DA6;
    case 0x18C24DC6u: goto L18C24DC6;
    case 0x18C24E1Bu: goto L18C24E1B;
    case 0x18C24E4Fu: goto L18C24E4F;
    case 0x18C24E53u: goto L18C24E53;
    case 0x18C24E73u: goto L18C24E73;
    case 0x18C24E93u: goto L18C24E93;
    case 0x18C24EE8u: goto L18C24EE8;
    case 0x18C24F1Cu: goto L18C24F1C;
    case 0x18C24F20u: goto L18C24F20;
    case 0x18C24F37u: goto L18C24F37;
    case 0x18C24F55u: goto L18C24F55;
    case 0x18C24F7Au: goto L18C24F7A;
    case 0x18C24FEAu: goto L18C24FEA;
    case 0x18C24FEEu: goto L18C24FEE;
    case 0x18C252EFu: goto L18C252EF;
    case 0x18C252FAu: goto L18C252FA;
    case 0x18C25300u: goto L18C25300;
    case 0x18C2534Bu: goto L18C2534B;
    case 0x18C25324u: goto L18C25324;
    case 0x18C25387u: goto L18C25387;
    case 0x18C2538Fu: goto L18C2538F;
    case 0x18C253E4u: goto L18C253E4;
    case 0x18C2549Au: goto L18C2549A;
    case 0x18C254BFu: goto L18C254BF;
    case 0x18C254D6u: goto L18C254D6;
    case 0x18C254EEu: goto L18C254EE;
    case 0x18C25516u: goto L18C25516;
    case 0x18C25552u: goto L18C25552;
    case 0x18C2557Eu: goto L18C2557E;
    case 0x18C255A0u: goto L18C255A0;
    case 0x18C255BBu: goto L18C255BB;
    case 0x18C255C1u: goto L18C255C1;
    default:
        /* not a label of this range: nothing to run; the draw is reported as failed */
        st.result = false;
        C3_EXIT_TO(0);
    }

/* ---- 0x18C24C21..0x18C24C5E: the first tile test of the row ---- */
L18C24C21:
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    S[0x24 / 4] = (uint32_t)ecx;                           /* mov [esp+0x24],ecx */

/* 0x18C24C2B: the same block entered from C2 at 0x18C24ADB (je after the test of [0x18CA11F0]); esi and the stack copy of ecx are set by C2 */
L18C24C2B:
    edx = 0;
    edi = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();         /* the GfxDevice object */
    edx = TileByte(eax, 2);                                /* mov dl,[eax+2] (edx zeroed first) */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11CC);
    ebp = edx;
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D4);
    ebp = Add32(ebp, edx);
    if (ebp == eax)
        goto L18C24F7A;                                    /* 0x18C24C47 je */
    if (LandscapeHwBit())                 /* test byte [0x18C38FCC],1; jg */
        goto L18C24E73;
    ebx = (int32_t)Mem32((uint32_t)edi);                   /* 0x18C24C5A mov ebx,[edi] */
    if ((uint32_t)ebx >= (uint32_t)esi)                    /* 0x18C24C5E jae */
        goto L18C24F20;
    /* 0x18C24C64: the loop of the row copies (E8CB over 0x60-byte records) falls into L18C24C67 */
    esi = Add32(ebx, 0x20);
L18C24C67:
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11E0);
    ecx = Add32(esi, 0x20);
    S4R_GfxLandscapeTriangleE8CB((uint32_t)ebx, (uint32_t)esi, (uint32_t)ecx, (uint32_t)eax, 8);
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ebx = Add32(ebx, 0x60);
    esi = Add32(esi, 0x60);
    if ((uint32_t)ebx < (uint32_t)eax)                     /* 0x18C24C8A jb */
        goto L18C24C67;
    goto L18C24F1C;                                        /* 0x18C24C8C jmp */

/* ---- 0x18C24C91: the table lookup when edx equals the row limit ---- */
L18C24C91:
    if ((uint32_t)edx != S[0x3C / 4])                      /* cmp edx,[esp+0x3c]; jne */
        goto L18C24CE8;
    eax = 0;
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);                /* and ebp,0xff */
    eax = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)edx);   /* mov al,[edx+0x18c33868] */
    edx = (int32_t)((uint32_t)eax * 5u);                   /* lea edx,[eax+eax*4] */
    edx = Shl32(edx, 3);
    edx = Sub32(edx, eax);
    eax = 0;
    eax = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)ecx);   /* mov al,[ecx+0x18c33868] */
    ecx = 0;
    edx = Add32(edx, eax);
    ecx = (int32_t)GAME_VAR(uint8_t, 0x18C76C1Bu + (uint32_t)edx * 4u);   /* mov cl,[edx*4+0x18c76c1b] */
    eax = (int32_t)(0x18C76C18u + (uint32_t)edx * 4u);     /* lea eax,[edx*4+0x18c76c18] */
    edx = 0;
    edx = (int32_t)GAME_VAR(uint8_t, EA(eax, 1));          /* mov dl,[eax+1] */
    ecx = (int32_t)((uint32_t)ecx & (uint32_t)ebp);
    ecx = Add32(ecx, edx);
    edx = 0;
    edx = (int32_t)GAME_VAR(uint8_t, EA(eax, 0));          /* mov dl,[eax] */
    ecx = Add32(ecx, (int32_t)((uint32_t)edx * 4u));       /* lea ecx,[ecx+edx*4] */
    ecx = (int32_t)((uint32_t)ecx * 9u);                   /* lea ecx,[ecx+ecx*8] */
    ecx = Shl32(ecx, 4);
    ecx = Add32(ecx, 0x18CA0940);
    goto L18C24C21;                                        /* 0x18C24CE3 jmp */

/* ---- 0x18C24CE8: the table lookup when edx differs from the row limit ---- */
L18C24CE8:
    eax = 0;
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);
    eax = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)ecx);   /* mov al,[ecx+0x18c33868] */
    ecx = (int32_t)((uint32_t)eax * 5u);                   /* lea ecx,[eax+eax*4] */
    ecx = Shl32(ecx, 3);
    ecx = Sub32(ecx, eax);
    eax = 0;
    eax = (int32_t)GAME_VAR(uint8_t, 0x18C33868u + (uint32_t)edx);   /* mov al,[edx+0x18c33868] */
    edx = 0;
    ecx = Add32(ecx, eax);
    edx = (int32_t)GAME_VAR(uint8_t, 0x18C76C19u + (uint32_t)ecx * 4u);   /* mov dl,[ecx*4+0x18c76c19] */
    eax = (int32_t)(0x18C76C18u + (uint32_t)ecx * 4u);     /* lea eax,[ecx*4+0x18c76c18] */
    ecx = 0;
    ecx = (int32_t)GAME_VAR(uint8_t, EA(eax, 3));          /* mov cl,[eax+3] */
    ecx = (int32_t)((uint32_t)ecx & (uint32_t)ebp);
    ecx = Add32(ecx, edx);
    edx = 0;
    edx = (int32_t)GAME_VAR(uint8_t, EA(eax, 0));          /* mov dl,[eax] */
    ecx = Add32(ecx, (int32_t)((uint32_t)edx * 4u));
    ecx = (int32_t)((uint32_t)ecx * 9u);
    ecx = Shl32(ecx, 4);
    ecx = Add32(ecx, 0x18CA08E0);
    goto L18C24C21;                                        /* 0x18C24D34 jmp */

/* ---- 0x18C24D39: the entry of the path with the flag at [0x18C38FCC] ---- */
L18C24D39:
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = S[0x24 / 4];                                     /* mov ecx,[esp+0x24] */

/* 0x18C24D43: the same block entered from C2 at 0x18C24AE1 (esi and ecx are set by C2) */
L18C24D43:
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D4);
    edi = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    GAME_VAR(uint8_t, 0x18CA11F0) = 0;                     /* mov byte [0x18ca11f0],0 */
    ebp = Add32(eax, 5);                                   /* lea ebp,[eax+5] */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11CC);
    if (ebp == eax)                                        /* 0x18C24D5F je */
        goto L18C24F7A;
    if (LandscapeHwBit())                 /* test; jg */
        goto L18C24DA6;
    ebx = (int32_t)Mem32((uint32_t)edi);                   /* 0x18C24D6E mov ebx,[edi] */
    if ((uint32_t)ebx >= (uint32_t)esi)                    /* 0x18C24D70 cmp; jae */
        goto L18C24E53;
    esi = Add32(ebx, 0x20);                                /* 0x18C24D78 lea esi,[ebx+0x20] */
L18C24D7B:
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18CA11E0);
    edx = Add32(esi, 0x20);
    S4R_GfxLandscapeTriangleE8CB((uint32_t)ebx, (uint32_t)esi, (uint32_t)edx, (uint32_t)ecx, 8);
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ebx = Add32(ebx, 0x60);
    esi = Add32(esi, 0x60);
    if ((uint32_t)ebx < (uint32_t)eax)                     /* 0x18C24D9F jb */
        goto L18C24D7B;
    goto L18C24E4F;                                        /* 0x18C24DA1 jmp */

/* ---- 0x18C24DA6: the row copy with the float additions (flag at [0x18CA11FC] set) ---- */
L18C24DA6:
    eax = (int32_t)Mem32((uint32_t)edi);                   /* mov eax,[edi] */
    edx = esi;
    edx = Sub32(edx, eax);
    if ((int32_t)((uint32_t)edx & 0xFFFFFFE0u) <= 0)       /* test edx,0xffffffe0; jle */
        goto L18C24E53;
    cl = GAME_VAR(uint8_t, 0x18CA11FC);
    if (cl == 0)                                           /* test cl,cl; je */
        goto L18C24E1B;
    if ((uint32_t)eax >= (uint32_t)esi)                    /* cmp eax,esi; jae */
        goto L18C24E1B;
L18C24DC6:
    /* fild [0x18C38FF0] ... fadd [eax-N] ... fstp [eax-N], six times, then the loop test */
    eax = Add32(eax, 0x60);
    MemF(EA(eax, -0x60)) = (float)GAME_VAR(int32_t, 0x18C38FF0) + MemF(EA(eax, -0x60));
    MemF(EA(eax, -0x5C)) = (float)GAME_VAR(int32_t, 0x18C38FF4) + MemF(EA(eax, -0x5C));
    MemF(EA(eax, -0x40)) = (float)GAME_VAR(int32_t, 0x18C38FF0) + MemF(EA(eax, -0x40));
    MemF(EA(eax, -0x3C)) = (float)GAME_VAR(int32_t, 0x18C38FF4) + MemF(EA(eax, -0x3C));
    MemF(EA(eax, -0x20)) = (float)GAME_VAR(int32_t, 0x18C38FF0) + MemF(EA(eax, -0x20));
    MemF(EA(eax, -0x1C)) = (float)GAME_VAR(int32_t, 0x18C38FF4) + MemF(EA(eax, -0x1C));
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    if ((uint32_t)eax < (uint32_t)esi)                     /* 0x18C24E19 jb */
        goto L18C24DC6;
    /* 0x18C24E1B: the call of the surface method, with the record base and the row count */
L18C24E1B:
    ecx = (int32_t)Mem32((uint32_t)edi);                   /* mov ecx,[edi] */
    eax = (int32_t)Mem32(EA(edi, 0x14));                   /* mov eax,[edi+0x14]: the surface */
    esi = Sub32(esi, ecx);
    edx = (int32_t)Mem32((uint32_t)eax);                   /* mov edx,[eax]: its vtable */
    esi = (int32_t)((int32_t)esi >> 5);                    /* sar esi,5 */
    /* push 0; push esi; push ecx; push 0x1c4; push 4; push eax; call [edx+0x64] (stdcall, six arguments) */
    fn = Mem32(EA(edx, 0x64));
    hr = ((SurfaceMethod6Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)eax, 4, 0x1c4u, (uint32_t)ecx,
                                           (uint32_t)esi, 0);
    eax = (int32_t)hr;
    if (eax == 0)                                          /* test eax,eax; je */
        goto L18C24E4F;
    ReportError((uint32_t)eax, StrAt(0x18C3A558));         /* push 0x18c3a558; push eax; call ReportError */
    GAME_VAR(uint8_t, 0x18C3A504) = 0;
    /* falls into L18C24E4F */

L18C24E4F:
    ecx = S[0x24 / 4];                                     /* mov ecx,[esp+0x24] */
L18C24E53:
    al = GAME_VAR(uint8_t, 0x18C38FCC);                    /* mov al,[0x18c38fcc] */
    esi = (int32_t)Mem32((uint32_t)edi);                   /* mov esi,[edi] */
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)esi;
    GAME_VAR(uint32_t, 0x18CA11CC) = (uint32_t)ebp;
    if (al & 1)                                            /* test al,1; jg */
        goto L18C24F55;
    goto L18C24F37;                                        /* jmp */

/* ---- 0x18C24E73: the same with the flag at [0x18C38FCC] set ---- */
L18C24E73:
    eax = (int32_t)Mem32((uint32_t)edi);
    edx = Sub32(esi, eax);
    if ((int32_t)((uint32_t)edx & 0xFFFFFFE0u) <= 0)       /* jle */
        goto L18C24F20;
    cl = GAME_VAR(uint8_t, 0x18CA11FC);
    if (cl == 0)                                           /* je */
        goto L18C24EE8;
    if ((uint32_t)eax >= (uint32_t)esi)                    /* jae */
        goto L18C24EE8;
L18C24E93:
    /* the same six float additions as at L18C24DC6 (fild, add eax,0x60 first) */
    eax = Add32(eax, 0x60);
    MemF(EA(eax, -0x60)) = (float)GAME_VAR(int32_t, 0x18C38FF0) + MemF(EA(eax, -0x60));
    MemF(EA(eax, -0x5C)) = (float)GAME_VAR(int32_t, 0x18C38FF4) + MemF(EA(eax, -0x5C));
    MemF(EA(eax, -0x40)) = (float)GAME_VAR(int32_t, 0x18C38FF0) + MemF(EA(eax, -0x40));
    MemF(EA(eax, -0x3C)) = (float)GAME_VAR(int32_t, 0x18C38FF4) + MemF(EA(eax, -0x3C));
    MemF(EA(eax, -0x20)) = (float)GAME_VAR(int32_t, 0x18C38FF0) + MemF(EA(eax, -0x20));
    MemF(EA(eax, -0x1C)) = (float)GAME_VAR(int32_t, 0x18C38FF4) + MemF(EA(eax, -0x1C));
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    if ((uint32_t)eax < (uint32_t)esi)                     /* jb */
        goto L18C24E93;
    /* 0x18C24EE8: the surface method again, then the error check and the shared exit of the row */
L18C24EE8:
    ecx = (int32_t)Mem32((uint32_t)edi);
    eax = (int32_t)Mem32(EA(edi, 0x14));
    esi = Sub32(esi, ecx);
    edx = (int32_t)Mem32((uint32_t)eax);
    esi = (int32_t)((int32_t)esi >> 5);
    fn = Mem32(EA(edx, 0x64));
    hr = ((SurfaceMethod6Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)eax, 4, 0x1c4u, (uint32_t)ecx,
                                           (uint32_t)esi, 0);
    eax = (int32_t)hr;
    if (eax == 0)                                          /* je 0x18C24F1C */
        goto L18C24F1C;
    ReportError((uint32_t)eax, StrAt(0x18C3A558));
    GAME_VAR(uint8_t, 0x18C3A504) = 0;
L18C24F1C:
    ecx = S[0x24 / 4];                                     /* mov ecx,[esp+0x24] */
L18C24F20:
    al = GAME_VAR(uint8_t, 0x18C38FCC);
    esi = (int32_t)Mem32((uint32_t)edi);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)esi;
    GAME_VAR(uint32_t, 0x18CA11CC) = (uint32_t)ebp;
    if (al & 1)
        goto L18C24F55;
    /* 0x18C24F37: the table of the row base (ebp) and the record pointer of the row */
L18C24F37:
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA0804u + (uint32_t)ebp * 4u);   /* mov eax,[ebp*4+0x18ca0804] */
    GAME_VAR(uint32_t, 0x18CA11E0) = (uint32_t)eax;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11EC);
    ebp = Shl32(ebp, 11);
    ebp = Add32(ebp, eax);
    GAME_VAR(uint32_t, 0x18CA155C) = (uint32_t)ebp;
    goto L18C24F7A;                                        /* jmp */

/* ---- 0x18C24F55: the frame call through the object of [edi+ebp*4+0x48] (flag at [0x18C38FCC] set) ---- */
L18C24F55:
    ecx = (int32_t)Mem32(EA(edi, ebp * 4 + 0x48));         /* mov ecx,[edi+ebp*4+0x48] */
    edx = (int32_t)Mem32(EA(edi, 0x14));                   /* mov edx,[edi+0x14] */
    eax = (int32_t)Mem32((uint32_t)ecx);                   /* mov eax,[ecx]: vtable */
    esi = (int32_t)Mem32((uint32_t)edx);                   /* mov esi,[edx]: vtable of the surface */
    /* call [eax+0x44]: thiscall, ecx = the object, no arguments; the result is in eax */
    fn = Mem32(EA(eax, 0x44));
    eax = (int32_t)((Thiscall0Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)ecx);
    ecx = (int32_t)Mem32(EA(edi, 0x14));                   /* mov ecx,[edi+0x14] */
    /* push eax; push 0; push ecx; call [esi+0x8c]: stdcall, the object is the first argument */
    fn = Mem32(EA(esi, 0x8C));
    ((Stdcall3Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)ecx, 0, (uint32_t)eax);
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = S[0x24 / 4];
    /* falls into L18C24F7A */

/* ---- 0x18C24F7A: store the four records of the row (and the frame values) and the stack pointer update ---- */
L18C24F7A:
    edx = (int32_t)Mem32((uint32_t)ecx);                   /* mov edx,[ecx] */
    Mem32(EA(esi, 0x18)) = (uint32_t)edx;                  /* mov [esi+0x18],edx */
    eax = S[0x24 / 4];
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = (int32_t)Mem32(EA(eax, 4));                      /* mov ecx,[eax+4] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;                  /* mov [edx+0x1c],ecx */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = S[0x24 / 4];
    eax = Add32(eax, 0x20);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    edx = (int32_t)Mem32(EA(ecx, 8));                      /* mov edx,[ecx+8] */
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;                  /* mov [eax+0x18],edx */
    eax = S[0x24 / 4];
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = (int32_t)Mem32(EA(eax, 0xC));                    /* mov ecx,[eax+0xc] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = S[0x24 / 4];
    eax = Add32(eax, 0x20);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    edx = (int32_t)Mem32(EA(ecx, 0x10));                   /* mov edx,[ecx+0x10] */
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;
    eax = S[0x24 / 4];
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = (int32_t)Mem32(EA(eax, 0x14));                   /* mov ecx,[eax+0x14] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    eax = Sub32(eax, 0x40);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
/* 0x18C24FEA: the tail of the row copy (entered from C2 at 0x18C24A44) */
L18C24FEA:
    ebx = (int32_t)S[0x74 / 4];                            /* mov ebx,[esp+0x74] */
/* 0x18C24FEE: the same tail from C2 at 0x18C249EB, after the ebx load */
L18C24FEE:
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    eax = (int32_t)S[0x80 / 4];
    esi = (int32_t)S[0x90 / 4];
    ebp = (int32_t)S[0xA4 / 4];
    Mem32(EA(ecx, 0x10)) = (uint32_t)eax;                  /* mov [ecx+0x10],eax */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    eax = (int32_t)S[0x7C / 4];
    ecx = (int32_t)S[0xC0 / 4];
    Mem32(EA(edx, 0x14)) = (uint32_t)eax;                  /* mov [edx+0x14],eax */
    edx = (int32_t)S[0x48 / 4];
    edi = (int32_t)S[0xA0 / 4];
    eax = Add32(edx, ecx);                                 /* lea eax,[edx+ecx] */
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    eax = (int32_t)((int32_t)eax >> 16);                   /* sar eax,0x10 */
    S[0x28 / 4] = (uint32_t)eax;
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    FPUSH(ST0());                                          /* fld st(0) */
    MemF((uint32_t)ecx) = FPOP();                          /* fstp [ecx] */

    /* 0x18C25043..0x18C25075: the second frame value, stored at [G+4] and the next record */
    ecx = (int32_t)S[0x38 / 4];
    eax = ecx;
    eax = Sub32(eax, esi);
    esi = (int32_t)S[0x34 / 4];
    eax = (int32_t)((int32_t)eax >> 16);
    S[0x28 / 4] = (uint32_t)eax;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    StoreFloatBits(S[0x14 / 4], ST0());                    /* fst dword [esp+0x14] */
    MemF(EA(eax, 4)) = FPOP();                             /* fstp [eax+4] */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    eax = Add32(eax, 0x20);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    Mem32(EA(eax, 0x10)) = (uint32_t)esi;                  /* mov [eax+0x10],esi */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    esi = (int32_t)S[0x68 / 4];
    Mem32(EA(eax, 0x14)) = (uint32_t)esi;                  /* mov [eax+0x14],esi */

    /* 0x18C25082..0x18C250E1: the third and fourth record values */
    eax = (int32_t)S[0x50 / 4];
    eax = Add32(eax, edx);
    esi = (int32_t)S[0x84 / 4];
    eax = (int32_t)((int32_t)eax >> 16);
    S[0x28 / 4] = (uint32_t)eax;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    edx = (int32_t)((int32_t)edx >> 16);                   /* sar edx,0x10 */
    StoreFloatBits(S[0x44 / 4], ST0());                    /* fst dword [esp+0x44] */
    MemF((uint32_t)eax) = FPOP();                          /* fstp [eax] */
    eax = ecx;
    eax = Sub32(eax, ebp);
    eax = Add32(eax, edi);
    eax = (int32_t)((int32_t)eax >> 16);
    S[0x28 / 4] = (uint32_t)eax;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    S[0x28 / 4] = (uint32_t)edx;                           /* mov [esp+0x28],edx */
    MemF(EA(eax, 4)) = FPOP();                             /* fstp [eax+4] */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    eax = Add32(eax, 0x20);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] (edx) */
    Mem32(EA(eax, 0x10)) = (uint32_t)ebx;                  /* mov [eax+0x10],ebx */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    Mem32(EA(eax, 0x14)) = (uint32_t)esi;                  /* mov [eax+0x14],esi */
    esi = (int32_t)S[0x64 / 4];                            /* mov esi,[esp+0x64] */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = Sub32(ecx, esi);
    ecx = (int32_t)((int32_t)ecx >> 16);
    MemF((uint32_t)edx) = FPOP();                          /* fstp [edx] */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    S[0x28 / 4] = (uint32_t)ecx;
    FPUSH((float)(int32_t)S[0x28 / 4]);                    /* fild [esp+0x28] */
    MemF(EA(eax, 4)) = FPOP();                             /* fstp [eax+4] */
    al = GAME_VAR(uint8_t, 0x18CA11F2);                    /* mov al,[0x18ca11f2] */
    if (al == 0)                                           /* test al,al; je */
        goto L18C252EF;

    /* 0x18C2510F..0x18C252ED: the flagged path (the byte at [0x18CA11F2] set): the tile index and the records */
    eax = 0;
    ecx = 0;
    al = B[0x82];                                          /* mov al,[esp+0x82] */
    cl = B[0x76];                                          /* mov cl,[esp+0x76] */
    eax = Add32(eax, ecx);
    ecx = (int32_t)S[0x80 / 4];
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    FPUSH(FloatFromBits(S[0x44 / 4]));                     /* fld dword [esp+0x44] */
    eax = Sub32(eax, edx);
    edx = 0;
    edi = eax;
    eax = 0;
    al = (uint8_t)((uint32_t)ecx >> 8);                    /* mov al,ch */
    dl = (uint8_t)((uint32_t)ebx >> 8);                    /* mov dl,bh */
    eax = Add32(eax, edx);
    ebx = (int32_t)((uint32_t)ebx & 0xFFu);                /* and ebx,0xff */
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    eax = Sub32(eax, edx);
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    edi = (int32_t)((int32_t)edi >> 1);                    /* sar edi,1 */
    edi = Shl32(edi, 8);
    eax = (int32_t)((int32_t)eax >> 1);                    /* sar eax,1 */
    edi = Add32(edi, eax);
    eax = (int32_t)((uint32_t)ecx & 0xFFu);                /* mov eax,ecx; and eax,0xff */
    ecx = 0;
    eax = Add32(eax, ebx);
    cl = B[0x86];                                          /* mov cl,[esp+0x86] */
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    eax = Sub32(eax, edx);
    ebx = (int32_t)S[0x7C / 4];
    edi = Shl32(edi, 8);
    eax = (int32_t)((int32_t)eax >> 1);
    esi = Sub32(esi, 0x40);
    GAME_VAR(uint8_t, 0x18CA11F2) = 0;                     /* mov byte [0x18ca11f2],0 */
    ebp = Add32(edi, eax);                                 /* lea ebp,[edi+eax] */
    eax = 0;
    al = B[0x7E];                                          /* mov al,[esp+0x7e] */
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)esi;
    eax = Add32(eax, ecx);
    ecx = (int32_t)S[0x84 / 4];
    edx = eax < 0 ? -1 : 0;                                /* cdq */
    eax = Sub32(eax, edx);
    Mem32(EA(esi, 0x10)) = (uint32_t)ebp;                  /* mov [esi+0x10],ebp */
    esi = eax;
    eax = 0;
    edx = 0;
    al = (uint8_t)((uint32_t)ebx >> 8);                    /* mov al,bh */
    dl = (uint8_t)((uint32_t)ecx >> 8);                    /* mov dl,ch */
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
    edx = (int32_t)S[0x90 / 4];
    esi = Shl32(esi, 8);
    eax = (int32_t)((int32_t)eax >> 1);
    ebx = Add32(esi, eax);                                 /* lea ebx,[esi+eax] */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    Mem32(EA(eax, 0x14)) = (uint32_t)ebx;                  /* mov [eax+0x14],ebx */
    eax = (int32_t)S[0x64 / 4];
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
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
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = 8;
    MemF(EA(edx, 4)) = FPOP();                             /* fstp [edx+4] */
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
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
    /* 0x18C2521A..0x18C25243: copy G+0x20 to G+0x80, then G+0x40 to G+0xA0 (8 dwords each) */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = 8;
    esi = Add32(eax, 0x20);
    edi = Add32(eax, 0x80);
    for (int i = 0; i < 8; i++)
        Mem32(EA(edi, 4 * i)) = Mem32(EA(esi, 4 * i));
    ecx = 0;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = 8;
    esi = Add32(eax, 0x40);
    edi = Add32(eax, 0xA0);
    for (int i = 0; i < 8; i++)
        Mem32(EA(edi, 4 * i)) = Mem32(EA(esi, 4 * i));
    ecx = 0;
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = (int32_t)S[0x80 / 4];
    eax = Add32(eax, 0x60);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    Mem32(EA(eax, 0x10)) = (uint32_t)ecx;                  /* mov [eax+0x10],ecx */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    eax = (int32_t)S[0x7C / 4];
    Mem32(EA(edx, 0x14)) = (uint32_t)eax;                  /* mov [edx+0x14],eax */
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    MemF((uint32_t)ecx) = FPOP();                          /* fstp [ecx] */
    FPUSH(FloatFromBits(S[0x14 / 4]));                     /* fld dword [esp+0x14] */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    MemF(EA(edx, 4)) = FPOP();                             /* fstp [edx+4] */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    eax = Add32(eax, 0x40);
    FPUSH(FloatFromBits(S[0x44 / 4]));                     /* fld dword [esp+0x44] */
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    Mem32(EA(eax, 0x10)) = (uint32_t)ebp;                  /* mov [eax+0x10],ebp */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    Mem32(EA(eax, 0x14)) = (uint32_t)ebx;                  /* mov [eax+0x14],ebx */
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    MemF((uint32_t)ecx) = FPOP();                          /* fstp [ecx] */
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    MemF(EA(edx, 4)) = FPOP();                             /* fstp [edx+4] */
    FPUSH(GAME_VAR(float, 0x18C33978));                    /* fld dword [0x18c33978] */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    MemF(EA(eax, 0x18)) = FPOP();                          /* fstp [eax+0x18] */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18C33978);         /* mov ecx,[0x18c33978]: the raw dword */
    eax = Sub32(eax, 0x20);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    Mem32(EA(eax, 0x18)) = (uint32_t)ecx;                  /* mov [eax+0x18],ecx */
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    edx = (int32_t)GAME_VAR(uint32_t, 0x18C33970);         /* mov edx,[0x18c33970]: the raw dword */
    eax = Sub32(eax, 0x20);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;                  /* mov [eax+0x18],edx */
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    esi = Add32(esi, 0x60);
    goto L18C252FA;                                        /* jmp */

/* ---- 0x18C252EF: the flag at [0x18CA11F2] clear: the pending float is dropped ---- */
L18C252EF:
    esi = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    fpn--;                                                 /* fstp st(0) */
    esi = Add32(esi, 0x20);
    /* falls into L18C252FA */

L18C252FA:
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)esi;        /* mov [0x18ca11d8],esi */

/* 0x18C25300: the compare of the row end (entered from C2 at 0x18C24961 and 0x18C2498F with the store done) */
L18C25300:
    if ((uint32_t)esi < GAME_VAR(uint32_t, 0x18CA11DC))    /* cmp esi,[0x18ca11dc]; jb */
        goto L18C2538F;
    al = GAME_VAR(uint8_t, 0x18C38FCC);                    /* 0x18C2530C */
    ebx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    if (al & 1)                                            /* test al,1; jg */
        goto L18C2534B;
    edi = (int32_t)Mem32((uint32_t)ebx);                   /* 0x18C2531B mov edi,[ebx] */
    if ((uint32_t)edi >= (uint32_t)esi)                    /* cmp; jae */
        goto L18C25387;
    esi = Add32(edi, 0x20);                                /* 0x18C25321 lea esi,[edi+0x20] */
L18C25324:
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11E0);
    ecx = Add32(esi, 0x20);
    S4R_GfxLandscapeTriangleE8CB((uint32_t)edi, (uint32_t)esi, (uint32_t)ecx, (uint32_t)eax, 8);
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    edi = Add32(edi, 0x60);
    esi = Add32(esi, 0x60);
    if ((uint32_t)edi < (uint32_t)eax)                     /* jb */
        goto L18C25324;
    goto L18C25387;                                        /* jmp */

/* ---- 0x18C2534B: the surface method on the record base (flag at [0x18C38FCC] set) ---- */
L18C2534B:
    ecx = (int32_t)Mem32((uint32_t)ebx);
    esi = Sub32(esi, ecx);
    if ((int32_t)((uint32_t)esi & 0xFFFFFFE0u) <= 0)       /* test esi,0xffffffe0; jle */
        goto L18C25387;
    eax = (int32_t)Mem32(EA(ebx, 0x14));
    esi = (int32_t)((int32_t)esi >> 5);
    edx = (int32_t)Mem32((uint32_t)eax);
    fn = Mem32(EA(edx, 0x64));
    hr = ((SurfaceMethod6Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)eax, 4, 0x1c4u, (uint32_t)ecx,
                                           (uint32_t)esi, 0);
    eax = (int32_t)hr;
    if (eax == 0)                                          /* je 0x18C25387 */
        goto L18C25387;
    ReportError((uint32_t)eax, StrAt(0x18C3A558));
    GAME_VAR(uint8_t, 0x18C3A504) = 0;
    /* falls into L18C25387 */

L18C25387:
    esi = (int32_t)Mem32((uint32_t)ebx);
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)esi;
    /* falls into L18C2538F */

/* ---- 0x18C2538F: the float steps of the column, the flag byte at [esp+0xBC] and the compare with 0x18C3397C ---- */
L18C2538F:
    FPUSH(GAME_VAR(float, 0x18C76788));                    /* fld dword [0x18c76788] */
    ST0() = ST0() + GAME_VAR(float, 0x18C3396C);           /* fadd dword [0x18c3396c] */
    eax = (int32_t)S[0xC0 / 4];                            /* mov eax,[esp+0xc0] */
    ecx = (int32_t)S[0x48 / 4];                            /* mov ecx,[esp+0x48] */
    ecx = Add32(ecx, eax);
    al = B[0xBC];                                          /* mov al,[esp+0xbc] */
    /* test al,al: the flags of this test feed sete below (the x87 instructions do not change the flags) */
    fv = ST0();
    GAME_VAR(float, 0x18C76788) = fv;                      /* fst dword [0x18c76788] */
    c0 = (ST0() < GAME_VAR(float, 0x18C3397C)) ? 1u : 0u;  /* fcomp dword [0x18c3397c]: C0 = st0 < m */
    FPOP();
    S[0x48 / 4] = (uint32_t)ecx;                           /* mov [esp+0x48],ecx */
    cl = (al == 0) ? 1 : 0;                                /* sete cl */
    B[0xBC] = cl;                                          /* mov [esp+0xbc],cl */
    eax = (int32_t)(((uint32_t)eax & 0xFFFF0000u) | (c0 ? 0x0100u : 0u));   /* fnstsw ax: C0 is bit 8 */
    ecx = (int32_t)(((uint32_t)ecx & 0xFFFFFF00u) | cl);
    if (eax & 0x100)                                       /* test ah,1; jne */
        goto L18C253E4;
    FPUSH(GAME_VAR(float, 0x18C76788));                    /* fld dword [0x18c76788] */
    ST0() = ST0() - GAME_VAR(float, 0x18C3397C);           /* fsub dword [0x18c3397c] */
    GAME_VAR(float, 0x18C76788) = FPOP();                  /* fstp dword [0x18c76788] */
    /* falls into L18C253E4 */

/* ---- 0x18C253E4: the next column: the pointers and the stack copies of the loop ---- */
L18C253E4:
    edx = (int32_t)GAME_VAR(uint32_t, 0x18CA07F8);
    ebx = (int32_t)S[0x70 / 4];
    ecx = (int32_t)S[0xA4 / 4];
    eax = (int32_t)((uint32_t)edx * 4u);                   /* lea eax,[edx*4] */
    edx = (int32_t)S[0xE8 / 4];
    S[0x14 / 4] = (uint32_t)eax;
    ebx = Add32(ebx, eax);
    eax = (int32_t)S[0x90 / 4];
    S[0x30 / 4] = (uint32_t)edx;
    edx = (int32_t)S[0x7C / 4];
    S[0x64 / 4] = (uint32_t)eax;
    eax = (int32_t)S[0xA8 / 4];
    S[0x44 / 4] = (uint32_t)ecx;
    ecx = (int32_t)S[0x34 / 4];
    S[0x40 / 4] = (uint32_t)eax;
    eax = (int32_t)S[0x68 / 4];
    S[0x84 / 4] = (uint32_t)edx;
    dl = B[0x8C];                                          /* mov dl,[esp+0x8c] */
    S[0x98 / 4] = (uint32_t)ecx;
    cl = B[0xC8];                                          /* mov cl,[esp+0xc8] */
    S[0x94 / 4] = (uint32_t)eax;
    eax = (int32_t)S[0x4C / 4];
    B[0xCC] = dl;                                          /* mov [esp+0xcc],dl */
    edx = (int32_t)S[0xD4 / 4];
    B[0xC4] = cl;                                          /* mov [esp+0xc4],cl */
    ecx = (int32_t)S[0x88 / 4];
    S[0x70 / 4] = (uint32_t)ebx;
    ebx = (int32_t)S[0x80 / 4];
    eax = Add32(eax, 1);                                   /* inc eax */
    edx = Add32(edx, 1);                                   /* inc edx */
    S[0x74 / 4] = (uint32_t)ebx;
    S[0x4C / 4] = (uint32_t)eax;
    S[0xD4 / 4] = (uint32_t)edx;
    if (eax < ecx)                                         /* cmp eax,ecx; jl: signed */
        C3_EXIT_TO(0x18C23C28u);

/* 0x18C2549A: the column past the limit (entered from A at 0x18C23C0B); the column loop's end */
L18C2549A:
    eax = (int32_t)S[0xA0 / 4];
    ecx = (int32_t)S[0x38 / 4];
    ebx = (int32_t)S[0xB8 / 4];
    edx = (int32_t)S[0x78 / 4];
    ebp = (int32_t)S[0xD8 / 4];
    ecx = Add32(ecx, eax);
    S[0x38 / 4] = (uint32_t)ecx;
    edi = ecx;                                             /* mov edi,ecx */
    /* falls into L18C254BF */

/* ---- 0x18C254BF: the row epilogue of the column loop: the column counter against [esp+0xD0] ---- */
L18C254BF:
    eax = (int32_t)S[0xD0 / 4];
    ebx = Add32(ebx, 1);                                   /* inc ebx */
    S[0xB8 / 4] = (uint32_t)ebx;
    if (ebx < eax)                                         /* cmp ebx,eax; jl: signed */
        C3_EXIT_TO(0x18C235D7u);                           /* the body's loop head (not in this range) */
    /* falls into L18C254D6 */

/* ---- 0x18C254D6: the final frame steps (flag at [0x18CA11FC] style loop with the surface method) ---- */
L18C254D6:
    al = GAME_VAR(uint8_t, 0x18C38FCC);
    ebx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    if (al & 1)                                            /* test al,1; jg */
        goto L18C25516;
    edi = (int32_t)Mem32((uint32_t)ebx);                   /* mov edi,[ebx] */
    if ((uint32_t)edi >= (uint32_t)esi)                    /* cmp edi,esi; jae */
        goto L18C25552;
    esi = Add32(edi, 0x20);                                /* lea esi,[edi+0x20] */
L18C254EE:
    ecx = (int32_t)GAME_VAR(uint32_t, 0x18CA11E0);
    edx = Add32(esi, 0x20);
    S4R_GfxLandscapeTriangleE8CB((uint32_t)edi, (uint32_t)esi, (uint32_t)edx, (uint32_t)ecx, 8);
    eax = (int32_t)GAME_VAR(uint32_t, 0x18CA11D8);
    edi = Add32(edi, 0x60);
    esi = Add32(esi, 0x60);
    if ((uint32_t)edi < (uint32_t)eax)                     /* jb */
        goto L18C254EE;
    goto L18C25552;                                        /* jmp */

/* ---- 0x18C25516: the surface method on the record base (flag at [0x18C38FCC] set) ---- */
L18C25516:
    ecx = (int32_t)Mem32((uint32_t)ebx);
    esi = Sub32(esi, ecx);
    if ((int32_t)((uint32_t)esi & 0xFFFFFFE0u) <= 0)       /* jle */
        goto L18C25552;
    eax = (int32_t)Mem32(EA(ebx, 0x14));
    esi = (int32_t)((int32_t)esi >> 5);
    edx = (int32_t)Mem32((uint32_t)eax);
    fn = Mem32(EA(edx, 0x64));
    hr = ((SurfaceMethod6Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)eax, 4, 0x1c4u, (uint32_t)ecx,
                                           (uint32_t)esi, 0);
    eax = (int32_t)hr;
    if (eax == 0)                                          /* je */
        goto L18C25552;
    ReportError((uint32_t)eax, StrAt(0x18C3A558));
    GAME_VAR(uint8_t, 0x18C3A504) = 0;
    /* falls into L18C25552 */

/* ---- 0x18C25552: the screen's record pointer and the final flag test ---- */
L18C25552:
    eax = (int32_t)Mem32((uint32_t)ebx);                   /* mov eax,[ebx] */
    GAME_VAR(uint32_t, 0x18CA11D8) = (uint32_t)eax;
    al = GAME_VAR(uint8_t, 0x18C38FCC);
    if (al & 1)                                            /* test al,1; jg */
        goto L18C2557E;
    ecx = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    ecx = (int32_t)Mem32(EA(ecx, 0x38));                   /* mov ecx,[ecx+0x38] */
    edx = (int32_t)Mem32((uint32_t)ecx);
    /* call [edx+0x20]: thiscall, ecx = the object, no arguments; the result is tested */
    fn = Mem32(EA(edx, 0x20));
    eax = (int32_t)((Thiscall0Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)ecx);
    if (eax == 0)                                          /* test eax,eax; je 0x18C255C1 */
        goto L18C255C1;
    /* push 0x18c3a52c; jmp 0x18c23552: the body's common error exit (ReportError, then return false) */
    ReportError((uint32_t)eax, StrAt(0x18C3A52C));
    st.result = false;
    C3_EXIT_TO(0);

/* ---- 0x18C2557E: the trace of the count and the release of the object ---- */
L18C2557E:
    esi = (int32_t)(uint32_t)(uintptr_t)GfxDevice::Current();
    eax = (int32_t)Mem32(EA(esi, 0x708));
    if (eax <= 1)                                          /* cmp eax,1; jle */
        goto L18C255A0;
    /* push eax; push 0x18c3a348; push 0; call [0x18c31000]: cdecl, level 0, caller cleans */
    ((GfxTraceFn)IAT_PTR(0x18C31000))(0u, StrAt(0x18C3A348), eax);
    /* falls into L18C255A0 */

L18C255A0:
    eax = (int32_t)Mem32(EA(esi, 0x14));                   /* mov eax,[esi+0x14] */
    /* push eax; mov ecx,[eax]; call [ecx+0x18]: stdcall, the object is the first argument */
    ecx = (int32_t)Mem32((uint32_t)eax);
    fn = Mem32(EA(ecx, 0x18));
    eax = (int32_t)((Stdcall1Fn)(uintptr_t)fn)((void *)(uintptr_t)(uint32_t)eax);
    if (eax == 0)                                          /* test eax,eax; je */
        goto L18C255BB;
    ReportError((uint32_t)eax, StrAt(0x18C3A518));         /* push 0x18c3a518; push eax; call ReportError */
    /* falls into L18C255BB */

L18C255BB:
    Mem32(EA(esi, 0x708)) = Mem32(EA(esi, 0x708)) - 1u;    /* dec dword [esi+0x708] */
    /* falls into L18C255C1 */

/* ---- 0x18C255C1: the final value of al and the return of the draw ---- */
L18C255C1:
    al = GAME_VAR(uint8_t, 0x18C3A504);                    /* mov al,[0x18c3a504] */
    st.result = (al != 0);
    C3_EXIT_TO(0);

#undef C3_SAVE_REGS
#undef C3_EXIT_TO
#undef FPUSH
#undef FPOP
#undef ST0
}

} // namespace engine::gfxengine
