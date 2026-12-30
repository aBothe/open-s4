/*
 * DeltaBody_EmitSecondTriangle.cpp - DeltaBody::EmitSecondTriangle, 0x18C26DB0 up to the final ret at 0x18C27749 of the
 * landscape delta draw (0x18C25610): the second triangle of a changed cell, the advance to the next cell and to the next
 * row, and the epilogue of the draw. See DeltaBody.hpp for the block contract.
 *
 * Entered at the labels of the switch below: 0x18C26DB0 (the fall-through of SelectSecondTexture) and every address of
 * this range that code outside it jumps to. Leaves to 0x18C25D52 (SelectFirstTexture, the next column) and to 0x18C25838
 * (the Prologue, the next row). The draw returns through state_.result with return 0.
 *
 * Registers: the locals eax..esi are loaded from state_ on entry and stored back on every exit. The byte registers
 * are always written before they are read inside this range, so they are not kept between blocks.
 * The stack is state_.S (S[N / 4] is [esp+N], the layout after the prologue of the draw); B is the byte view of it.
 *
 * The x87 stack is the small array fp (fp[fpn - 1] is st0). The control word 0x0C7F means single precision and
 * truncate: sums, differences and integer loads go through ChopToFloat. Loads and stores of floats are exact.
 *
 * Calls (see the blocks for the stack layout of each):
 *   - 0x18C2E8CB: SoftwareTriangle::Draw (cdecl, five arguments).
 *   - DrawPrimitive through the surface at [G+0x14] (landscape::DrawTriangles).
 *   - the object at [G+0x38]: vtable slot 0x20, thiscall with ecx = the object, no arguments.
 *   - the object at [G+0x48+ebp*4]: vtable slot 0x44 thiscall, then slot 0x8C stdcall (object, 0, texture).
 *   - the surface at [G+0x14]: vtable slot 0x18 stdcall, the object is the first argument.
 *   - 0x18C0FC80: ReportError(hr, what), cdecl.
 *   - the IAT slot 0x18C31000 (BBSupportTracePrintF) with level 0 (cdecl).
 *
 * Labels: each `L18Cxxxxx:` is the original address of the first instruction of that block. Only the labels that are
 * jumped to or are entries are used. All variables are declared at the top, so no goto jumps over an initialisation.
 */
#include "engine/gfxengine/GfxSurface.hpp"
#include "engine/gfxengine/GfxImports.hpp"
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxDevice.hpp"
#include "engine/gfxengine/delta/DeltaBody.hpp"
#include "engine/gfxengine/landscape/BodyMath.hpp"
#include "engine/gfxengine/landscape/Globals.hpp"
#include "engine/gfxengine/landscape/SoftwareTriangle.hpp"
#include "engine/gfxengine/landscape/TextureEntry.hpp"
#include "engine/gfxengine/landscape/Triangles.hpp"
#include "engine/gfxengine/GfxDrawBuffers.hpp"
#include "engine/gfxengine/GfxViewState.hpp"

namespace engine::gfxengine::delta {

using namespace engine::gfxengine::landscape;

namespace {

/* memory at a 32-bit address of the original */
inline uint32_t &Mem32(uint32_t addr) { return *reinterpret_cast<uint32_t *>(static_cast<uintptr_t>(addr)); }
inline float &MemF(uint32_t addr) { return *reinterpret_cast<float *>(static_cast<uintptr_t>(addr)); }
/* the address base + off, computed in 32 bits */
inline uint32_t EA(int32_t base, int32_t off) { return (uint32_t)base + (uint32_t)off; }
/* a string literal of the original image */

/* the high and low byte of a register (ch / cl) */
inline uint8_t Hi8(int32_t v) { return (uint8_t)(((uint32_t)v >> 8) & 0xFFu); }
inline uint8_t Lo8(int32_t v) { return (uint8_t)((uint32_t)v & 0xFFu); }
/* cdq: the sign of eax in edx */
inline int32_t Cdq(int32_t v) { return v < 0 ? -1 : 0; }

/* the x87 operations under the control word 0x0C7F: fild of a dword, and the sums and differences truncated to single */
inline float FIld(int32_t v) { return (float)landscape::ChopToFloat((double)v); }
inline float FAdd(float a, float b) { return (float)landscape::ChopToFloat((double)a + (double)b); }
inline float FSub(float a, float b) { return (float)landscape::ChopToFloat((double)a - (double)b); }

/* a float stored in a stack slot (fst dword [esp+N]) and read back (fld dword [esp+N]) */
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

/* the origin of the batched vertices added to one stored float: fild origin; fadd dword [addr]; fstp dword [addr] */
inline void AddOrigin(uint32_t addr, int32_t origin) { MemF(addr) = FAdd(FIld(origin), MemF(addr)); }

/* the COM and vtable calls of this range; the object is the first argument, as the original pushes it */

} // namespace

using landscape::Add32;
using landscape::Sub32;
using landscape::Shl32;
using landscape::SetLow8;

DeltaBlock DeltaBody::EmitSecondTriangle(DeltaBlock addr)
{
    DeltaBodyState &st = state_;
    /* the registers of the original, as locals (the values on entry) */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* B[N] is the byte [esp+N] */

    /* the x87 stack: fp[fpn - 1] is st0 */
    float fp[8];
    int fpn = 0;
    float ftmp = 0.0f;
    uint8_t al = 0, cl = 0;
    uint32_t fn = 0;
    uint32_t c0 = 0;
    uint32_t hr = 0;
    landscape::TextureEntry te{0, 0};

#define D3_SAVE_REGS()                                                                              \
    do {                                                                                            \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp; st.edi = edi;         \
        st.esi = esi;                                                                               \
    } while (0)
#define D3_EXIT_TO(target)                                                                          \
    do {                                                                                            \
        D3_SAVE_REGS();                                                                             \
        return (target);                                                                  \
    } while (0)
#define FPUSH(v) (fp[fpn++] = (v))
#define FPOP() (fp[--fpn])
#define ST0() (fp[fpn - 1])

    /* the entry: the dispatcher calls this with the address of a label of the range */
    switch (addr) {
    case DeltaBlock::EmitSecondTriangle: goto emitSecondTriangle;
    case DeltaBlock::SecondTriangleLoaded: goto loaded;
    case DeltaBlock::SecondTriangleCheckSlot: goto checkCachedTile;
    case DeltaBlock::SecondTriangleNewSlot: goto newSlot;
    case DeltaBlock::SecondTriangleNewSlotLoaded: goto newSlotLoaded;
    case DeltaBlock::Tail: goto tail;
    case DeltaBlock::TailLoaded: goto tailLoaded;
    case DeltaBlock::FlushCheck: goto flushCheck;
    case DeltaBlock::ColumnTail: goto columnTail;
    case DeltaBlock::NextRow: goto nextRow;
    case DeltaBlock::EndOfRows: goto endOfRows;
    case DeltaBlock::Finish: goto finish;
    default:
        /* not an entry of this range: nothing to run; the draw is reported as failed */
        st.result = false;
        D3_EXIT_TO(DeltaBlock::Done);
    }

/* ---- 0x18C26DB0: the entry of the second triangle (the fall-through of SelectSecondTexture) ---- */
emitSecondTriangle:
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    S[0x20 / 4] = (uint32_t)ecx;                                /* mov [esp+0x20],ecx */

/* 0x18C26DBA: the same block, entered from 0x18C26C6E (je) with the record address in eax */
loaded:
    edx = 0;                                                    /* xor edx,edx */
    edi = (int32_t)(uint32_t)(uintptr_t)gfxengine::GfxDevice::Current();   /* mov edi,[0x18c664f4] */
    edx = (int32_t)landscape::TileByte(eax, 2);                 /* mov dl,[eax+2] */
    eax = landscape::TextureSlot();                             /* mov eax,[0x18ca11cc] */
    ebp = edx;                                                  /* mov ebp,edx */
    edx = landscape::TextureSlotBias();                         /* mov edx,[0x18ca11d4] */
    ebp = Add32(ebp, edx);                                      /* add ebp,edx */
    if (ebp == eax) goto writeTextureCoords;                             /* cmp ebp,eax; je */
    if (GraphicsFlagsByte() & 1) goto flushHardware;      /* test byte [0x18c38fcc],1; jg */
    ebx = (int32_t)GfxDevice::FromWord((uint32_t)edi)->vertices;                           /* mov ebx,[edi] */
    if ((uint32_t)ebx >= (uint32_t)esi) goto batchFlushed;         /* cmp ebx,esi; jae */
    esi = Add32(ebx, 0x20);                                     /* lea esi,[ebx+0x20] */

/* 0x18C26DF6: the loop over the vertices of the triangle row (each step draws one software triangle) */
drawSoftwareLoop:
    eax = (int32_t)landscape::TexturePixels();                  /* mov eax,[0x18ca11e0] */
    ecx = Add32(esi, 0x20);                                     /* lea ecx,[esi+0x20] */
    landscape::SoftwareTriangle::Draw((uint32_t)ebx, (uint32_t)esi, (uint32_t)ecx, (uint32_t)eax, 8);
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    ebx = Add32(ebx, 0x60);                                     /* add ebx,0x60 */
    esi = Add32(esi, 0x60);                                     /* add esi,0x60 */
    if ((uint32_t)ebx < (uint32_t)eax) goto drawSoftwareLoop;          /* cmp ebx,eax; jb */
    goto softwareDrawn;                                             /* jmp 0x18c270ab */

/* ---- 0x18C26E20: the texture entry when edx equals the row limit [esp+0x2c] ---- */
checkCachedTile:
    if (edx != (int32_t)S[0x2C / 4]) goto findTexture;           /* cmp edx,[esp+0x2c]; jne */
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);                     /* and ebp,0xff */
    te = landscape::TextureEntry::Find(edx, ecx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x78));
    eax = (int32_t)te.address;
    ecx = (int32_t)te.uv;
    goto emitSecondTriangle;                                             /* jmp 0x18c26db0 */

