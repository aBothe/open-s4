/*
 * Lists.cpp - GfxEngine.dll 0x18C13011..0x18C13FF4, the flush of the two lists of DrawObjects (Pieces::Lists): first the
 * object list (Frame::list, count listCount), then the top list (Frame::top, count topCount).
 *
 * The object list has three kinds of entry by id:
 *   0xFFFFFFFF (-1) the sprite with word sizes; the cache key is the counter less 1000000 (18C13088);
 *   0xFFFFFFFE (-2) the sprite with byte sizes; the palette of the entry is copied first (18C137B3);
 *   any other id   an object: the info callback (fastcall, id, -1) and slot 2 (18C13F6A).
 * The -1 and -2 entries go to the cache helper (0x18C0AC40, engine::gfxengine::objectdraw::ObjectDrawCacheEntry::Run) when the flag 0x02 of
 * [0x18C38FCC] is set, otherwise they are shaded (0x18C22F30) and drawn by the software blit.
 *
 * The blit bodies (listing 18C1314D..18C133EB unclipped, 18C133F4..18C137AA clipped) are inline assembly, generated from
 * the listing. The -2 entries run the same two bodies (18C13907..18C13BA5 and 18C13BAE..18C13F64, identical after the
 * branch targets are normalised). The bodies read and write only S4R_blitScratch, the surface
 * and the scratch copies, which the C++ preambles set up here.
 */
#include "engine/gfxengine/ObjectProcSlot.hpp"
#include "engine/gfxengine/PixelShade.hpp"
#include <stddef.h>
#include <stdint.h>
#include "engine/gfxengine/GfxVariables.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/drawobjects/BlitScratch.hpp"
#include "msvc6.h"
#include "engine/IGfxEngine.hpp"
#include "engine/gfxengine/ExportGlobals.hpp"
#include "engine/gfxengine/GfxEngineGlobals.hpp"
#include "engine/gfxengine/GfxHardwareState.hpp"
#include "engine/gfxengine/drawobjects/Frame.hpp"
#include "engine/gfxengine/drawobjects/ObjectRecord.hpp"
#include "engine/gfxengine/drawobjects/Pieces.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawCacheEntry.hpp"
#include "engine/gfxengine/objectdraw/ObjectDrawGlobals.hpp"

