/*
 * DeltaBody_EmitFirstTriangle.cpp - the landscape delta draw block EmitFirstTriangle, 0x18C263A4..0x18C26AAA (see DeltaBody.hpp).
 *
 * Entry: DeltaBody::Draw calls this block with an address of the range. The switch accepts the addresses that code outside
 * the range jumps to: 0x18C263A4 (je at 0x18C26258; 0x18C2639A falls through into it), 0x18C26420 (jne at 0x18C26346),
 * 0x18C264CA (jne at 0x18C26336), 0x18C264D4 (jmp at 0x18C2625E), 0x18C267A1 (jmp at 0x18C26152 and 0x18C261B3).
 *
 * Exits (returned to the dispatcher):
 *   0x18C2639A  the jmps at 0x18C26472 and 0x18C264C5. SelectFirstTexture holds this address; it falls into 0x18C263A4.
 *   0x18C26AAA  the je at 0x18C268B0 (UvWrapped clear). The block there starts with fstp st(0), see below.
 *   0x18C26AC3  the jmp at 0x18C26AA8 (after the second epilogue).
 *
 * Stack model: S[N / 4] is [esp+N] at the body level. Inside a push sequence the original reads [esp+N] as
 * S[(N - pushed) / 4]; the only such reads are the two [esp+0x2c] after the SoftwareTriangle calls (five pushed, so S[6]).
 *
 * x87: fpu.v[fpu.n - 1] is st(0). The loops and the blocks are balanced. The je exit at 0x18C268B0 leaves one float on the
 * stack (the first fild of [esp+0x14] at 0x18C267DD); the block at 0x18C26AAA pops it with fstp st(0) and does not use it.
 * The delta state has no x87 slot, so this block drops it at the boundary. Precision: the control word is 0x0C7F, so a sum
 * is the exact sum cut to single precision toward zero (ChopSum).
 *
 * Calls: SoftwareTriangle::Draw (0x18C2E8CB), DrawTriangles (the vtable slot 0x64 of the device at [GfxDevice+0x14]),
 * ReportError (0x18C0FC80), the texture wrapper's slot 0x44 (thiscall), the device's slot 0x8C (SetTexture, stdcall).
 */
#include <string.h>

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

namespace landscape = engine::gfxengine::landscape;

namespace {

/* memory at a 32-bit address held in a register (the original's [reg+N]) */
inline uint32_t Rd32(uint32_t a) { return *(const uint32_t *)(uintptr_t)a; }
inline uint8_t Rd8(uint32_t a) { return *(const uint8_t *)(uintptr_t)a; }
inline void Wr32(uint32_t a, uint32_t v) { *(uint32_t *)(uintptr_t)a = v; }
inline float RdF(uint32_t a) { float f; memcpy(&f, (const void *)(uintptr_t)a, sizeof f); return f; }
inline void WrF(uint32_t a, float v) { memcpy((void *)(uintptr_t)a, &v, sizeof v); }

/* a dword of the stack as a float (fld dword) and back (fst dword) */
inline float BitsF(uint32_t b) { float f; memcpy(&f, &b, sizeof f); return f; }
inline uint32_t FBits(float f) { uint32_t b; memcpy(&b, &f, sizeof b); return b; }

/* the x87 stack of this range: v[n - 1] is st(0) */
struct FpuStack {
    float v[8];
    int n;
    void Push(float f) { v[n++] = f; }
    float Pop() { return v[--n]; }
    float &St0() { return v[n - 1]; }
    float &St1() { return v[n - 2]; }
};

/* the x87 fadd of two single values under control word 0x0C7F: the exact sum cut to single precision toward zero */
inline float ChopSum(float a, float b) { return (float)landscape::ChopToFloat((double)a + (double)b); }

/* cdq: edx = the sign of eax */
inline int32_t Cdq(int32_t a) { return a < 0 ? -1 : 0; }

/* rep movsd of eight dwords from esi to edi; esi and edi advance by 0x20 */
inline void RepMovsd8(uint32_t &esi, uint32_t &edi)
{
    for (unsigned i = 0; i < 8; i++)
        Wr32(edi + 4 * i, Rd32(esi + 4 * i));
    esi += 0x20;
    edi += 0x20;
}

/* one pass of the origin loop (0x18C2656D..0x18C26591 and 0x18C2665F..): the view origin is added to the six float fields
 * of the vertex pair; returns eax after its add 0x60 */
inline uint32_t AddViewOriginPair(FpuStack &fpu, uint32_t eax)
{
    fpu.Push((float)GfxViewState::OriginX());                    /* fild dword [0x18c38ff0] */
    eax += 0x60;                                                  /* add eax,0x60 */
    fpu.St0() = ChopSum(fpu.St0(), RdF(eax - 0x60));              /* fadd dword [eax-0x60] */
    WrF(eax - 0x60, fpu.Pop());                                   /* fstp dword [eax-0x60] */
    fpu.Push((float)GfxViewState::OriginY());                    /* fild dword [0x18c38ff4] */
    fpu.St0() = ChopSum(fpu.St0(), RdF(eax - 0x5C));              /* fadd dword [eax-0x5c] */
    WrF(eax - 0x5C, fpu.Pop());                                   /* fstp dword [eax-0x5c] */
    fpu.Push((float)GfxViewState::OriginX());                    /* fild dword [0x18c38ff0] */
    fpu.St0() = ChopSum(fpu.St0(), RdF(eax - 0x40));              /* fadd dword [eax-0x40] */
    WrF(eax - 0x40, fpu.Pop());                                   /* fstp dword [eax-0x40] */
    fpu.Push((float)GfxViewState::OriginY());                    /* fild dword [0x18c38ff4] */
    fpu.St0() = ChopSum(fpu.St0(), RdF(eax - 0x3C));              /* fadd dword [eax-0x3c] */
    WrF(eax - 0x3C, fpu.Pop());                                   /* fstp dword [eax-0x3c] */
    fpu.Push((float)GfxViewState::OriginX());                    /* fild dword [0x18c38ff0] */
    fpu.St0() = ChopSum(fpu.St0(), RdF(eax - 0x20));              /* fadd dword [eax-0x20] */
    WrF(eax - 0x20, fpu.Pop());                                   /* fstp dword [eax-0x20] */
    fpu.Push((float)GfxViewState::OriginY());                    /* fild dword [0x18c38ff4] */
    fpu.St0() = ChopSum(fpu.St0(), RdF(eax - 0x1C));              /* fadd dword [eax-0x1c] */
    WrF(eax - 0x1C, fpu.Pop());                                   /* fstp dword [eax-0x1c] */
    return eax;
}

} // namespace