/* ---- 0x18C26E77: the texture entry when edx differs from the row limit ---- */
findTexture:
    ebp = (int32_t)((uint32_t)ebp & 0xFFu);                     /* and ebp,0xff */
    te = landscape::TextureEntry::Find(ecx, edx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x18));
    eax = (int32_t)te.address;
    ecx = (int32_t)te.uv;
    goto emitSecondTriangle;                                             /* jmp 0x18c26db0 */

/* ---- 0x18C26EC8: the entry of the path with the flag at [0x18ca11f0] cleared ---- */
newSlot:
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    ecx = (int32_t)S[0x20 / 4];                                 /* mov ecx,[esp+0x20] */

/* 0x18C26ED2: the same block, entered from 0x18C26C74 (jmp) with esi and ecx set */
newSlotLoaded:
    eax = landscape::TextureSlotBias();                         /* mov eax,[0x18ca11d4] */
    edi = (int32_t)(uint32_t)(uintptr_t)gfxengine::GfxDevice::Current();   /* mov edi,[0x18c664f4] */
    TextureFlagByte() = 0;                          /* mov byte [0x18ca11f0],0 */
    ebp = Add32(eax, 5);                                        /* lea ebp,[eax+5] */
    eax = landscape::TextureSlot();                             /* mov eax,[0x18ca11cc] */
    if (ebp == eax) goto writeTextureCoords;                             /* cmp ebp,eax; je */
    if (GraphicsFlagsByte() & 1) goto copy2FlushHardware;      /* test byte [0x18c38fcc],1; jg */
    ebx = (int32_t)GfxDevice::FromWord((uint32_t)edi)->vertices;                           /* mov ebx,[edi] */
    if ((uint32_t)ebx >= (uint32_t)esi) goto copy2BatchFlushed;         /* cmp ebx,esi; jae */
    esi = Add32(ebx, 0x20);                                     /* lea esi,[ebx+0x20] */

/* 0x18C26F0A: the loop of the same triangles on the second path (the texels from [0x18ca11e0]) */
copy2DrawSoftwareLoop:
    ecx = (int32_t)landscape::TexturePixels();                  /* mov ecx,[0x18ca11e0] */
    edx = Add32(esi, 0x20);                                     /* lea edx,[esi+0x20] */
    landscape::SoftwareTriangle::Draw((uint32_t)ebx, (uint32_t)esi, (uint32_t)edx, (uint32_t)ecx, 8);
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    ebx = Add32(ebx, 0x60);
    esi = Add32(esi, 0x60);
    if ((uint32_t)ebx < (uint32_t)eax) goto copy2DrawSoftwareLoop;          /* cmp ebx,eax; jb */
    goto copy2SoftwareDrawn;                                             /* jmp 0x18c26fde */

/* ---- 0x18C26F35: the flagged path (the flag at [0x18ca11f0] is set): the sweep of the origin into the batch ---- */
copy2FlushHardware:
    eax = (int32_t)GfxDevice::FromWord((uint32_t)edi)->vertices;                           /* mov eax,[edi] */
    edx = Sub32(esi, eax);                                      /* mov edx,esi; sub edx,eax */
    if ((int32_t)((uint32_t)edx & 0xFFFFFFE0u) <= 0) goto copy2BatchFlushed;   /* test edx,0xffffffe0; jle */
    cl = landscape::VerticesNeedOrigin();                         /* mov cl,[0x18ca11fc] */
    ecx = SetLow8(ecx, cl);
    if (cl == 0) goto copy2SubmitHardware;                                /* test cl,cl; je */
    if ((uint32_t)eax >= (uint32_t)esi) goto copy2SubmitHardware;         /* cmp eax,esi; jae */

/* 0x18C26F55: the six origin adds of one column of vertices (fild origin; fadd; fstp) */
copy2AddOriginLoop:
    eax = Add32(eax, 0x60);                                     /* add eax,0x60 */
    AddOrigin(EA(eax, -0x60), GfxViewState::OriginX());
    AddOrigin(EA(eax, -0x5C), GfxViewState::OriginY());
    AddOrigin(EA(eax, -0x40), GfxViewState::OriginX());
    AddOrigin(EA(eax, -0x3C), GfxViewState::OriginY());
    AddOrigin(EA(eax, -0x20), GfxViewState::OriginX());
    AddOrigin(EA(eax, -0x1C), GfxViewState::OriginY());
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    if ((uint32_t)eax < (uint32_t)esi) goto copy2AddOriginLoop;          /* cmp eax,esi; jb */