namespace engine::gfxengine::drawobjects {

namespace {

/* the ids of the sprite entries of the object list (the id is stored as an unsigned value) */
constexpr uint32_t kIdWordSizes = 0xFFFFFFFFu; /* -1 */
constexpr uint32_t kIdByteSizes = 0xFFFFFFFEu; /* -2 */

/* the cache key counter starts at 11000000 (0xA7D8C0, the value of [ebp-0x50]) and counts one per list entry */
constexpr uint32_t kKeyCounterStart = 0xA7D8C0u;
/* the key of a -1 entry is the counter less 1000000 (add 0xFFF0BDC0 at 18C13088) */
constexpr uint32_t kWordKeyOffset = 1000000u;

/* the flag of [0x18C38FCC] that sends the entries to the cache helper */
constexpr uint8_t kCacheFlag = 0x02;

/* the info block of a top draw is built at ebp-0x368 (inside the column map: columnMap starts at ebp-0x498) */
constexpr uint32_t kInfoBlockOffset = Frame::kColumns - 0x368;

/* the 16 bytes of a palette row copy, the 0x180-byte copy of the palette source */
constexpr uint32_t kSourceDwords = 0x60;
constexpr uint32_t kRowDwords = 0x10;

using Slot1Proc = void(CC_CDECL *)(uint32_t drawArgument, uint32_t xy, uint32_t yOnly, uint32_t info);
using Slot2Proc = void(CC_CDECL *)(uint32_t drawArgument, int32_t x, int32_t y, uint32_t info);

Slot1Proc TopDrawProc()
{
    return reinterpret_cast<Slot1Proc>(static_cast<uintptr_t>(GfxHardwareState::ObjectProc(ObjectProcSlot::MapObject)));
}

Slot2Proc ListDrawProc()
{
    return reinterpret_cast<Slot2Proc>(static_cast<uintptr_t>(GfxHardwareState::ObjectProc(ObjectProcSlot::Ship)));
}

/* the address held in a 32-bit field */
uintptr_t AddressOf(uint32_t value) { return static_cast<uintptr_t>(value); }

const uint8_t *HeaderOf(int32_t field) { return reinterpret_cast<const uint8_t *>(AddressOf(static_cast<uint32_t>(field))); }

uint16_t ReadWord(const uint8_t *address) { return *reinterpret_cast<const uint16_t *>(address); }

void WriteDword(uint8_t *address, uint32_t value) { *reinterpret_cast<uint32_t *>(address) = value; }

void CopyDwords(uint32_t *dst, const uint32_t *src, uint32_t count)
{
    for (uint32_t i = 0; i < count; ++i) {
        dst[i] = src[i];
    }
}

/* the colour key of the entry: (shadeValue & 0xFF) * 0x10101, as the listing builds it in esi */
uint32_t ShadeKey(uint32_t shadeValue)
{
    const uint32_t shade = shadeValue & 0xFFu;
    return (shade << 16) + (shade << 8) + shade;
}

/* the fill bodies: the unclipped one (18C1314D..18C133EB) and the clipped one (18C133F4..18C137AA) */
__attribute__((noinline)) void FillUnclipped()
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n\t"
        "pushal\n\t"
        "mov ebx, dword ptr [_S4R_blitScratch+28]\n\t"
        "cmp ebx, dword ptr [_S4R_renderConfig+20]\n\t"
        "jge LBlitEnd\n\t"
        "add ebx, dword ptr [_S4R_blitScratch+20]\n\t"
        "jl LBlitEnd\n\t"
        "mov edi, dword ptr [_S4R_surfaceState+12]\n\t"
        "mov esi, dword ptr [_S4R_blitScratch+4]\n\t"
        "mov ebp, dword ptr [_S4R_blitScratch+0]\n\t"
        "xor edx, edx\n\t"
        "mov eax, dword ptr [_S4R_blitScratch+28]\n\t"
        "dec eax\n\t"
        "imul eax, dword ptr [_S4R_surfaceState+4]\n\t"
        "add edi, eax\n\t"
        "add edi, dword ptr [_S4R_blitScratch+40]\n\t"
        "add edi, dword ptr [_S4R_blitScratch+40]\n\t"
        "mov dword ptr [_S4R_blitScratch+48], edi\n\t"
        "mov dword ptr [_S4R_blitScratch+52], esi\n\t"
        "mov dword ptr [_S4R_blitScratch+56], 0\n\t"
        "xor eax, eax\n\t"
        "mov ebx, dword ptr [_S4R_blitScratch+8]\n\t"
        "mov dword ptr [_S4R_blitScratch+60], ebx\n\t"
        "mov ecx, dword ptr [_S4R_renderMask]\n\t"
        "mov dword ptr [_S4R_blitScratch+64], ecx\n\t"
        "mov dword ptr [_S4R_blitScratch+68], ecx\n\t"
        "jmp LNextRow\n\t"
        "LDropRow:\n\t"
        "mov dword ptr [_S4R_blitScratch+64], edx\n\t"
        "cmp ebx, 0\n\t"
        "jg LDropByte\n\t"
        "add ebx, dword ptr [_S4R_blitScratch+8]\n\t"
        "jmp LDropByte\n\t"
        "LDropRun:\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "test al, al\n\t"
        "je LBlitEnd\n\t"
        "sub ebx, eax\n\t"
        "jle LRowDropped\n\t"
        "LDropByte:\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "cmp al, 1\n\t"
        "jbe LDropRun\n\t"
        "dec ebx\n\t"
        "jg LDropByte\n\t"
        "LRowDropped:\n\t"
        "mov dword ptr [_S4R_blitScratch+52], esi\n\t"
        "jmp LStepSourceRow\n\t"
        "LNextRow:\n\t"
        "xor ebx, ebx\n\t"
        "LNextRowKeepColumns:\n\t"
        "mov edi, dword ptr [_S4R_blitScratch+48]\n\t"
        "mov ecx, dword ptr [_S4R_renderMask]\n\t"
        "mov edx, dword ptr [_S4R_blitScratch+64]\n\t"
        "LStepSourceRow:\n\t"
        "add edx, dword ptr [_S4R_blitScratch+44]\n\t"
        "jl LDropRow\n\t"
        "add edi, dword ptr [_S4R_surfaceState+4]\n\t"
        "inc dword ptr [_S4R_blitScratch+28]\n\t"
        "add ebx, dword ptr [_S4R_blitScratch+8]\n\t"
        "sub edx, 0x10000\n\t"
        "jl LNewSourceRow\n\t"
        "sub edx, dword ptr [_S4R_blitScratch+44]\n\t"
        "mov esi, dword ptr [_S4R_blitScratch+52]\n\t"
        "mov dword ptr [_S4R_blitScratch+64], edx\n\t"
        "mov edx, dword ptr [_S4R_blitScratch+56]\n\t"
        "mov dword ptr [_S4R_blitScratch+48], edi\n\t"
        "mov ebx, dword ptr [_S4R_blitScratch+60]\n\t"
        "mov ecx, dword ptr [_S4R_blitScratch+68]\n\t"
        "jmp LRowPositioned\n\t"
        "LNewSourceRow:\n\t"
        "mov dword ptr [_S4R_blitScratch+64], edx\n\t"
        "mov dword ptr [_S4R_blitScratch+48], edi\n\t"
        "mov eax, dword ptr [_S4R_blitScratch+8]\n\t"
        "sub eax, ebx\n\t"
        "imul eax, dword ptr [_S4R_blitScratch+44]\n\t"
        "mov edx, ecx\n\t"
        "add edx, 0x10000\n\t"
        "add edx, eax\n\t"
        "shr edx, 0x10\n\t"
        "add cx, ax\n\t"
        "mov dword ptr [_S4R_blitScratch+56], edx\n\t"
        "mov dword ptr [_S4R_blitScratch+60], ebx\n\t"
        "mov dword ptr [_S4R_blitScratch+68], ecx\n\t"
        "mov dword ptr [_S4R_blitScratch+52], esi\n\t"
        "xor eax, eax\n\t"
        "LRowPositioned:\n\t"
        "lea edi, [edi + edx*2]\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+32]\n\t"
        "jl LClipLeftCode\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+36]\n\t"
        "jge LBlitEnd\n\t"
        "LNextCode:\n\t"
        "dec ebx\n\t"
        "jl LNextRow\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "cmp al, 1\n\t"
        "jb LTransparentRun\n\t"
        "je LShadowRun\n\t"
        "add ecx, dword ptr [_S4R_blitScratch+44]\n\t"
        "LFillRun:\n\t"
        "jl LNextCode\n\t"
        "mov dx, word ptr [ebp + eax*2]\n\t"
        "mov word ptr [edi], dx\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LNextCode\n\t"
        "mov word ptr [edi], dx\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LNextCode\n\t"
        "mov word ptr [edi], dx\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LNextCode\n\t"
        "mov word ptr [edi], dx\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jmp LFillRun\n\t"
        "LClipLeftRun:\n\t"
        "inc ebx\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "test al, al\n\t"
        "je LBlitEnd\n\t"
        "sub ebx, eax\n\t"
        "jl LNextRowKeepColumns\n\t"
        "LClipLeftCode:\n\t"
        "dec ebx\n\t"
        "jl LNextRow\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "cmp al, 1\n\t"
        "jbe LClipLeftRun\n\t"
        "jmp LClipLeftCode\n\t"
        "LTransparentRun:\n\t"
        "inc ebx\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "sub ebx, eax\n\t"
        "jl LNextRowKeepColumns\n\t"
        "imul eax, dword ptr [_S4R_blitScratch+44]\n\t"
        "mov edx, ecx\n\t"
        "add edx, 0x10000\n\t"
        "add edx, eax\n\t"
        "shr edx, 0x10\n\t"
        "add cx, ax\n\t"
        "lea edi, [edi + edx*2]\n\t"
        "xor eax, eax\n\t"
        "jmp LNextCode\n\t"
        "LShadowRun:\n\t"
        "inc ebx\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "test al, al\n\t"
        "je LBlitEnd\n\t"
        "sub ebx, eax\n\t"
        "imul eax, dword ptr [_S4R_blitScratch+44]\n\t"
        "mov edx, ecx\n\t"
        "mov ebp, dword ptr [_S4R_blitScratch+28]\n\t"
        "add edx, 0x10000\n\t"
        "shl ebp, 1\n\t"
        "add edx, eax\n\t"
        "add cx, ax\n\t"
        "mov eax, edi\n\t"
        "shr edx, 0x10\n\t"
        "and ebp, 2\n\t"
        "and eax, 2\n\t"
        "xor ebp, eax\n\t"
        "lea ebp, [edi + edx*2]\n\t"
        "je LShadowQuads\n\t"
        "dec edx\n\t"
        "add edi, 2\n\t"
        "LShadowQuads:\n\t"
        "cmp edx, 8\n\t"
        "jl LShadowPairs\n\t"
        "mov word ptr [edi], 0\n\t"
        "mov word ptr [edi + 4], 0\n\t"
        "mov word ptr [edi + 8], 0\n\t"
        "mov word ptr [edi + 0xc], 0\n\t"
        "sub edx, 8\n\t"
        "add edi, 0x10\n\t"
        "jmp LShadowQuads\n\t"
        "LShadowPairs:\n\t"
        "dec edx\n\t"
        "jl LShadowDone\n\t"
        "mov word ptr [edi], 0\n\t"
        "dec edx\n\t"
        "add edi, 4\n\t"
        "jmp LShadowPairs\n\t"
        "LShadowDone:\n\t"
        "mov edi, ebp\n\t"
        "xor eax, eax\n\t"
        "mov ebp, dword ptr [_S4R_blitScratch+0]\n\t"
        "jmp LNextCode\n\t"
        "LBlitEnd:\n\t"
        "popal\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "memory", "cc");
}

__attribute__((noinline)) void FillClipped()
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n\t"
        "pushal\n\t"
        "mov ebx, dword ptr [_S4R_blitScratch+28]\n\t"
        "cmp ebx, dword ptr [_S4R_renderConfig+20]\n\t"
        "jge LClippedBlitEnd\n\t"
        "add ebx, dword ptr [_S4R_blitScratch+20]\n\t"
        "jl LClippedBlitEnd\n\t"
        "mov ebx, dword ptr [_S4R_blitScratch+40]\n\t"
        "cmp ebx, dword ptr [_S4R_renderConfig+16]\n\t"
        "jge LClippedBlitEnd\n\t"
        "add ebx, dword ptr [_S4R_blitScratch+16]\n\t"
        "jl LClippedBlitEnd\n\t"
        "mov edi, dword ptr [_S4R_surfaceState+12]\n\t"
        "mov esi, dword ptr [_S4R_blitScratch+4]\n\t"
        "mov ebp, dword ptr [_S4R_blitScratch+0]\n\t"
        "xor edx, edx\n\t"
        "mov eax, dword ptr [_S4R_blitScratch+28]\n\t"
        "dec eax\n\t"
        "imul eax, dword ptr [_S4R_surfaceState+4]\n\t"
        "add edi, eax\n\t"
        "mov dword ptr [_S4R_blitScratch+72], edi\n\t"
        "add edi, dword ptr [_S4R_blitScratch+40]\n\t"
        "add edi, dword ptr [_S4R_blitScratch+40]\n\t"
        "mov dword ptr [_S4R_blitScratch+48], edi\n\t"
        "mov dword ptr [_S4R_blitScratch+52], esi\n\t"
        "mov dword ptr [_S4R_blitScratch+56], 0\n\t"
        "xor eax, eax\n\t"
        "mov ebx, dword ptr [_S4R_blitScratch+8]\n\t"
        "mov dword ptr [_S4R_blitScratch+60], ebx\n\t"
        "mov dword ptr [_S4R_blitScratch+68], ecx\n\t"
        "mov ecx, dword ptr [_S4R_renderMask]\n\t"
        "mov dword ptr [_S4R_blitScratch+64], ecx\n\t"
        "mov dword ptr [_S4R_blitScratch+68], ecx\n\t"
        "jmp LClippedNextRow\n\t"
        "LClippedDropRow:\n\t"
        "mov dword ptr [_S4R_blitScratch+64], edx\n\t"
        "cmp ebx, 0\n\t"
        "jg LClippedDropByte\n\t"
        "add ebx, dword ptr [_S4R_blitScratch+8]\n\t"
        "jmp LClippedDropByte\n\t"
        "LClippedDropRun:\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "test al, al\n\t"
        "je LClippedBlitEnd\n\t"
        "sub ebx, eax\n\t"
        "jle LClippedRowDropped\n\t"
        "LClippedDropByte:\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "cmp al, 1\n\t"
        "jbe LClippedDropRun\n\t"
        "dec ebx\n\t"
        "jg LClippedDropByte\n\t"
        "LClippedRowDropped:\n\t"
        "mov dword ptr [_S4R_blitScratch+52], esi\n\t"
        "jmp LClippedStepSourceRow\n\t"
        "LClippedNextRow:\n\t"
        "xor ebx, ebx\n\t"
        "LClippedNextRowKeepColumns:\n\t"
        "mov edi, dword ptr [_S4R_blitScratch+48]\n\t"
        "mov ecx, dword ptr [_S4R_renderMask]\n\t"
        "mov edx, dword ptr [_S4R_blitScratch+64]\n\t"
        "LClippedStepSourceRow:\n\t"
        "add edx, dword ptr [_S4R_blitScratch+44]\n\t"
        "jl LClippedDropRow\n\t"
        "add edi, dword ptr [_S4R_surfaceState+4]\n\t"
        "mov eax, dword ptr [_S4R_blitScratch+72]\n\t"
        "add eax, dword ptr [_S4R_surfaceState+4]\n\t"
        "mov dword ptr [_S4R_blitScratch+72], eax\n\t"
        "cmp eax, dword ptr [_S4R_blitScratch+32]\n\t"
        "jge LClippedLeftSet\n\t"
        "mov eax, dword ptr [_S4R_blitScratch+32]\n\t"
        "LClippedLeftSet:\n\t"
        "mov dword ptr [_S4R_blitScratch+76], eax\n\t"
        "add eax, dword ptr [_S4R_drawState]\n\t"
        "cmp eax, dword ptr [_S4R_blitScratch+36]\n\t"
        "jl LClippedRightSet\n\t"
        "mov eax, dword ptr [_S4R_blitScratch+36]\n\t"
        "LClippedRightSet:\n\t"
        "mov dword ptr [_S4R_blitScratch+80], eax\n\t"
        "inc dword ptr [_S4R_blitScratch+28]\n\t"
        "xor eax, eax\n\t"
        "add ebx, dword ptr [_S4R_blitScratch+8]\n\t"
        "sub edx, 0x10000\n\t"
        "jl LClippedNewSourceRow\n\t"
        "sub edx, dword ptr [_S4R_blitScratch+44]\n\t"
        "mov esi, dword ptr [_S4R_blitScratch+52]\n\t"
        "mov dword ptr [_S4R_blitScratch+64], edx\n\t"
        "mov edx, dword ptr [_S4R_blitScratch+56]\n\t"
        "mov dword ptr [_S4R_blitScratch+48], edi\n\t"
        "mov ebx, dword ptr [_S4R_blitScratch+60]\n\t"
        "mov ecx, dword ptr [_S4R_blitScratch+68]\n\t"
        "jmp LClippedRowPositioned\n\t"
        "LClippedNewSourceRow:\n\t"
        "mov dword ptr [_S4R_blitScratch+64], edx\n\t"
        "mov dword ptr [_S4R_blitScratch+48], edi\n\t"
        "mov eax, dword ptr [_S4R_blitScratch+8]\n\t"
        "sub eax, ebx\n\t"
        "imul eax, dword ptr [_S4R_blitScratch+44]\n\t"
        "mov edx, ecx\n\t"
        "add edx, 0x10000\n\t"
        "add edx, eax\n\t"
        "shr edx, 0x10\n\t"
        "add cx, ax\n\t"
        "mov dword ptr [_S4R_blitScratch+56], edx\n\t"
        "mov dword ptr [_S4R_blitScratch+60], ebx\n\t"
        "mov dword ptr [_S4R_blitScratch+68], ecx\n\t"
        "mov dword ptr [_S4R_blitScratch+52], esi\n\t"
        "xor eax, eax\n\t"
        "LClippedRowPositioned:\n\t"
        "lea edi, [edi + edx*2]\n\t"
        "mov edx, dword ptr [_S4R_blitScratch+32]\n\t"
        "add edx, dword ptr [_S4R_drawState]\n\t"
        "cmp edi, edx\n\t"
        "jl LClippedLeftOfLine\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+36]\n\t"
        "jge LClippedBlitEnd\n\t"
        "LClippedNextCode:\n\t"
        "dec ebx\n\t"
        "jl LClippedNextRow\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "cmp al, 1\n\t"
        "jb LClippedTransparentRun\n\t"
        "je LClippedShadowRun\n\t"
        "add ecx, dword ptr [_S4R_blitScratch+44]\n\t"
        "LClippedFillRun:\n\t"
        "jl LClippedNextCode\n\t"
        "mov dx, word ptr [ebp + eax*2]\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+76]\n\t"
        "jl LClippedPixel1Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+80]\n\t"
        "jge LClippedPixel1Done\n\t"
        "mov word ptr [edi], dx\n\t"
        "LClippedPixel1Done:\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LClippedNextCode\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+76]\n\t"
        "jl LClippedPixel2Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+80]\n\t"
        "jge LClippedPixel2Done\n\t"
        "mov word ptr [edi], dx\n\t"
        "LClippedPixel2Done:\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LClippedNextCode\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+76]\n\t"
        "jl LClippedPixel3Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+80]\n\t"
        "jge LClippedPixel3Done\n\t"
        "mov word ptr [edi], dx\n\t"
        "LClippedPixel3Done:\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LClippedNextCode\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+76]\n\t"
        "jl LClippedPixel4Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+80]\n\t"
        "jge LClippedPixel4Done\n\t"
        "mov word ptr [edi], dx\n\t"
        "LClippedPixel4Done:\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jmp LClippedFillRun\n\t"
        "LClippedLeftOfLine:\n\t"
        "mov eax, dword ptr [_S4R_blitScratch+28]\n\t"
        "cmp eax, dword ptr [_S4R_blitScratch+24]\n\t"
        "mov eax, 0\n\t"
        "jg LClippedNextCode\n\t"
        "jmp LClippedSkipLeftCode\n\t"
        "LClippedSkipLeftRun:\n\t"
        "inc ebx\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "test al, al\n\t"
        "je LClippedBlitEnd\n\t"
        "sub ebx, eax\n\t"
        "jl LClippedNextRowKeepColumns\n\t"
        "LClippedSkipLeftCode:\n\t"
        "dec ebx\n\t"
        "jl LClippedNextRow\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "cmp al, 1\n\t"
        "jbe LClippedSkipLeftRun\n\t"
        "jmp LClippedSkipLeftCode\n\t"
        "LClippedTransparentRun:\n\t"
        "inc ebx\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "sub ebx, eax\n\t"
        "jl LClippedNextRowKeepColumns\n\t"
        "imul eax, dword ptr [_S4R_blitScratch+44]\n\t"
        "mov edx, ecx\n\t"
        "add edx, 0x10000\n\t"
        "add edx, eax\n\t"
        "shr edx, 0x10\n\t"
        "add cx, ax\n\t"
        "lea edi, [edi + edx*2]\n\t"
        "xor eax, eax\n\t"
        "jmp LClippedNextCode\n\t"
        "LClippedShadowRun:\n\t"
        "inc ebx\n\t"
        "mov al, byte ptr [esi]\n\t"
        "inc esi\n\t"
        "test al, al\n\t"
        "je LClippedBlitEnd\n\t"
        "sub ebx, eax\n\t"
        "mov edx, edi\n\t"
        "inc eax\n\t"
        "and edx, 2\n\t"
        "jne LClippedShadowPhase\n\t"
        "dec edx\n\t"
        "LClippedShadowPhase:\n\t"
        "test dword ptr [_S4R_blitScratch+28], 1\n\t"
        "je LClippedShadowNext\n\t"
        "neg edx\n\t"
        "LClippedShadowNext:\n\t"
        "dec eax\n\t"
        "je LClippedNextCode\n\t"
        "add ecx, dword ptr [_S4R_blitScratch+44]\n\t"
        "LClippedShadowLoop:\n\t"
        "jl LClippedShadowNext\n\t"
        "neg edx\n\t"
        "jl LClippedShadow1Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+76]\n\t"
        "jl LClippedShadow1Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+80]\n\t"
        "jge LClippedShadow1Done\n\t"
        "mov word ptr [edi], 0\n\t"
        "LClippedShadow1Done:\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LClippedShadowNext\n\t"
        "neg edx\n\t"
        "jl LClippedShadow2Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+76]\n\t"
        "jl LClippedShadow2Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+80]\n\t"
        "jge LClippedShadow2Done\n\t"
        "mov word ptr [edi], 0\n\t"
        "LClippedShadow2Done:\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LClippedShadowNext\n\t"
        "neg edx\n\t"
        "jl LClippedShadow3Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+76]\n\t"
        "jl LClippedShadow3Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+80]\n\t"
        "jge LClippedShadow3Done\n\t"
        "mov word ptr [edi], 0\n\t"
        "LClippedShadow3Done:\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jl LClippedShadowNext\n\t"
        "neg edx\n\t"
        "jl LClippedShadow4Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+76]\n\t"
        "jl LClippedShadow4Done\n\t"
        "cmp edi, dword ptr [_S4R_blitScratch+80]\n\t"
        "jge LClippedShadow4Done\n\t"
        "mov word ptr [edi], 0\n\t"
        "LClippedShadow4Done:\n\t"
        "add edi, 2\n\t"
        "sub ecx, 0x10000\n\t"
        "jmp LClippedShadowLoop\n\t"
        "LClippedBlitEnd:\n\t"
        "popal\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "memory", "cc");
}

