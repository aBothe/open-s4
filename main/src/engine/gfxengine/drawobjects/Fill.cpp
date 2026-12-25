/*
 * Fill.cpp - Pieces::Fill, 0x18C13FF5..0x18C15753: the quad-fill groups of DrawObjects. Ends at 0x18C15757 (Finish's row
 * loop, when the row is drawn) or at 0x18C158C6 (Finish's post-pass, when it is not).
 *
 * This is a first, mechanical port: each listing instruction is one statement with its address in a comment, the
 * registers are locals (eax..edi, the pushal / popal block is written to an emulated stack), the flags are a Flags
 * struct set by the same instructions, and the x87 int-to-float stores are inline asm. The three software groups and the
 * three CachedPicture groups are NOT yet merged into one body (see "Open" in the gfxengine README).
 */
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "msvc6.h"
#include "engine/gfxengine/drawobjects/BlitScratch.hpp"
#include "engine/gfxengine/drawobjects/Frame.hpp"
#include "engine/gfxengine/drawobjects/Pieces.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawHardwareCachedPicture.hpp"

__attribute__((used)) engine::gfxengine::drawobjects::BlitScratch S4R_blitScratch = {};

namespace engine::gfxengine::drawobjects {

namespace {

template <typename T> inline T &At(uint32_t address)
{
    return *reinterpret_cast<T *>(static_cast<uintptr_t>(address));
}

/* the x86 flags the listing reads: ZF, SF, CF, OF */
struct Flags {
    bool zf;
    bool sf;
    bool cf;
    bool of;
};

inline uint32_t Mask(int width)
{
    return width == 8 ? 0xFFu : width == 16 ? 0xFFFFu : 0xFFFFFFFFu;
}

inline uint32_t SignBit(int width)
{
    return width == 8 ? 0x80u : width == 16 ? 0x8000u : 0x80000000u;
}

inline void SetResultFlags(Flags &fl, uint32_t result, int width)
{
    fl.zf = result == 0;
    fl.sf = (result & SignBit(width)) != 0;
}

inline uint32_t Sub(Flags &fl, uint32_t a, uint32_t b, int width)
{
    const uint32_t m = Mask(width), s = SignBit(width);
    a &= m;
    b &= m;
    const uint32_t r = (a - b) & m;
    SetResultFlags(fl, r, width);
    fl.cf = a < b;
    fl.of = (((a ^ b) & (a ^ r)) & s) != 0;
    return r;
}

inline uint32_t Add(Flags &fl, uint32_t a, uint32_t b, int width)
{
    const uint32_t m = Mask(width), s = SignBit(width);
    a &= m;
    b &= m;
    const uint32_t r = (a + b) & m;
    SetResultFlags(fl, r, width);
    fl.cf = r < a;
    fl.of = ((~(a ^ b) & (a ^ r)) & s) != 0;
    return r;
}

inline uint32_t Logic(Flags &fl, uint32_t value, int width)
{
    const uint32_t r = value & Mask(width);
    SetResultFlags(fl, r, width);
    fl.cf = false;
    fl.of = false;
    return r;
}

/* inc and dec leave CF alone */
inline uint32_t Inc(Flags &fl, uint32_t a, int width)
{
    const uint32_t m = Mask(width), s = SignBit(width);
    const uint32_t r = (a + 1) & m;
    SetResultFlags(fl, r, width);
    fl.of = r == s;
    return r;
}

inline uint32_t Dec(Flags &fl, uint32_t a, int width)
{
    const uint32_t m = Mask(width), s = SignBit(width);
    const uint32_t r = (a - 1) & m;
    SetResultFlags(fl, r, width);
    fl.of = (a & m) == s;
    return r;
}

inline uint32_t Neg(Flags &fl, uint32_t a, int width)
{
    const uint32_t m = Mask(width), s = SignBit(width);
    const uint32_t r = (0u - a) & m;
    SetResultFlags(fl, r, width);
    fl.cf = (a & m) != 0;
    fl.of = (a & m) == s;
    return r;
}

/* fild dword / fstp dword: the int to float32 conversion, round to nearest as the FPU does it */
inline uint32_t FloatBitsOf(int32_t value)
{
    uint32_t bits = 0;
    __asm__ volatile("fildl %1\n\t"
                     "fstps %0"
                     : "=m"(bits)
                     : "m"(value)
                     : "st");
    return bits;
}

/* call 0x18C0BCB0 (cdecl, 12 dwords on the stack at esp, the first at the lowest address) */
inline uint32_t CallCachedPicture(uint32_t esp)
{
    return engine::gfxengine::objectdraw::ObjectDrawHardwareCachedPicture::Run(
        At<uint32_t>(esp + 0), At<uint32_t>(esp + 4), At<uint32_t>(esp + 8), At<uint32_t>(esp + 12),
        At<uint32_t>(esp + 16), At<uint32_t>(esp + 20), At<uint32_t>(esp + 24), At<uint32_t>(esp + 28),
        At<uint32_t>(esp + 32), At<uint32_t>(esp + 36), At<uint32_t>(esp + 40), At<uint32_t>(esp + 44));
}

} /* namespace */

bool Pieces::Fill(Frame &f)
{
    uint32_t eax = 0, ebx = 0, ecx = 0, edx = 0, esi = 0, edi = 0, ebp = 0;
    alignas(4) uint8_t stackBuf[0x400];
    uint32_t esp = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(stackBuf + sizeof stackBuf));
    Flags fl = {false, false, false, false};
    int32_t fpuValue = 0;