/* 0x18C26FAA: DrawPrimitive of the batch from [edi] for (VertexEnd - [edi]) / 32 vertices */
copy2SubmitHardware:
    ecx = (int32_t)GfxDevice::FromWord((uint32_t)edi)->vertices;                           /* mov ecx,[edi] */
    eax = (int32_t)static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GfxDevice::FromWord((uint32_t)edi)->landscapeRenderer));                        /* mov eax,[edi+0x14] */
    esi = Sub32(esi, ecx);                                      /* sub esi,ecx */
    esi = (int32_t)esi >> 5;                                    /* sar esi,5 */
    hr = landscape::DrawTriangles((uint32_t)eax, (uint32_t)ecx, (uint32_t)esi);
    eax = (int32_t)hr;
    if (eax == 0) goto copy2SoftwareDrawn;                               /* test eax,eax; je */
    gfxengine::ReportError((uint32_t)eax, "DrawPrimitive");   /* 'DrawPrimitive' */
    landscape::DrawOk() = 0;                                    /* mov byte [0x18c3a504],0 */

/* 0x18C26FDE: the reload of the record pointer (entered from the paths that call DrawPrimitive) */
copy2SoftwareDrawn:
    ecx = (int32_t)S[0x20 / 4];                                 /* mov ecx,[esp+0x20] */

/* 0x18C26FE2: the common tail of the path: the vertex end, the slot and the flag test */
copy2BatchFlushed:
    al = GraphicsFlagsByte();                         /* mov al,[0x18c38fcc] */
    esi = (int32_t)GfxDevice::FromWord((uint32_t)edi)->vertices;                           /* mov esi,[edi] */
    eax = SetLow8(eax, al);
    landscape::VertexEnd() = (uint32_t)esi;                     /* mov [0x18ca11d8],esi */
    landscape::TextureSlot() = ebp;                             /* mov [0x18ca11cc],ebp */
    if (al & 1) goto setDeviceTexture;                                 /* test al,1; jg */
    goto bindTexturePage;                                             /* jmp 0x18c270c6 */

/* ---- 0x18C27002: the flagged path of the first block (the flag at [0x18c38fcc] is set): the same sweep ---- */
flushHardware:
    eax = (int32_t)GfxDevice::FromWord((uint32_t)edi)->vertices;                           /* mov eax,[edi] */
    edx = Sub32(esi, eax);                                      /* mov edx,esi; sub edx,eax */
    if ((int32_t)((uint32_t)edx & 0xFFFFFFE0u) <= 0) goto batchFlushed;   /* test edx,0xffffffe0; jle */
    cl = landscape::VerticesNeedOrigin();                         /* mov cl,[0x18ca11fc] */
    ecx = SetLow8(ecx, cl);
    if (cl == 0) goto submitHardware;                                /* test cl,cl; je */
    if ((uint32_t)eax >= (uint32_t)esi) goto submitHardware;         /* cmp eax,esi; jae */

/* 0x18C27022: the six origin adds of one column (see 0x18C26F55) */
addOriginLoop:
    eax = Add32(eax, 0x60);                                     /* add eax,0x60 */
    AddOrigin(EA(eax, -0x60), GfxViewState::OriginX());
    AddOrigin(EA(eax, -0x5C), GfxViewState::OriginY());
    AddOrigin(EA(eax, -0x40), GfxViewState::OriginX());
    AddOrigin(EA(eax, -0x3C), GfxViewState::OriginY());
    AddOrigin(EA(eax, -0x20), GfxViewState::OriginX());
    AddOrigin(EA(eax, -0x1C), GfxViewState::OriginY());
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    if ((uint32_t)eax < (uint32_t)esi) goto addOriginLoop;          /* cmp eax,esi; jb */

/* 0x18C27077: DrawPrimitive of the batch (the same call as 0x18C26FAA) */
submitHardware:
    ecx = (int32_t)GfxDevice::FromWord((uint32_t)edi)->vertices;                           /* mov ecx,[edi] */
    eax = (int32_t)static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GfxDevice::FromWord((uint32_t)edi)->landscapeRenderer));                        /* mov eax,[edi+0x14] */
    esi = Sub32(esi, ecx);                                      /* sub esi,ecx */
    esi = (int32_t)esi >> 5;                                    /* sar esi,5 */
    hr = landscape::DrawTriangles((uint32_t)eax, (uint32_t)ecx, (uint32_t)esi);
    eax = (int32_t)hr;
    if (eax == 0) goto softwareDrawn;                               /* test eax,eax; je */
    gfxengine::ReportError((uint32_t)eax, "DrawPrimitive");   /* 'DrawPrimitive' */
    landscape::DrawOk() = 0;                                    /* mov byte [0x18c3a504],0 */

/* 0x18C270AB: the reload of the record pointer */
softwareDrawn:
    ecx = (int32_t)S[0x20 / 4];                                 /* mov ecx,[esp+0x20] */

/* 0x18C270AF: the common tail (the vertex end, the slot and the flag test), entered from DBA and 27002 */
batchFlushed:
    al = GraphicsFlagsByte();                         /* mov al,[0x18c38fcc] */
    esi = (int32_t)GfxDevice::FromWord((uint32_t)edi)->vertices;                           /* mov esi,[edi] */
    eax = SetLow8(eax, al);
    landscape::VertexEnd() = (uint32_t)esi;                     /* mov [0x18ca11d8],esi */
    landscape::TextureSlot() = ebp;                             /* mov [0x18ca11cc],ebp */
    if (al & 1) goto setDeviceTexture;                                 /* test al,1; jg */

/* 0x18C270C6: the texel base and the record pointer of the slot (the unflagged end of the tail) */
bindTexturePage:
    eax = (int32_t)landscape::TexturePixelTable((uint32_t)ebp);   /* mov eax,[ebp*4+0x18ca0804] */
    landscape::TexturePixels() = (uint32_t)eax;                 /* mov [0x18ca11e0],eax */
    eax = (int32_t)GfxDrawBuffers::LuminanceTables();             /* mov eax,[0x18ca11ec] */
    ebp = Shl32(ebp, 0xb);                                      /* shl ebp,0xb */
    ebp = Add32(ebp, eax);                                      /* add ebp,eax */
    TemplateWord() = (uint32_t)ebp;            /* mov [0x18ca155c],ebp */
    goto writeTextureCoords;                                             /* jmp 0x18c27109 */