/* the blit state of a -1 entry (18C13107..18C1314D); true when the entry is clipped (18C13137, 18C13147) */
bool SetupWordBlit(const ListDraw &entry, uint32_t palette)
{
    const uint8_t *header = HeaderOf(entry.imageKey);
    const int32_t cols = ReadWord(header);
    const int32_t rows = ReadWord(header + 2);
    const int32_t *sizes = objectdraw::ObjectDrawGlobals::Sizes();

    S4R_blitScratch.palette = palette;
    S4R_blitScratch.stream = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(header + 0xC));
    S4R_blitScratch.cols = cols;
    S4R_blitScratch.rows = rows;
    S4R_blitScratch.width = sizes[cols];
    S4R_blitScratch.height = sizes[rows];
    S4R_blitScratch.yLimit = 0;
    S4R_blitScratch.y = entry.y >> 16;
    S4R_blitScratch.surfaceMin = objectdraw::ObjectDrawGlobals::SurfaceMin();
    S4R_blitScratch.surfaceMax = objectdraw::ObjectDrawGlobals::SurfaceMax();
    S4R_blitScratch.x = entry.x >> 16;
    S4R_blitScratch.step = *objectdraw::ObjectDrawGlobals::Step();

    return S4R_blitScratch.x < 0 || S4R_blitScratch.x + S4R_blitScratch.width >= objectdraw::ObjectDrawGlobals::ClipRight();
}