/* the blocks of 0x18C263A4..0x18C26AAA. Returns the address of the next block when a jump leaves the range. */
DeltaBlock DeltaBody::EmitFirstTriangle(DeltaBlock addr)
{
    DeltaBodyState &st = state_;
    uint32_t *S = st.S;                                    /* S[N / 4] is [esp+N] */
    uint8_t *B = reinterpret_cast<uint8_t *>(st.S);        /* byte view of the stack: [esp+N] as a byte */
    int32_t eax = st.eax, ebx = st.ebx, ecx = st.ecx, edx = st.edx, ebp = st.ebp, edi = st.edi, esi = st.esi;
    FpuStack fpu;
    fpu.n = 0;
    landscape::TextureEntry te = {0, 0};                   /* the result of TextureEntry::Find */

/* the registers back into st, before a return to the dispatcher */
#define C1_SAVE()                                                              \
    do {                                                                       \
        st.eax = eax; st.ebx = ebx; st.ecx = ecx; st.edx = edx; st.ebp = ebp;  \
        st.edi = edi; st.esi = esi;                                            \
    } while (0)
#define C1_LEAVE(target)                                                       \
    do {                                                                       \
        C1_SAVE();                                                             \
        return (target);                                                       \
    } while (0)

    switch (addr) {
    case DeltaBlock::EmitFirstTriangle: goto emitFirstTriangle;
    case DeltaBlock::FirstTriangleCheckTile: goto checkTile;
    case DeltaBlock::FirstTriangleReload: goto reload;
    case DeltaBlock::FirstTriangleSecondCopy: goto secondCopy;
    case DeltaBlock::FirstTriangleStore: goto storeVertices;
    default:
        /* not a block head of this range: nothing is run, the draw is reported as not drawn */
        C1_SAVE();
        st.result = false;
        return DeltaBlock::Done;
    }

emitFirstTriangle:
    /* 0x18C263A4..0x18C263C5: the slot of the tile at eax (byte [eax+2]) plus the bias, compared with the batch's slot */
    edi = (int32_t)landscape::TextureSlotBias();
    edx = (int32_t)Rd8((uint32_t)eax + 2u);                /* xor edx,edx; mov dl,[eax+2] */
    eax = edx;                                             /* mov eax,edx */
    edx = (int32_t)landscape::TextureSlot();               /* mov edx,[0x18ca11cc] */
    eax = landscape::Add32(eax, edi);                      /* add eax,edi */
    edi = (int32_t)(uintptr_t)engine::gfxengine::GfxDevice::Current();  /* mov edi,[0x18c664f4]: the pointer value */
    S[5] = (uint32_t)eax;                                  /* mov [esp+0x14],eax */
    if (eax == edx)
        goto writeTextureCoords;                                    /* je 0x18c26731 */
    /* 0x18C263CB..0x18C26419: the hardware path (jg after test: the landscape hardware bit) or the software triangles */
    eax = (int32_t)Rd32((uint32_t)edi);                    /* mov eax,[edi] runs before the jg */
    if (LandscapeHwByte() & 1)
        goto flushHardware;                                    /* test byte [0x18c38fcc],1; jg 0x18c26641 */
    eax = (int32_t)Rd32((uint32_t)edi);                    /* mov eax,[edi]: the vertex buffer */
    S[6] = (uint32_t)eax;                                  /* mov [esp+0x18],eax */
    if ((uint32_t)eax >= (uint32_t)esi)
        goto batchFlushed;                                    /* cmp eax,esi; jae 0x18c266ec */
    esi = landscape::Add32(eax, 0x20);                     /* lea esi,[eax+0x20] */
drawSoftwareLoop:
    /* 0x18C263E9..0x18C26419: one software triangle per 0x60 bytes of the batch */
    eax = (int32_t)landscape::TexturePixels();             /* mov eax,[0x18ca11e0] */
    edx = (int32_t)S[6];                                   /* mov edx,[esp+0x18] */
    ecx = landscape::Add32(esi, 0x20);                     /* lea ecx,[esi+0x20] */
    /* push 8; push eax; push ecx; push esi; push edx; call 0x18c2e8cb (cdecl, the caller pops 0x14) */
    landscape::SoftwareTriangle::Draw((uint32_t)edx, (uint32_t)esi, (uint32_t)ecx, (uint32_t)eax, 8u);
    eax = (int32_t)S[6];                                   /* mov eax,[esp+0x2c]: five pushed, so S[0x18/4] */
    ecx = (int32_t)landscape::VertexEnd();                 /* mov ecx,[0x18ca11d8] */
    eax = landscape::Add32(eax, 0x60);                     /* add eax,0x60 */
    /* add esp,0x14 */
    esi = landscape::Add32(esi, 0x60);                     /* add esi,0x60 */
    S[6] = (uint32_t)eax;                                  /* mov [esp+0x18],eax (after cmp: the flags are from cmp) */
    if ((uint32_t)eax < (uint32_t)ecx)
        goto drawSoftwareLoop;                                    /* cmp eax,ecx; jb 0x18c263e9 */
    goto softwareDrawn;                                        /* jmp 0x18c266e8 */

checkTile:
    /* 0x18C26420..0x18C26425: entry from the jne of SelectFirstTexture */
    esi = (int32_t)S[0x30 / 4];                            /* mov esi,[esp+0x30] */
    if (ecx != esi)
        goto findTexture;                                    /* cmp ecx,esi; jne 0x18c26477 */
    /* 0x18C26428..0x18C26472: the texture entry of the pair (ecx, edi) with the table at 0x18ca08f8 */
    te = landscape::TextureEntry::Find(ecx, edi, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x30));
    eax = (int32_t)te.address;
    ecx = (int32_t)te.uv;
    C1_LEAVE(DeltaBlock::FirstTextureCursor);                                  /* jmp 0x18c2639a */