/* ---- 0x18C270E4: the texture of the slot from its surface object (the flagged tail) ---- */
setDeviceTexture:
    ecx = (int32_t)static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GfxDevice::FromWord((uint32_t)edi)->landscapeTextures[ebp]));   /* mov ecx,[edi+ebp*4+0x48] */
    /* call [wrapper vtable+0x44]: the wrapped surface, which the renderer at device+0x14 takes as its texture (the
     * original: SetTexture of the device) */
    /* mov eax,[ecx]; call [eax+0x44] */
    eax = (int32_t)static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
        reinterpret_cast<gfxengine::GfxSurface *>(static_cast<uintptr_t>(static_cast<uint32_t>(ecx)))->Inner()));
    reinterpret_cast<opengl::TriangleRenderer *>(static_cast<uintptr_t>(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GfxDevice::FromWord((uint32_t)edi)->landscapeRenderer))))
        ->SetTexture(reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(eax))));
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    ecx = (int32_t)S[0x20 / 4];                                 /* mov ecx,[esp+0x20] */

/* ---- 0x18C27109: the four records of the triangle and the advance of the vertex end ---- */
writeTextureCoords:
    edx = (int32_t)Mem32((uint32_t)ecx);                        /* mov edx,[ecx] */
    Mem32(EA(esi, 0x18)) = (uint32_t)edx;                       /* mov [esi+0x18],edx */
    eax = (int32_t)S[0x20 / 4];                                 /* mov eax,[esp+0x20] */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Mem32(EA(eax, 4));                           /* mov ecx,[eax+4] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;                       /* mov [edx+0x1c],ecx */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[0x20 / 4];                                 /* mov ecx,[esp+0x20] */
    eax = Add32(eax, 0x20);                                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    edx = (int32_t)Mem32(EA(ecx, 8));                           /* mov edx,[ecx+8] */
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;                       /* mov [eax+0x18],edx */
    eax = (int32_t)S[0x20 / 4];                                 /* mov eax,[esp+0x20] */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Mem32(EA(eax, 0xC));                         /* mov ecx,[eax+0xc] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;                       /* mov [edx+0x1c],ecx */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[0x20 / 4];                                 /* mov ecx,[esp+0x20] */
    eax = Add32(eax, 0x20);                                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    edx = (int32_t)Mem32(EA(ecx, 0x10));                        /* mov edx,[ecx+0x10] */
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;                       /* mov [eax+0x18],edx */
    eax = (int32_t)S[0x20 / 4];                                 /* mov eax,[esp+0x20] */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Mem32(EA(eax, 0x14));                        /* mov ecx,[eax+0x14] */
    Mem32(EA(edx, 0x1C)) = (uint32_t)ecx;                       /* mov [edx+0x1c],ecx */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    eax = Sub32(eax, 0x40);                                     /* sub eax,0x40 */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */

/* 0x18C27179: entered from SelectSecondTexture (jmp 0x18c26bd7) with the loop registers set */
tail:
    ebx = (int32_t)S[0x70 / 4];                                 /* mov ebx,[esp+0x70] */