/* the blit state of a -2 entry (18C13875..18C138F1); true when the entry is clipped (18C138F1, 18C13901) */
bool SetupByteBlit(const ListDraw &entry, uint32_t palette)
{
    const uint8_t *header = HeaderOf(entry.imageKey);
    const int32_t cols = header[0];
    const int32_t rows = header[1];
    const int32_t *sizes = objectdraw::ObjectDrawGlobals::Sizes();

    S4R_blitScratch.palette = palette;
    S4R_blitScratch.stream = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(header + 8));
    S4R_blitScratch.cols = cols;
    S4R_blitScratch.rows = rows;
    S4R_blitScratch.width = sizes[cols];
    S4R_blitScratch.height = sizes[rows];
    S4R_blitScratch.yLimit = 0;
    S4R_blitScratch.y = entry.y;
    S4R_blitScratch.surfaceMin = objectdraw::ObjectDrawGlobals::SurfaceMin();
    S4R_blitScratch.surfaceMax = objectdraw::ObjectDrawGlobals::SurfaceMax();
    S4R_blitScratch.x = entry.x;
    S4R_blitScratch.step = *objectdraw::ObjectDrawGlobals::Step();

    return S4R_blitScratch.x < 0 || S4R_blitScratch.x + S4R_blitScratch.width >= objectdraw::ObjectDrawGlobals::ClipRight();
}