findTexture:
    /* 0x18C26477..0x18C264C5: the texture entry of the pair (esi, ecx) with the table at 0x18ca0928 */
    te = landscape::TextureEntry::Find(esi, ecx, ebp, (GFX_ADDR(S4R_vertexTemplates) + 0x60));
    eax = (int32_t)te.address;
    ecx = (int32_t)te.uv;
    C1_LEAVE(DeltaBlock::FirstTextureCursor);                                  /* jmp 0x18c2639a */

reload:
    /* 0x18C264CA..0x18C264D3: entry from the jne of SelectFirstTexture */
    esi = (int32_t)landscape::VertexEnd();         /* mov esi,[0x18ca11d8] */
    ecx = (int32_t)S[7];                                   /* mov ecx,[esp+0x1c] */

secondCopy:
    /* 0x18C264D4..0x18C2654E: the slot after the bias + 5, compared with the batch's slot */
    eax = (int32_t)landscape::TextureSlotBias();           /* mov eax,[0x18ca11d4] */
    edx = (int32_t)landscape::TextureSlot();               /* mov edx,[0x18ca11cc] */
    edi = (int32_t)(uintptr_t)engine::gfxengine::GfxDevice::Current();  /* mov edi,[0x18c664f4] */
    eax = landscape::Add32(eax, 5);                        /* add eax,5 */
    /* cmp eax,edx */
    landscape::TextureFlagByte() = 0;                     /* mov byte [0x18ca11f0],0 */
    S[5] = (uint32_t)eax;                                  /* mov [esp+0x14],eax */
    if (eax == edx)
        goto writeTextureCoords;                                    /* je 0x18c26731 */
    /* 0x18C26504..0x18C26515: the same choice of path as at 0x18C263CB */
    eax = (int32_t)Rd32((uint32_t)edi);                    /* mov eax,[edi] runs before the jg */
    if (LandscapeHwByte() & 1)
        goto copy2FlushHardware;                                    /* test; jg 0x18c2654f (the flag is read after the mov below) */
    eax = (int32_t)Rd32((uint32_t)edi);                    /* mov eax,[edi] */
    S[6] = (uint32_t)eax;                                  /* mov [esp+0x18],eax */
    if ((uint32_t)eax >= (uint32_t)esi)
        goto copy2BatchFlushed;                                    /* cmp eax,esi; jae 0x18c265fa */
    ecx = (int32_t)(uint32_t)eax;                          /* mov ecx,eax */
    esi = landscape::Add32(ecx, 0x20);                     /* lea esi,[ecx+0x20] */
copy2DrawSoftwareLoop:
    /* 0x18C26517..0x18C2654A: one software triangle per 0x60 bytes of the batch */
    edx = (int32_t)landscape::TexturePixels();             /* mov edx,[0x18ca11e0] */
    ecx = (int32_t)S[6];                                   /* mov ecx,[esp+0x18] */
    eax = landscape::Add32(esi, 0x20);                     /* lea eax,[esi+0x20] */
    /* push 8; push edx; push eax; push esi; push ecx; call 0x18c2e8cb */
    landscape::SoftwareTriangle::Draw((uint32_t)ecx, (uint32_t)esi, (uint32_t)eax, (uint32_t)edx, 8u);
    eax = (int32_t)S[6];                                   /* mov eax,[esp+0x2c]: five pushed, so S[0x18/4] */
    ecx = (int32_t)landscape::VertexEnd();                 /* mov ecx,[0x18ca11d8] */
    eax = landscape::Add32(eax, 0x60);                     /* add eax,0x60 */
    /* add esp,0x14 */
    esi = landscape::Add32(esi, 0x60);                     /* add esi,0x60 */
    S[6] = (uint32_t)eax;                                  /* mov [esp+0x18],eax */
    if ((uint32_t)eax < (uint32_t)ecx)
        goto copy2DrawSoftwareLoop;                                    /* cmp eax,ecx; jb 0x18c26517 */
    goto copy2SoftwareDrawn;                                        /* jmp 0x18c265f6 */

copy2FlushHardware:
    /* 0x18C2654F..0x18C2656C: the origin loop over the pairs from eax to esi (the hardware path with the batch) */
    edx = landscape::Sub32(esi, eax);                      /* mov edx,esi; sub edx,eax */
    if ((int32_t)((uint32_t)edx & 0xffffffe0u) <= 0)
        goto copy2BatchFlushed;                                    /* test edx,0xffffffe0; jle 0x18c265fa */
    ecx = landscape::SetLow8(ecx, landscape::VerticesNeedOrigin());   /* mov cl,[0x18ca11fc] */
    if (((uint8_t)ecx) == 0)
        goto copy2SubmitHardware;                                    /* test cl,cl; je 0x18c265c2 */
    if ((uint32_t)eax >= (uint32_t)esi)
        goto copy2SubmitHardware;                                    /* cmp eax,esi; jae 0x18c265c2 */
copy2AddOriginLoop:
    eax = (int32_t)AddViewOriginPair(fpu, (uint32_t)eax);  /* 0x18C2656D..0x18C265B5 */
    esi = (int32_t)landscape::VertexEnd();         /* mov esi,[0x18ca11d8] */
    if ((uint32_t)eax < (uint32_t)esi)
        goto copy2AddOriginLoop;                                    /* cmp eax,esi; jb 0x18c2656d */