         /* 18c13ff5 mov eax, dword ptr [0x18c74234] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_objectCounts) + 0x4))));
         /* 18c13ffa test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c13ffc je 0x18c147b6 */ if (fl.zf) goto listCStart;
         /* 18c14002 mov cl, byte ptr [0x18c3907a] */ ecx = (ecx & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>(((GFX_ADDR(S4R_viewState) + 0x8A))))) & 0xFFu);
         /* 18c14008 test cl, cl */ (void)Logic(fl, (ecx & 0xFFu) & (ecx & 0xFFu), 8);
         /* 18c1400a je 0x18c1407a */ if (fl.zf) goto listA_softwareStart;
         /* 18c1400c xor edi, edi */ { uint32_t t = Logic(fl, edi ^ edi, 32); edi = t; }
         /* 18c1400e test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c14010 jle 0x18c147b6 */ if ((fl.zf || fl.sf != fl.of)) goto listCStart;
         /* 18c14016 mov esi, 0x18c75464 */ esi = (GFX_ADDR(S4R_objectListA) + 0x4);
        listA_pictureLoop: /* 18c1401b mov ecx, dword ptr [esi + 4] */ ecx = static_cast<uint32_t>(At<uint32_t>((esi + 0x4u)));
         /* 18c1401e push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c14020 fild dword ptr [esi] */ fpuValue = static_cast<int32_t>(static_cast<uint32_t>(At<uint32_t>((esi))));
         /* 18c14022 mov eax, dword ptr [ecx*4 + 0x18c7631c] */ eax = static_cast<uint32_t>(At<uint32_t>((ecx*4u + GFX_ADDR(S4R_accessoryIcons))));
         /* 18c14029 xor ecx, ecx */ { uint32_t t = Logic(fl, ecx ^ ecx, 32); ecx = t; }
         /* 18c1402b push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c1402d push 0xffffff */ esp -= 4u; At<uint32_t>(esp) = 0xffffffu;
         /* 18c14032 mov cx, word ptr [eax] */ ecx = (ecx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((eax)))) & 0xFFFFu);
         /* 18c14035 push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c14037 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14038 add eax, 2 */ { uint32_t t = Add(fl, eax, 0x2u, 32); eax = t; }
         /* 18c1403b xor edx, edx */ { uint32_t t = Logic(fl, edx ^ edx, 32); edx = t; }
         /* 18c1403d fstp dword ptr [esp] */ At<uint32_t>((esp)) = static_cast<uint32_t>(FloatBitsOf(fpuValue));
         /* 18c14040 fild dword ptr [esi - 4] */ fpuValue = static_cast<int32_t>(static_cast<uint32_t>(At<uint32_t>((esi + 0xfffffffcu))));
         /* 18c14043 mov dx, word ptr [eax] */ edx = (edx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((eax)))) & 0xFFFFu);
         /* 18c14046 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14047 add eax, 0xa */ { uint32_t t = Add(fl, eax, 0xau, 32); eax = t; }
         /* 18c1404a fstp dword ptr [esp] */ At<uint32_t>((esp)) = static_cast<uint32_t>(FloatBitsOf(fpuValue));
         /* 18c1404d push edx */ esp -= 4u; At<uint32_t>(esp) = edx;
         /* 18c1404e mov edx, dword ptr [0x18c76758] */ edx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_engineCallbacks) + 0x1C))));
         /* 18c14054 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14055 xor ecx, ecx */ { uint32_t t = Logic(fl, ecx ^ ecx, 32); ecx = t; }
         /* 18c14057 mov cx, word ptr [eax - 2] */ ecx = (ecx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((eax + 0xfffffffeu)))) & 0xFFFFu);
         /* 18c1405b push 0x40 */ esp -= 4u; At<uint32_t>(esp) = 0x40u;
         /* 18c1405d push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c1405e push eax */ esp -= 4u; At<uint32_t>(esp) = eax;
         /* 18c1405f push edx */ esp -= 4u; At<uint32_t>(esp) = edx;
         /* 18c14060 call 0x18c0bcb0 */ { uint8_t r = CallCachedPicture(esp); eax = (eax & 0xFFFFFF00u) | r; }
         /* 18c14065 mov eax, dword ptr [0x18c74234] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_objectCounts) + 0x4))));
         /* 18c1406a add esp, 0x30 */ { uint32_t t = Add(fl, esp, 0x30u, 32); esp = t; }
         /* 18c1406d inc edi */ { uint32_t t = Inc(fl, edi, 32); edi = t; }
         /* 18c1406e add esi, 0xc */ { uint32_t t = Add(fl, esi, 0xcu, 32); esi = t; }
         /* 18c14071 cmp edi, eax */ (void)Sub(fl, edi, eax, 32);
         /* 18c14073 jl 0x18c1401b */ if (fl.sf != fl.of) goto listA_pictureLoop;
         /* 18c14075 jmp 0x18c147b6 */ goto listCStart;
        listA_softwareStart: /* 18c1407a test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c1407c mov dword ptr [ebp - 0x18], 0 */ f.row = static_cast<decltype(f.row)>(0x0u);
         /* 18c14083 jle 0x18c147b6 */ if ((fl.zf || fl.sf != fl.of)) goto listCStart;
         /* 18c14089 mov esi, 0x18c75460 */ esi = GFX_ADDR(S4R_objectListA);
         /* 18c1408e mov dword ptr [ebp - 0x28], esi */ f.rowCellIndex = static_cast<decltype(f.rowCellIndex)>(esi);
         /* 18c14091 jmp 0x18c14096 */ goto listA_entry;
        listA_nextEntry: /* 18c14093 mov esi, dword ptr [ebp - 0x28] */ esi = static_cast<uint32_t>(f.rowCellIndex);
        listA_entry: /* 18c14096 mov eax, dword ptr [esi + 8] */ eax = static_cast<uint32_t>(At<uint32_t>((esi + 0x8u)));
         /* 18c14099 xor ecx, ecx */ { uint32_t t = Logic(fl, ecx ^ ecx, 32); ecx = t; }
         /* 18c1409b mov edi, dword ptr [0x18c76758] */ edi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_engineCallbacks) + 0x1C))));
         /* 18c140a1 xor edx, edx */ { uint32_t t = Logic(fl, edx ^ edx, 32); edx = t; }
         /* 18c140a3 mov eax, dword ptr [eax*4 + 0x18c7631c] */ eax = static_cast<uint32_t>(At<uint32_t>((eax*4u + GFX_ADDR(S4R_accessoryIcons))));
         /* 18c140aa mov cx, word ptr [eax] */ ecx = (ecx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((eax)))) & 0xFFFFu);
         /* 18c140ad mov dx, word ptr [eax + 2] */ edx = (edx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((eax + 0x2u)))) & 0xFFFFu);
         /* 18c140b1 add eax, 2 */ { uint32_t t = Add(fl, eax, 0x2u, 32); eax = t; }
         /* 18c140b4 mov dword ptr [0x18cb7df8], edi */ S4R_blitScratch.palette = static_cast<uint32_t>(edi);
         /* 18c140ba add eax, 0xa */ { uint32_t t = Add(fl, eax, 0xau, 32); eax = t; }
         /* 18c140bd mov dword ptr [0x18cb7e00], ecx */ S4R_blitScratch.cols = static_cast<uint32_t>(ecx);
         /* 18c140c3 mov dword ptr [0x18cb7dfc], eax */ S4R_blitScratch.stream = static_cast<uint32_t>(eax);
         /* 18c140c8 mov eax, dword ptr [0x18c76738] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x1C))));
         /* 18c140cd mov dword ptr [0x18cb7e04], edx */ S4R_blitScratch.rows = static_cast<uint32_t>(edx);
         /* 18c140d3 mov ecx, dword ptr [eax + ecx*4] */ ecx = static_cast<uint32_t>(At<uint32_t>((eax + ecx*4u)));
         /* 18c140d6 mov dword ptr [0x18cb7e08], ecx */ S4R_blitScratch.width = static_cast<uint32_t>(ecx);
         /* 18c140dc mov edx, dword ptr [eax + edx*4] */ edx = static_cast<uint32_t>(At<uint32_t>((eax + edx*4u)));
         /* 18c140df mov dword ptr [0x18cb7e0c], edx */ S4R_blitScratch.height = static_cast<uint32_t>(edx);
         /* 18c140e5 mov edx, dword ptr [esi + 4] */ edx = static_cast<uint32_t>(At<uint32_t>((esi + 0x4u)));
         /* 18c140e8 mov eax, dword ptr [esi] */ eax = static_cast<uint32_t>(At<uint32_t>((esi)));
         /* 18c140ea mov dword ptr [0x18cb7e14], edx */ S4R_blitScratch.y = static_cast<uint32_t>(edx);
         /* 18c140f0 mov edx, dword ptr [0x18c76724] */ edx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x8))));
         /* 18c140f6 mov dword ptr [0x18cb7e20], eax */ S4R_blitScratch.x = static_cast<uint32_t>(eax);
         /* 18c140fb mov dword ptr [0x18cb7e18], edx */ S4R_blitScratch.surfaceMin = static_cast<uint32_t>(edx);
         /* 18c14101 mov edx, dword ptr [0x18c7672c] */ edx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x10))));
         /* 18c14107 mov dword ptr [0x18cb7e1c], edx */ S4R_blitScratch.surfaceMax = static_cast<uint32_t>(edx);
         /* 18c1410d mov edx, dword ptr [0x18c76318] */ edx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x14))));
         /* 18c14113 mov dword ptr [0x18cb7e10], 0 */ S4R_blitScratch.yLimit = static_cast<uint32_t>(0x0u);
         /* 18c1411d mov edx, dword ptr [edx] */ edx = static_cast<uint32_t>(At<uint32_t>((edx)));
         /* 18c1411f test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c14121 mov dword ptr [0x18cb7e24], edx */ S4R_blitScratch.step = static_cast<uint32_t>(edx);
         /* 18c14127 jl 0x18c143e1 */ if (fl.sf != fl.of) goto listA_clippedBlit;
         /* 18c1412d add eax, ecx */ { uint32_t t = Add(fl, eax, ecx, 32); eax = t; }
         /* 18c1412f mov ecx, dword ptr [0x18c38fd8] */ ecx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x10))));
         /* 18c14135 cmp eax, ecx */ (void)Sub(fl, eax, ecx, 32);
         /* 18c14137 jge 0x18c143e1 */ if (fl.sf == fl.of) goto listA_clippedBlit;
         /* 18c1413d pushal */ esp -= 32u; At<uint32_t>(esp + 28u) = eax; At<uint32_t>(esp + 24u) = ecx; At<uint32_t>(esp + 20u) = edx; At<uint32_t>(esp + 16u) = ebx; At<uint32_t>(esp + 12u) = esp + 32u; At<uint32_t>(esp + 8u) = ebp; At<uint32_t>(esp + 4u) = esi; At<uint32_t>(esp) = edi;
         /* 18c1413e mov ebx, dword ptr [0x18cb7e14] */ ebx = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14144 cmp ebx, dword ptr [0x18c38fdc] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x14)))), 32);
         /* 18c1414a jge 0x18c143db */ if (fl.sf == fl.of) goto listA_blitEnd;
         /* 18c14150 add ebx, dword ptr [0x18cb7e0c] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.height), 32); ebx = t; }
         /* 18c14156 jl 0x18c143db */ if (fl.sf != fl.of) goto listA_blitEnd;
         /* 18c1415c mov edi, dword ptr [0x18c76728] */ edi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0xC))));
         /* 18c14162 mov esi, dword ptr [0x18cb7dfc] */ esi = static_cast<uint32_t>(S4R_blitScratch.stream);
         /* 18c14168 mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c1416e xor edx, edx */ { uint32_t t = Logic(fl, edx ^ edx, 32); edx = t; }
         /* 18c14170 mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14175 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c14176 imul eax, dword ptr [0x18c76720] */ { uint32_t t = (eax * static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4))))); eax = t; }
         /* 18c1417d add edi, eax */ { uint32_t t = Add(fl, edi, eax, 32); edi = t; }
         /* 18c1417f add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c14185 add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c1418b mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14191 mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c14197 mov dword ptr [0x18cb7e30], 0 */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(0x0u);
         /* 18c141a1 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c141a3 mov ebx, dword ptr [0x18cb7e00] */ ebx = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c141a9 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c141af mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c141b5 mov dword ptr [0x18cb7e38], ecx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(ecx);
         /* 18c141bb mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c141c1 jmp 0x18c141f7 */ goto listA_nextRow;
        listA_dropRow: /* 18c141c3 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c141c9 cmp ebx, 0 */ (void)Sub(fl, ebx, 0x0u, 32);
         /* 18c141cc jg 0x18c141e5 */ if ((!fl.zf && fl.sf == fl.of)) goto listA_dropByte;
         /* 18c141ce add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c141d4 jmp 0x18c141e5 */ goto listA_dropByte;
        listA_dropRun: /* 18c141d6 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c141d8 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c141d9 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c141db je 0x18c143db */ if (fl.zf) goto listA_blitEnd;
         /* 18c141e1 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c141e3 jle 0x18c141ef */ if ((fl.zf || fl.sf != fl.of)) goto listA_rowDropped;
        listA_dropByte: /* 18c141e5 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c141e7 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c141e8 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c141ea jbe 0x18c141d6 */ if ((fl.cf || fl.zf)) goto listA_dropRun;
         /* 18c141ec dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c141ed jg 0x18c141e5 */ if ((!fl.zf && fl.sf == fl.of)) goto listA_dropByte;
        listA_rowDropped: /* 18c141ef mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c141f5 jmp 0x18c1420b */ goto listA_stepSourceRow;
        listA_nextRow: /* 18c141f7 xor ebx, ebx */ { uint32_t t = Logic(fl, ebx ^ ebx, 32); ebx = t; }
        listA_nextRowKeepColumns: /* 18c141f9 mov edi, dword ptr [0x18cb7e28] */ edi = static_cast<uint32_t>(S4R_blitScratch.rowStart);
         /* 18c141ff mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c14205 mov edx, dword ptr [0x18cb7e38] */ edx = static_cast<uint32_t>(S4R_blitScratch.fractionY);
        listA_stepSourceRow: /* 18c1420b add edx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c14211 jl 0x18c141c3 */ if (fl.sf != fl.of) goto listA_dropRow;
         /* 18c14213 add edi, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); edi = t; }
         /* 18c14219 inc dword ptr [0x18cb7e14] */ { uint32_t t = Inc(fl, static_cast<uint32_t>(S4R_blitScratch.y), 32); S4R_blitScratch.y = static_cast<uint32_t>(t); }
         /* 18c1421f add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c14225 sub edx, 0x10000 */ { uint32_t t = Sub(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c1422b jl 0x18c14259 */ if (fl.sf != fl.of) goto listA_newSourceRow;
         /* 18c1422d sub edx, dword ptr [0x18cb7e24] */ { uint32_t t = Sub(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c14233 mov esi, dword ptr [0x18cb7e2c] */ esi = static_cast<uint32_t>(S4R_blitScratch.rowStream);
         /* 18c14239 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c1423f mov edx, dword ptr [0x18cb7e30] */ edx = static_cast<uint32_t>(S4R_blitScratch.rowRepeat);
         /* 18c14245 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c1424b mov ebx, dword ptr [0x18cb7e34] */ ebx = static_cast<uint32_t>(S4R_blitScratch.rowColumns);
         /* 18c14251 mov ecx, dword ptr [0x18cb7e3c] */ ecx = static_cast<uint32_t>(S4R_blitScratch.fractionX);
         /* 18c14257 jmp 0x18c1429d */ goto listA_rowPositioned;
        listA_newSourceRow: /* 18c14259 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c1425f mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14265 mov eax, dword ptr [0x18cb7e00] */ eax = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c1426a sub eax, ebx */ { uint32_t t = Sub(fl, eax, ebx, 32); eax = t; }
         /* 18c1426c imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c14273 mov edx, ecx */ edx = ecx;
         /* 18c14275 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c1427b add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c1427d shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c14280 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c14283 mov dword ptr [0x18cb7e30], edx */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(edx);
         /* 18c14289 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c1428f mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c14295 mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c1429b xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
        listA_rowPositioned: /* 18c1429d lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c142a0 cmp edi, dword ptr [0x18cb7e18] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMin), 32);
         /* 18c142a6 jl 0x18c14321 */ if (fl.sf != fl.of) goto listA_clipLeftCode;
         /* 18c142a8 cmp edi, dword ptr [0x18cb7e1c] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c142ae jge 0x18c143db */ if (fl.sf == fl.of) goto listA_blitEnd;
        listA_nextCode: /* 18c142b4 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c142b5 jl 0x18c141f7 */ if (fl.sf != fl.of) goto listA_nextRow;
         /* 18c142bb mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c142bd inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c142be cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c142c0 jb 0x18c14331 */ if (fl.cf) goto listA_transparentRun;
         /* 18c142c2 je 0x18c1435e */ if (fl.zf) goto listA_shadowRun;
         /* 18c142c8 add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listA_fillRun: /* 18c142ce jl 0x18c142b4 */ if (fl.sf != fl.of) goto listA_nextCode;
         /* 18c142d0 mov dx, word ptr [ebp + eax*2] */ edx = (edx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((ebp + eax*2u)))) & 0xFFFFu);
         /* 18c142d5 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c142d8 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c142db sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c142e1 jl 0x18c142b4 */ if (fl.sf != fl.of) goto listA_nextCode;
         /* 18c142e3 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c142e6 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c142e9 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c142ef jl 0x18c142b4 */ if (fl.sf != fl.of) goto listA_nextCode;
         /* 18c142f1 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c142f4 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c142f7 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c142fd jl 0x18c142b4 */ if (fl.sf != fl.of) goto listA_nextCode;
         /* 18c142ff mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c14302 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14305 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c1430b jmp 0x18c142ce */ goto listA_fillRun;
        listA_clipLeftRun: /* 18c1430d inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c1430e mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14310 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14311 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c14313 je 0x18c143db */ if (fl.zf) goto listA_blitEnd;
         /* 18c14319 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c1431b jl 0x18c141f9 */ if (fl.sf != fl.of) goto listA_nextRowKeepColumns;
        listA_clipLeftCode: /* 18c14321 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c14322 jl 0x18c141f7 */ if (fl.sf != fl.of) goto listA_nextRow;
         /* 18c14328 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c1432a inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c1432b cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c1432d jbe 0x18c1430d */ if ((fl.cf || fl.zf)) goto listA_clipLeftRun;
         /* 18c1432f jmp 0x18c14321 */ goto listA_clipLeftCode;
        listA_transparentRun: /* 18c14331 inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c14332 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14334 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14335 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14337 jl 0x18c141f9 */ if (fl.sf != fl.of) goto listA_nextRowKeepColumns;
         /* 18c1433d imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c14344 mov edx, ecx */ edx = ecx;
         /* 18c14346 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c1434c add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c1434e shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c14351 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c14354 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c14357 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c14359 jmp 0x18c142b4 */ goto listA_nextCode;
        listA_shadowRun: /* 18c1435e inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c1435f mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14361 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14362 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c14364 je 0x18c143db */ if (fl.zf) goto listA_blitEnd;
         /* 18c14366 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14368 imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c1436f mov edx, ecx */ edx = ecx;
         /* 18c14371 mov ebp, dword ptr [0x18cb7e14] */ ebp = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14377 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c1437d shl ebp, 1 */ { uint32_t t = ebp << 1; ebp = t; }
         /* 18c1437f add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c14381 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c14384 mov eax, edi */ eax = edi;
         /* 18c14386 shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c14389 and ebp, 2 */ { uint32_t t = Logic(fl, ebp & 0x2u, 32); ebp = t; }
         /* 18c1438c and eax, 2 */ { uint32_t t = Logic(fl, eax & 0x2u, 32); eax = t; }
         /* 18c1438f xor ebp, eax */ { uint32_t t = Logic(fl, ebp ^ eax, 32); ebp = t; }
         /* 18c14391 lea ebp, [edi + edx*2] */ ebp = (edi + edx*2u);
         /* 18c14394 je 0x18c1439a */ if (fl.zf) goto listA_shadowQuads;
         /* 18c14396 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c14397 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
        listA_shadowQuads: /* 18c1439a cmp edx, 8 */ (void)Sub(fl, edx, 0x8u, 32);
         /* 18c1439d jl 0x18c143be */ if (fl.sf != fl.of) goto listA_shadowPairs;
         /* 18c1439f mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
         /* 18c143a4 mov word ptr [edi + 4], 0 */ At<uint16_t>((edi + 0x4u)) = static_cast<uint16_t>(0x0u);
         /* 18c143aa mov word ptr [edi + 8], 0 */ At<uint16_t>((edi + 0x8u)) = static_cast<uint16_t>(0x0u);
         /* 18c143b0 mov word ptr [edi + 0xc], 0 */ At<uint16_t>((edi + 0xcu)) = static_cast<uint16_t>(0x0u);
         /* 18c143b6 sub edx, 8 */ { uint32_t t = Sub(fl, edx, 0x8u, 32); edx = t; }
         /* 18c143b9 add edi, 0x10 */ { uint32_t t = Add(fl, edi, 0x10u, 32); edi = t; }
         /* 18c143bc jmp 0x18c1439a */ goto listA_shadowQuads;
        listA_shadowPairs: /* 18c143be dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c143bf jl 0x18c143cc */ if (fl.sf != fl.of) goto listA_shadowDone;
         /* 18c143c1 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
         /* 18c143c6 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c143c7 add edi, 4 */ { uint32_t t = Add(fl, edi, 0x4u, 32); edi = t; }
         /* 18c143ca jmp 0x18c143be */ goto listA_shadowPairs;
        listA_shadowDone: /* 18c143cc mov edi, ebp */ edi = ebp;
         /* 18c143ce xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c143d0 mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c143d6 jmp 0x18c142b4 */ goto listA_nextCode;
        listA_blitEnd: /* 18c143db popal */ edi = At<uint32_t>(esp); esi = At<uint32_t>(esp + 4u); ebp = At<uint32_t>(esp + 8u); ebx = At<uint32_t>(esp + 16u); edx = At<uint32_t>(esp + 20u); ecx = At<uint32_t>(esp + 24u); eax = At<uint32_t>(esp + 28u); esp += 32u;
         /* 18c143dc jmp 0x18c14798 */ goto listA_advanceEntry;
        listA_clippedBlit: /* 18c143e1 pushal */ esp -= 32u; At<uint32_t>(esp + 28u) = eax; At<uint32_t>(esp + 24u) = ecx; At<uint32_t>(esp + 20u) = edx; At<uint32_t>(esp + 16u) = ebx; At<uint32_t>(esp + 12u) = esp + 32u; At<uint32_t>(esp + 8u) = ebp; At<uint32_t>(esp + 4u) = esi; At<uint32_t>(esp) = edi;
         /* 18c143e2 mov ebx, dword ptr [0x18cb7e14] */ ebx = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c143e8 cmp ebx, dword ptr [0x18c38fdc] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x14)))), 32);
         /* 18c143ee jge 0x18c14797 */ if (fl.sf == fl.of) goto listA_clippedBlitEnd;
         /* 18c143f4 add ebx, dword ptr [0x18cb7e0c] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.height), 32); ebx = t; }
         /* 18c143fa jl 0x18c14797 */ if (fl.sf != fl.of) goto listA_clippedBlitEnd;
         /* 18c14400 mov ebx, dword ptr [0x18cb7e20] */ ebx = static_cast<uint32_t>(S4R_blitScratch.x);
         /* 18c14406 cmp ebx, dword ptr [0x18c38fd8] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x10)))), 32);
         /* 18c1440c jge 0x18c14797 */ if (fl.sf == fl.of) goto listA_clippedBlitEnd;
         /* 18c14412 add ebx, dword ptr [0x18cb7e08] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.width), 32); ebx = t; }
         /* 18c14418 jl 0x18c14797 */ if (fl.sf != fl.of) goto listA_clippedBlitEnd;
         /* 18c1441e mov edi, dword ptr [0x18c76728] */ edi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0xC))));
         /* 18c14424 mov esi, dword ptr [0x18cb7dfc] */ esi = static_cast<uint32_t>(S4R_blitScratch.stream);
         /* 18c1442a mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c14430 xor edx, edx */ { uint32_t t = Logic(fl, edx ^ edx, 32); edx = t; }
         /* 18c14432 mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14437 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c14438 imul eax, dword ptr [0x18c76720] */ { uint32_t t = (eax * static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4))))); eax = t; }
         /* 18c1443f add edi, eax */ { uint32_t t = Add(fl, edi, eax, 32); edi = t; }
         /* 18c14441 mov dword ptr [0x18cb7e40], edi */ S4R_blitScratch.lineStart = static_cast<uint32_t>(edi);
         /* 18c14447 add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c1444d add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c14453 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14459 mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c1445f mov dword ptr [0x18cb7e30], 0 */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(0x0u);
         /* 18c14469 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c1446b mov ebx, dword ptr [0x18cb7e00] */ ebx = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c14471 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c14477 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c1447d mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c14483 mov dword ptr [0x18cb7e38], ecx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(ecx);
         /* 18c14489 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c1448f jmp 0x18c144c5 */ goto listA_clippedNextRow;
        listA_clippedDropRow: /* 18c14491 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c14497 cmp ebx, 0 */ (void)Sub(fl, ebx, 0x0u, 32);
         /* 18c1449a jg 0x18c144b3 */ if ((!fl.zf && fl.sf == fl.of)) goto listA_clippedDropByte;
         /* 18c1449c add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c144a2 jmp 0x18c144b3 */ goto listA_clippedDropByte;
        listA_clippedDropRun: /* 18c144a4 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c144a6 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c144a7 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c144a9 je 0x18c14797 */ if (fl.zf) goto listA_clippedBlitEnd;
         /* 18c144af sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c144b1 jle 0x18c144bd */ if ((fl.zf || fl.sf != fl.of)) goto listA_clippedRowDropped;
        listA_clippedDropByte: /* 18c144b3 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c144b5 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c144b6 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c144b8 jbe 0x18c144a4 */ if ((fl.cf || fl.zf)) goto listA_clippedDropRun;
         /* 18c144ba dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c144bb jg 0x18c144b3 */ if ((!fl.zf && fl.sf == fl.of)) goto listA_clippedDropByte;
        listA_clippedRowDropped: /* 18c144bd mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c144c3 jmp 0x18c144d9 */ goto listA_clippedStepSourceRow;
        listA_clippedNextRow: /* 18c144c5 xor ebx, ebx */ { uint32_t t = Logic(fl, ebx ^ ebx, 32); ebx = t; }
        listA_clippedNextRowKeepColumns: /* 18c144c7 mov edi, dword ptr [0x18cb7e28] */ edi = static_cast<uint32_t>(S4R_blitScratch.rowStart);
         /* 18c144cd mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c144d3 mov edx, dword ptr [0x18cb7e38] */ edx = static_cast<uint32_t>(S4R_blitScratch.fractionY);
        listA_clippedStepSourceRow: /* 18c144d9 add edx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c144df jl 0x18c14491 */ if (fl.sf != fl.of) goto listA_clippedDropRow;
         /* 18c144e1 add edi, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); edi = t; }
         /* 18c144e7 mov eax, dword ptr [0x18cb7e40] */ eax = static_cast<uint32_t>(S4R_blitScratch.lineStart);
         /* 18c144ec add eax, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, eax, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); eax = t; }
         /* 18c144f2 mov dword ptr [0x18cb7e40], eax */ S4R_blitScratch.lineStart = static_cast<uint32_t>(eax);
         /* 18c144f7 cmp eax, dword ptr [0x18cb7e18] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.surfaceMin), 32);
         /* 18c144fd jge 0x18c14504 */ if (fl.sf == fl.of) goto listA_clippedLeftSet;
         /* 18c144ff mov eax, dword ptr [0x18cb7e18] */ eax = static_cast<uint32_t>(S4R_blitScratch.surfaceMin);
        listA_clippedLeftSet: /* 18c14504 mov dword ptr [0x18cb7e44], eax */ S4R_blitScratch.clipLeft = static_cast<uint32_t>(eax);
         /* 18c14509 add eax, dword ptr [0x18c76304] */ { uint32_t t = Add(fl, eax, static_cast<uint32_t>(At<uint32_t>((GFX_ADDR(S4R_drawState)))), 32); eax = t; }
         /* 18c1450f cmp eax, dword ptr [0x18cb7e1c] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c14515 jl 0x18c1451c */ if (fl.sf != fl.of) goto listA_clippedRightSet;
         /* 18c14517 mov eax, dword ptr [0x18cb7e1c] */ eax = static_cast<uint32_t>(S4R_blitScratch.surfaceMax);
        listA_clippedRightSet: /* 18c1451c mov dword ptr [0x18cb7e48], eax */ S4R_blitScratch.clipRight = static_cast<uint32_t>(eax);
         /* 18c14521 inc dword ptr [0x18cb7e14] */ { uint32_t t = Inc(fl, static_cast<uint32_t>(S4R_blitScratch.y), 32); S4R_blitScratch.y = static_cast<uint32_t>(t); }
         /* 18c14527 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c14529 add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c1452f sub edx, 0x10000 */ { uint32_t t = Sub(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c14535 jl 0x18c14563 */ if (fl.sf != fl.of) goto listA_clippedNewSourceRow;
         /* 18c14537 sub edx, dword ptr [0x18cb7e24] */ { uint32_t t = Sub(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c1453d mov esi, dword ptr [0x18cb7e2c] */ esi = static_cast<uint32_t>(S4R_blitScratch.rowStream);
         /* 18c14543 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c14549 mov edx, dword ptr [0x18cb7e30] */ edx = static_cast<uint32_t>(S4R_blitScratch.rowRepeat);
         /* 18c1454f mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14555 mov ebx, dword ptr [0x18cb7e34] */ ebx = static_cast<uint32_t>(S4R_blitScratch.rowColumns);
         /* 18c1455b mov ecx, dword ptr [0x18cb7e3c] */ ecx = static_cast<uint32_t>(S4R_blitScratch.fractionX);
         /* 18c14561 jmp 0x18c145a7 */ goto listA_clippedRowPositioned;
        listA_clippedNewSourceRow: /* 18c14563 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c14569 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c1456f mov eax, dword ptr [0x18cb7e00] */ eax = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c14574 sub eax, ebx */ { uint32_t t = Sub(fl, eax, ebx, 32); eax = t; }
         /* 18c14576 imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c1457d mov edx, ecx */ edx = ecx;
         /* 18c1457f add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c14585 add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c14587 shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c1458a add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c1458d mov dword ptr [0x18cb7e30], edx */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(edx);
         /* 18c14593 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c14599 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c1459f mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c145a5 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
        listA_clippedRowPositioned: /* 18c145a7 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c145aa mov edx, dword ptr [0x18cb7e18] */ edx = static_cast<uint32_t>(S4R_blitScratch.surfaceMin);
         /* 18c145b0 add edx, dword ptr [0x18c76304] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(At<uint32_t>((GFX_ADDR(S4R_drawState)))), 32); edx = t; }
         /* 18c145b6 cmp edi, edx */ (void)Sub(fl, edi, edx, 32);
         /* 18c145b8 jl 0x18c14667 */ if (fl.sf != fl.of) goto listA_clippedLeftOfLine;
         /* 18c145be cmp edi, dword ptr [0x18cb7e1c] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c145c4 jge 0x18c14797 */ if (fl.sf == fl.of) goto listA_clippedBlitEnd;
        listA_clippedNextCode: /* 18c145ca dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c145cb jl 0x18c144c5 */ if (fl.sf != fl.of) goto listA_clippedNextRow;
         /* 18c145d1 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c145d3 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c145d4 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c145d6 jb 0x18c146a3 */ if (fl.cf) goto listA_clippedTransparentRun;
         /* 18c145dc je 0x18c146d0 */ if (fl.zf) goto listA_clippedShadowRun;
         /* 18c145e2 add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listA_clippedFillRun: /* 18c145e8 jl 0x18c145ca */ if (fl.sf != fl.of) goto listA_clippedNextCode;
         /* 18c145ea mov dx, word ptr [ebp + eax*2] */ edx = (edx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((ebp + eax*2u)))) & 0xFFFFu);
         /* 18c145ef cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c145f5 jl 0x18c14602 */ if (fl.sf != fl.of) goto listA_clippedPixel1Done;
         /* 18c145f7 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c145fd jge 0x18c14602 */ if (fl.sf == fl.of) goto listA_clippedPixel1Done;
         /* 18c145ff mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listA_clippedPixel1Done: /* 18c14602 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14605 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c1460b jl 0x18c145ca */ if (fl.sf != fl.of) goto listA_clippedNextCode;
         /* 18c1460d cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14613 jl 0x18c14620 */ if (fl.sf != fl.of) goto listA_clippedPixel2Done;
         /* 18c14615 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c1461b jge 0x18c14620 */ if (fl.sf == fl.of) goto listA_clippedPixel2Done;
         /* 18c1461d mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listA_clippedPixel2Done: /* 18c14620 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14623 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14629 jl 0x18c145ca */ if (fl.sf != fl.of) goto listA_clippedNextCode;
         /* 18c1462b cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14631 jl 0x18c1463e */ if (fl.sf != fl.of) goto listA_clippedPixel3Done;
         /* 18c14633 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14639 jge 0x18c1463e */ if (fl.sf == fl.of) goto listA_clippedPixel3Done;
         /* 18c1463b mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listA_clippedPixel3Done: /* 18c1463e add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14641 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14647 jl 0x18c145ca */ if (fl.sf != fl.of) goto listA_clippedNextCode;
         /* 18c14649 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c1464f jl 0x18c1465c */ if (fl.sf != fl.of) goto listA_clippedPixel4Done;
         /* 18c14651 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14657 jge 0x18c1465c */ if (fl.sf == fl.of) goto listA_clippedPixel4Done;
         /* 18c14659 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listA_clippedPixel4Done: /* 18c1465c add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c1465f sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14665 jmp 0x18c145e8 */ goto listA_clippedFillRun;
        listA_clippedLeftOfLine: /* 18c14667 mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c1466c cmp eax, dword ptr [0x18cb7e10] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.yLimit), 32);
         /* 18c14672 mov eax, 0 */ eax = 0x0u;
         /* 18c14677 jg 0x18c145ca */ if ((!fl.zf && fl.sf == fl.of)) goto listA_clippedNextCode;
         /* 18c1467d jmp 0x18c14693 */ goto listA_clippedSkipLeftCode;
        listA_clippedSkipLeftRun: /* 18c1467f inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c14680 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14682 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14683 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c14685 je 0x18c14797 */ if (fl.zf) goto listA_clippedBlitEnd;
         /* 18c1468b sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c1468d jl 0x18c144c7 */ if (fl.sf != fl.of) goto listA_clippedNextRowKeepColumns;
        listA_clippedSkipLeftCode: /* 18c14693 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c14694 jl 0x18c144c5 */ if (fl.sf != fl.of) goto listA_clippedNextRow;
         /* 18c1469a mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c1469c inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c1469d cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c1469f jbe 0x18c1467f */ if ((fl.cf || fl.zf)) goto listA_clippedSkipLeftRun;
         /* 18c146a1 jmp 0x18c14693 */ goto listA_clippedSkipLeftCode;
        listA_clippedTransparentRun: /* 18c146a3 inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c146a4 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c146a6 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c146a7 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c146a9 jl 0x18c144c7 */ if (fl.sf != fl.of) goto listA_clippedNextRowKeepColumns;
         /* 18c146af imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c146b6 mov edx, ecx */ edx = ecx;
         /* 18c146b8 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c146be add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c146c0 shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c146c3 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c146c6 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c146c9 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c146cb jmp 0x18c145ca */ goto listA_clippedNextCode;
        listA_clippedShadowRun: /* 18c146d0 inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c146d1 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c146d3 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c146d4 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c146d6 je 0x18c14797 */ if (fl.zf) goto listA_clippedBlitEnd;
         /* 18c146dc sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c146de mov edx, edi */ edx = edi;
         /* 18c146e0 inc eax */ { uint32_t t = Inc(fl, eax, 32); eax = t; }
         /* 18c146e1 and edx, 2 */ { uint32_t t = Logic(fl, edx & 0x2u, 32); edx = t; }
         /* 18c146e4 jne 0x18c146e7 */ if (!fl.zf) goto listA_clippedShadowPhase;
         /* 18c146e6 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
        listA_clippedShadowPhase: /* 18c146e7 test dword ptr [0x18cb7e14], 1 */ (void)Logic(fl, static_cast<uint32_t>(S4R_blitScratch.y) & 0x1u, 32);
         /* 18c146f1 je 0x18c146f5 */ if (fl.zf) goto listA_clippedShadowNext;
         /* 18c146f3 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
        listA_clippedShadowNext: /* 18c146f5 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c146f6 je 0x18c145ca */ if (fl.zf) goto listA_clippedNextCode;
         /* 18c146fc add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listA_clippedShadowLoop: /* 18c14702 jl 0x18c146f5 */ if (fl.sf != fl.of) goto listA_clippedShadowNext;
         /* 18c14704 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c14706 jl 0x18c1471d */ if (fl.sf != fl.of) goto listA_clippedShadow1Done;
         /* 18c14708 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c1470e jl 0x18c1471d */ if (fl.sf != fl.of) goto listA_clippedShadow1Done;
         /* 18c14710 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14716 jge 0x18c1471d */ if (fl.sf == fl.of) goto listA_clippedShadow1Done;
         /* 18c14718 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listA_clippedShadow1Done: /* 18c1471d add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14720 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14726 jl 0x18c146f5 */ if (fl.sf != fl.of) goto listA_clippedShadowNext;
         /* 18c14728 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c1472a jl 0x18c14741 */ if (fl.sf != fl.of) goto listA_clippedShadow2Done;
         /* 18c1472c cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14732 jl 0x18c14741 */ if (fl.sf != fl.of) goto listA_clippedShadow2Done;
         /* 18c14734 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c1473a jge 0x18c14741 */ if (fl.sf == fl.of) goto listA_clippedShadow2Done;
         /* 18c1473c mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listA_clippedShadow2Done: /* 18c14741 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14744 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c1474a jl 0x18c146f5 */ if (fl.sf != fl.of) goto listA_clippedShadowNext;
         /* 18c1474c neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c1474e jl 0x18c14765 */ if (fl.sf != fl.of) goto listA_clippedShadow3Done;
         /* 18c14750 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14756 jl 0x18c14765 */ if (fl.sf != fl.of) goto listA_clippedShadow3Done;
         /* 18c14758 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c1475e jge 0x18c14765 */ if (fl.sf == fl.of) goto listA_clippedShadow3Done;
         /* 18c14760 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listA_clippedShadow3Done: /* 18c14765 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14768 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c1476e jl 0x18c146f5 */ if (fl.sf != fl.of) goto listA_clippedShadowNext;
         /* 18c14770 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c14772 jl 0x18c14789 */ if (fl.sf != fl.of) goto listA_clippedShadow4Done;
         /* 18c14774 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c1477a jl 0x18c14789 */ if (fl.sf != fl.of) goto listA_clippedShadow4Done;
         /* 18c1477c cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14782 jge 0x18c14789 */ if (fl.sf == fl.of) goto listA_clippedShadow4Done;
         /* 18c14784 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listA_clippedShadow4Done: /* 18c14789 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c1478c sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14792 jmp 0x18c14702 */ goto listA_clippedShadowLoop;
        listA_clippedBlitEnd: /* 18c14797 popal */ edi = At<uint32_t>(esp); esi = At<uint32_t>(esp + 4u); ebp = At<uint32_t>(esp + 8u); ebx = At<uint32_t>(esp + 16u); edx = At<uint32_t>(esp + 20u); ecx = At<uint32_t>(esp + 24u); eax = At<uint32_t>(esp + 28u); esp += 32u;
        listA_advanceEntry: /* 18c14798 mov eax, dword ptr [ebp - 0x18] */ eax = static_cast<uint32_t>(f.row);
         /* 18c1479b mov edx, dword ptr [ebp - 0x28] */ edx = static_cast<uint32_t>(f.rowCellIndex);
         /* 18c1479e mov ecx, dword ptr [0x18c74234] */ ecx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_objectCounts) + 0x4))));
         /* 18c147a4 inc eax */ { uint32_t t = Inc(fl, eax, 32); eax = t; }
         /* 18c147a5 add edx, 0xc */ { uint32_t t = Add(fl, edx, 0xcu, 32); edx = t; }
         /* 18c147a8 cmp eax, ecx */ (void)Sub(fl, eax, ecx, 32);
         /* 18c147aa mov dword ptr [ebp - 0x18], eax */ f.row = static_cast<decltype(f.row)>(eax);
         /* 18c147ad mov dword ptr [ebp - 0x28], edx */ f.rowCellIndex = static_cast<decltype(f.rowCellIndex)>(edx);
         /* 18c147b0 jl 0x18c14093 */ if (fl.sf != fl.of) goto listA_nextEntry;
        listCStart: /* 18c147b6 mov eax, dword ptr [0x18c76308] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x4))));
         /* 18c147bb test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c147bd je 0x18c14f55 */ if (fl.zf) goto listBStart;
         /* 18c147c3 mov cl, byte ptr [0x18c3907a] */ ecx = (ecx & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>(((GFX_ADDR(S4R_viewState) + 0x8A))))) & 0xFFu);
         /* 18c147c9 test cl, cl */ (void)Logic(fl, (ecx & 0xFFu) & (ecx & 0xFFu), 8);
         /* 18c147cb je 0x18c1482d */ if (fl.zf) goto listC_softwareStart;
         /* 18c147cd xor edi, edi */ { uint32_t t = Logic(fl, edi ^ edi, 32); edi = t; }
         /* 18c147cf test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c147d1 jle 0x18c14f55 */ if ((fl.zf || fl.sf != fl.of)) goto listBStart;
         /* 18c147d7 mov esi, 0x18c73a50 */ esi = (GFX_ADDR(S4R_objectListC) + 0x4);
        listC_pictureLoop: /* 18c147dc fild dword ptr [esi] */ fpuValue = static_cast<int32_t>(static_cast<uint32_t>(At<uint32_t>((esi))));
         /* 18c147de push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c147e0 push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c147e2 push 0xffffff */ esp -= 4u; At<uint32_t>(esp) = 0xffffffu;
         /* 18c147e7 push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c147e9 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c147ea mov eax, dword ptr [esi + 0xc] */ eax = static_cast<uint32_t>(At<uint32_t>((esi + 0xcu)));
         /* 18c147ed mov edx, dword ptr [esi + 4] */ edx = static_cast<uint32_t>(At<uint32_t>((esi + 0x4u)));
         /* 18c147f0 add eax, 6 */ { uint32_t t = Add(fl, eax, 0x6u, 32); eax = t; }
         /* 18c147f3 fstp dword ptr [esp] */ At<uint32_t>((esp)) = static_cast<uint32_t>(FloatBitsOf(fpuValue));
         /* 18c147f6 fild dword ptr [esi - 4] */ fpuValue = static_cast<int32_t>(static_cast<uint32_t>(At<uint32_t>((esi + 0xfffffffcu))));
         /* 18c147f9 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c147fa mov ecx, dword ptr [esi + 8] */ ecx = static_cast<uint32_t>(At<uint32_t>((esi + 0x8u)));
         /* 18c147fd fstp dword ptr [esp] */ At<uint32_t>((esp)) = static_cast<uint32_t>(FloatBitsOf(fpuValue));
         /* 18c14800 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14801 xor ecx, ecx */ { uint32_t t = Logic(fl, ecx ^ ecx, 32); ecx = t; }
         /* 18c14803 mov cx, word ptr [eax - 2] */ ecx = (ecx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((eax + 0xfffffffeu)))) & 0xFFFFu);
         /* 18c14807 push edx */ esp -= 4u; At<uint32_t>(esp) = edx;
         /* 18c14808 mov edx, dword ptr [0x18c76758] */ edx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_engineCallbacks) + 0x1C))));
         /* 18c1480e push 0x40 */ esp -= 4u; At<uint32_t>(esp) = 0x40u;
         /* 18c14810 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14811 push eax */ esp -= 4u; At<uint32_t>(esp) = eax;
         /* 18c14812 push edx */ esp -= 4u; At<uint32_t>(esp) = edx;
         /* 18c14813 call 0x18c0bcb0 */ { uint8_t r = CallCachedPicture(esp); eax = (eax & 0xFFFFFF00u) | r; }
         /* 18c14818 mov eax, dword ptr [0x18c76308] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x4))));
         /* 18c1481d add esp, 0x30 */ { uint32_t t = Add(fl, esp, 0x30u, 32); esp = t; }
         /* 18c14820 inc edi */ { uint32_t t = Inc(fl, edi, 32); edi = t; }
         /* 18c14821 add esi, 0x14 */ { uint32_t t = Add(fl, esi, 0x14u, 32); esi = t; }
         /* 18c14824 cmp edi, eax */ (void)Sub(fl, edi, eax, 32);
         /* 18c14826 jl 0x18c147dc */ if (fl.sf != fl.of) goto listC_pictureLoop;
         /* 18c14828 jmp 0x18c14f55 */ goto listBStart;
        listC_softwareStart: /* 18c1482d test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c1482f mov dword ptr [ebp - 0x18], 0 */ f.row = static_cast<decltype(f.row)>(0x0u);
         /* 18c14836 jle 0x18c14f55 */ if ((fl.zf || fl.sf != fl.of)) goto listBStart;
         /* 18c1483c mov eax, 0x18c73a54 */ eax = (GFX_ADDR(S4R_objectListC) + 0x8);
         /* 18c14841 mov dword ptr [ebp - 0x28], eax */ f.rowCellIndex = static_cast<decltype(f.rowCellIndex)>(eax);
         /* 18c14844 jmp 0x18c14849 */ goto listC_entry;
        listC_nextEntry: /* 18c14846 mov eax, dword ptr [ebp - 0x28] */ eax = static_cast<uint32_t>(f.rowCellIndex);
        listC_entry: /* 18c14849 mov esi, dword ptr [0x18c76758] */ esi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_engineCallbacks) + 0x1C))));
         /* 18c1484f mov ecx, dword ptr [eax + 4] */ ecx = static_cast<uint32_t>(At<uint32_t>((eax + 0x4u)));
         /* 18c14852 mov edx, dword ptr [eax] */ edx = static_cast<uint32_t>(At<uint32_t>((eax)));
         /* 18c14854 mov dword ptr [0x18cb7df8], esi */ S4R_blitScratch.palette = static_cast<uint32_t>(esi);
         /* 18c1485a mov esi, dword ptr [eax + 8] */ esi = static_cast<uint32_t>(At<uint32_t>((eax + 0x8u)));
         /* 18c1485d mov dword ptr [0x18cb7e00], edx */ S4R_blitScratch.cols = static_cast<uint32_t>(edx);
         /* 18c14863 add esi, 6 */ { uint32_t t = Add(fl, esi, 0x6u, 32); esi = t; }
         /* 18c14866 mov dword ptr [0x18cb7e04], ecx */ S4R_blitScratch.rows = static_cast<uint32_t>(ecx);
         /* 18c1486c mov dword ptr [0x18cb7dfc], esi */ S4R_blitScratch.stream = static_cast<uint32_t>(esi);
         /* 18c14872 mov esi, dword ptr [0x18c76738] */ esi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x1C))));
         /* 18c14878 mov edx, dword ptr [esi + edx*4] */ edx = static_cast<uint32_t>(At<uint32_t>((esi + edx*4u)));
         /* 18c1487b mov dword ptr [0x18cb7e08], edx */ S4R_blitScratch.width = static_cast<uint32_t>(edx);
         /* 18c14881 mov ecx, dword ptr [esi + ecx*4] */ ecx = static_cast<uint32_t>(At<uint32_t>((esi + ecx*4u)));
         /* 18c14884 mov dword ptr [0x18cb7e0c], ecx */ S4R_blitScratch.height = static_cast<uint32_t>(ecx);
         /* 18c1488a mov ecx, dword ptr [eax - 8] */ ecx = static_cast<uint32_t>(At<uint32_t>((eax + 0xfffffff8u)));
         /* 18c1488d mov eax, dword ptr [eax - 4] */ eax = static_cast<uint32_t>(At<uint32_t>((eax + 0xfffffffcu)));
         /* 18c14890 mov dword ptr [0x18cb7e20], ecx */ S4R_blitScratch.x = static_cast<uint32_t>(ecx);
         /* 18c14896 mov dword ptr [0x18cb7e14], eax */ S4R_blitScratch.y = static_cast<uint32_t>(eax);
         /* 18c1489b mov eax, dword ptr [0x18c76724] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x8))));
         /* 18c148a0 mov dword ptr [0x18cb7e18], eax */ S4R_blitScratch.surfaceMin = static_cast<uint32_t>(eax);
         /* 18c148a5 mov eax, dword ptr [0x18c7672c] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x10))));
         /* 18c148aa mov dword ptr [0x18cb7e1c], eax */ S4R_blitScratch.surfaceMax = static_cast<uint32_t>(eax);
         /* 18c148af mov eax, dword ptr [0x18c76318] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x14))));
         /* 18c148b4 mov dword ptr [0x18cb7e10], 0 */ S4R_blitScratch.yLimit = static_cast<uint32_t>(0x0u);
         /* 18c148be mov eax, dword ptr [eax] */ eax = static_cast<uint32_t>(At<uint32_t>((eax)));
         /* 18c148c0 test ecx, ecx */ (void)Logic(fl, ecx & ecx, 32);
         /* 18c148c2 mov dword ptr [0x18cb7e24], eax */ S4R_blitScratch.step = static_cast<uint32_t>(eax);
         /* 18c148c7 jl 0x18c14b80 */ if (fl.sf != fl.of) goto listC_clippedBlit;
         /* 18c148cd mov eax, dword ptr [0x18c38fd8] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x10))));
         /* 18c148d2 add ecx, edx */ { uint32_t t = Add(fl, ecx, edx, 32); ecx = t; }
         /* 18c148d4 cmp ecx, eax */ (void)Sub(fl, ecx, eax, 32);
         /* 18c148d6 jge 0x18c14b80 */ if (fl.sf == fl.of) goto listC_clippedBlit;
         /* 18c148dc pushal */ esp -= 32u; At<uint32_t>(esp + 28u) = eax; At<uint32_t>(esp + 24u) = ecx; At<uint32_t>(esp + 20u) = edx; At<uint32_t>(esp + 16u) = ebx; At<uint32_t>(esp + 12u) = esp + 32u; At<uint32_t>(esp + 8u) = ebp; At<uint32_t>(esp + 4u) = esi; At<uint32_t>(esp) = edi;
         /* 18c148dd mov ebx, dword ptr [0x18cb7e14] */ ebx = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c148e3 cmp ebx, dword ptr [0x18c38fdc] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x14)))), 32);
         /* 18c148e9 jge 0x18c14b7a */ if (fl.sf == fl.of) goto listC_blitEnd;
         /* 18c148ef add ebx, dword ptr [0x18cb7e0c] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.height), 32); ebx = t; }
         /* 18c148f5 jl 0x18c14b7a */ if (fl.sf != fl.of) goto listC_blitEnd;
         /* 18c148fb mov edi, dword ptr [0x18c76728] */ edi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0xC))));
         /* 18c14901 mov esi, dword ptr [0x18cb7dfc] */ esi = static_cast<uint32_t>(S4R_blitScratch.stream);
         /* 18c14907 mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c1490d xor edx, edx */ { uint32_t t = Logic(fl, edx ^ edx, 32); edx = t; }
         /* 18c1490f mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14914 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c14915 imul eax, dword ptr [0x18c76720] */ { uint32_t t = (eax * static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4))))); eax = t; }
         /* 18c1491c add edi, eax */ { uint32_t t = Add(fl, edi, eax, 32); edi = t; }
         /* 18c1491e add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c14924 add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c1492a mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14930 mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c14936 mov dword ptr [0x18cb7e30], 0 */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(0x0u);
         /* 18c14940 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c14942 mov ebx, dword ptr [0x18cb7e00] */ ebx = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c14948 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c1494e mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c14954 mov dword ptr [0x18cb7e38], ecx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(ecx);
         /* 18c1495a mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c14960 jmp 0x18c14996 */ goto listC_nextRow;
        listC_dropRow: /* 18c14962 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c14968 cmp ebx, 0 */ (void)Sub(fl, ebx, 0x0u, 32);
         /* 18c1496b jg 0x18c14984 */ if ((!fl.zf && fl.sf == fl.of)) goto listC_dropByte;
         /* 18c1496d add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c14973 jmp 0x18c14984 */ goto listC_dropByte;
        listC_dropRun: /* 18c14975 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14977 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14978 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c1497a je 0x18c14b7a */ if (fl.zf) goto listC_blitEnd;
         /* 18c14980 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14982 jle 0x18c1498e */ if ((fl.zf || fl.sf != fl.of)) goto listC_rowDropped;
        listC_dropByte: /* 18c14984 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14986 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14987 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c14989 jbe 0x18c14975 */ if ((fl.cf || fl.zf)) goto listC_dropRun;
         /* 18c1498b dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c1498c jg 0x18c14984 */ if ((!fl.zf && fl.sf == fl.of)) goto listC_dropByte;
        listC_rowDropped: /* 18c1498e mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c14994 jmp 0x18c149aa */ goto listC_stepSourceRow;
        listC_nextRow: /* 18c14996 xor ebx, ebx */ { uint32_t t = Logic(fl, ebx ^ ebx, 32); ebx = t; }
        listC_nextRowKeepColumns: /* 18c14998 mov edi, dword ptr [0x18cb7e28] */ edi = static_cast<uint32_t>(S4R_blitScratch.rowStart);
         /* 18c1499e mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c149a4 mov edx, dword ptr [0x18cb7e38] */ edx = static_cast<uint32_t>(S4R_blitScratch.fractionY);
        listC_stepSourceRow: /* 18c149aa add edx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c149b0 jl 0x18c14962 */ if (fl.sf != fl.of) goto listC_dropRow;
         /* 18c149b2 add edi, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); edi = t; }
         /* 18c149b8 inc dword ptr [0x18cb7e14] */ { uint32_t t = Inc(fl, static_cast<uint32_t>(S4R_blitScratch.y), 32); S4R_blitScratch.y = static_cast<uint32_t>(t); }
         /* 18c149be add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c149c4 sub edx, 0x10000 */ { uint32_t t = Sub(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c149ca jl 0x18c149f8 */ if (fl.sf != fl.of) goto listC_newSourceRow;
         /* 18c149cc sub edx, dword ptr [0x18cb7e24] */ { uint32_t t = Sub(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c149d2 mov esi, dword ptr [0x18cb7e2c] */ esi = static_cast<uint32_t>(S4R_blitScratch.rowStream);
         /* 18c149d8 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c149de mov edx, dword ptr [0x18cb7e30] */ edx = static_cast<uint32_t>(S4R_blitScratch.rowRepeat);
         /* 18c149e4 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c149ea mov ebx, dword ptr [0x18cb7e34] */ ebx = static_cast<uint32_t>(S4R_blitScratch.rowColumns);
         /* 18c149f0 mov ecx, dword ptr [0x18cb7e3c] */ ecx = static_cast<uint32_t>(S4R_blitScratch.fractionX);
         /* 18c149f6 jmp 0x18c14a3c */ goto listC_rowPositioned;
        listC_newSourceRow: /* 18c149f8 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c149fe mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14a04 mov eax, dword ptr [0x18cb7e00] */ eax = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c14a09 sub eax, ebx */ { uint32_t t = Sub(fl, eax, ebx, 32); eax = t; }
         /* 18c14a0b imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c14a12 mov edx, ecx */ edx = ecx;
         /* 18c14a14 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c14a1a add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c14a1c shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c14a1f add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c14a22 mov dword ptr [0x18cb7e30], edx */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(edx);
         /* 18c14a28 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c14a2e mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c14a34 mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c14a3a xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
        listC_rowPositioned: /* 18c14a3c lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c14a3f cmp edi, dword ptr [0x18cb7e18] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMin), 32);
         /* 18c14a45 jl 0x18c14ac0 */ if (fl.sf != fl.of) goto listC_clipLeftCode;
         /* 18c14a47 cmp edi, dword ptr [0x18cb7e1c] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c14a4d jge 0x18c14b7a */ if (fl.sf == fl.of) goto listC_blitEnd;
        listC_nextCode: /* 18c14a53 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c14a54 jl 0x18c14996 */ if (fl.sf != fl.of) goto listC_nextRow;
         /* 18c14a5a mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14a5c inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14a5d cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c14a5f jb 0x18c14ad0 */ if (fl.cf) goto listC_transparentRun;
         /* 18c14a61 je 0x18c14afd */ if (fl.zf) goto listC_shadowRun;
         /* 18c14a67 add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listC_fillRun: /* 18c14a6d jl 0x18c14a53 */ if (fl.sf != fl.of) goto listC_nextCode;
         /* 18c14a6f mov dx, word ptr [ebp + eax*2] */ edx = (edx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((ebp + eax*2u)))) & 0xFFFFu);
         /* 18c14a74 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c14a77 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14a7a sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14a80 jl 0x18c14a53 */ if (fl.sf != fl.of) goto listC_nextCode;
         /* 18c14a82 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c14a85 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14a88 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14a8e jl 0x18c14a53 */ if (fl.sf != fl.of) goto listC_nextCode;
         /* 18c14a90 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c14a93 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14a96 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14a9c jl 0x18c14a53 */ if (fl.sf != fl.of) goto listC_nextCode;
         /* 18c14a9e mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c14aa1 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14aa4 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14aaa jmp 0x18c14a6d */ goto listC_fillRun;
        listC_clipLeftRun: /* 18c14aac inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c14aad mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14aaf inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14ab0 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c14ab2 je 0x18c14b7a */ if (fl.zf) goto listC_blitEnd;
         /* 18c14ab8 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14aba jl 0x18c14998 */ if (fl.sf != fl.of) goto listC_nextRowKeepColumns;
        listC_clipLeftCode: /* 18c14ac0 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c14ac1 jl 0x18c14996 */ if (fl.sf != fl.of) goto listC_nextRow;
         /* 18c14ac7 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14ac9 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14aca cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c14acc jbe 0x18c14aac */ if ((fl.cf || fl.zf)) goto listC_clipLeftRun;
         /* 18c14ace jmp 0x18c14ac0 */ goto listC_clipLeftCode;
        listC_transparentRun: /* 18c14ad0 inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c14ad1 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14ad3 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14ad4 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14ad6 jl 0x18c14998 */ if (fl.sf != fl.of) goto listC_nextRowKeepColumns;
         /* 18c14adc imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c14ae3 mov edx, ecx */ edx = ecx;
         /* 18c14ae5 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c14aeb add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c14aed shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c14af0 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c14af3 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c14af6 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c14af8 jmp 0x18c14a53 */ goto listC_nextCode;
        listC_shadowRun: /* 18c14afd inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c14afe mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14b00 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14b01 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c14b03 je 0x18c14b7a */ if (fl.zf) goto listC_blitEnd;
         /* 18c14b05 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14b07 imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c14b0e mov edx, ecx */ edx = ecx;
         /* 18c14b10 mov ebp, dword ptr [0x18cb7e14] */ ebp = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14b16 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c14b1c shl ebp, 1 */ { uint32_t t = ebp << 1; ebp = t; }
         /* 18c14b1e add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c14b20 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c14b23 mov eax, edi */ eax = edi;
         /* 18c14b25 shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c14b28 and ebp, 2 */ { uint32_t t = Logic(fl, ebp & 0x2u, 32); ebp = t; }
         /* 18c14b2b and eax, 2 */ { uint32_t t = Logic(fl, eax & 0x2u, 32); eax = t; }
         /* 18c14b2e xor ebp, eax */ { uint32_t t = Logic(fl, ebp ^ eax, 32); ebp = t; }
         /* 18c14b30 lea ebp, [edi + edx*2] */ ebp = (edi + edx*2u);
         /* 18c14b33 je 0x18c14b39 */ if (fl.zf) goto listC_shadowQuads;
         /* 18c14b35 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c14b36 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
        listC_shadowQuads: /* 18c14b39 cmp edx, 8 */ (void)Sub(fl, edx, 0x8u, 32);
         /* 18c14b3c jl 0x18c14b5d */ if (fl.sf != fl.of) goto listC_shadowPairs;
         /* 18c14b3e mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
         /* 18c14b43 mov word ptr [edi + 4], 0 */ At<uint16_t>((edi + 0x4u)) = static_cast<uint16_t>(0x0u);
         /* 18c14b49 mov word ptr [edi + 8], 0 */ At<uint16_t>((edi + 0x8u)) = static_cast<uint16_t>(0x0u);
         /* 18c14b4f mov word ptr [edi + 0xc], 0 */ At<uint16_t>((edi + 0xcu)) = static_cast<uint16_t>(0x0u);
         /* 18c14b55 sub edx, 8 */ { uint32_t t = Sub(fl, edx, 0x8u, 32); edx = t; }
         /* 18c14b58 add edi, 0x10 */ { uint32_t t = Add(fl, edi, 0x10u, 32); edi = t; }
         /* 18c14b5b jmp 0x18c14b39 */ goto listC_shadowQuads;
        listC_shadowPairs: /* 18c14b5d dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c14b5e jl 0x18c14b6b */ if (fl.sf != fl.of) goto listC_shadowDone;
         /* 18c14b60 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
         /* 18c14b65 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c14b66 add edi, 4 */ { uint32_t t = Add(fl, edi, 0x4u, 32); edi = t; }
         /* 18c14b69 jmp 0x18c14b5d */ goto listC_shadowPairs;
        listC_shadowDone: /* 18c14b6b mov edi, ebp */ edi = ebp;
         /* 18c14b6d xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c14b6f mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c14b75 jmp 0x18c14a53 */ goto listC_nextCode;
        listC_blitEnd: /* 18c14b7a popal */ edi = At<uint32_t>(esp); esi = At<uint32_t>(esp + 4u); ebp = At<uint32_t>(esp + 8u); ebx = At<uint32_t>(esp + 16u); edx = At<uint32_t>(esp + 20u); ecx = At<uint32_t>(esp + 24u); eax = At<uint32_t>(esp + 28u); esp += 32u;
         /* 18c14b7b jmp 0x18c14f37 */ goto listC_advanceEntry;
        listC_clippedBlit: /* 18c14b80 pushal */ esp -= 32u; At<uint32_t>(esp + 28u) = eax; At<uint32_t>(esp + 24u) = ecx; At<uint32_t>(esp + 20u) = edx; At<uint32_t>(esp + 16u) = ebx; At<uint32_t>(esp + 12u) = esp + 32u; At<uint32_t>(esp + 8u) = ebp; At<uint32_t>(esp + 4u) = esi; At<uint32_t>(esp) = edi;
         /* 18c14b81 mov ebx, dword ptr [0x18cb7e14] */ ebx = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14b87 cmp ebx, dword ptr [0x18c38fdc] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x14)))), 32);
         /* 18c14b8d jge 0x18c14f36 */ if (fl.sf == fl.of) goto listC_clippedBlitEnd;
         /* 18c14b93 add ebx, dword ptr [0x18cb7e0c] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.height), 32); ebx = t; }
         /* 18c14b99 jl 0x18c14f36 */ if (fl.sf != fl.of) goto listC_clippedBlitEnd;
         /* 18c14b9f mov ebx, dword ptr [0x18cb7e20] */ ebx = static_cast<uint32_t>(S4R_blitScratch.x);
         /* 18c14ba5 cmp ebx, dword ptr [0x18c38fd8] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x10)))), 32);
         /* 18c14bab jge 0x18c14f36 */ if (fl.sf == fl.of) goto listC_clippedBlitEnd;
         /* 18c14bb1 add ebx, dword ptr [0x18cb7e08] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.width), 32); ebx = t; }
         /* 18c14bb7 jl 0x18c14f36 */ if (fl.sf != fl.of) goto listC_clippedBlitEnd;
         /* 18c14bbd mov edi, dword ptr [0x18c76728] */ edi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0xC))));
         /* 18c14bc3 mov esi, dword ptr [0x18cb7dfc] */ esi = static_cast<uint32_t>(S4R_blitScratch.stream);
         /* 18c14bc9 mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c14bcf xor edx, edx */ { uint32_t t = Logic(fl, edx ^ edx, 32); edx = t; }
         /* 18c14bd1 mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14bd6 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c14bd7 imul eax, dword ptr [0x18c76720] */ { uint32_t t = (eax * static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4))))); eax = t; }
         /* 18c14bde add edi, eax */ { uint32_t t = Add(fl, edi, eax, 32); edi = t; }
         /* 18c14be0 mov dword ptr [0x18cb7e40], edi */ S4R_blitScratch.lineStart = static_cast<uint32_t>(edi);
         /* 18c14be6 add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c14bec add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c14bf2 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14bf8 mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c14bfe mov dword ptr [0x18cb7e30], 0 */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(0x0u);
         /* 18c14c08 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c14c0a mov ebx, dword ptr [0x18cb7e00] */ ebx = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c14c10 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c14c16 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c14c1c mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c14c22 mov dword ptr [0x18cb7e38], ecx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(ecx);
         /* 18c14c28 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c14c2e jmp 0x18c14c64 */ goto listC_clippedNextRow;
        listC_clippedDropRow: /* 18c14c30 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c14c36 cmp ebx, 0 */ (void)Sub(fl, ebx, 0x0u, 32);
         /* 18c14c39 jg 0x18c14c52 */ if ((!fl.zf && fl.sf == fl.of)) goto listC_clippedDropByte;
         /* 18c14c3b add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c14c41 jmp 0x18c14c52 */ goto listC_clippedDropByte;
        listC_clippedDropRun: /* 18c14c43 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14c45 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14c46 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c14c48 je 0x18c14f36 */ if (fl.zf) goto listC_clippedBlitEnd;
         /* 18c14c4e sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14c50 jle 0x18c14c5c */ if ((fl.zf || fl.sf != fl.of)) goto listC_clippedRowDropped;
        listC_clippedDropByte: /* 18c14c52 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14c54 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14c55 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c14c57 jbe 0x18c14c43 */ if ((fl.cf || fl.zf)) goto listC_clippedDropRun;
         /* 18c14c59 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c14c5a jg 0x18c14c52 */ if ((!fl.zf && fl.sf == fl.of)) goto listC_clippedDropByte;
        listC_clippedRowDropped: /* 18c14c5c mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c14c62 jmp 0x18c14c78 */ goto listC_clippedStepSourceRow;
        listC_clippedNextRow: /* 18c14c64 xor ebx, ebx */ { uint32_t t = Logic(fl, ebx ^ ebx, 32); ebx = t; }
        listC_clippedNextRowKeepColumns: /* 18c14c66 mov edi, dword ptr [0x18cb7e28] */ edi = static_cast<uint32_t>(S4R_blitScratch.rowStart);
         /* 18c14c6c mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c14c72 mov edx, dword ptr [0x18cb7e38] */ edx = static_cast<uint32_t>(S4R_blitScratch.fractionY);
        listC_clippedStepSourceRow: /* 18c14c78 add edx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c14c7e jl 0x18c14c30 */ if (fl.sf != fl.of) goto listC_clippedDropRow;
         /* 18c14c80 add edi, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); edi = t; }
         /* 18c14c86 mov eax, dword ptr [0x18cb7e40] */ eax = static_cast<uint32_t>(S4R_blitScratch.lineStart);
         /* 18c14c8b add eax, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, eax, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); eax = t; }
         /* 18c14c91 mov dword ptr [0x18cb7e40], eax */ S4R_blitScratch.lineStart = static_cast<uint32_t>(eax);
         /* 18c14c96 cmp eax, dword ptr [0x18cb7e18] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.surfaceMin), 32);
         /* 18c14c9c jge 0x18c14ca3 */ if (fl.sf == fl.of) goto listC_clippedLeftSet;
         /* 18c14c9e mov eax, dword ptr [0x18cb7e18] */ eax = static_cast<uint32_t>(S4R_blitScratch.surfaceMin);
        listC_clippedLeftSet: /* 18c14ca3 mov dword ptr [0x18cb7e44], eax */ S4R_blitScratch.clipLeft = static_cast<uint32_t>(eax);
         /* 18c14ca8 add eax, dword ptr [0x18c76304] */ { uint32_t t = Add(fl, eax, static_cast<uint32_t>(At<uint32_t>((GFX_ADDR(S4R_drawState)))), 32); eax = t; }
         /* 18c14cae cmp eax, dword ptr [0x18cb7e1c] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c14cb4 jl 0x18c14cbb */ if (fl.sf != fl.of) goto listC_clippedRightSet;
         /* 18c14cb6 mov eax, dword ptr [0x18cb7e1c] */ eax = static_cast<uint32_t>(S4R_blitScratch.surfaceMax);
        listC_clippedRightSet: /* 18c14cbb mov dword ptr [0x18cb7e48], eax */ S4R_blitScratch.clipRight = static_cast<uint32_t>(eax);
         /* 18c14cc0 inc dword ptr [0x18cb7e14] */ { uint32_t t = Inc(fl, static_cast<uint32_t>(S4R_blitScratch.y), 32); S4R_blitScratch.y = static_cast<uint32_t>(t); }
         /* 18c14cc6 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c14cc8 add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c14cce sub edx, 0x10000 */ { uint32_t t = Sub(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c14cd4 jl 0x18c14d02 */ if (fl.sf != fl.of) goto listC_clippedNewSourceRow;
         /* 18c14cd6 sub edx, dword ptr [0x18cb7e24] */ { uint32_t t = Sub(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c14cdc mov esi, dword ptr [0x18cb7e2c] */ esi = static_cast<uint32_t>(S4R_blitScratch.rowStream);
         /* 18c14ce2 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c14ce8 mov edx, dword ptr [0x18cb7e30] */ edx = static_cast<uint32_t>(S4R_blitScratch.rowRepeat);
         /* 18c14cee mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14cf4 mov ebx, dword ptr [0x18cb7e34] */ ebx = static_cast<uint32_t>(S4R_blitScratch.rowColumns);
         /* 18c14cfa mov ecx, dword ptr [0x18cb7e3c] */ ecx = static_cast<uint32_t>(S4R_blitScratch.fractionX);
         /* 18c14d00 jmp 0x18c14d46 */ goto listC_clippedRowPositioned;
        listC_clippedNewSourceRow: /* 18c14d02 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c14d08 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c14d0e mov eax, dword ptr [0x18cb7e00] */ eax = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c14d13 sub eax, ebx */ { uint32_t t = Sub(fl, eax, ebx, 32); eax = t; }
         /* 18c14d15 imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c14d1c mov edx, ecx */ edx = ecx;
         /* 18c14d1e add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c14d24 add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c14d26 shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c14d29 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c14d2c mov dword ptr [0x18cb7e30], edx */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(edx);
         /* 18c14d32 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c14d38 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c14d3e mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c14d44 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
        listC_clippedRowPositioned: /* 18c14d46 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c14d49 mov edx, dword ptr [0x18cb7e18] */ edx = static_cast<uint32_t>(S4R_blitScratch.surfaceMin);
         /* 18c14d4f add edx, dword ptr [0x18c76304] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(At<uint32_t>((GFX_ADDR(S4R_drawState)))), 32); edx = t; }
         /* 18c14d55 cmp edi, edx */ (void)Sub(fl, edi, edx, 32);
         /* 18c14d57 jl 0x18c14e06 */ if (fl.sf != fl.of) goto listC_clippedLeftOfLine;
         /* 18c14d5d cmp edi, dword ptr [0x18cb7e1c] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c14d63 jge 0x18c14f36 */ if (fl.sf == fl.of) goto listC_clippedBlitEnd;
        listC_clippedNextCode: /* 18c14d69 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c14d6a jl 0x18c14c64 */ if (fl.sf != fl.of) goto listC_clippedNextRow;
         /* 18c14d70 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14d72 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14d73 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c14d75 jb 0x18c14e42 */ if (fl.cf) goto listC_clippedTransparentRun;
         /* 18c14d7b je 0x18c14e6f */ if (fl.zf) goto listC_clippedShadowRun;
         /* 18c14d81 add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listC_clippedFillRun: /* 18c14d87 jl 0x18c14d69 */ if (fl.sf != fl.of) goto listC_clippedNextCode;
         /* 18c14d89 mov dx, word ptr [ebp + eax*2] */ edx = (edx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((ebp + eax*2u)))) & 0xFFFFu);
         /* 18c14d8e cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14d94 jl 0x18c14da1 */ if (fl.sf != fl.of) goto listC_clippedPixel1Done;
         /* 18c14d96 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14d9c jge 0x18c14da1 */ if (fl.sf == fl.of) goto listC_clippedPixel1Done;
         /* 18c14d9e mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listC_clippedPixel1Done: /* 18c14da1 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14da4 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14daa jl 0x18c14d69 */ if (fl.sf != fl.of) goto listC_clippedNextCode;
         /* 18c14dac cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14db2 jl 0x18c14dbf */ if (fl.sf != fl.of) goto listC_clippedPixel2Done;
         /* 18c14db4 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14dba jge 0x18c14dbf */ if (fl.sf == fl.of) goto listC_clippedPixel2Done;
         /* 18c14dbc mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listC_clippedPixel2Done: /* 18c14dbf add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14dc2 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14dc8 jl 0x18c14d69 */ if (fl.sf != fl.of) goto listC_clippedNextCode;
         /* 18c14dca cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14dd0 jl 0x18c14ddd */ if (fl.sf != fl.of) goto listC_clippedPixel3Done;
         /* 18c14dd2 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14dd8 jge 0x18c14ddd */ if (fl.sf == fl.of) goto listC_clippedPixel3Done;
         /* 18c14dda mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listC_clippedPixel3Done: /* 18c14ddd add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14de0 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14de6 jl 0x18c14d69 */ if (fl.sf != fl.of) goto listC_clippedNextCode;
         /* 18c14de8 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14dee jl 0x18c14dfb */ if (fl.sf != fl.of) goto listC_clippedPixel4Done;
         /* 18c14df0 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14df6 jge 0x18c14dfb */ if (fl.sf == fl.of) goto listC_clippedPixel4Done;
         /* 18c14df8 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listC_clippedPixel4Done: /* 18c14dfb add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14dfe sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14e04 jmp 0x18c14d87 */ goto listC_clippedFillRun;
        listC_clippedLeftOfLine: /* 18c14e06 mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c14e0b cmp eax, dword ptr [0x18cb7e10] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.yLimit), 32);
         /* 18c14e11 mov eax, 0 */ eax = 0x0u;
         /* 18c14e16 jg 0x18c14d69 */ if ((!fl.zf && fl.sf == fl.of)) goto listC_clippedNextCode;
         /* 18c14e1c jmp 0x18c14e32 */ goto listC_clippedSkipLeftCode;
        listC_clippedSkipLeftRun: /* 18c14e1e inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c14e1f mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14e21 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14e22 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c14e24 je 0x18c14f36 */ if (fl.zf) goto listC_clippedBlitEnd;
         /* 18c14e2a sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14e2c jl 0x18c14c66 */ if (fl.sf != fl.of) goto listC_clippedNextRowKeepColumns;
        listC_clippedSkipLeftCode: /* 18c14e32 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c14e33 jl 0x18c14c64 */ if (fl.sf != fl.of) goto listC_clippedNextRow;
         /* 18c14e39 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14e3b inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14e3c cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c14e3e jbe 0x18c14e1e */ if ((fl.cf || fl.zf)) goto listC_clippedSkipLeftRun;
         /* 18c14e40 jmp 0x18c14e32 */ goto listC_clippedSkipLeftCode;
        listC_clippedTransparentRun: /* 18c14e42 inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c14e43 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14e45 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14e46 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14e48 jl 0x18c14c66 */ if (fl.sf != fl.of) goto listC_clippedNextRowKeepColumns;
         /* 18c14e4e imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c14e55 mov edx, ecx */ edx = ecx;
         /* 18c14e57 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c14e5d add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c14e5f shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c14e62 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c14e65 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c14e68 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c14e6a jmp 0x18c14d69 */ goto listC_clippedNextCode;
        listC_clippedShadowRun: /* 18c14e6f inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c14e70 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c14e72 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c14e73 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c14e75 je 0x18c14f36 */ if (fl.zf) goto listC_clippedBlitEnd;
         /* 18c14e7b sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c14e7d mov edx, edi */ edx = edi;
         /* 18c14e7f inc eax */ { uint32_t t = Inc(fl, eax, 32); eax = t; }
         /* 18c14e80 and edx, 2 */ { uint32_t t = Logic(fl, edx & 0x2u, 32); edx = t; }
         /* 18c14e83 jne 0x18c14e86 */ if (!fl.zf) goto listC_clippedShadowPhase;
         /* 18c14e85 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
        listC_clippedShadowPhase: /* 18c14e86 test dword ptr [0x18cb7e14], 1 */ (void)Logic(fl, static_cast<uint32_t>(S4R_blitScratch.y) & 0x1u, 32);
         /* 18c14e90 je 0x18c14e94 */ if (fl.zf) goto listC_clippedShadowNext;
         /* 18c14e92 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
        listC_clippedShadowNext: /* 18c14e94 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c14e95 je 0x18c14d69 */ if (fl.zf) goto listC_clippedNextCode;
         /* 18c14e9b add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listC_clippedShadowLoop: /* 18c14ea1 jl 0x18c14e94 */ if (fl.sf != fl.of) goto listC_clippedShadowNext;
         /* 18c14ea3 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c14ea5 jl 0x18c14ebc */ if (fl.sf != fl.of) goto listC_clippedShadow1Done;
         /* 18c14ea7 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14ead jl 0x18c14ebc */ if (fl.sf != fl.of) goto listC_clippedShadow1Done;
         /* 18c14eaf cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14eb5 jge 0x18c14ebc */ if (fl.sf == fl.of) goto listC_clippedShadow1Done;
         /* 18c14eb7 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listC_clippedShadow1Done: /* 18c14ebc add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14ebf sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14ec5 jl 0x18c14e94 */ if (fl.sf != fl.of) goto listC_clippedShadowNext;
         /* 18c14ec7 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c14ec9 jl 0x18c14ee0 */ if (fl.sf != fl.of) goto listC_clippedShadow2Done;
         /* 18c14ecb cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14ed1 jl 0x18c14ee0 */ if (fl.sf != fl.of) goto listC_clippedShadow2Done;
         /* 18c14ed3 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14ed9 jge 0x18c14ee0 */ if (fl.sf == fl.of) goto listC_clippedShadow2Done;
         /* 18c14edb mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listC_clippedShadow2Done: /* 18c14ee0 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14ee3 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14ee9 jl 0x18c14e94 */ if (fl.sf != fl.of) goto listC_clippedShadowNext;
         /* 18c14eeb neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c14eed jl 0x18c14f04 */ if (fl.sf != fl.of) goto listC_clippedShadow3Done;
         /* 18c14eef cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14ef5 jl 0x18c14f04 */ if (fl.sf != fl.of) goto listC_clippedShadow3Done;
         /* 18c14ef7 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14efd jge 0x18c14f04 */ if (fl.sf == fl.of) goto listC_clippedShadow3Done;
         /* 18c14eff mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listC_clippedShadow3Done: /* 18c14f04 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14f07 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14f0d jl 0x18c14e94 */ if (fl.sf != fl.of) goto listC_clippedShadowNext;
         /* 18c14f0f neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c14f11 jl 0x18c14f28 */ if (fl.sf != fl.of) goto listC_clippedShadow4Done;
         /* 18c14f13 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c14f19 jl 0x18c14f28 */ if (fl.sf != fl.of) goto listC_clippedShadow4Done;
         /* 18c14f1b cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c14f21 jge 0x18c14f28 */ if (fl.sf == fl.of) goto listC_clippedShadow4Done;
         /* 18c14f23 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listC_clippedShadow4Done: /* 18c14f28 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c14f2b sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c14f31 jmp 0x18c14ea1 */ goto listC_clippedShadowLoop;
        listC_clippedBlitEnd: /* 18c14f36 popal */ edi = At<uint32_t>(esp); esi = At<uint32_t>(esp + 4u); ebp = At<uint32_t>(esp + 8u); ebx = At<uint32_t>(esp + 16u); edx = At<uint32_t>(esp + 20u); ecx = At<uint32_t>(esp + 24u); eax = At<uint32_t>(esp + 28u); esp += 32u;
        listC_advanceEntry: /* 18c14f37 mov eax, dword ptr [ebp - 0x18] */ eax = static_cast<uint32_t>(f.row);
         /* 18c14f3a mov edx, dword ptr [ebp - 0x28] */ edx = static_cast<uint32_t>(f.rowCellIndex);
         /* 18c14f3d mov ecx, dword ptr [0x18c76308] */ ecx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x4))));
         /* 18c14f43 inc eax */ { uint32_t t = Inc(fl, eax, 32); eax = t; }
         /* 18c14f44 add edx, 0x14 */ { uint32_t t = Add(fl, edx, 0x14u, 32); edx = t; }
         /* 18c14f47 cmp eax, ecx */ (void)Sub(fl, eax, ecx, 32);
         /* 18c14f49 mov dword ptr [ebp - 0x18], eax */ f.row = static_cast<decltype(f.row)>(eax);
         /* 18c14f4c mov dword ptr [ebp - 0x28], edx */ f.rowCellIndex = static_cast<decltype(f.rowCellIndex)>(edx);
         /* 18c14f4f jl 0x18c14846 */ if (fl.sf != fl.of) goto listC_nextEntry;
        listBStart: /* 18c14f55 mov eax, dword ptr [0x18c7630c] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x8))));
         /* 18c14f5a test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c14f5c je 0x18c156f4 */ if (fl.zf) goto rowLoopSetup;
         /* 18c14f62 mov cl, byte ptr [0x18c3907a] */ ecx = (ecx & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>(((GFX_ADDR(S4R_viewState) + 0x8A))))) & 0xFFu);
         /* 18c14f68 test cl, cl */ (void)Logic(fl, (ecx & 0xFFu) & (ecx & 0xFFu), 8);
         /* 18c14f6a je 0x18c14fcc */ if (fl.zf) goto listB_softwareStart;
         /* 18c14f6c xor edi, edi */ { uint32_t t = Logic(fl, edi ^ edi, 32); edi = t; }
         /* 18c14f6e test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c14f70 jle 0x18c156f4 */ if ((fl.zf || fl.sf != fl.of)) goto rowLoopSetup;
         /* 18c14f76 mov esi, 0x18c75b24 */ esi = (GFX_ADDR(S4R_objectListB) + 0x4);
        listB_pictureLoop: /* 18c14f7b fild dword ptr [esi] */ fpuValue = static_cast<int32_t>(static_cast<uint32_t>(At<uint32_t>((esi))));
         /* 18c14f7d push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c14f7f push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c14f81 push 0xffffff */ esp -= 4u; At<uint32_t>(esp) = 0xffffffu;
         /* 18c14f86 push 0 */ esp -= 4u; At<uint32_t>(esp) = 0x0u;
         /* 18c14f88 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14f89 mov eax, dword ptr [esi + 0xc] */ eax = static_cast<uint32_t>(At<uint32_t>((esi + 0xcu)));
         /* 18c14f8c mov edx, dword ptr [esi + 4] */ edx = static_cast<uint32_t>(At<uint32_t>((esi + 0x4u)));
         /* 18c14f8f add eax, 6 */ { uint32_t t = Add(fl, eax, 0x6u, 32); eax = t; }
         /* 18c14f92 fstp dword ptr [esp] */ At<uint32_t>((esp)) = static_cast<uint32_t>(FloatBitsOf(fpuValue));
         /* 18c14f95 fild dword ptr [esi - 4] */ fpuValue = static_cast<int32_t>(static_cast<uint32_t>(At<uint32_t>((esi + 0xfffffffcu))));
         /* 18c14f98 push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14f99 mov ecx, dword ptr [esi + 8] */ ecx = static_cast<uint32_t>(At<uint32_t>((esi + 0x8u)));
         /* 18c14f9c fstp dword ptr [esp] */ At<uint32_t>((esp)) = static_cast<uint32_t>(FloatBitsOf(fpuValue));
         /* 18c14f9f push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14fa0 xor ecx, ecx */ { uint32_t t = Logic(fl, ecx ^ ecx, 32); ecx = t; }
         /* 18c14fa2 mov cx, word ptr [eax - 2] */ ecx = (ecx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((eax + 0xfffffffeu)))) & 0xFFFFu);
         /* 18c14fa6 push edx */ esp -= 4u; At<uint32_t>(esp) = edx;
         /* 18c14fa7 mov edx, dword ptr [0x18c76758] */ edx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_engineCallbacks) + 0x1C))));
         /* 18c14fad push 0x40 */ esp -= 4u; At<uint32_t>(esp) = 0x40u;
         /* 18c14faf push ecx */ esp -= 4u; At<uint32_t>(esp) = ecx;
         /* 18c14fb0 push eax */ esp -= 4u; At<uint32_t>(esp) = eax;
         /* 18c14fb1 push edx */ esp -= 4u; At<uint32_t>(esp) = edx;
         /* 18c14fb2 call 0x18c0bcb0 */ { uint8_t r = CallCachedPicture(esp); eax = (eax & 0xFFFFFF00u) | r; }
         /* 18c14fb7 mov eax, dword ptr [0x18c7630c] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x8))));
         /* 18c14fbc add esp, 0x30 */ { uint32_t t = Add(fl, esp, 0x30u, 32); esp = t; }
         /* 18c14fbf inc edi */ { uint32_t t = Inc(fl, edi, 32); edi = t; }
         /* 18c14fc0 add esi, 0x14 */ { uint32_t t = Add(fl, esi, 0x14u, 32); esi = t; }
         /* 18c14fc3 cmp edi, eax */ (void)Sub(fl, edi, eax, 32);
         /* 18c14fc5 jl 0x18c14f7b */ if (fl.sf != fl.of) goto listB_pictureLoop;
         /* 18c14fc7 jmp 0x18c156f4 */ goto rowLoopSetup;
        listB_softwareStart: /* 18c14fcc test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c14fce mov dword ptr [ebp - 0x18], 0 */ f.row = static_cast<decltype(f.row)>(0x0u);
         /* 18c14fd5 jle 0x18c156f4 */ if ((fl.zf || fl.sf != fl.of)) goto rowLoopSetup;
         /* 18c14fdb mov eax, 0x18c75b28 */ eax = (GFX_ADDR(S4R_objectListB) + 0x8);
         /* 18c14fe0 mov dword ptr [ebp - 0x28], eax */ f.rowCellIndex = static_cast<decltype(f.rowCellIndex)>(eax);
         /* 18c14fe3 jmp 0x18c14fe8 */ goto listB_entry;
        listB_nextEntry: /* 18c14fe5 mov eax, dword ptr [ebp - 0x28] */ eax = static_cast<uint32_t>(f.rowCellIndex);
        listB_entry: /* 18c14fe8 mov esi, dword ptr [0x18c76758] */ esi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_engineCallbacks) + 0x1C))));
         /* 18c14fee mov ecx, dword ptr [eax + 4] */ ecx = static_cast<uint32_t>(At<uint32_t>((eax + 0x4u)));
         /* 18c14ff1 mov edx, dword ptr [eax] */ edx = static_cast<uint32_t>(At<uint32_t>((eax)));
         /* 18c14ff3 mov dword ptr [0x18cb7df8], esi */ S4R_blitScratch.palette = static_cast<uint32_t>(esi);
         /* 18c14ff9 mov esi, dword ptr [eax + 8] */ esi = static_cast<uint32_t>(At<uint32_t>((eax + 0x8u)));
         /* 18c14ffc mov dword ptr [0x18cb7e00], edx */ S4R_blitScratch.cols = static_cast<uint32_t>(edx);
         /* 18c15002 add esi, 6 */ { uint32_t t = Add(fl, esi, 0x6u, 32); esi = t; }
         /* 18c15005 mov dword ptr [0x18cb7e04], ecx */ S4R_blitScratch.rows = static_cast<uint32_t>(ecx);
         /* 18c1500b mov dword ptr [0x18cb7dfc], esi */ S4R_blitScratch.stream = static_cast<uint32_t>(esi);
         /* 18c15011 mov esi, dword ptr [0x18c76738] */ esi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x1C))));
         /* 18c15017 mov edx, dword ptr [esi + edx*4] */ edx = static_cast<uint32_t>(At<uint32_t>((esi + edx*4u)));
         /* 18c1501a mov dword ptr [0x18cb7e08], edx */ S4R_blitScratch.width = static_cast<uint32_t>(edx);
         /* 18c15020 mov ecx, dword ptr [esi + ecx*4] */ ecx = static_cast<uint32_t>(At<uint32_t>((esi + ecx*4u)));
         /* 18c15023 mov dword ptr [0x18cb7e0c], ecx */ S4R_blitScratch.height = static_cast<uint32_t>(ecx);
         /* 18c15029 mov ecx, dword ptr [eax - 8] */ ecx = static_cast<uint32_t>(At<uint32_t>((eax + 0xfffffff8u)));
         /* 18c1502c mov eax, dword ptr [eax - 4] */ eax = static_cast<uint32_t>(At<uint32_t>((eax + 0xfffffffcu)));
         /* 18c1502f mov dword ptr [0x18cb7e20], ecx */ S4R_blitScratch.x = static_cast<uint32_t>(ecx);
         /* 18c15035 mov dword ptr [0x18cb7e14], eax */ S4R_blitScratch.y = static_cast<uint32_t>(eax);
         /* 18c1503a mov eax, dword ptr [0x18c76724] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x8))));
         /* 18c1503f mov dword ptr [0x18cb7e18], eax */ S4R_blitScratch.surfaceMin = static_cast<uint32_t>(eax);
         /* 18c15044 mov eax, dword ptr [0x18c7672c] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x10))));
         /* 18c15049 mov dword ptr [0x18cb7e1c], eax */ S4R_blitScratch.surfaceMax = static_cast<uint32_t>(eax);
         /* 18c1504e mov eax, dword ptr [0x18c76318] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x14))));
         /* 18c15053 mov dword ptr [0x18cb7e10], 0 */ S4R_blitScratch.yLimit = static_cast<uint32_t>(0x0u);
         /* 18c1505d mov eax, dword ptr [eax] */ eax = static_cast<uint32_t>(At<uint32_t>((eax)));
         /* 18c1505f test ecx, ecx */ (void)Logic(fl, ecx & ecx, 32);
         /* 18c15061 mov dword ptr [0x18cb7e24], eax */ S4R_blitScratch.step = static_cast<uint32_t>(eax);
         /* 18c15066 jl 0x18c1531f */ if (fl.sf != fl.of) goto listB_clippedBlit;
         /* 18c1506c mov eax, dword ptr [0x18c38fd8] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x10))));
         /* 18c15071 add ecx, edx */ { uint32_t t = Add(fl, ecx, edx, 32); ecx = t; }
         /* 18c15073 cmp ecx, eax */ (void)Sub(fl, ecx, eax, 32);
         /* 18c15075 jge 0x18c1531f */ if (fl.sf == fl.of) goto listB_clippedBlit;
         /* 18c1507b pushal */ esp -= 32u; At<uint32_t>(esp + 28u) = eax; At<uint32_t>(esp + 24u) = ecx; At<uint32_t>(esp + 20u) = edx; At<uint32_t>(esp + 16u) = ebx; At<uint32_t>(esp + 12u) = esp + 32u; At<uint32_t>(esp + 8u) = ebp; At<uint32_t>(esp + 4u) = esi; At<uint32_t>(esp) = edi;
         /* 18c1507c mov ebx, dword ptr [0x18cb7e14] */ ebx = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c15082 cmp ebx, dword ptr [0x18c38fdc] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x14)))), 32);
         /* 18c15088 jge 0x18c15319 */ if (fl.sf == fl.of) goto listB_blitEnd;
         /* 18c1508e add ebx, dword ptr [0x18cb7e0c] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.height), 32); ebx = t; }
         /* 18c15094 jl 0x18c15319 */ if (fl.sf != fl.of) goto listB_blitEnd;
         /* 18c1509a mov edi, dword ptr [0x18c76728] */ edi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0xC))));
         /* 18c150a0 mov esi, dword ptr [0x18cb7dfc] */ esi = static_cast<uint32_t>(S4R_blitScratch.stream);
         /* 18c150a6 mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c150ac xor edx, edx */ { uint32_t t = Logic(fl, edx ^ edx, 32); edx = t; }
         /* 18c150ae mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c150b3 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c150b4 imul eax, dword ptr [0x18c76720] */ { uint32_t t = (eax * static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4))))); eax = t; }
         /* 18c150bb add edi, eax */ { uint32_t t = Add(fl, edi, eax, 32); edi = t; }
         /* 18c150bd add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c150c3 add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c150c9 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c150cf mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c150d5 mov dword ptr [0x18cb7e30], 0 */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(0x0u);
         /* 18c150df xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c150e1 mov ebx, dword ptr [0x18cb7e00] */ ebx = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c150e7 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c150ed mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c150f3 mov dword ptr [0x18cb7e38], ecx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(ecx);
         /* 18c150f9 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c150ff jmp 0x18c15135 */ goto listB_nextRow;
        listB_dropRow: /* 18c15101 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c15107 cmp ebx, 0 */ (void)Sub(fl, ebx, 0x0u, 32);
         /* 18c1510a jg 0x18c15123 */ if ((!fl.zf && fl.sf == fl.of)) goto listB_dropByte;
         /* 18c1510c add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c15112 jmp 0x18c15123 */ goto listB_dropByte;
        listB_dropRun: /* 18c15114 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c15116 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c15117 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c15119 je 0x18c15319 */ if (fl.zf) goto listB_blitEnd;
         /* 18c1511f sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c15121 jle 0x18c1512d */ if ((fl.zf || fl.sf != fl.of)) goto listB_rowDropped;
        listB_dropByte: /* 18c15123 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c15125 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c15126 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c15128 jbe 0x18c15114 */ if ((fl.cf || fl.zf)) goto listB_dropRun;
         /* 18c1512a dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c1512b jg 0x18c15123 */ if ((!fl.zf && fl.sf == fl.of)) goto listB_dropByte;
        listB_rowDropped: /* 18c1512d mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c15133 jmp 0x18c15149 */ goto listB_stepSourceRow;
        listB_nextRow: /* 18c15135 xor ebx, ebx */ { uint32_t t = Logic(fl, ebx ^ ebx, 32); ebx = t; }
        listB_nextRowKeepColumns: /* 18c15137 mov edi, dword ptr [0x18cb7e28] */ edi = static_cast<uint32_t>(S4R_blitScratch.rowStart);
         /* 18c1513d mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c15143 mov edx, dword ptr [0x18cb7e38] */ edx = static_cast<uint32_t>(S4R_blitScratch.fractionY);
        listB_stepSourceRow: /* 18c15149 add edx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c1514f jl 0x18c15101 */ if (fl.sf != fl.of) goto listB_dropRow;
         /* 18c15151 add edi, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); edi = t; }
         /* 18c15157 inc dword ptr [0x18cb7e14] */ { uint32_t t = Inc(fl, static_cast<uint32_t>(S4R_blitScratch.y), 32); S4R_blitScratch.y = static_cast<uint32_t>(t); }
         /* 18c1515d add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c15163 sub edx, 0x10000 */ { uint32_t t = Sub(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c15169 jl 0x18c15197 */ if (fl.sf != fl.of) goto listB_newSourceRow;
         /* 18c1516b sub edx, dword ptr [0x18cb7e24] */ { uint32_t t = Sub(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c15171 mov esi, dword ptr [0x18cb7e2c] */ esi = static_cast<uint32_t>(S4R_blitScratch.rowStream);
         /* 18c15177 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c1517d mov edx, dword ptr [0x18cb7e30] */ edx = static_cast<uint32_t>(S4R_blitScratch.rowRepeat);
         /* 18c15183 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c15189 mov ebx, dword ptr [0x18cb7e34] */ ebx = static_cast<uint32_t>(S4R_blitScratch.rowColumns);
         /* 18c1518f mov ecx, dword ptr [0x18cb7e3c] */ ecx = static_cast<uint32_t>(S4R_blitScratch.fractionX);
         /* 18c15195 jmp 0x18c151db */ goto listB_rowPositioned;
        listB_newSourceRow: /* 18c15197 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c1519d mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c151a3 mov eax, dword ptr [0x18cb7e00] */ eax = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c151a8 sub eax, ebx */ { uint32_t t = Sub(fl, eax, ebx, 32); eax = t; }
         /* 18c151aa imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c151b1 mov edx, ecx */ edx = ecx;
         /* 18c151b3 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c151b9 add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c151bb shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c151be add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c151c1 mov dword ptr [0x18cb7e30], edx */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(edx);
         /* 18c151c7 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c151cd mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c151d3 mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c151d9 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
        listB_rowPositioned: /* 18c151db lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c151de cmp edi, dword ptr [0x18cb7e18] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMin), 32);
         /* 18c151e4 jl 0x18c1525f */ if (fl.sf != fl.of) goto listB_clipLeftCode;
         /* 18c151e6 cmp edi, dword ptr [0x18cb7e1c] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c151ec jge 0x18c15319 */ if (fl.sf == fl.of) goto listB_blitEnd;
        listB_nextCode: /* 18c151f2 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c151f3 jl 0x18c15135 */ if (fl.sf != fl.of) goto listB_nextRow;
         /* 18c151f9 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c151fb inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c151fc cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c151fe jb 0x18c1526f */ if (fl.cf) goto listB_transparentRun;
         /* 18c15200 je 0x18c1529c */ if (fl.zf) goto listB_shadowRun;
         /* 18c15206 add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listB_fillRun: /* 18c1520c jl 0x18c151f2 */ if (fl.sf != fl.of) goto listB_nextCode;
         /* 18c1520e mov dx, word ptr [ebp + eax*2] */ edx = (edx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((ebp + eax*2u)))) & 0xFFFFu);
         /* 18c15213 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c15216 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c15219 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c1521f jl 0x18c151f2 */ if (fl.sf != fl.of) goto listB_nextCode;
         /* 18c15221 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c15224 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c15227 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c1522d jl 0x18c151f2 */ if (fl.sf != fl.of) goto listB_nextCode;
         /* 18c1522f mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c15232 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c15235 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c1523b jl 0x18c151f2 */ if (fl.sf != fl.of) goto listB_nextCode;
         /* 18c1523d mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
         /* 18c15240 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c15243 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c15249 jmp 0x18c1520c */ goto listB_fillRun;
        listB_clipLeftRun: /* 18c1524b inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c1524c mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c1524e inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c1524f test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c15251 je 0x18c15319 */ if (fl.zf) goto listB_blitEnd;
         /* 18c15257 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c15259 jl 0x18c15137 */ if (fl.sf != fl.of) goto listB_nextRowKeepColumns;
        listB_clipLeftCode: /* 18c1525f dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c15260 jl 0x18c15135 */ if (fl.sf != fl.of) goto listB_nextRow;
         /* 18c15266 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c15268 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c15269 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c1526b jbe 0x18c1524b */ if ((fl.cf || fl.zf)) goto listB_clipLeftRun;
         /* 18c1526d jmp 0x18c1525f */ goto listB_clipLeftCode;
        listB_transparentRun: /* 18c1526f inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c15270 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c15272 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c15273 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c15275 jl 0x18c15137 */ if (fl.sf != fl.of) goto listB_nextRowKeepColumns;
         /* 18c1527b imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c15282 mov edx, ecx */ edx = ecx;
         /* 18c15284 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c1528a add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c1528c shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c1528f add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c15292 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c15295 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c15297 jmp 0x18c151f2 */ goto listB_nextCode;
        listB_shadowRun: /* 18c1529c inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c1529d mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c1529f inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c152a0 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c152a2 je 0x18c15319 */ if (fl.zf) goto listB_blitEnd;
         /* 18c152a4 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c152a6 imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c152ad mov edx, ecx */ edx = ecx;
         /* 18c152af mov ebp, dword ptr [0x18cb7e14] */ ebp = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c152b5 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c152bb shl ebp, 1 */ { uint32_t t = ebp << 1; ebp = t; }
         /* 18c152bd add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c152bf add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c152c2 mov eax, edi */ eax = edi;
         /* 18c152c4 shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c152c7 and ebp, 2 */ { uint32_t t = Logic(fl, ebp & 0x2u, 32); ebp = t; }
         /* 18c152ca and eax, 2 */ { uint32_t t = Logic(fl, eax & 0x2u, 32); eax = t; }
         /* 18c152cd xor ebp, eax */ { uint32_t t = Logic(fl, ebp ^ eax, 32); ebp = t; }
         /* 18c152cf lea ebp, [edi + edx*2] */ ebp = (edi + edx*2u);
         /* 18c152d2 je 0x18c152d8 */ if (fl.zf) goto listB_shadowQuads;
         /* 18c152d4 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c152d5 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
        listB_shadowQuads: /* 18c152d8 cmp edx, 8 */ (void)Sub(fl, edx, 0x8u, 32);
         /* 18c152db jl 0x18c152fc */ if (fl.sf != fl.of) goto listB_shadowPairs;
         /* 18c152dd mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
         /* 18c152e2 mov word ptr [edi + 4], 0 */ At<uint16_t>((edi + 0x4u)) = static_cast<uint16_t>(0x0u);
         /* 18c152e8 mov word ptr [edi + 8], 0 */ At<uint16_t>((edi + 0x8u)) = static_cast<uint16_t>(0x0u);
         /* 18c152ee mov word ptr [edi + 0xc], 0 */ At<uint16_t>((edi + 0xcu)) = static_cast<uint16_t>(0x0u);
         /* 18c152f4 sub edx, 8 */ { uint32_t t = Sub(fl, edx, 0x8u, 32); edx = t; }
         /* 18c152f7 add edi, 0x10 */ { uint32_t t = Add(fl, edi, 0x10u, 32); edi = t; }
         /* 18c152fa jmp 0x18c152d8 */ goto listB_shadowQuads;
        listB_shadowPairs: /* 18c152fc dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c152fd jl 0x18c1530a */ if (fl.sf != fl.of) goto listB_shadowDone;
         /* 18c152ff mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
         /* 18c15304 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
         /* 18c15305 add edi, 4 */ { uint32_t t = Add(fl, edi, 0x4u, 32); edi = t; }
         /* 18c15308 jmp 0x18c152fc */ goto listB_shadowPairs;
        listB_shadowDone: /* 18c1530a mov edi, ebp */ edi = ebp;
         /* 18c1530c xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c1530e mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c15314 jmp 0x18c151f2 */ goto listB_nextCode;
        listB_blitEnd: /* 18c15319 popal */ edi = At<uint32_t>(esp); esi = At<uint32_t>(esp + 4u); ebp = At<uint32_t>(esp + 8u); ebx = At<uint32_t>(esp + 16u); edx = At<uint32_t>(esp + 20u); ecx = At<uint32_t>(esp + 24u); eax = At<uint32_t>(esp + 28u); esp += 32u;
         /* 18c1531a jmp 0x18c156d6 */ goto listB_advanceEntry;
        listB_clippedBlit: /* 18c1531f pushal */ esp -= 32u; At<uint32_t>(esp + 28u) = eax; At<uint32_t>(esp + 24u) = ecx; At<uint32_t>(esp + 20u) = edx; At<uint32_t>(esp + 16u) = ebx; At<uint32_t>(esp + 12u) = esp + 32u; At<uint32_t>(esp + 8u) = ebp; At<uint32_t>(esp + 4u) = esi; At<uint32_t>(esp) = edi;
         /* 18c15320 mov ebx, dword ptr [0x18cb7e14] */ ebx = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c15326 cmp ebx, dword ptr [0x18c38fdc] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x14)))), 32);
         /* 18c1532c jge 0x18c156d5 */ if (fl.sf == fl.of) goto listB_clippedBlitEnd;
         /* 18c15332 add ebx, dword ptr [0x18cb7e0c] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.height), 32); ebx = t; }
         /* 18c15338 jl 0x18c156d5 */ if (fl.sf != fl.of) goto listB_clippedBlitEnd;
         /* 18c1533e mov ebx, dword ptr [0x18cb7e20] */ ebx = static_cast<uint32_t>(S4R_blitScratch.x);
         /* 18c15344 cmp ebx, dword ptr [0x18c38fd8] */ (void)Sub(fl, ebx, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_renderConfig) + 0x10)))), 32);
         /* 18c1534a jge 0x18c156d5 */ if (fl.sf == fl.of) goto listB_clippedBlitEnd;
         /* 18c15350 add ebx, dword ptr [0x18cb7e08] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.width), 32); ebx = t; }
         /* 18c15356 jl 0x18c156d5 */ if (fl.sf != fl.of) goto listB_clippedBlitEnd;
         /* 18c1535c mov edi, dword ptr [0x18c76728] */ edi = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0xC))));
         /* 18c15362 mov esi, dword ptr [0x18cb7dfc] */ esi = static_cast<uint32_t>(S4R_blitScratch.stream);
         /* 18c15368 mov ebp, dword ptr [0x18cb7df8] */ ebp = static_cast<uint32_t>(S4R_blitScratch.palette);
         /* 18c1536e xor edx, edx */ { uint32_t t = Logic(fl, edx ^ edx, 32); edx = t; }
         /* 18c15370 mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c15375 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c15376 imul eax, dword ptr [0x18c76720] */ { uint32_t t = (eax * static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4))))); eax = t; }
         /* 18c1537d add edi, eax */ { uint32_t t = Add(fl, edi, eax, 32); edi = t; }
         /* 18c1537f mov dword ptr [0x18cb7e40], edi */ S4R_blitScratch.lineStart = static_cast<uint32_t>(edi);
         /* 18c15385 add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c1538b add edi, dword ptr [0x18cb7e20] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(S4R_blitScratch.x), 32); edi = t; }
         /* 18c15391 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c15397 mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c1539d mov dword ptr [0x18cb7e30], 0 */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(0x0u);
         /* 18c153a7 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c153a9 mov ebx, dword ptr [0x18cb7e00] */ ebx = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c153af mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c153b5 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c153bb mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c153c1 mov dword ptr [0x18cb7e38], ecx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(ecx);
         /* 18c153c7 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c153cd jmp 0x18c15403 */ goto listB_clippedNextRow;
        listB_clippedDropRow: /* 18c153cf mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c153d5 cmp ebx, 0 */ (void)Sub(fl, ebx, 0x0u, 32);
         /* 18c153d8 jg 0x18c153f1 */ if ((!fl.zf && fl.sf == fl.of)) goto listB_clippedDropByte;
         /* 18c153da add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c153e0 jmp 0x18c153f1 */ goto listB_clippedDropByte;
        listB_clippedDropRun: /* 18c153e2 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c153e4 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c153e5 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c153e7 je 0x18c156d5 */ if (fl.zf) goto listB_clippedBlitEnd;
         /* 18c153ed sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c153ef jle 0x18c153fb */ if ((fl.zf || fl.sf != fl.of)) goto listB_clippedRowDropped;
        listB_clippedDropByte: /* 18c153f1 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c153f3 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c153f4 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c153f6 jbe 0x18c153e2 */ if ((fl.cf || fl.zf)) goto listB_clippedDropRun;
         /* 18c153f8 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c153f9 jg 0x18c153f1 */ if ((!fl.zf && fl.sf == fl.of)) goto listB_clippedDropByte;
        listB_clippedRowDropped: /* 18c153fb mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c15401 jmp 0x18c15417 */ goto listB_clippedStepSourceRow;
        listB_clippedNextRow: /* 18c15403 xor ebx, ebx */ { uint32_t t = Logic(fl, ebx ^ ebx, 32); ebx = t; }
        listB_clippedNextRowKeepColumns: /* 18c15405 mov edi, dword ptr [0x18cb7e28] */ edi = static_cast<uint32_t>(S4R_blitScratch.rowStart);
         /* 18c1540b mov ecx, dword ptr [0x18c3a030] */ ecx = static_cast<uint32_t>(S4R_renderMask);
         /* 18c15411 mov edx, dword ptr [0x18cb7e38] */ edx = static_cast<uint32_t>(S4R_blitScratch.fractionY);
        listB_clippedStepSourceRow: /* 18c15417 add edx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c1541d jl 0x18c153cf */ if (fl.sf != fl.of) goto listB_clippedDropRow;
         /* 18c1541f add edi, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, edi, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); edi = t; }
         /* 18c15425 mov eax, dword ptr [0x18cb7e40] */ eax = static_cast<uint32_t>(S4R_blitScratch.lineStart);
         /* 18c1542a add eax, dword ptr [0x18c76720] */ { uint32_t t = Add(fl, eax, static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_surfaceState) + 0x4)))), 32); eax = t; }
         /* 18c15430 mov dword ptr [0x18cb7e40], eax */ S4R_blitScratch.lineStart = static_cast<uint32_t>(eax);
         /* 18c15435 cmp eax, dword ptr [0x18cb7e18] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.surfaceMin), 32);
         /* 18c1543b jge 0x18c15442 */ if (fl.sf == fl.of) goto listB_clippedLeftSet;
         /* 18c1543d mov eax, dword ptr [0x18cb7e18] */ eax = static_cast<uint32_t>(S4R_blitScratch.surfaceMin);
        listB_clippedLeftSet: /* 18c15442 mov dword ptr [0x18cb7e44], eax */ S4R_blitScratch.clipLeft = static_cast<uint32_t>(eax);
         /* 18c15447 add eax, dword ptr [0x18c76304] */ { uint32_t t = Add(fl, eax, static_cast<uint32_t>(At<uint32_t>((GFX_ADDR(S4R_drawState)))), 32); eax = t; }
         /* 18c1544d cmp eax, dword ptr [0x18cb7e1c] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c15453 jl 0x18c1545a */ if (fl.sf != fl.of) goto listB_clippedRightSet;
         /* 18c15455 mov eax, dword ptr [0x18cb7e1c] */ eax = static_cast<uint32_t>(S4R_blitScratch.surfaceMax);
        listB_clippedRightSet: /* 18c1545a mov dword ptr [0x18cb7e48], eax */ S4R_blitScratch.clipRight = static_cast<uint32_t>(eax);
         /* 18c1545f inc dword ptr [0x18cb7e14] */ { uint32_t t = Inc(fl, static_cast<uint32_t>(S4R_blitScratch.y), 32); S4R_blitScratch.y = static_cast<uint32_t>(t); }
         /* 18c15465 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c15467 add ebx, dword ptr [0x18cb7e00] */ { uint32_t t = Add(fl, ebx, static_cast<uint32_t>(S4R_blitScratch.cols), 32); ebx = t; }
         /* 18c1546d sub edx, 0x10000 */ { uint32_t t = Sub(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c15473 jl 0x18c154a1 */ if (fl.sf != fl.of) goto listB_clippedNewSourceRow;
         /* 18c15475 sub edx, dword ptr [0x18cb7e24] */ { uint32_t t = Sub(fl, edx, static_cast<uint32_t>(S4R_blitScratch.step), 32); edx = t; }
         /* 18c1547b mov esi, dword ptr [0x18cb7e2c] */ esi = static_cast<uint32_t>(S4R_blitScratch.rowStream);
         /* 18c15481 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c15487 mov edx, dword ptr [0x18cb7e30] */ edx = static_cast<uint32_t>(S4R_blitScratch.rowRepeat);
         /* 18c1548d mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c15493 mov ebx, dword ptr [0x18cb7e34] */ ebx = static_cast<uint32_t>(S4R_blitScratch.rowColumns);
         /* 18c15499 mov ecx, dword ptr [0x18cb7e3c] */ ecx = static_cast<uint32_t>(S4R_blitScratch.fractionX);
         /* 18c1549f jmp 0x18c154e5 */ goto listB_clippedRowPositioned;
        listB_clippedNewSourceRow: /* 18c154a1 mov dword ptr [0x18cb7e38], edx */ S4R_blitScratch.fractionY = static_cast<uint32_t>(edx);
         /* 18c154a7 mov dword ptr [0x18cb7e28], edi */ S4R_blitScratch.rowStart = static_cast<uint32_t>(edi);
         /* 18c154ad mov eax, dword ptr [0x18cb7e00] */ eax = static_cast<uint32_t>(S4R_blitScratch.cols);
         /* 18c154b2 sub eax, ebx */ { uint32_t t = Sub(fl, eax, ebx, 32); eax = t; }
         /* 18c154b4 imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c154bb mov edx, ecx */ edx = ecx;
         /* 18c154bd add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c154c3 add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c154c5 shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c154c8 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c154cb mov dword ptr [0x18cb7e30], edx */ S4R_blitScratch.rowRepeat = static_cast<uint32_t>(edx);
         /* 18c154d1 mov dword ptr [0x18cb7e34], ebx */ S4R_blitScratch.rowColumns = static_cast<uint32_t>(ebx);
         /* 18c154d7 mov dword ptr [0x18cb7e3c], ecx */ S4R_blitScratch.fractionX = static_cast<uint32_t>(ecx);
         /* 18c154dd mov dword ptr [0x18cb7e2c], esi */ S4R_blitScratch.rowStream = static_cast<uint32_t>(esi);
         /* 18c154e3 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
        listB_clippedRowPositioned: /* 18c154e5 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c154e8 mov edx, dword ptr [0x18cb7e18] */ edx = static_cast<uint32_t>(S4R_blitScratch.surfaceMin);
         /* 18c154ee add edx, dword ptr [0x18c76304] */ { uint32_t t = Add(fl, edx, static_cast<uint32_t>(At<uint32_t>((GFX_ADDR(S4R_drawState)))), 32); edx = t; }
         /* 18c154f4 cmp edi, edx */ (void)Sub(fl, edi, edx, 32);
         /* 18c154f6 jl 0x18c155a5 */ if (fl.sf != fl.of) goto listB_clippedLeftOfLine;
         /* 18c154fc cmp edi, dword ptr [0x18cb7e1c] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.surfaceMax), 32);
         /* 18c15502 jge 0x18c156d5 */ if (fl.sf == fl.of) goto listB_clippedBlitEnd;
        listB_clippedNextCode: /* 18c15508 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c15509 jl 0x18c15403 */ if (fl.sf != fl.of) goto listB_clippedNextRow;
         /* 18c1550f mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c15511 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c15512 cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c15514 jb 0x18c155e1 */ if (fl.cf) goto listB_clippedTransparentRun;
         /* 18c1551a je 0x18c1560e */ if (fl.zf) goto listB_clippedShadowRun;
         /* 18c15520 add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listB_clippedFillRun: /* 18c15526 jl 0x18c15508 */ if (fl.sf != fl.of) goto listB_clippedNextCode;
         /* 18c15528 mov dx, word ptr [ebp + eax*2] */ edx = (edx & 0xFFFF0000u) | ((static_cast<uint32_t>(At<uint16_t>((ebp + eax*2u)))) & 0xFFFFu);
         /* 18c1552d cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c15533 jl 0x18c15540 */ if (fl.sf != fl.of) goto listB_clippedPixel1Done;
         /* 18c15535 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c1553b jge 0x18c15540 */ if (fl.sf == fl.of) goto listB_clippedPixel1Done;
         /* 18c1553d mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listB_clippedPixel1Done: /* 18c15540 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c15543 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c15549 jl 0x18c15508 */ if (fl.sf != fl.of) goto listB_clippedNextCode;
         /* 18c1554b cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c15551 jl 0x18c1555e */ if (fl.sf != fl.of) goto listB_clippedPixel2Done;
         /* 18c15553 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c15559 jge 0x18c1555e */ if (fl.sf == fl.of) goto listB_clippedPixel2Done;
         /* 18c1555b mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listB_clippedPixel2Done: /* 18c1555e add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c15561 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c15567 jl 0x18c15508 */ if (fl.sf != fl.of) goto listB_clippedNextCode;
         /* 18c15569 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c1556f jl 0x18c1557c */ if (fl.sf != fl.of) goto listB_clippedPixel3Done;
         /* 18c15571 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c15577 jge 0x18c1557c */ if (fl.sf == fl.of) goto listB_clippedPixel3Done;
         /* 18c15579 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listB_clippedPixel3Done: /* 18c1557c add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c1557f sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c15585 jl 0x18c15508 */ if (fl.sf != fl.of) goto listB_clippedNextCode;
         /* 18c15587 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c1558d jl 0x18c1559a */ if (fl.sf != fl.of) goto listB_clippedPixel4Done;
         /* 18c1558f cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c15595 jge 0x18c1559a */ if (fl.sf == fl.of) goto listB_clippedPixel4Done;
         /* 18c15597 mov word ptr [edi], dx */ At<uint16_t>((edi)) = static_cast<uint16_t>((edx & 0xFFFFu));
        listB_clippedPixel4Done: /* 18c1559a add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c1559d sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c155a3 jmp 0x18c15526 */ goto listB_clippedFillRun;
        listB_clippedLeftOfLine: /* 18c155a5 mov eax, dword ptr [0x18cb7e14] */ eax = static_cast<uint32_t>(S4R_blitScratch.y);
         /* 18c155aa cmp eax, dword ptr [0x18cb7e10] */ (void)Sub(fl, eax, static_cast<uint32_t>(S4R_blitScratch.yLimit), 32);
         /* 18c155b0 mov eax, 0 */ eax = 0x0u;
         /* 18c155b5 jg 0x18c15508 */ if ((!fl.zf && fl.sf == fl.of)) goto listB_clippedNextCode;
         /* 18c155bb jmp 0x18c155d1 */ goto listB_clippedSkipLeftCode;
        listB_clippedSkipLeftRun: /* 18c155bd inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c155be mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c155c0 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c155c1 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c155c3 je 0x18c156d5 */ if (fl.zf) goto listB_clippedBlitEnd;
         /* 18c155c9 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c155cb jl 0x18c15405 */ if (fl.sf != fl.of) goto listB_clippedNextRowKeepColumns;
        listB_clippedSkipLeftCode: /* 18c155d1 dec ebx */ { uint32_t t = Dec(fl, ebx, 32); ebx = t; }
         /* 18c155d2 jl 0x18c15403 */ if (fl.sf != fl.of) goto listB_clippedNextRow;
         /* 18c155d8 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c155da inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c155db cmp al, 1 */ (void)Sub(fl, (eax & 0xFFu), 0x1u, 8);
         /* 18c155dd jbe 0x18c155bd */ if ((fl.cf || fl.zf)) goto listB_clippedSkipLeftRun;
         /* 18c155df jmp 0x18c155d1 */ goto listB_clippedSkipLeftCode;
        listB_clippedTransparentRun: /* 18c155e1 inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c155e2 mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c155e4 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c155e5 sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c155e7 jl 0x18c15405 */ if (fl.sf != fl.of) goto listB_clippedNextRowKeepColumns;
         /* 18c155ed imul eax, dword ptr [0x18cb7e24] */ { uint32_t t = (eax * static_cast<uint32_t>(S4R_blitScratch.step)); eax = t; }
         /* 18c155f4 mov edx, ecx */ edx = ecx;
         /* 18c155f6 add edx, 0x10000 */ { uint32_t t = Add(fl, edx, 0x10000u, 32); edx = t; }
         /* 18c155fc add edx, eax */ { uint32_t t = Add(fl, edx, eax, 32); edx = t; }
         /* 18c155fe shr edx, 0x10 */ { uint32_t t = edx >> 16; edx = t; }
         /* 18c15601 add cx, ax */ { uint32_t t = Add(fl, (ecx & 0xFFFFu), (eax & 0xFFFFu), 16); ecx = (ecx & 0xFFFF0000u) | ((t) & 0xFFFFu); }
         /* 18c15604 lea edi, [edi + edx*2] */ edi = (edi + edx*2u);
         /* 18c15607 xor eax, eax */ { uint32_t t = Logic(fl, eax ^ eax, 32); eax = t; }
         /* 18c15609 jmp 0x18c15508 */ goto listB_clippedNextCode;
        listB_clippedShadowRun: /* 18c1560e inc ebx */ { uint32_t t = Inc(fl, ebx, 32); ebx = t; }
         /* 18c1560f mov al, byte ptr [esi] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>((esi)))) & 0xFFu);
         /* 18c15611 inc esi */ { uint32_t t = Inc(fl, esi, 32); esi = t; }
         /* 18c15612 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c15614 je 0x18c156d5 */ if (fl.zf) goto listB_clippedBlitEnd;
         /* 18c1561a sub ebx, eax */ { uint32_t t = Sub(fl, ebx, eax, 32); ebx = t; }
         /* 18c1561c mov edx, edi */ edx = edi;
         /* 18c1561e inc eax */ { uint32_t t = Inc(fl, eax, 32); eax = t; }
         /* 18c1561f and edx, 2 */ { uint32_t t = Logic(fl, edx & 0x2u, 32); edx = t; }
         /* 18c15622 jne 0x18c15625 */ if (!fl.zf) goto listB_clippedShadowPhase;
         /* 18c15624 dec edx */ { uint32_t t = Dec(fl, edx, 32); edx = t; }
        listB_clippedShadowPhase: /* 18c15625 test dword ptr [0x18cb7e14], 1 */ (void)Logic(fl, static_cast<uint32_t>(S4R_blitScratch.y) & 0x1u, 32);
         /* 18c1562f je 0x18c15633 */ if (fl.zf) goto listB_clippedShadowNext;
         /* 18c15631 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
        listB_clippedShadowNext: /* 18c15633 dec eax */ { uint32_t t = Dec(fl, eax, 32); eax = t; }
         /* 18c15634 je 0x18c15508 */ if (fl.zf) goto listB_clippedNextCode;
         /* 18c1563a add ecx, dword ptr [0x18cb7e24] */ { uint32_t t = Add(fl, ecx, static_cast<uint32_t>(S4R_blitScratch.step), 32); ecx = t; }
        listB_clippedShadowLoop: /* 18c15640 jl 0x18c15633 */ if (fl.sf != fl.of) goto listB_clippedShadowNext;
         /* 18c15642 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c15644 jl 0x18c1565b */ if (fl.sf != fl.of) goto listB_clippedShadow1Done;
         /* 18c15646 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c1564c jl 0x18c1565b */ if (fl.sf != fl.of) goto listB_clippedShadow1Done;
         /* 18c1564e cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c15654 jge 0x18c1565b */ if (fl.sf == fl.of) goto listB_clippedShadow1Done;
         /* 18c15656 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listB_clippedShadow1Done: /* 18c1565b add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c1565e sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c15664 jl 0x18c15633 */ if (fl.sf != fl.of) goto listB_clippedShadowNext;
         /* 18c15666 neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c15668 jl 0x18c1567f */ if (fl.sf != fl.of) goto listB_clippedShadow2Done;
         /* 18c1566a cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c15670 jl 0x18c1567f */ if (fl.sf != fl.of) goto listB_clippedShadow2Done;
         /* 18c15672 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c15678 jge 0x18c1567f */ if (fl.sf == fl.of) goto listB_clippedShadow2Done;
         /* 18c1567a mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listB_clippedShadow2Done: /* 18c1567f add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c15682 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c15688 jl 0x18c15633 */ if (fl.sf != fl.of) goto listB_clippedShadowNext;
         /* 18c1568a neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c1568c jl 0x18c156a3 */ if (fl.sf != fl.of) goto listB_clippedShadow3Done;
         /* 18c1568e cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c15694 jl 0x18c156a3 */ if (fl.sf != fl.of) goto listB_clippedShadow3Done;
         /* 18c15696 cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c1569c jge 0x18c156a3 */ if (fl.sf == fl.of) goto listB_clippedShadow3Done;
         /* 18c1569e mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listB_clippedShadow3Done: /* 18c156a3 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c156a6 sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c156ac jl 0x18c15633 */ if (fl.sf != fl.of) goto listB_clippedShadowNext;
         /* 18c156ae neg edx */ { uint32_t t = Neg(fl, edx, 32); edx = t; }
         /* 18c156b0 jl 0x18c156c7 */ if (fl.sf != fl.of) goto listB_clippedShadow4Done;
         /* 18c156b2 cmp edi, dword ptr [0x18cb7e44] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipLeft), 32);
         /* 18c156b8 jl 0x18c156c7 */ if (fl.sf != fl.of) goto listB_clippedShadow4Done;
         /* 18c156ba cmp edi, dword ptr [0x18cb7e48] */ (void)Sub(fl, edi, static_cast<uint32_t>(S4R_blitScratch.clipRight), 32);
         /* 18c156c0 jge 0x18c156c7 */ if (fl.sf == fl.of) goto listB_clippedShadow4Done;
         /* 18c156c2 mov word ptr [edi], 0 */ At<uint16_t>((edi)) = static_cast<uint16_t>(0x0u);
        listB_clippedShadow4Done: /* 18c156c7 add edi, 2 */ { uint32_t t = Add(fl, edi, 0x2u, 32); edi = t; }
         /* 18c156ca sub ecx, 0x10000 */ { uint32_t t = Sub(fl, ecx, 0x10000u, 32); ecx = t; }
         /* 18c156d0 jmp 0x18c15640 */ goto listB_clippedShadowLoop;
        listB_clippedBlitEnd: /* 18c156d5 popal */ edi = At<uint32_t>(esp); esi = At<uint32_t>(esp + 4u); ebp = At<uint32_t>(esp + 8u); ebx = At<uint32_t>(esp + 16u); edx = At<uint32_t>(esp + 20u); ecx = At<uint32_t>(esp + 24u); eax = At<uint32_t>(esp + 28u); esp += 32u;
        listB_advanceEntry: /* 18c156d6 mov eax, dword ptr [ebp - 0x18] */ eax = static_cast<uint32_t>(f.row);
         /* 18c156d9 mov edx, dword ptr [ebp - 0x28] */ edx = static_cast<uint32_t>(f.rowCellIndex);
         /* 18c156dc mov ecx, dword ptr [0x18c7630c] */ ecx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_drawState) + 0x8))));
         /* 18c156e2 inc eax */ { uint32_t t = Inc(fl, eax, 32); eax = t; }
         /* 18c156e3 add edx, 0x14 */ { uint32_t t = Add(fl, edx, 0x14u, 32); edx = t; }
         /* 18c156e6 cmp eax, ecx */ (void)Sub(fl, eax, ecx, 32);
         /* 18c156e8 mov dword ptr [ebp - 0x18], eax */ f.row = static_cast<decltype(f.row)>(eax);
         /* 18c156eb mov dword ptr [ebp - 0x28], edx */ f.rowCellIndex = static_cast<decltype(f.rowCellIndex)>(edx);
         /* 18c156ee jl 0x18c14fe5 */ if (fl.sf != fl.of) goto listB_nextEntry;
        rowLoopSetup: /* 18c156f4 mov al, byte ptr [0x18c39079] */ eax = (eax & 0xFFFFFF00u) | ((static_cast<uint32_t>(At<uint8_t>(((GFX_ADDR(S4R_viewState) + 0x89))))) & 0xFFu);
         /* 18c156f9 test al, al */ (void)Logic(fl, (eax & 0xFFu) & (eax & 0xFFu), 8);
         /* 18c156fb je 0x18c158c6 */ if (fl.zf) return false; /* exit: skips the row loop, Finish at 0x18C158C6 */
         /* 18c15701 mov eax, dword ptr [0x18c76760] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_engineCallbacks) + 0x24))));
         /* 18c15706 test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c15708 je 0x18c158c6 */ if (fl.zf) return false; /* exit: skips the row loop, Finish at 0x18C158C6 */
         /* 18c1570e mov eax, dword ptr [0x18c76764] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_engineCallbacks) + 0x28))));
         /* 18c15713 test eax, eax */ (void)Logic(fl, eax & eax, 32);
         /* 18c15715 je 0x18c158c6 */ if (fl.zf) return false; /* exit: skips the row loop, Finish at 0x18C158C6 */
         /* 18c1571b mov ecx, dword ptr [0x18c39020] */ ecx = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_viewState) + 0x30))));
         /* 18c15721 mov eax, dword ptr [ebp - 0x74] */ eax = static_cast<uint32_t>(f.heightOffset);
         /* 18c15724 mov edx, dword ptr [ebp - 0x90] */ edx = static_cast<uint32_t>(f.rowSpan);
         /* 18c1572a shl ecx, 0x10 */ { uint32_t t = ecx << 16; ecx = t; }
         /* 18c1572d sub eax, ecx */ { uint32_t t = Sub(fl, eax, ecx, 32); eax = t; }
         /* 18c1572f mov dword ptr [ebp - 0xc], eax */ f.screenY = static_cast<decltype(f.screenY)>(eax);
         /* 18c15732 mov eax, dword ptr [0x18c39018] */ eax = static_cast<uint32_t>(At<uint32_t>(((GFX_ADDR(S4R_viewState) + 0x28))));
         /* 18c15737 lea ecx, [eax - 7] */ ecx = (eax + 0xfffffff9u);
         /* 18c1573a lea eax, [eax + edx + 0x10] */ eax = (eax + edx + 0x10u);
         /* 18c1573e cmp ecx, eax */ (void)Sub(fl, ecx, eax, 32);
         /* 18c15740 mov dword ptr [ebp - 0x18], ecx */ f.row = static_cast<decltype(f.row)>(ecx);
         /* 18c15743 jge 0x18c158c6 */ if (fl.sf == fl.of) return false; /* exit: skips the row loop, Finish at 0x18C158C6 */
         /* 18c15749 mov edi, ecx */ edi = ecx;
         /* 18c1574b imul edi, dword ptr [ebp - 0x38] */ { uint32_t t = (edi * static_cast<uint32_t>(f.stride)); edi = t; }
         /* 18c1574f mov dword ptr [ebp - 0x28], edi */ f.rowCellIndex = static_cast<decltype(f.rowCellIndex)>(edi);
         /* 18c15752 jmp 0x18c15757 */ return true; /* exit: Finish row loop at 0x18C15757 (edi = rowCellIndex, row in f.row) */
}

} /* namespace engine::gfxengine::drawobjects */