/* 0x18C2717D: entered from SelectSecondTexture (jmp 0x18c26b7e) with ebx set */
tailLoaded:
    ecx = (int32_t)landscape::VertexEnd();                      /* mov ecx,[0x18ca11d8] */
    eax = (int32_t)S[0x68 / 4];                                 /* mov eax,[esp+0x68] */
    esi = (int32_t)S[0x84 / 4];                                 /* mov esi,[esp+0x84] */
    ebp = (int32_t)S[0x40 / 4];                                 /* mov ebp,[esp+0x40] */
    Mem32(EA(ecx, 0x10)) = (uint32_t)eax;                       /* mov [ecx+0x10],eax */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    eax = (int32_t)S[0x5C / 4];                                 /* mov eax,[esp+0x5c] */
    ecx = (int32_t)S[0xA4 / 4];                                 /* mov ecx,[esp+0xa4] */
    Mem32(EA(edx, 0x14)) = (uint32_t)eax;                       /* mov [edx+0x14],eax */
    edx = (int32_t)S[0x60 / 4];                                 /* mov edx,[esp+0x60] */
    edi = (int32_t)S[0x6C / 4];                                 /* mov edi,[esp+0x6c] */
    eax = Add32(edx, ecx);                                      /* lea eax,[edx+ecx] */
    ecx = (int32_t)landscape::VertexEnd();                      /* mov ecx,[0x18ca11d8] */
    eax = (int32_t)eax >> 16;                                   /* sar eax,0x10 */
    S[0x28 / 4] = (uint32_t)eax;                                /* mov [esp+0x28],eax */
    FPUSH(FIld((int32_t)S[0x28 / 4]));                          /* fild [esp+0x28] */
    FPUSH(ST0());                                               /* fld st(0) */
    MemF((uint32_t)ecx) = FPOP();                               /* fstp [ecx] */
    ecx = (int32_t)S[0x3C / 4];                                 /* mov ecx,[esp+0x3c] */
    eax = Sub32(ecx, esi);                                      /* mov eax,ecx; sub eax,esi */
    esi = (int32_t)S[0x4C / 4];                                 /* mov esi,[esp+0x4c] */
    eax = (int32_t)eax >> 16;                                   /* sar eax,0x10 */
    S[0x28 / 4] = (uint32_t)eax;                                /* mov [esp+0x28],eax */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    FPUSH(FIld((int32_t)S[0x28 / 4]));                          /* fild [esp+0x28] */
    StoreFloatBits(S[0x14 / 4], ST0());                         /* fst dword [esp+0x14] */
    MemF(EA(eax, 4)) = FPOP();                                  /* fstp [eax+4] */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    eax = Add32(eax, 0x20);                                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    Mem32(EA(eax, 0x10)) = (uint32_t)esi;                       /* mov [eax+0x10],esi */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    esi = (int32_t)S[0x54 / 4];                                 /* mov esi,[esp+0x54] */
    Mem32(EA(eax, 0x14)) = (uint32_t)esi;                       /* mov [eax+0x14],esi */
    eax = (int32_t)S[0xB4 / 4];                                 /* mov eax,[esp+0xb4] */
    eax = Add32(eax, edx);                                      /* add eax,edx */
    esi = (int32_t)S[0x64 / 4];                                 /* mov esi,[esp+0x64] */
    eax = (int32_t)eax >> 16;                                   /* sar eax,0x10 */
    S[0x28 / 4] = (uint32_t)eax;                                /* mov [esp+0x28],eax */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    FPUSH(FIld((int32_t)S[0x28 / 4]));                          /* fild [esp+0x28] */
    edx = (int32_t)edx >> 16;                                   /* sar edx,0x10 */
    StoreFloatBits(S[0x44 / 4], ST0());                         /* fst dword [esp+0x44] */
    MemF((uint32_t)eax) = FPOP();                               /* fstp [eax] */
    eax = ecx;                                                  /* mov eax,ecx */
    eax = Sub32(eax, ebp);                                      /* sub eax,ebp */
    eax = Add32(eax, edi);                                      /* add eax,edi */
    eax = (int32_t)eax >> 16;                                   /* sar eax,0x10 */
    S[0x28 / 4] = (uint32_t)eax;                                /* mov [esp+0x28],eax */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    FPUSH(FIld((int32_t)S[0x28 / 4]));                          /* fild [esp+0x28] */
    S[0x28 / 4] = (uint32_t)edx;                                /* mov [esp+0x28],edx */
    MemF(EA(eax, 4)) = FPOP();                                  /* fstp [eax+4] */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    eax = Add32(eax, 0x20);                                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    FPUSH(FIld((int32_t)S[0x28 / 4]));                          /* fild [esp+0x28] (edx) */
    Mem32(EA(eax, 0x10)) = (uint32_t)ebx;                       /* mov [eax+0x10],ebx */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    Mem32(EA(eax, 0x14)) = (uint32_t)esi;                       /* mov [eax+0x14],esi */
    esi = (int32_t)S[0x50 / 4];                                 /* mov esi,[esp+0x50] */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    ecx = Sub32(ecx, esi);                                      /* sub ecx,esi */
    ecx = (int32_t)ecx >> 16;                                   /* sar ecx,0x10 */
    MemF((uint32_t)edx) = FPOP();                               /* fstp [edx] */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    S[0x28 / 4] = (uint32_t)ecx;                                /* mov [esp+0x28],ecx */
    FPUSH(FIld((int32_t)S[0x28 / 4]));                          /* fild [esp+0x28] */
    MemF(EA(eax, 4)) = FPOP();                                  /* fstp [eax+4] */
    al = landscape::UvWrapped();                                /* mov al,[0x18ca11f2] */
    eax = SetLow8(eax, al);
    if (al == 0) goto softwareAdvance;                                /* test al,al; je 0x18c27466 */

    /* the flagged path: the byte at [0x18ca11f2] is set (the tile index and the records of the triangle) */
    eax = 0;                                                    /* xor eax,eax */
    ecx = 0;                                                    /* xor ecx,ecx */
    eax = B[0x6A];                                              /* mov al,[esp+0x6a] */
    ecx = B[0x72];                                              /* mov cl,[esp+0x72] */
    eax = Add32(eax, ecx);                                      /* add eax,ecx */
    ecx = (int32_t)S[0x68 / 4];                                 /* mov ecx,[esp+0x68] */
    edx = Cdq(eax);                                             /* cdq */
    FPUSH(FloatFromBits(S[0x44 / 4]));                          /* fld dword [esp+0x44] */
    eax = Sub32(eax, edx);                                      /* sub eax,edx */
    edx = 0;                                                    /* xor edx,edx */
    edi = eax;                                                  /* mov edi,eax */
    eax = 0;                                                    /* xor eax,eax */
    eax = Hi8(ecx);                                             /* mov al,ch */
    edx = Hi8(ebx);                                             /* mov dl,bh */
    eax = Add32(eax, edx);                                      /* add eax,edx */
    ebx = (int32_t)((uint32_t)ebx & 0xFFu);                     /* and ebx,0xff */
    edx = Cdq(eax);                                             /* cdq */
    eax = Sub32(eax, edx);                                      /* sub eax,edx */
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    edi = (int32_t)edi >> 1;                                    /* sar edi,1 */
    edi = Shl32(edi, 8);                                        /* shl edi,8 */
    eax = (int32_t)eax >> 1;                                    /* sar eax,1 */
    edi = Add32(edi, eax);                                      /* add edi,eax */
    eax = (int32_t)((uint32_t)ecx & 0xFFu);                     /* mov eax,ecx; and eax,0xff */
    ecx = 0;                                                    /* xor ecx,ecx */
    eax = Add32(eax, ebx);                                      /* add eax,ebx */
    ecx = B[0x66];                                              /* mov cl,[esp+0x66] */
    edx = Cdq(eax);                                             /* cdq */
    eax = Sub32(eax, edx);                                      /* sub eax,edx */
    ebx = (int32_t)S[0x5C / 4];                                 /* mov ebx,[esp+0x5c] */
    edi = Shl32(edi, 8);                                        /* shl edi,8 */
    eax = (int32_t)eax >> 1;                                    /* sar eax,1 */
    esi = Sub32(esi, 0x40);                                     /* sub esi,0x40 */
    landscape::UvWrapped() = 0;                                 /* mov byte [0x18ca11f2],0 */
    ebp = Add32(edi, eax);                                      /* lea ebp,[edi+eax] */
    eax = 0;                                                    /* xor eax,eax */
    eax = B[0x5E];                                              /* mov al,[esp+0x5e] */
    landscape::VertexEnd() = (uint32_t)esi;                     /* mov [0x18ca11d8],esi */
    eax = Add32(eax, ecx);                                      /* add eax,ecx */
    ecx = (int32_t)S[0x64 / 4];                                 /* mov ecx,[esp+0x64] */
    edx = Cdq(eax);                                             /* cdq */
    eax = Sub32(eax, edx);                                      /* sub eax,edx */
    Mem32(EA(esi, 0x10)) = (uint32_t)ebp;                       /* mov [esi+0x10],ebp */
    esi = eax;                                                  /* mov esi,eax */
    eax = 0;                                                    /* xor eax,eax */
    edx = 0;                                                    /* xor edx,edx */
    eax = Hi8(ebx);                                             /* mov al,bh */
    edx = Hi8(ecx);                                             /* mov dl,ch */
    ecx = (int32_t)((uint32_t)ecx & 0xFFu);                     /* and ecx,0xff */
    eax = Add32(eax, edx);                                      /* add eax,edx */
    edx = Cdq(eax);                                             /* cdq */
    esi = (int32_t)esi >> 1;                                    /* sar esi,1 */
    eax = Sub32(eax, edx);                                      /* sub eax,edx */
    esi = Shl32(esi, 8);                                        /* shl esi,8 */
    eax = (int32_t)eax >> 1;                                    /* sar eax,1 */
    esi = Add32(esi, eax);                                      /* add esi,eax */
    eax = (int32_t)((uint32_t)ebx & 0xFFu);                     /* mov eax,ebx; and eax,0xff */
    eax = Add32(eax, ecx);                                      /* add eax,ecx */
    edx = Cdq(eax);                                             /* cdq */
    eax = Sub32(eax, edx);                                      /* sub eax,edx */
    edx = (int32_t)S[0x84 / 4];                                 /* mov edx,[esp+0x84] */
    esi = Shl32(esi, 8);                                        /* shl esi,8 */
    eax = (int32_t)eax >> 1;                                    /* sar eax,1 */
    ebx = Add32(esi, eax);                                      /* lea ebx,[esi+eax] */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    Mem32(EA(eax, 0x14)) = (uint32_t)ebx;                       /* mov [eax+0x14],ebx */
    eax = (int32_t)S[0x50 / 4];                                 /* mov eax,[esp+0x50] */
    ecx = (int32_t)landscape::VertexEnd();                      /* mov ecx,[0x18ca11d8] */
    eax = Add32(eax, edx);                                      /* add eax,edx */
    edx = Cdq(eax);                                             /* cdq */
    MemF((uint32_t)ecx) = FPOP();                               /* fstp [ecx] */
    ecx = (int32_t)S[0x3C / 4];                                 /* mov ecx,[esp+0x3c] */
    eax = Sub32(eax, edx);                                      /* sub eax,edx */
    eax = (int32_t)eax >> 1;                                    /* sar eax,1 */
    ecx = Sub32(ecx, eax);                                      /* sub ecx,eax */
    ecx = (int32_t)ecx >> 16;                                   /* sar ecx,0x10 */
    S[0x28 / 4] = (uint32_t)ecx;                                /* mov [esp+0x28],ecx */
    FPUSH(FIld((int32_t)S[0x28 / 4]));                          /* fild [esp+0x28] */
    FPUSH(ST0());                                               /* fld st(0) */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    ecx = 8;                                                    /* mov ecx,8 */
    MemF(EA(edx, 4)) = FPOP();                                  /* fstp [edx+4] */
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    /* fxch st(1) */
    ftmp = fp[fpn - 1];
    fp[fpn - 1] = fp[fpn - 2];
    fp[fpn - 2] = ftmp;
    edi = Add32(esi, 0x60);                                     /* lea edi,[esi+0x60] */
    /* rep movsd: 8 dwords from [esi] to [edi] */
    for (int i = 0; i < 8; ++i)
        Mem32(EA(edi, 4 * i)) = Mem32(EA(esi, 4 * i));
    esi = Add32(esi, 0x20);
    edi = Add32(edi, 0x20);
    ecx = 0;
    /* 0x18C27394: copy G+0x20 to G+0x80, then G+0x40 to G+0xA0 (8 dwords each, rep movsd) */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    ecx = 8;
    esi = Add32(eax, 0x20);                                     /* lea esi,[eax+0x20] */
    edi = Add32(eax, 0x80);                                     /* lea edi,[eax+0x80] */
    for (int i = 0; i < 8; ++i)
        Mem32(EA(edi, 4 * i)) = Mem32(EA(esi, 4 * i));
    esi = Add32(esi, 0x20);
    edi = Add32(edi, 0x20);
    ecx = 0;
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    ecx = 8;
    esi = Add32(eax, 0x40);                                     /* lea esi,[eax+0x40] */
    edi = Add32(eax, 0xA0);                                     /* lea edi,[eax+0xa0] */
    for (int i = 0; i < 8; ++i)
        Mem32(EA(edi, 4 * i)) = Mem32(EA(esi, 4 * i));
    esi = Add32(esi, 0x20);
    edi = Add32(edi, 0x20);
    ecx = 0;
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[0x68 / 4];                                 /* mov ecx,[esp+0x68] */
    eax = Add32(eax, 0x60);                                     /* add eax,0x60 */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    Mem32(EA(eax, 0x10)) = (uint32_t)ecx;                       /* mov [eax+0x10],ecx */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    eax = (int32_t)S[0x5C / 4];                                 /* mov eax,[esp+0x5c] */
    Mem32(EA(edx, 0x14)) = (uint32_t)eax;                       /* mov [edx+0x14],eax */
    ecx = (int32_t)landscape::VertexEnd();                      /* mov ecx,[0x18ca11d8] */
    MemF((uint32_t)ecx) = FPOP();                               /* fstp [ecx] */
    FPUSH(FloatFromBits(S[0x14 / 4]));                          /* fld dword [esp+0x14] */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    MemF(EA(edx, 4)) = FPOP();                                  /* fstp [edx+4] */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    eax = Add32(eax, 0x40);                                     /* add eax,0x40 */
    FPUSH(FloatFromBits(S[0x44 / 4]));                          /* fld dword [esp+0x44] */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    Mem32(EA(eax, 0x10)) = (uint32_t)ebp;                       /* mov [eax+0x10],ebp */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    Mem32(EA(eax, 0x14)) = (uint32_t)ebx;                       /* mov [eax+0x14],ebx */
    ecx = (int32_t)landscape::VertexEnd();                      /* mov ecx,[0x18ca11d8] */
    MemF((uint32_t)ecx) = FPOP();                               /* fstp [ecx] */
    edx = (int32_t)landscape::VertexEnd();                      /* mov edx,[0x18ca11d8] */
    MemF(EA(edx, 4)) = FPOP();                                  /* fstp [edx+4] */
    FPUSH(ColumnThreshold());                         /* fld dword [0x18c33978] */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    MemF(EA(eax, 0x18)) = FPOP();                               /* fstp [eax+0x18] */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)landscape::ColumnThresholdBits();              /* mov ecx,[0x18c33978] (the raw dword) */
    eax = Sub32(eax, 0x20);                                     /* sub eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    Mem32(EA(eax, 0x18)) = (uint32_t)ecx;                       /* mov [eax+0x18],ecx */
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    edx = (int32_t)landscape::ColumnBaseBits();              /* mov edx,[0x18c33970] (the raw dword) */
    eax = Sub32(eax, 0x20);                                     /* sub eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    Mem32(EA(eax, 0x18)) = (uint32_t)edx;                       /* mov [eax+0x18],edx */
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    esi = Add32(esi, 0x60);                                     /* add esi,0x60 */
    goto storeCursor;                                             /* jmp 0x18c27471 */