void RunFill(bool clipped)
{
    if (clipped) {
        FillClipped();
    } else {
        FillUnclipped();
    }
}

/* a -1 entry: the cache helper when the flag is set (18C13038), else the shade and the software blit (18C1309C) */
void DrawWordEntry(const ListDraw &entry, uint32_t key)
{
    const uint8_t *header = HeaderOf(entry.imageKey);
    if ((GraphicsFlagsByte() & kCacheFlag) != 0) {
        const uint8_t *stream = header + 0xC;
        engine::gfxengine::objectdraw::ObjectDrawCacheEntry::Run(
            key - kWordKeyOffset, reinterpret_cast<uint16_t *>(AddressOf(static_cast<uint32_t>(entry.palette))),
            stream, ReadWord(header), ReadWord(header + 2), static_cast<float>(entry.x), static_cast<float>(entry.y),
            ShadeKey(entry.shadeFactor), 0, 0, 0);
        return;
    }
    /* the shade factor is the whole shadeFactor (18C1309C) */
    uint32_t palette = static_cast<uint32_t>(entry.palette);
    PixelShade::Scale(reinterpret_cast<uint16_t **>(&palette), static_cast<int32_t>(entry.shadeFactor));
    RunFill(SetupWordBlit(entry, palette));
}

/* a -2 entry: the palette copies (18C137B3..18C13807), then the cache helper (18C13822) or the shade and the blit (18C13866) */
void DrawByteEntry(const ListDraw &entry, uint32_t key)
{
    const uint8_t *header = HeaderOf(entry.imageKey);
    const uint32_t shade = static_cast<uint32_t>(static_cast<int32_t>(entry.shadeFactor) >> 16);
    const uint32_t *source = reinterpret_cast<const uint32_t *>(AddressOf(static_cast<uint32_t>(entry.palette)));

    /* the copies of 18C137B3..18C13807: the 0x180-byte palette source, the shade's palette row and the row at shade+8 */
    CopyDwords(reinterpret_cast<uint32_t *>(objectdraw::ObjectDrawGlobals::ScaleSource()), source, kSourceDwords);
    const uint32_t *paletteRow = reinterpret_cast<const uint32_t *>(objectdraw::ObjectDrawGlobals::PaletteRow(shade));
    CopyDwords(reinterpret_cast<uint32_t *>(objectdraw::ObjectDrawGlobals::PaletteCopy()), paletteRow, kRowDwords);
    /* (shade + 8) * 64 bytes on, in 32-bit arithmetic as the listing's shl and add */
    const uint32_t *recordRow = reinterpret_cast<const uint32_t *>(
        AddressOf(static_cast<uint32_t>(entry.palette) + ((shade + 8u) << 6)));
    CopyDwords(reinterpret_cast<uint32_t *>(objectdraw::ObjectDrawGlobals::RecordCopy()), recordRow, kRowDwords);

    if ((GraphicsFlagsByte() & kCacheFlag) != 0) {
        const uint8_t *stream = header + 8;
        engine::gfxengine::objectdraw::ObjectDrawCacheEntry::Run(
            key, reinterpret_cast<uint16_t *>(objectdraw::ObjectDrawGlobals::ScaleSource()), stream, header[0], header[1],
            static_cast<float>(entry.x), static_cast<float>(entry.y), ShadeKey(entry.shadeFactor), 0, 0, 0);
        return;
    }
    /* the palette starts at the scaled source (18C13807), the factor is shadeFactor & 0xFF (18C13866) */
    uint32_t palette = static_cast<uint32_t>(AddressOf(GFX_ADDR(S4R_rowScratch)));
    PixelShade::Scale(reinterpret_cast<uint16_t **>(&palette), static_cast<int32_t>(entry.shadeFactor & 0xFFu));
    RunFill(SetupByteBlit(entry, palette));
}