copy2SubmitHardware:
    /* 0x18C265C2..0x18C265F5: DrawPrimitive of the batch from [edi] to the vertex end */
    ecx = (int32_t)Rd32((uint32_t)edi);                    /* mov ecx,[edi] */
    eax = (int32_t)Rd32((uint32_t)edi + 0x14u);            /* mov eax,[edi+0x14] */
    esi = landscape::Sub32(esi, ecx);                      /* sub esi,ecx */
    /* push 0; mov edx,[eax]; sar esi,5; push esi; push ecx; push 0x1c4; push 4; push eax; call [edx+0x64] */
    edx = (int32_t)Rd32((uint32_t)eax);                    /* mov edx,[eax] (the device's vtable) */
    esi = esi >> 5;                                        /* sar esi,5 */
    {
        const uint32_t device = (uint32_t)eax;
        eax = (int32_t)landscape::DrawTriangles(device, (uint32_t)ecx, (uint32_t)esi);
    }
    if (eax == 0)
        goto copy2SoftwareDrawn;                                    /* test eax,eax; je 0x18c265f6 */
    /* push 'DrawPrimitive'; push eax; call 0x18c0fc80; add esp,8 */
    engine::gfxengine::ReportError((uint32_t)eax, "DrawPrimitive");
    landscape::DrawOk() = 0;                               /* mov byte [0x18c3a504],0 */

copy2SoftwareDrawn:
    ecx = (int32_t)S[7];                                   /* mov ecx,[esp+0x1c] */

copy2BatchFlushed:
    /* 0x18C265FA..0x18C26615: the batch's vertex end and slot are stored; the hardware bit picks the next block */
    edx = landscape::SetLow8(edx, LandscapeHwByte());    /* mov dl,[0x18c38fcc] */
    esi = (int32_t)Rd32((uint32_t)edi);                    /* mov esi,[edi] */
    eax = (int32_t)S[5];                                   /* mov eax,[esp+0x14] */
    landscape::VertexEnd() = (uint32_t)esi;                /* mov [0x18ca11d8],esi */
    landscape::TextureSlot() = eax;                        /* mov [0x18ca11cc],eax (after test dl,1; flags kept) */
    if (edx & 1)
        goto copy2ReloadSlot;                                    /* test dl,1; jg 0x18c26638 */
bindTexturePage:
    /* 0x18C26616..0x18C26630: the software path, the texture pixels of the slot */
    edx = (int32_t)Rd32(GFX_ADDR(S4R_texturePages) + (uint32_t)eax * 4u); /* mov edx,[eax*4+0x18ca0804] */
    landscape::TexturePixels() = (uint32_t)edx;            /* mov [0x18ca11e0],edx */
    edx = (int32_t)GfxDrawBuffers::LuminanceTables();         /* mov edx,[0x18ca11ec] */
    eax = landscape::Shl32(eax, 11);                       /* shl eax,0xb */
    eax = landscape::Add32(eax, edx);                      /* add eax,edx */
    landscape::TemplateWord() = (uint32_t)eax;        /* mov [0x18ca155c],eax */
    goto writeTextureCoords;                                        /* jmp 0x18c26731 */

copy2ReloadSlot:
    eax = (int32_t)S[5];                                   /* mov eax,[esp+0x14] */
    goto setDeviceTexture;                                        /* jmp 0x18c2670c */

flushHardware:
    /* 0x18C26641..0x18C266E7: the hardware path, the origin loop over the pairs from eax to esi, then DrawPrimitive */
    edx = landscape::Sub32(esi, eax);                      /* mov edx,esi; sub edx,eax */
    if ((int32_t)((uint32_t)edx & 0xffffffe0u) <= 0)
        goto batchFlushed;                                    /* test edx,0xffffffe0; jle 0x18c266ec */
    ecx = landscape::SetLow8(ecx, landscape::VerticesNeedOrigin());  /* mov cl,[0x18ca11fc] */
    if (((uint8_t)ecx) == 0)
        goto submitHardware;                                    /* test cl,cl; je 0x18c266b4 */
    if ((uint32_t)eax >= (uint32_t)esi)
        goto submitHardware;                                    /* cmp eax,esi; jae 0x18c266b4 */
addOriginLoop:
    eax = (int32_t)AddViewOriginPair(fpu, (uint32_t)eax);  /* 0x18C2665F..0x18C266A7 */
    esi = (int32_t)landscape::VertexEnd();         /* mov esi,[0x18ca11d8] */
    if ((uint32_t)eax < (uint32_t)esi)
        goto addOriginLoop;                                    /* cmp eax,esi; jb 0x18c2665f */

submitHardware:
    /* 0x18C266B4..0x18C266E7: DrawPrimitive of the batch from [edi] to the vertex end */
    ecx = (int32_t)Rd32((uint32_t)edi);                    /* mov ecx,[edi] */
    eax = (int32_t)Rd32((uint32_t)edi + 0x14u);            /* mov eax,[edi+0x14] */
    esi = landscape::Sub32(esi, ecx);                      /* sub esi,ecx */
    edx = (int32_t)Rd32((uint32_t)eax);                    /* mov edx,[eax] */
    esi = esi >> 5;                                        /* sar esi,5 */
    {
        const uint32_t device = (uint32_t)eax;
        eax = (int32_t)landscape::DrawTriangles(device, (uint32_t)ecx, (uint32_t)esi);
    }
    if (eax == 0)
        goto softwareDrawn;                                    /* test eax,eax; je 0x18c266e8 */
    engine::gfxengine::ReportError((uint32_t)eax, "DrawPrimitive");
    landscape::DrawOk() = 0;                               /* mov byte [0x18c3a504],0 */