/* ---- 0x18C27466: the unflagged path: the pending float of the column is dropped ---- */
softwareAdvance:
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */
    FPOP();                                                     /* fstp st(0) */
    esi = Add32(esi, 0x20);                                     /* add esi,0x20 */

/* 0x18C27471: store the vertex end (entered from the paths above) */
storeCursor:
    landscape::VertexEnd() = (uint32_t)esi;                     /* mov [0x18ca11d8],esi */

/* 0x18C27477: entered from SelectSecondTexture (jne 0x18c26add) with esi set */
flushCheck:
    if ((uint32_t)esi <= GfxDrawBuffers::VertexCursorLimit()) goto advanceColumn;   /* cmp esi,[0x18ca11dc]; jbe */
    al = GraphicsFlagsByte();                         /* mov al,[0x18c38fcc] */
    ebx = GfxDevice::CurrentWord();                          /* mov ebx,[0x18c664f4] */
    eax = SetLow8(eax, al);
    if (al & 1) goto flushHardwareBatch;                                 /* test al,1; jg */
    edi = (int32_t)GfxDevice::FromWord((uint32_t)ebx)->vertices;                           /* mov edi,[ebx] */
    if ((uint32_t)edi >= (uint32_t)esi) goto flushDone;         /* cmp edi,esi; jae */
    esi = Add32(edi, 0x20);                                     /* lea esi,[edi+0x20] */

/* 0x18C2749B: the loop of the second triangles of the flushed row (the texels from [0x18ca11e0]) */
flushSoftwareLoop:
    eax = (int32_t)landscape::TexturePixels();                  /* mov eax,[0x18ca11e0] */
    ecx = Add32(esi, 0x20);                                     /* lea ecx,[esi+0x20] */
    landscape::SoftwareTriangle::Draw((uint32_t)edi, (uint32_t)esi, (uint32_t)ecx, (uint32_t)eax, 8);
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    edi = Add32(edi, 0x60);
    esi = Add32(esi, 0x60);
    if ((uint32_t)edi < (uint32_t)eax) goto flushSoftwareLoop;          /* cmp edi,eax; jb */
    goto flushDone;                                             /* jmp 0x18c274fe */