/* an object entry: the info callback (ecx = id, edx = -1; 18C13F6A) and slot 2 (shadeFactor, x, y, info) */
void DrawObjectEntry(const ListDraw &entry)
{
    const SGfxObjectInfo *info = ExportGlobals::ObjectInfoProc()(entry.id, -1);
    ListDrawProc()(entry.shadeFactor, entry.x, entry.y, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(info)));
}

} /* namespace */

void Pieces::Lists(Frame &frame)
{
    /* the object list (18C13011..18C13F89) */
    for (int32_t i = 0; i < frame.listCount; ++i) {
        const ListDraw &entry = frame.list[i];
        const uint32_t key = kKeyCounterStart + static_cast<uint32_t>(i);
        if (entry.id == kIdWordSizes) {
            DrawWordEntry(entry, key);
        } else if (entry.id == kIdByteSizes) {
            DrawByteEntry(entry, key);
        } else {
            DrawObjectEntry(entry);
        }
    }

    /* the top list (18C13FA6..18C13FF4): slot 1 with the info block at ebp-0x368 */
    ObjectRecord *const info = reinterpret_cast<ObjectRecord *>(&frame.columnMap[kInfoBlockOffset]); /* a record inside the frame */
    for (int32_t i = 0; i < frame.topCount; ++i) {
        const TopDraw &topDraw = frame.top[i];
        info->stream = topDraw.stream;
        info->data = topDraw.data;
        info->unknown016 = 0; /* ebp-0x352 */
        TopDrawProc()(topDraw.shadeFactor, topDraw.xy << 16, topDraw.xy & 0xFFFF0000u, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(info)));
    }
}

} /* namespace engine::gfxengine::drawobjects */