softwareDrawn:
    ecx = (int32_t)S[7];                                   /* mov ecx,[esp+0x1c] */

batchFlushed:
    /* 0x18C266EC..0x18C2670B: the vertex end and the slot again; the hardware bit picks the bind of the texture */
    edx = landscape::SetLow8(edx, LandscapeHwByte());   /* mov dl,[0x18c38fcc] */
    esi = (int32_t)Rd32((uint32_t)edi);                    /* mov esi,[edi] */
    eax = (int32_t)S[5];                                   /* mov eax,[esp+0x14] */
    landscape::VertexEnd() = (uint32_t)esi;                /* mov [0x18ca11d8],esi */
    landscape::TextureSlot() = eax;                        /* mov [0x18ca11cc],eax */
    if (!(edx & 1))
        goto bindTexturePage;                                    /* test dl,1; jle 0x18c26616 */

setDeviceTexture:
    /* 0x18C2670C..0x18C26730: the texture wrapper of the slot (device+0x48) is bound: slot 0x44 gives the handle, slot 0x8C
     * of the device sets it (SetTexture(device, 0, handle)) */
    ecx = (int32_t)Rd32((uint32_t)edi + (uint32_t)eax * 4u + 0x48u);  /* mov ecx,[edi+eax*4+0x48] */
    edx = (int32_t)Rd32((uint32_t)edi + 0x14u);            /* mov edx,[edi+0x14] */
    eax = (int32_t)Rd32((uint32_t)ecx);                    /* mov eax,[ecx]: the wrapper's vtable */
    esi = (int32_t)Rd32((uint32_t)edx);                    /* mov esi,[edx]: the device's vtable */
    {
        /* call [eax+0x44]: thiscall, ecx = the wrapper, no arguments; eax = the result */
        const uint32_t wrapper = (uint32_t)ecx;
        const uint32_t slot44 = Rd32(Rd32(wrapper) + 0x44u);
        typedef uint32_t(CC_THISCALL *WrapperGetFn)(void *self);
        eax = (int32_t)reinterpret_cast<WrapperGetFn>(static_cast<uintptr_t>(slot44))(
            reinterpret_cast<void *>(static_cast<uintptr_t>(wrapper)));
    }
    ecx = (int32_t)Rd32((uint32_t)edi + 0x14u);            /* mov ecx,[edi+0x14] */
    {
        /* push eax; push 0; push ecx; call [esi+0x8c]: stdcall, SetTexture(device, 0, handle) */
        typedef void(CC_STDCALL *SetTextureFn)(void *device, uint32_t stage, uint32_t texture);
        const uint32_t slot8c = Rd32((uint32_t)esi + 0x8Cu);
        reinterpret_cast<SetTextureFn>(static_cast<uintptr_t>(slot8c))(
            reinterpret_cast<void *>(static_cast<uintptr_t>((uint32_t)ecx)), 0u, (uint32_t)eax);
    }
    esi = (int32_t)landscape::VertexEnd();         /* mov esi,[0x18ca11d8] */
    ecx = (int32_t)S[7];                                   /* mov ecx,[esp+0x1c] */

writeTextureCoords:
    /* 0x18C26731..0x18C2679C: the first triangle's vertices of the batch (the three of the first texture) */
    edx = (int32_t)Rd32((uint32_t)ecx);                    /* mov edx,[ecx] */
    Wr32((uint32_t)esi + 0x18u, (uint32_t)edx);            /* mov [esi+0x18],edx */
    eax = (int32_t)S[7];                                   /* mov eax,[esp+0x1c] */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Rd32((uint32_t)eax + 4u);               /* mov ecx,[eax+4] */
    Wr32((uint32_t)edx + 0x1Cu, (uint32_t)ecx);            /* mov [edx+0x1c],ecx */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[7];                                   /* mov ecx,[esp+0x1c] */
    eax = landscape::Add32(eax, 0x20);                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */
    edx = (int32_t)Rd32((uint32_t)ecx + 8u);               /* mov edx,[ecx+8] */
    Wr32((uint32_t)eax + 0x18u, (uint32_t)edx);            /* mov [eax+0x18],edx */
    eax = (int32_t)S[7];                                   /* mov eax,[esp+0x1c] */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Rd32((uint32_t)eax + 0xCu);             /* mov ecx,[eax+0xc] */
    Wr32((uint32_t)edx + 0x1Cu, (uint32_t)ecx);            /* mov [edx+0x1c],ecx */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[7];                                   /* mov ecx,[esp+0x1c] */
    eax = landscape::Add32(eax, 0x20);                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */
    edx = (int32_t)Rd32((uint32_t)ecx + 0x10u);            /* mov edx,[ecx+0x10] */
    Wr32((uint32_t)eax + 0x18u, (uint32_t)edx);            /* mov [eax+0x18],edx */
    eax = (int32_t)S[7];                                   /* mov eax,[esp+0x1c] */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    ecx = (int32_t)Rd32((uint32_t)eax + 0x14u);            /* mov ecx,[eax+0x14] */
    Wr32((uint32_t)edx + 0x1Cu, (uint32_t)ecx);            /* mov [edx+0x1c],ecx */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    eax = landscape::Sub32(eax, 0x40);                     /* sub eax,0x40 */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */

storeVertices:
    /* 0x18C267A1..0x18C268AF: entry from the jmps of SelectFirstTexture (0x18C26152, 0x18C261B3) */
    ecx = (int32_t)landscape::VertexEnd();                 /* mov ecx,[0x18ca11d8] */
    eax = (int32_t)S[0x4C / 4];                            /* mov eax,[esp+0x4c] */
    esi = (int32_t)S[0xB4 / 4];                            /* mov esi,[esp+0xb4] */
    edi = (int32_t)S[0x40 / 4];                            /* mov edi,[esp+0x40] */
    Wr32((uint32_t)ecx + 0x10u, (uint32_t)eax);            /* mov [ecx+0x10],eax */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    eax = (int32_t)S[0x54 / 4];                            /* mov eax,[esp+0x54] */
    Wr32((uint32_t)edx + 0x14u, (uint32_t)eax);            /* mov [edx+0x14],eax */
    edx = (int32_t)S[0x60 / 4];                            /* mov edx,[esp+0x60] */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ecx = landscape::Add32(edx, esi);                      /* lea ecx,[edx+esi] */
    ecx = ecx >> 16;                                       /* sar ecx,0x10 */
    S[5] = (uint32_t)ecx;                                  /* mov [esp+0x14],ecx */
    ecx = (int32_t)S[0x3C / 4];                            /* mov ecx,[esp+0x3c] */
    fpu.Push((float)(int32_t)S[5]);                        /* fild dword [esp+0x14] */
    fpu.Push(fpu.St0());                                   /* fld st(0) */
    WrF((uint32_t)eax, fpu.Pop());                         /* fstp dword [eax] */
    eax = ecx;                                             /* mov eax,ecx */
    eax = landscape::Sub32(eax, edi);                      /* sub eax,edi */
    edi = (int32_t)S[0x6C / 4];                            /* mov edi,[esp+0x6c] */
    eax = landscape::Add32(eax, edi);                      /* add eax,edi */
    edi = (int32_t)S[0x78 / 4];                            /* mov edi,[esp+0x78] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[5] = (uint32_t)eax;                                  /* mov [esp+0x14],eax */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    fpu.Push((float)(int32_t)S[5]);                        /* fild dword [esp+0x14] */
    S[5] = FBits(fpu.St0());                               /* fst dword [esp+0x14] */
    WrF((uint32_t)eax + 4u, fpu.Pop());                    /* fstp dword [eax+4] */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    eax = landscape::Add32(eax, 0x20);                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */
    Wr32((uint32_t)eax + 0x10u, (uint32_t)edi);            /* mov [eax+0x10],edi */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    edi = (int32_t)S[0x74 / 4];                            /* mov edi,[esp+0x74] */
    Wr32((uint32_t)eax + 0x14u, (uint32_t)edi);            /* mov [eax+0x14],edi */
    eax = edx;                                             /* mov eax,edx */
    eax = landscape::Sub32(eax, esi);                      /* sub eax,esi */
    edi = (int32_t)S[0x44 / 4];                            /* mov edi,[esp+0x44] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[6] = (uint32_t)eax;                                  /* mov [esp+0x18],eax */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    fpu.Push((float)(int32_t)S[6]);                        /* fild dword [esp+0x18] */
    esi = (int32_t)S[0x6C / 4];                            /* mov esi,[esp+0x6c] */
    edx = edx >> 16;                                       /* sar edx,0x10 */
    WrF((uint32_t)eax, fpu.Pop());                         /* fstp dword [eax] */
    eax = landscape::Sub32(ecx, edi);                      /* mov eax,ecx; sub eax,edi */
    eax = landscape::Add32(eax, esi);                      /* add eax,esi */
    esi = (int32_t)S[0x64 / 4];                            /* mov esi,[esp+0x64] */
    eax = eax >> 16;                                       /* sar eax,0x10 */
    S[6] = (uint32_t)eax;                                  /* mov [esp+0x18],eax */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    fpu.Push((float)(int32_t)S[6]);                        /* fild dword [esp+0x18] */
    S[6] = (uint32_t)edx;                                  /* mov [esp+0x18],edx: an int store */
    WrF((uint32_t)eax + 4u, fpu.Pop());                    /* fstp dword [eax+4] */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    eax = landscape::Add32(eax, 0x20);                     /* add eax,0x20 */
    fpu.Push((float)(int32_t)S[6]);                        /* fild dword [esp+0x18]: the int edx stored above */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */
    Wr32((uint32_t)eax + 0x10u, (uint32_t)ebx);            /* mov [eax+0x10],ebx */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    S[6] = FBits(fpu.St0());                               /* fst dword [esp+0x18] */
    Wr32((uint32_t)eax + 0x14u, (uint32_t)esi);            /* mov [eax+0x14],esi */
    esi = (int32_t)S[0x50 / 4];                            /* mov esi,[esp+0x50] */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    ecx = landscape::Sub32(ecx, esi);                      /* sub ecx,esi */
    ecx = ecx >> 16;                                       /* sar ecx,0x10 */
    WrF((uint32_t)edx, fpu.Pop());                         /* fstp dword [edx] */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    S[10] = (uint32_t)ecx;                                 /* mov [esp+0x28],ecx */
    fpu.Push((float)(int32_t)S[10]);                       /* fild dword [esp+0x28] */
    WrF((uint32_t)eax + 4u, fpu.Pop());                    /* fstp dword [eax+4] */
    /* 0x18C26AA0..: the wrap flag of the texture u (al = UvWrapped) */
    eax = landscape::SetLow8(eax, landscape::UvWrapped());         /* mov al,[0x18ca11f2] */
    if ((eax & 0xff) == 0)
        C1_LEAVE(DeltaBlock::SelectSecondTexture);                              /* test al,al; je 0x18c26aaa (one float is left on the x87 stack) */

    /* 0x18C268B6..0x18C26AA8: the second epilogue, the stores of the frame's other rows (a wrapped u) */
    eax = 0;
    ecx = 0;
    eax = landscape::SetLow8(eax, B[0x4E]);                      /* mov al,[esp+0x4e] */
    ecx = landscape::SetLow8(ecx, B[0x7A]);                      /* mov cl,[esp+0x7a] */
    eax = landscape::Add32(eax, ecx);                      /* add eax,ecx */
    ecx = (int32_t)S[0x4C / 4];                            /* mov ecx,[esp+0x4c] */
    ebx = (int32_t)S[0x78 / 4];                            /* mov ebx,[esp+0x78] */
    esi = (int32_t)landscape::VertexEnd();                 /* mov esi,[0x18ca11d8] */
    edx = Cdq(eax);                                        /* cdq */
    fpu.Push(BitsF(S[6]));                                 /* fld dword [esp+0x18] */
    eax = landscape::Sub32(eax, edx);                      /* sub eax,edx */
    edx = 0;                                               /* xor edx,edx */
    edi = eax;                                             /* mov edi,eax */
    eax = 0;                                               /* xor eax,eax */
    eax = landscape::SetLow8(eax, (uint8_t)(((uint32_t)ecx >> 8) & 0xffu));    /* mov al,ch */
    edx = landscape::SetLow8(edx, (uint8_t)(((uint32_t)ebx >> 8) & 0xffu));    /* mov dl,bh */
    eax = landscape::Add32(eax, edx);                      /* add eax,edx */
    ebx = (int32_t)((uint32_t)ebx & 0xffu);                /* and ebx,0xff */
    edx = Cdq(eax);                                        /* cdq */
    eax = landscape::Sub32(eax, edx);                      /* sub eax,edx */
    esi = landscape::Sub32(esi, 0x40);                     /* sub esi,0x40 */
    edi = edi >> 1;                                        /* sar edi,1 */
    edi = landscape::Shl32(edi, 8);                        /* shl edi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    edi = landscape::Add32(edi, eax);                      /* add edi,eax */
    eax = (int32_t)((uint32_t)ecx & 0xffu);                /* mov eax,ecx; and eax,0xff */
    ecx = 0;                                               /* xor ecx,ecx */
    eax = landscape::Add32(eax, ebx);                      /* add eax,ebx */
    ecx = landscape::SetLow8(ecx, B[0x76]);                      /* mov cl,[esp+0x76] */
    edx = Cdq(eax);                                        /* cdq */
    eax = landscape::Sub32(eax, edx);                      /* sub eax,edx */
    ebx = (int32_t)S[0x54 / 4];                            /* mov ebx,[esp+0x54] */
    edi = landscape::Shl32(edi, 8);                        /* shl edi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    landscape::UvWrapped() = 0;                            /* mov byte [0x18ca11f2],0 */
    landscape::VertexEnd() = (uint32_t)esi;                /* mov [0x18ca11d8],esi */
    ebp = landscape::Add32(edi, eax);                      /* lea ebp,[edi+eax] */
    eax = 0;                                               /* xor eax,eax */
    eax = landscape::SetLow8(eax, B[0x56]);                      /* mov al,[esp+0x56] */
    Wr32((uint32_t)esi + 0x10u, (uint32_t)ebp);            /* mov [esi+0x10],ebp */
    eax = landscape::Add32(eax, ecx);                      /* add eax,ecx */
    ecx = (int32_t)S[0x74 / 4];                            /* mov ecx,[esp+0x74] */
    edx = Cdq(eax);                                        /* cdq */
    eax = landscape::Sub32(eax, edx);                      /* sub eax,edx */
    edx = 0;                                               /* xor edx,edx */
    esi = eax;                                             /* mov esi,eax */
    eax = 0;                                               /* xor eax,eax */
    eax = landscape::SetLow8(eax, (uint8_t)(((uint32_t)ebx >> 8) & 0xffu));    /* mov al,bh */
    edx = landscape::SetLow8(edx, (uint8_t)(((uint32_t)ecx >> 8) & 0xffu));    /* mov dl,ch */
    eax = landscape::Add32(eax, edx);                      /* add eax,edx */
    ecx = (int32_t)((uint32_t)ecx & 0xffu);                /* and ecx,0xff */
    edx = Cdq(eax);                                        /* cdq */
    esi = esi >> 1;                                        /* sar esi,1 */
    eax = landscape::Sub32(eax, edx);                      /* sub eax,edx */
    esi = landscape::Shl32(esi, 8);                        /* shl esi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    esi = landscape::Add32(esi, eax);                      /* add esi,eax */
    eax = (int32_t)((uint32_t)ebx & 0xffu);                /* mov eax,ebx; and eax,0xff */
    eax = landscape::Add32(eax, ecx);                      /* add eax,ecx */
    edx = Cdq(eax);                                        /* cdq */
    eax = landscape::Sub32(eax, edx);                      /* sub eax,edx */
    edx = (int32_t)S[0x40 / 4];                            /* mov edx,[esp+0x40] */
    esi = landscape::Shl32(esi, 8);                        /* shl esi,8 */
    eax = eax >> 1;                                        /* sar eax,1 */
    ebx = landscape::Add32(esi, eax);                      /* lea ebx,[esi+eax] */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    Wr32((uint32_t)eax + 0x14u, (uint32_t)ebx);            /* mov [eax+0x14],ebx */
    eax = (int32_t)S[0x44 / 4];                            /* mov eax,[esp+0x44] */
    ecx = (int32_t)landscape::VertexEnd();                 /* mov ecx,[0x18ca11d8] */
    eax = landscape::Add32(eax, edx);                      /* add eax,edx */
    edx = Cdq(eax);                                        /* cdq */
    WrF((uint32_t)ecx, fpu.Pop());                         /* fstp dword [ecx] */
    ecx = (int32_t)S[0x3C / 4];                            /* mov ecx,[esp+0x3c] */
    eax = landscape::Sub32(eax, edx);                      /* sub eax,edx */
    edx = (int32_t)S[0x6C / 4];                            /* mov edx,[esp+0x6c] */
    eax = eax >> 1;                                        /* sar eax,1 */
    ecx = landscape::Sub32(ecx, eax);                      /* sub ecx,eax */
    ecx = landscape::Add32(ecx, edx);                      /* add ecx,edx */
    ecx = ecx >> 16;                                       /* sar ecx,0x10 */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    S[10] = (uint32_t)ecx;                                 /* mov [esp+0x28],ecx */
    fpu.Push((float)(int32_t)S[10]);                       /* fild dword [esp+0x28] */
    ecx = 8;                                               /* mov ecx,8 */
    fpu.Push(fpu.St0());                                   /* fld st(0) */
    WrF((uint32_t)edx + 4u, fpu.Pop());                    /* fstp dword [edx+4] */
    esi = (int32_t)landscape::VertexEnd();                 /* mov esi,[0x18ca11d8] */
    {
        /* fxch st(1): the two values swap, the float of [esp+0x18] is now on top */
        const float t0 = fpu.St0();
        fpu.St0() = fpu.St1();
        fpu.St1() = t0;
    }
    edi = landscape::Add32(esi, 0x60);                     /* lea edi,[esi+0x60] */
    ecx = 8;                                               /* mov ecx,8 */
    {
        uint32_t rs = (uint32_t)esi, rd = (uint32_t)edi;
        RepMovsd8(rs, rd);                                 /* rep movsd: esi and edi advance by 0x20 */
        esi = (int32_t)rs;
        edi = (int32_t)rd;
    }
    ecx = 0;                                               /* the rep leaves ecx = 0 */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ecx = 8;                                               /* mov ecx,8 */
    esi = landscape::Add32(eax, 0x20);                     /* lea esi,[eax+0x20] */
    edi = landscape::Add32(eax, 0x80);                     /* lea edi,[eax+0x80] */
    {
        uint32_t rs = (uint32_t)esi, rd = (uint32_t)edi;
        RepMovsd8(rs, rd);                                 /* rep movsd */
        esi = (int32_t)rs;
        edi = (int32_t)rd;
    }
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ecx = 8;                                               /* mov ecx,8 */
    esi = landscape::Add32(eax, 0x40);                     /* lea esi,[eax+0x40] */
    edi = landscape::Add32(eax, 0xA0);                     /* lea edi,[eax+0xa0] */
    {
        uint32_t rs = (uint32_t)esi, rd = (uint32_t)edi;
        RepMovsd8(rs, rd);                                 /* rep movsd */
        esi = (int32_t)rs;
        edi = (int32_t)rd;
    }
    ecx = 0;                                               /* ecx = 0 after the rep */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)S[0x4C / 4];                            /* mov ecx,[esp+0x4c] */
    Wr32((uint32_t)eax + 0x10u, (uint32_t)ecx);            /* mov [eax+0x10],ecx */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    eax = (int32_t)S[0x54 / 4];                            /* mov eax,[esp+0x54] */
    Wr32((uint32_t)edx + 0x14u, (uint32_t)eax);            /* mov [edx+0x14],eax */
    ecx = (int32_t)landscape::VertexEnd();                 /* mov ecx,[0x18ca11d8] */
    WrF((uint32_t)ecx, fpu.Pop());                         /* fstp dword [ecx]: the float of the first fxch */
    fpu.Push(BitsF(S[5]));                                 /* fld dword [esp+0x14] */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    WrF((uint32_t)edx + 4u, fpu.Pop());                    /* fstp dword [edx+4] */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    eax = landscape::Add32(eax, 0x20);                     /* add eax,0x20 */
    fpu.Push(BitsF(S[6]));                                 /* fld dword [esp+0x18] */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */
    Wr32((uint32_t)eax + 0x10u, (uint32_t)ebp);            /* mov [eax+0x10],ebp */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ebp = (int32_t)S[0x8C / 4];                            /* mov ebp,[esp+0x8c] */
    Wr32((uint32_t)eax + 0x14u, (uint32_t)ebx);            /* mov [eax+0x14],ebx */
    ecx = (int32_t)landscape::VertexEnd();                 /* mov ecx,[0x18ca11d8] */
    ebx = (int32_t)S[0x70 / 4];                            /* mov ebx,[esp+0x70] */
    WrF((uint32_t)ecx, fpu.Pop());                         /* fstp dword [ecx] */
    edx = (int32_t)landscape::VertexEnd();                 /* mov edx,[0x18ca11d8] */
    WrF((uint32_t)edx + 4u, fpu.Pop());                    /* fstp dword [edx+4] */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)landscape::ColumnBaseBits();         /* mov ecx,[0x18c33970] */
    eax = landscape::Sub32(eax, 0x20);                     /* sub eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */
    Wr32((uint32_t)eax + 0x18u, (uint32_t)ecx);            /* mov [eax+0x18],ecx */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    edx = (int32_t)landscape::ColumnThresholdBits();         /* mov edx,[0x18c33978] */
    eax = landscape::Add32(eax, 0x20);                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */
    Wr32((uint32_t)eax + 0x18u, (uint32_t)edx);            /* mov [eax+0x18],edx */
    eax = (int32_t)landscape::VertexEnd();                 /* mov eax,[0x18ca11d8] */
    ecx = (int32_t)landscape::ColumnThresholdBits();         /* mov ecx,[0x18c33978] */
    eax = landscape::Add32(eax, 0x20);                     /* add eax,0x20 */
    landscape::VertexEnd() = (uint32_t)eax;                /* mov [0x18ca11d8],eax */
    Wr32((uint32_t)eax + 0x18u, (uint32_t)ecx);            /* mov [eax+0x18],ecx */
    esi = (int32_t)landscape::VertexEnd();                 /* mov esi,[0x18ca11d8] */
    edi = (int32_t)S[0x30 / 4];                            /* mov edi,[esp+0x30] */
    ecx = (int32_t)S[0x48 / 4];                            /* mov ecx,[esp+0x48] */
    esi = landscape::Add32(esi, 0x80);                     /* add esi,0x80 */
    landscape::VertexEnd() = (uint32_t)esi;                /* mov [0x18ca11d8],esi */
    /* jmp 0x18c26ac3 */
    C1_LEAVE(DeltaBlock::SecondTextureFromFirstTriangle);
}

} // namespace engine::gfxengine::delta