/* 0x18C274C2: the flagged path of the batch: DrawPrimitive from [ebx] (the device's batch) */
flushHardwareBatch:
    ecx = (int32_t)GfxDevice::FromWord((uint32_t)ebx)->vertices;                           /* mov ecx,[ebx] */
    esi = Sub32(esi, ecx);                                      /* sub esi,ecx */
    if ((int32_t)((uint32_t)esi & 0xFFFFFFE0u) <= 0) goto flushDone;   /* test esi,0xffffffe0; jle */
    eax = (int32_t)static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GfxDevice::FromWord((uint32_t)ebx)->landscapeRenderer));                        /* mov eax,[ebx+0x14] */
    esi = (int32_t)esi >> 5;                                    /* sar esi,5 */
    hr = landscape::DrawTriangles((uint32_t)eax, (uint32_t)ecx, (uint32_t)esi);
    eax = (int32_t)hr;
    if (eax == 0) goto flushDone;                               /* test eax,eax; je */
    gfxengine::ReportError((uint32_t)eax, "DrawPrimitive");   /* 'DrawPrimitive' */
    landscape::DrawOk() = 0;                                    /* mov byte [0x18c3a504],0 */

/* 0x18C274FE: the vertex end from the device's batch base */
flushDone:
    esi = (int32_t)GfxDevice::FromWord((uint32_t)ebx)->vertices;                           /* mov esi,[ebx] */
    landscape::VertexEnd() = (uint32_t)esi;                     /* mov [0x18ca11d8],esi */

/* 0x18C27506: the float step of the column (the flag byte at [esp+0x8c] and the compare with 0x18C3397C) */
advanceColumn:
    FPUSH(ColumnTempB());                         /* fld dword [0x18c76788] */
    ST0() = FAdd(ST0(), ColumnStep());           /* fadd dword [0x18c3396c] */
    eax = (int32_t)S[0xA4 / 4];                                 /* mov eax,[esp+0xa4] */
    ecx = (int32_t)S[0x60 / 4];                                 /* mov ecx,[esp+0x60] */
    ecx = Add32(ecx, eax);                                      /* add ecx,eax */
    eax = SetLow8(eax, B[0x8C]);                                /* mov al,[esp+0x8c] */
    /* test al,al: the flags feed sete below; the x87 instructions do not change them */
    ColumnTempB() = ST0();                        /* fst dword [0x18c76788] */
    c0 = (ST0() >= ColumnScale()) ? 0u : 1u;      /* fcomp dword [0x18c3397c]: C0 = st0 < m (or unordered) */
    FPOP();
    S[0x60 / 4] = (uint32_t)ecx;                                /* mov [esp+0x60],ecx */
    cl = (Lo8(eax) == 0) ? 1 : 0;                               /* sete cl */
    ecx = SetLow8(ecx, cl);
    B[0x8C] = cl;                                               /* mov [esp+0x8c],cl */
    eax = (int32_t)(((uint32_t)eax & 0xFFFF0000u) | (c0 ? 0x0100u : 0u));   /* fnstsw ax: C0 is bit 8 */
    if (eax & 0x100) goto nextMapCell;                            /* test ah,1; jne */
    FPUSH(ColumnTempB());                         /* fld dword [0x18c76788] */
    ST0() = FSub(ST0(), ColumnScale());           /* fsub dword [0x18c3397c] */
    ColumnTempB() = FPOP();                       /* fstp dword [0x18c76788] */

/* 0x18C2755B: the column's pointers, the stack copies and the loop of the cells (inc and the compare) */
nextMapCell:
    edx = (int32_t)S[0x34 / 4];                                 /* mov edx,[esp+0x34] */
    ecx = (int32_t)S[0x84 / 4];                                 /* mov ecx,[esp+0x84] */
    ebp = (int32_t)S[0x98 / 4];                                 /* mov ebp,[esp+0x98] */
    eax = (int32_t)landscape::MapStride();                      /* mov eax,[0x18ca07f8] */
    eax = Add32(edx, Shl32(eax, 2));                            /* lea eax,[edx+eax*4] */
    edx = (int32_t)S[0x40 / 4];                                 /* mov edx,[esp+0x40] */
    S[0x50 / 4] = (uint32_t)ecx;                                /* mov [esp+0x50],ecx */
    ecx = (int32_t)S[0xA8 / 4];                                 /* mov ecx,[esp+0xa8] */
    S[0x44 / 4] = (uint32_t)edx;                                /* mov [esp+0x44],edx */
    edx = (int32_t)S[0x4C / 4];                                 /* mov edx,[esp+0x4c] */
    S[0x58 / 4] = (uint32_t)ecx;                                /* mov [esp+0x58],ecx */
    ecx = (int32_t)S[0x5C / 4];                                 /* mov ecx,[esp+0x5c] */
    S[0x78 / 4] = (uint32_t)edx;                                /* mov [esp+0x78],edx */
    edx = (int32_t)S[0x54 / 4];                                 /* mov edx,[esp+0x54] */
    S[0x64 / 4] = (uint32_t)ecx;                                /* mov [esp+0x64],ecx */
    ecx = SetLow8(ecx, B[0xB0]);                                /* mov cl,[esp+0xb0] */
    edi = (int32_t)S[0xCC / 4];                                 /* mov edi,[esp+0xcc] */
    ebx = (int32_t)S[0x68 / 4];                                 /* mov ebx,[esp+0x68] */
    S[0x74 / 4] = (uint32_t)edx;                                /* mov [esp+0x74],edx */
    edx = SetLow8(edx, B[0x94]);                                /* mov dl,[esp+0x94] */
    B[0x90] = Lo8(ecx);                                         /* mov [esp+0x90],cl */
    ecx = SetLow8(ecx, B[0x13]);                                /* mov cl,[esp+0x13] */
    B[0x9C] = Lo8(edx);                                         /* mov [esp+0x9c],dl */
    edx = SetLow8(edx, B[0x11]);                                /* mov dl,[esp+0x11] */
    B[0x27] = Lo8(ecx);                                         /* mov [esp+0x27],cl */
    ecx = (int32_t)S[0x88 / 4];                                 /* mov ecx,[esp+0x88] */
    B[0x12] = Lo8(edx);                                         /* mov [esp+0x12],dl */
    edx = (int32_t)S[0xA0 / 4];                                 /* mov edx,[esp+0xa0] */
    ecx = Add32(ecx, 1);                                        /* inc ecx */
    ebp = Add32(ebp, 1);                                        /* inc ebp */
    S[0x30 / 4] = (uint32_t)edi;                                /* mov [esp+0x30],edi */
    S[0x70 / 4] = (uint32_t)ebx;                                /* mov [esp+0x70],ebx */
    S[0x88 / 4] = (uint32_t)ecx;                                /* mov [esp+0x88],ecx */
    S[0x98 / 4] = (uint32_t)ebp;                                /* mov [esp+0x98],ebp */
    if (ecx < edx) D3_EXIT_TO(DeltaBlock::FirstTextureRowCheck);                     /* cmp ecx,edx; jl (signed) */

/* 0x18C27609: entered from SelectFirstTexture-side flow (jge 0x18c25d4c) with the registers set */
columnTail:
    eax = (int32_t)S[0x6C / 4];                                 /* mov eax,[esp+0x6c] */
    ecx = (int32_t)S[0x3C / 4];                                 /* mov ecx,[esp+0x3c] */
    ebp = (int32_t)S[0xB8 / 4];                                 /* mov ebp,[esp+0xb8] */
    ebx = (int32_t)S[0x80 / 4];                                 /* mov ebx,[esp+0x80] */
    edi = (int32_t)S[0xA4 / 4];                                 /* mov edi,[esp+0xa4] */
    ecx = Add32(ecx, eax);                                      /* add ecx,eax */
    eax = (int32_t)Mem32((GFX_ADDR(S4R_viewState) + 0x38));                          /* mov eax,[0x18c39028] */
    S[0x3C / 4] = (uint32_t)ecx;                                /* mov [esp+0x3c],ecx */
    ecx = (int32_t)Mem32((GFX_ADDR(S4R_viewState) + 0x2C));                          /* mov ecx,[0x18c3901c] */

/* 0x18C27637: the row loop (entered from the prologue with jmp 0x18c2584d) */
nextRow:
    ebx = Add32(ebx, 1);                                        /* inc ebx */
    S[0x80 / 4] = (uint32_t)ebx;                                /* mov [esp+0x80],ebx */
    if (ebx < ebp) D3_EXIT_TO(DeltaBlock::RowLoop);                     /* cmp ebx,ebp; jl (signed) */
    goto finish;                                             /* jmp 0x18c2764f */

/* ---- 0x18C27649: entered from the prologue (jge 0x18c25821) with esi not yet loaded ---- */
endOfRows:
    esi = (int32_t)landscape::VertexEnd();                      /* mov esi,[0x18ca11d8] */

/* 0x18C2764F: the final flush of the batch and the epilogue (entered from the row loop with esi set) */
finish:
    al = GraphicsFlagsByte();                         /* mov al,[0x18c38fcc] */
    ebx = GfxDevice::CurrentWord();                          /* mov ebx,[0x18c664f4] */
    eax = SetLow8(eax, al);
    if (al & 1) goto finalHardware;                                 /* test al,1; jg */
    edi = (int32_t)GfxDevice::FromWord((uint32_t)ebx)->vertices;                           /* mov edi,[ebx] */
    if ((uint32_t)edi >= (uint32_t)esi) goto restoreCursor;         /* cmp edi,esi; jae */
    esi = Add32(edi, 0x20);                                     /* lea esi,[edi+0x20] */

/* 0x18C27667: the loop of the second triangles of the last batch */
finalSoftwareLoop:
    ecx = (int32_t)landscape::TexturePixels();                  /* mov ecx,[0x18ca11e0] */
    edx = Add32(esi, 0x20);                                     /* lea edx,[esi+0x20] */
    landscape::SoftwareTriangle::Draw((uint32_t)edi, (uint32_t)esi, (uint32_t)edx, (uint32_t)ecx, 8);
    eax = (int32_t)landscape::VertexEnd();                      /* mov eax,[0x18ca11d8] */
    edi = Add32(edi, 0x60);
    esi = Add32(esi, 0x60);
    if ((uint32_t)edi < (uint32_t)eax) goto finalSoftwareLoop;          /* cmp edi,eax; jb */
    goto restoreCursor;                                             /* jmp 0x18c276cb */

/* 0x18C2768F: the flagged path of the last batch: DrawPrimitive from [ebx] */
finalHardware:
    ecx = (int32_t)GfxDevice::FromWord((uint32_t)ebx)->vertices;                           /* mov ecx,[ebx] */
    esi = Sub32(esi, ecx);                                      /* sub esi,ecx */
    if ((int32_t)((uint32_t)esi & 0xFFFFFFE0u) <= 0) goto restoreCursor;   /* test esi,0xffffffe0; jle */
    eax = (int32_t)static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GfxDevice::FromWord((uint32_t)ebx)->landscapeRenderer));                        /* mov eax,[ebx+0x14] */
    esi = (int32_t)esi >> 5;                                    /* sar esi,5 */
    hr = landscape::DrawTriangles((uint32_t)eax, (uint32_t)ecx, (uint32_t)esi);
    eax = (int32_t)hr;
    if (eax == 0) goto restoreCursor;                               /* test eax,eax; je */
    gfxengine::ReportError((uint32_t)eax, "DrawPrimitive");   /* 'DrawPrimitive' */
    landscape::DrawOk() = 0;                                    /* mov byte [0x18c3a504],0 */

/* 0x18C276CB: the vertex end from the device's batch base, then the lock release of the landscape surface */
restoreCursor:
    eax = (int32_t)GfxDevice::FromWord((uint32_t)ebx)->vertices;                           /* mov eax,[ebx] */
    landscape::VertexEnd() = (uint32_t)eax;                     /* mov [0x18ca11d8],eax */
    al = GraphicsFlagsByte();                         /* mov al,[0x18c38fcc] */
    eax = SetLow8(eax, al);
    if (al & 1) goto unlockDirect3D;                                 /* test al,1; jg */
    ecx = GfxDevice::CurrentWord();                          /* mov ecx,[0x18c664f4] */
    ecx = (int32_t)static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GfxDevice::FromWord((uint32_t)ecx)->landscapeSurface));   /* mov ecx,[ecx+0x38] */
    /* mov edx,[ecx]; call [edx+0x20]: GfxSurface::Unlock */
    eax = (int32_t)reinterpret_cast<gfxengine::GfxSurface *>(static_cast<uintptr_t>(static_cast<uint32_t>(ecx)))->Unlock();
    if (eax == 0) goto done;                               /* test eax,eax; je 0x18c2773a */
    /* push 0x18c3a52c; jmp 0x18c257d4: ReportError(eax, string) and return false from the draw */
    gfxengine::ReportError((uint32_t)eax, "UnlockLandscapeSurfaceForSoftwareRendering");
    st.result = false;
    D3_EXIT_TO(DeltaBlock::Done);

/* 0x18C276F7: the trace of the lock count and the release of the scene object */
unlockDirect3D:
    esi = GfxDevice::CurrentWord();                          /* mov esi,[0x18c664f4] */
    eax = (int32_t)GfxDevice::FromWord((uint32_t)esi)->sceneCount;                       /* mov eax,[esi+0x708] */
    if (eax <= 1) goto endScene;                               /* cmp eax,1; jle */
    /* push eax; push 0x18c3a348; push 0; call [0x18c31000]: cdecl, level 0 */
    engine::gfxengine::GfxImports::trace(0u, "GFX ENGINE: WARNING: LandscapeScene Lockcounter is %d instead of 1", eax);

/* 0x18C27719: the release of the scene object (stdcall, the object is the first argument) */
endScene:
    /* the original calls EndScene of the Direct3D device here */

    GfxDevice::FromWord((uint32_t)esi)->sceneCount -= 1u;          /* dec dword [esi+0x708] */

/* 0x18C2773A: the result of the draw is the draw flag (the epilogue's al) */
done:
    st.result = (landscape::DrawOk() != 0);                     /* mov al,[0x18c3a504]; the epilogue returns al */
    D3_EXIT_TO(DeltaBlock::Done);

#undef D3_SAVE_REGS
#undef D3_EXIT_TO
#undef FPUSH
#undef FPOP
#undef ST0
}

} // namespace engine::gfxengine::delta
