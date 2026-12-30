/* GuiBlitB.cpp - the three blit routines of GuiEngine2 (0x18801BD0, 0x18801DA0, 0x18801F70), transcribed instruction by
 * instruction from the listing. The two grey blitters are GNU inline asm (Intel syntax) in naked functions: their stack
 * frames, pushal/popal blocks, register use, scratch globals and ret (cdecl, the caller pops the arguments) are those of
 * the original, and the comment after each instruction is its address in GuiEngine2.dll. FrameRect16 is C++.
 */
#include "engine/guiengine/blit/GuiRampTables.hpp"
#include "engine/guiengine/blit/GuiBlitB.hpp"
#include "engine/guiengine/GuiEngineGlobals.hpp"

/* The scratch words of the two grey blitters: the asm stores its arguments and running values here, as the original does in its own
 * data (the original address is in each comment). C names, so that the asm can use them. */
extern "C" {
__attribute__((used)) int32_t S4RGui_Rle555GreyDst; /* 0x1880B574 */
__attribute__((used)) int32_t S4RGui_Rle555GreyPalette; /* 0x1880B578 */
__attribute__((used)) int32_t S4RGui_Rle565GreyStride; /* 0x1880B594 */
__attribute__((used)) int32_t S4RGui_Rle555GreySpare; /* 0x1880B5A4 */
__attribute__((used)) int32_t S4RGui_Rle555GreyStream; /* 0x1880B5A8 */
__attribute__((used)) int32_t S4RGui_Rle565GreyDst; /* 0x1880B5FC */
__attribute__((used)) int32_t S4RGui_Rle565GreyStream; /* 0x1880B608 */
__attribute__((used)) int32_t S4RGui_Rle565GreySpare; /* 0x1880B61C */
__attribute__((used)) int32_t S4RGui_Rle565GreyWidth; /* 0x1880B6B8 */
__attribute__((used)) int32_t S4RGui_Rle555GreyWidth; /* 0x1880B6E4 */
__attribute__((used)) int32_t S4RGui_Rle565GreyPalette; /* 0x1880B730 */
__attribute__((used)) int32_t S4RGui_Rle555GreyStride; /* 0x1880B7B0 */
}

namespace engine::guiengine::blit {

/* 0x18801BD0 (cdecl, ret, 6 stack arguments, the caller pops them): the stream is decoded into the rows at dst
 *   arg +0x08 palette (16-bit 555 entries) -> 0x1880B578; +0x0C stream -> 0x1880B5A8; +0x10 dst -> 0x1880B574;
 *   +0x14 dstStride (bytes) -> 0x1880B7B0; +0x18 width (pixels) -> 0x1880B6E4; +0x1C spare -> 0x1880B5A4 (stored only).
 *   Stream codes, read as bytes: 0 = skip count bytes (dst untouched); 1 = zero count pixels (count 0 ends the blit;
 *   the zero run is not clipped at the row end, as the original); >1 = palette[code] is turned to grey:
 *   r + g + b of the 555 entry indexes RampTable96 (0x1880B648, value sum / 3) and the result is v * 0x421 (word store).
 */
__attribute__((naked)) void GuiBlitB::BlitRle555Grey(const uint16_t *palette, const uint8_t *stream, uint16_t *dst, int32_t dstStride, int32_t width, int32_t spare)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n\t"
        "push ebp\t# 18801bd0\n\t"
        "mov ebp, esp\t# 18801bd1\n\t"
        "mov eax, dword ptr [ebp + 8]\t# 18801bd3\n\t"
        "mov ecx, dword ptr [ebp + 0x10]\t# 18801bd6\n\t"
        "mov edx, dword ptr [ebp + 0xc]\t# 18801bd9\n\t"
        "mov dword ptr [_S4RGui_Rle555GreyPalette], eax\t# 18801bdc\n\t"
        "mov eax, dword ptr [ebp + 0x14]\t# 18801be1\n\t"
        "mov dword ptr [_S4RGui_Rle555GreyDst], ecx\t# 18801be4\n\t"
        "mov ecx, dword ptr [ebp + 0x18]\t# 18801bea\n\t"
        "mov dword ptr [_S4RGui_Rle555GreyStream], edx\t# 18801bed\n\t"
        "mov edx, dword ptr [ebp + 0x1c]\t# 18801bf3\n\t"
        "push ebx\t# 18801bf6\n\t"
        "push esi\t# 18801bf7\n\t"
        "push edi\t# 18801bf8\n\t"
        "mov dword ptr [_S4RGui_Rle555GreyStride], eax\t# 18801bf9\n\t"
        "mov dword ptr [_S4RGui_Rle555GreyWidth], ecx\t# 18801bfe\n\t"
        "mov dword ptr [_S4RGui_Rle555GreySpare], edx\t# 18801c04\n\t"
        "pushal\t# 18801c0a\n\t"
        "mov ebp, dword ptr [_S4RGui_Rle555GreyPalette]\t# 18801c0b\n\t"
        "mov esi, dword ptr [_S4RGui_Rle555GreyStream]\t# 18801c11\n\t"
        "mov edi, dword ptr [_S4RGui_Rle555GreyDst]\t# 18801c17\n\t"
        "mov edx, 0xffffffff\t# 18801c1d\n\t"
        "mov ecx, dword ptr [_S4RGui_Rle555GreyWidth]\t# 18801c22\n\t"
        "xor eax, eax\t# 18801c28\n\t"
        "jmp R555_18801c6d\t# 18801c2a\n\t"
        "R555_18801c2c:\n\t"
        "inc edx\t# 18801c2c\n\t"
        "push edx\t# 18801c2d\n\t"
        "mov bx, word ptr [ebp + eax*2]\t# 18801c2e\n\t"
        "mov eax, ebx\t# 18801c33\n\t"
        "mov edx, ebx\t# 18801c35\n\t"
        "and eax, 0x7c00\t# 18801c37\n\t"
        "and edx, 0x3e0\t# 18801c3c\n\t"
        "shr eax, 0xa\t# 18801c42\n\t"
        "shr edx, 5\t# 18801c45\n\t"
        "and ebx, 0x1f\t# 18801c48\n\t"
        "add eax, edx\t# 18801c4b\n\t"
        "add ebx, eax\t# 18801c4d\n\t"
        "mov bl, byte ptr [ebx + _S4RGui_RampTable96]\t# 18801c4f\n\t"
        "mov eax, ebx\t# 18801c55\n\t"
        "mov edx, ebx\t# 18801c57\n\t"
        "shl eax, 0xa\t# 18801c59\n\t"
        "shl edx, 5\t# 18801c5c\n\t"
        "add ebx, eax\t# 18801c5f\n\t"
        "add ebx, edx\t# 18801c61\n\t"
        "pop edx\t# 18801c63\n\t"
        "xor eax, eax\t# 18801c64\n\t"
        "dec ecx\t# 18801c66\n\t"
        "mov word ptr [edi + edx*2], bx\t# 18801c67\n\t"
        "je R555_18801ca1\t# 18801c6b\n\t"
        "R555_18801c6d:\n\t"
        "mov al, byte ptr [esi]\t# 18801c6d\n\t"
        "inc esi\t# 18801c6f\n\t"
        "cmp al, 1\t# 18801c70\n\t"
        "ja R555_18801c2c\t# 18801c72\n\t"
        "je R555_18801cb4\t# 18801c74\n\t"
        "mov bl, byte ptr [esi]\t# 18801c76\n\t"
        "and ebx, 0xff\t# 18801c78\n\t"
        "inc esi\t# 18801c7e\n\t"
        "cmp ebx, ecx\t# 18801c7f\n\t"
        "jbe R555_18801c96\t# 18801c81\n\t"
        "sub ebx, ecx\t# 18801c83\n\t"
        "mov edx, 0xffffffff\t# 18801c85\n\t"
        "mov ecx, dword ptr [_S4RGui_Rle555GreyWidth]\t# 18801c8a\n\t"
        "add edi, dword ptr [_S4RGui_Rle555GreyStride]\t# 18801c90\n\t"
        "R555_18801c96:\n\t"
        "add edx, ebx\t# 18801c96\n\t"
        "sub ecx, ebx\t# 18801c98\n\t"
        "jmp R555_18801c9d\t# 18801c9a\n\t"
        "R555_18801c9c:\n\t"
        "dec edx\t# 18801c9c\n\t"
        "R555_18801c9d:\n\t"
        "test ecx, ecx\t# 18801c9d\n\t"
        "jg R555_18801c6d\t# 18801c9f\n\t"
        "R555_18801ca1:\n\t"
        "add edi, dword ptr [_S4RGui_Rle555GreyStride]\t# 18801ca1\n\t"
        "mov ecx, dword ptr [_S4RGui_Rle555GreyWidth]\t# 18801ca7\n\t"
        "mov edx, 0xffffffff\t# 18801cad\n\t"
        "jmp R555_18801c6d\t# 18801cb2\n\t"
        "R555_18801cb4:\n\t"
        "mov bl, byte ptr [esi]\t# 18801cb4\n\t"
        "and ebx, 0xff\t# 18801cb6\n\t"
        "je R555_18801d97\t# 18801cbc\n\t"
        "inc esi\t# 18801cc2\n\t"
        "inc edx\t# 18801cc3\n\t"
        "sub ecx, ebx\t# 18801cc4\n\t"
        "cmp ebx, 0x10\t# 18801cc6\n\t"
        "jb R555_18801d7e\t# 18801cc9\n\t"
        "push edi\t# 18801ccf\n\t"
        "lea edi, [edi + edx*2]\t# 18801cd0\n\t"
        "test edi, 3\t# 18801cd3\n\t"
        "je R555_18801d30\t# 18801cd9\n\t"
        "R555_18801cdb:\n\t"
        "mov word ptr [edi], 0\t# 18801cdb\n\t"
        "mov dword ptr [edi + 2], 0\t# 18801ce0\n\t"
        "mov dword ptr [edi + 6], 0\t# 18801ce7\n\t"
        "mov dword ptr [edi + 0xa], 0\t# 18801cee\n\t"
        "mov dword ptr [edi + 0xe], 0\t# 18801cf5\n\t"
        "mov dword ptr [edi + 0x12], 0\t# 18801cfc\n\t"
        "mov dword ptr [edi + 0x16], 0\t# 18801d03\n\t"
        "mov dword ptr [edi + 0x1a], 0\t# 18801d0a\n\t"
        "mov word ptr [edi + 0x1e], 0\t# 18801d11\n\t"
        "sub ebx, 0x10\t# 18801d17\n\t"
        "add edi, 0x20\t# 18801d1a\n\t"
        "add edx, 0x10\t# 18801d1d\n\t"
        "cmp ebx, 0x10\t# 18801d20\n\t"
        "jae R555_18801cdb\t# 18801d23\n\t"
        "pop edi\t# 18801d25\n\t"
        "test ebx, ebx\t# 18801d26\n\t"
        "je R555_18801c9c\t# 18801d28\n\t"
        "jmp R555_18801d7e\t# 18801d2e\n\t"
        "R555_18801d30:\n\t"
        "mov dword ptr [edi], 0\t# 18801d30\n\t"
        "mov dword ptr [edi + 4], 0\t# 18801d36\n\t"
        "mov dword ptr [edi + 8], 0\t# 18801d3d\n\t"
        "mov dword ptr [edi + 0xc], 0\t# 18801d44\n\t"
        "mov dword ptr [edi + 0x10], 0\t# 18801d4b\n\t"
        "mov dword ptr [edi + 0x14], 0\t# 18801d52\n\t"
        "mov dword ptr [edi + 0x18], 0\t# 18801d59\n\t"
        "mov dword ptr [edi + 0x1c], 0\t# 18801d60\n\t"
        "sub ebx, 0x10\t# 18801d67\n\t"
        "add edi, 0x20\t# 18801d6a\n\t"
        "add edx, 0x10\t# 18801d6d\n\t"
        "cmp ebx, 0x10\t# 18801d70\n\t"
        "jae R555_18801d30\t# 18801d73\n\t"
        "pop edi\t# 18801d75\n\t"
        "test ebx, ebx\t# 18801d76\n\t"
        "je R555_18801c9c\t# 18801d78\n\t"
        "R555_18801d7e:\n\t"
        "mov word ptr [edi + edx*2], 0\t# 18801d7e\n\t"
        "inc edx\t# 18801d84\n\t"
        "dec ebx\t# 18801d85\n\t"
        "jne R555_18801d7e\t# 18801d86\n\t"
        "jmp R555_18801c9c\t# 18801d88\n\t"
        "R555_18801d8d:\n\t"
        "mov word ptr [edi + edx*2], 0\t# 18801d8d\n\t"
        "inc edx\t# 18801d93\n\t"
        "dec ecx\t# 18801d94\n\t"
        "jne R555_18801d8d\t# 18801d95\n\t"
        "R555_18801d97:\n\t"
        "popal\t# 18801d97\n\t"
        "pop edi\t# 18801d98\n\t"
        "pop esi\t# 18801d99\n\t"
        "pop ebx\t# 18801d9a\n\t"
        "pop ebp\t# 18801d9b\n\t"
        "ret\t# 18801d9c\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "memory", "cc");
}

/* 0x18801DA0 (cdecl, ret, 6 stack arguments): the 565 twin of BlitRle555Grey (0x18801BD0).
 *   arg +0x08 palette -> 0x1880B730; +0x0C stream -> 0x1880B608; +0x10 dst -> 0x1880B5FC;
 *   +0x14 dstStride -> 0x1880B594; +0x18 width -> 0x1880B6B8; +0x1C spare -> 0x1880B61C (stored only).
 *   Same codes. A pixel is grey as r (5 bits) + g (6 bits) + b (5 bits) indexes RampTable96; the result is v * 0x841.
 */
__attribute__((naked)) void GuiBlitB::BlitRle565Grey(const uint16_t *palette, const uint8_t *stream, uint16_t *dst, int32_t dstStride, int32_t width, int32_t spare)
{
    __asm__ __volatile__(
        ".intel_syntax noprefix\n\t"
        "push ebp\t# 18801da0\n\t"
        "mov ebp, esp\t# 18801da1\n\t"
        "mov eax, dword ptr [ebp + 8]\t# 18801da3\n\t"
        "mov ecx, dword ptr [ebp + 0x10]\t# 18801da6\n\t"
        "mov edx, dword ptr [ebp + 0xc]\t# 18801da9\n\t"
        "mov dword ptr [_S4RGui_Rle565GreyPalette], eax\t# 18801dac\n\t"
        "mov eax, dword ptr [ebp + 0x14]\t# 18801db1\n\t"
        "mov dword ptr [_S4RGui_Rle565GreyDst], ecx\t# 18801db4\n\t"
        "mov ecx, dword ptr [ebp + 0x18]\t# 18801dba\n\t"
        "mov dword ptr [_S4RGui_Rle565GreyStream], edx\t# 18801dbd\n\t"
        "mov edx, dword ptr [ebp + 0x1c]\t# 18801dc3\n\t"
        "push ebx\t# 18801dc6\n\t"
        "push esi\t# 18801dc7\n\t"
        "push edi\t# 18801dc8\n\t"
        "mov dword ptr [_S4RGui_Rle565GreyStride], eax\t# 18801dc9\n\t"
        "mov dword ptr [_S4RGui_Rle565GreyWidth], ecx\t# 18801dce\n\t"
        "mov dword ptr [_S4RGui_Rle565GreySpare], edx\t# 18801dd4\n\t"
        "pushal\t# 18801dda\n\t"
        "mov ebp, dword ptr [_S4RGui_Rle565GreyPalette]\t# 18801ddb\n\t"
        "mov esi, dword ptr [_S4RGui_Rle565GreyStream]\t# 18801de1\n\t"
        "mov edi, dword ptr [_S4RGui_Rle565GreyDst]\t# 18801de7\n\t"
        "mov edx, 0xffffffff\t# 18801ded\n\t"
        "mov ecx, dword ptr [_S4RGui_Rle565GreyWidth]\t# 18801df2\n\t"
        "xor eax, eax\t# 18801df8\n\t"
        "jmp R565_18801e3d\t# 18801dfa\n\t"
        "R565_18801dfc:\n\t"
        "inc edx\t# 18801dfc\n\t"
        "push edx\t# 18801dfd\n\t"
        "mov bx, word ptr [ebp + eax*2]\t# 18801dfe\n\t"
        "mov eax, ebx\t# 18801e03\n\t"
        "mov edx, ebx\t# 18801e05\n\t"
        "and eax, 0xf800\t# 18801e07\n\t"
        "and edx, 0x7e0\t# 18801e0c\n\t"
        "shr eax, 0xb\t# 18801e12\n\t"
        "shr edx, 6\t# 18801e15\n\t"
        "and ebx, 0x1f\t# 18801e18\n\t"
        "add eax, edx\t# 18801e1b\n\t"
        "add ebx, eax\t# 18801e1d\n\t"
        "mov bl, byte ptr [ebx + _S4RGui_RampTable96]\t# 18801e1f\n\t"
        "mov eax, ebx\t# 18801e25\n\t"
        "mov edx, ebx\t# 18801e27\n\t"
        "shl eax, 0xb\t# 18801e29\n\t"
        "shl edx, 6\t# 18801e2c\n\t"
        "add ebx, eax\t# 18801e2f\n\t"
        "add ebx, edx\t# 18801e31\n\t"
        "pop edx\t# 18801e33\n\t"
        "xor eax, eax\t# 18801e34\n\t"
        "dec ecx\t# 18801e36\n\t"
        "mov word ptr [edi + edx*2], bx\t# 18801e37\n\t"
        "je R565_18801e71\t# 18801e3b\n\t"
        "R565_18801e3d:\n\t"
        "mov al, byte ptr [esi]\t# 18801e3d\n\t"
        "inc esi\t# 18801e3f\n\t"
        "cmp al, 1\t# 18801e40\n\t"
        "ja R565_18801dfc\t# 18801e42\n\t"
        "je R565_18801e84\t# 18801e44\n\t"
        "mov bl, byte ptr [esi]\t# 18801e46\n\t"
        "and ebx, 0xff\t# 18801e48\n\t"
        "inc esi\t# 18801e4e\n\t"
        "cmp ebx, ecx\t# 18801e4f\n\t"
        "jbe R565_18801e66\t# 18801e51\n\t"
        "sub ebx, ecx\t# 18801e53\n\t"
        "mov edx, 0xffffffff\t# 18801e55\n\t"
        "mov ecx, dword ptr [_S4RGui_Rle565GreyWidth]\t# 18801e5a\n\t"
        "add edi, dword ptr [_S4RGui_Rle565GreyStride]\t# 18801e60\n\t"
        "R565_18801e66:\n\t"
        "add edx, ebx\t# 18801e66\n\t"
        "sub ecx, ebx\t# 18801e68\n\t"
        "jmp R565_18801e6d\t# 18801e6a\n\t"
        "R565_18801e6c:\n\t"
        "dec edx\t# 18801e6c\n\t"
        "R565_18801e6d:\n\t"
        "test ecx, ecx\t# 18801e6d\n\t"
        "jg R565_18801e3d\t# 18801e6f\n\t"
        "R565_18801e71:\n\t"
        "add edi, dword ptr [_S4RGui_Rle565GreyStride]\t# 18801e71\n\t"
        "mov ecx, dword ptr [_S4RGui_Rle565GreyWidth]\t# 18801e77\n\t"
        "mov edx, 0xffffffff\t# 18801e7d\n\t"
        "jmp R565_18801e3d\t# 18801e82\n\t"
        "R565_18801e84:\n\t"
        "mov bl, byte ptr [esi]\t# 18801e84\n\t"
        "and ebx, 0xff\t# 18801e86\n\t"
        "je R565_18801f67\t# 18801e8c\n\t"
        "inc esi\t# 18801e92\n\t"
        "inc edx\t# 18801e93\n\t"
        "sub ecx, ebx\t# 18801e94\n\t"
        "cmp ebx, 0x10\t# 18801e96\n\t"
        "jb R565_18801f4e\t# 18801e99\n\t"
        "push edi\t# 18801e9f\n\t"
        "lea edi, [edi + edx*2]\t# 18801ea0\n\t"
        "test edi, 3\t# 18801ea3\n\t"
        "je R565_18801f00\t# 18801ea9\n\t"
        "R565_18801eab:\n\t"
        "mov word ptr [edi], 0\t# 18801eab\n\t"
        "mov dword ptr [edi + 2], 0\t# 18801eb0\n\t"
        "mov dword ptr [edi + 6], 0\t# 18801eb7\n\t"
        "mov dword ptr [edi + 0xa], 0\t# 18801ebe\n\t"
        "mov dword ptr [edi + 0xe], 0\t# 18801ec5\n\t"
        "mov dword ptr [edi + 0x12], 0\t# 18801ecc\n\t"
        "mov dword ptr [edi + 0x16], 0\t# 18801ed3\n\t"
        "mov dword ptr [edi + 0x1a], 0\t# 18801eda\n\t"
        "mov word ptr [edi + 0x1e], 0\t# 18801ee1\n\t"
        "sub ebx, 0x10\t# 18801ee7\n\t"
        "add edi, 0x20\t# 18801eea\n\t"
        "add edx, 0x10\t# 18801eed\n\t"
        "cmp ebx, 0x10\t# 18801ef0\n\t"
        "jae R565_18801eab\t# 18801ef3\n\t"
        "pop edi\t# 18801ef5\n\t"
        "test ebx, ebx\t# 18801ef6\n\t"
        "je R565_18801e6c\t# 18801ef8\n\t"
        "jmp R565_18801f4e\t# 18801efe\n\t"
        "R565_18801f00:\n\t"
        "mov dword ptr [edi], 0\t# 18801f00\n\t"
        "mov dword ptr [edi + 4], 0\t# 18801f06\n\t"
        "mov dword ptr [edi + 8], 0\t# 18801f0d\n\t"
        "mov dword ptr [edi + 0xc], 0\t# 18801f14\n\t"
        "mov dword ptr [edi + 0x10], 0\t# 18801f1b\n\t"
        "mov dword ptr [edi + 0x14], 0\t# 18801f22\n\t"
        "mov dword ptr [edi + 0x18], 0\t# 18801f29\n\t"
        "mov dword ptr [edi + 0x1c], 0\t# 18801f30\n\t"
        "sub ebx, 0x10\t# 18801f37\n\t"
        "add edi, 0x20\t# 18801f3a\n\t"
        "add edx, 0x10\t# 18801f3d\n\t"
        "cmp ebx, 0x10\t# 18801f40\n\t"
        "jae R565_18801f00\t# 18801f43\n\t"
        "pop edi\t# 18801f45\n\t"
        "test ebx, ebx\t# 18801f46\n\t"
        "je R565_18801e6c\t# 18801f48\n\t"
        "R565_18801f4e:\n\t"
        "mov word ptr [edi + edx*2], 0\t# 18801f4e\n\t"
        "inc edx\t# 18801f54\n\t"
        "dec ebx\t# 18801f55\n\t"
        "jne R565_18801f4e\t# 18801f56\n\t"
        "jmp R565_18801e6c\t# 18801f58\n\t"
        "R565_18801f5d:\n\t"
        "mov word ptr [edi + edx*2], 0\t# 18801f5d\n\t"
        "inc edx\t# 18801f63\n\t"
        "dec ecx\t# 18801f64\n\t"
        "jne R565_18801f5d\t# 18801f65\n\t"
        "R565_18801f67:\n\t"
        "popal\t# 18801f67\n\t"
        "pop edi\t# 18801f68\n\t"
        "pop esi\t# 18801f69\n\t"
        "pop ebx\t# 18801f6a\n\t"
        "pop ebp\t# 18801f6b\n\t"
        "ret\t# 18801f6c\n\t"
        ".att_syntax prefix\n\t"
        :
        :
        : "memory", "cc");
}

/* 0x18801F70 (cdecl, ret, 7 stack arguments): draws the outline of a rectangle of 16-bit pixels.
 *   arg +0x08 dstBase -> 0x1880B628; +0x0C stride (bytes) -> 0x1880B718; +0x10 x0 (pixels) -> 0x1880B580;
 *   +0x14 y0 -> 0x1880B6B4; +0x18 xEnd -> 0x1880B6F8; +0x1C y1 -> 0x1880B5B0; +0x20 colour (word) -> 0x1880B6EC.
 *   Row y0 is filled from x0 to xEnd (both inclusive); rows y0+1 .. y1 get their first and last pixel; row y1 is filled
 *   from x0+1 to xEnd. With y1 == y0 only the first row is written.
 *
 * Listing (the Frame* names are its scratch words 0x1880B580..0x1880B718, which only this routine uses):
 *   18801F70  push ebp
 *   18801F71  mov ebp, esp
 *   18801F73  mov eax, dword [ebp + 0x14]
 *   18801F76  mov ecx, dword [ebp + 0x1c]
 *   18801F79  mov edx, dword [ebp + 0x10]
 *   18801F7C  mov dword [FrameY0], eax
 *   18801F81  mov eax, dword [ebp + 0x18]
 *   18801F84  mov dword [FrameY1], ecx
 *   18801F8A  mov ecx, dword [ebp + 0xc]
 *   18801F8D  mov dword [FrameX0], edx
 *   18801F93  mov dx, word [ebp + 0x20]
 *   18801F97  mov dword [FrameXEnd], eax
 *   18801F9C  mov eax, dword [ebp + 8]
 *   18801F9F  push ebx
 *   18801FA0  push esi
 *   18801FA1  push edi
 *   18801FA2  mov dword [FrameStride], ecx
 *   18801FA8  mov word [FrameColour], dx
 *   18801FAF  mov dword [FrameBase], eax
 *   18801FB4  pushal
 *   18801FB5  mov edi, dword [FrameBase]
 *   18801FBB  mov eax, dword [FrameY0]
 *   18801FC0  imul eax, dword [FrameStride]
 *   18801FC7  add edi, eax
 *   18801FC9  add edi, dword [FrameX0]
 *   18801FCF  mov cx, word [FrameColour]
 *   18801FD6  add edi, dword [FrameX0]
 *   18801FDC  mov ebx, edi
 *   18801FDE  mov esi, edi
 *   18801FE0  mov eax, dword [FrameXEnd]
 *   18801FE5  sub eax, dword [FrameX0]
 *   18801FEB  add esi, eax
 *   18801FED  add esi, eax
 *   FR_18801fef:
 *   18801FEF  mov word [edi], cx
 *   18801FF2  add edi, 2
 *   18801FF5  cmp edi, esi
 *   18801FF7  jle FR_18801fef
 *   18801FF9  mov edi, ebx
 *   18801FFB  mov edx, dword [FrameY1]
 *   18802001  sub edx, dword [FrameY0]
 *   18802007  je FR_18802028
 *   FR_18802009:
 *   18802009  add esi, dword [FrameStride]
 *   1880200F  add edi, dword [FrameStride]
 *   18802015  mov word [edi], cx
 *   18802018  mov word [esi], cx
 *   1880201B  dec edx
 *   1880201C  jg FR_18802009
 *   FR_1880201e:
 *   1880201E  add edi, 2
 *   18802021  mov word [edi], cx
 *   18802024  cmp edi, esi
 *   18802026  jl FR_1880201e
 *   FR_18802028:
 *   18802028  popal
 *   18802029  pop edi
 *   1880202A  pop esi
 *   1880202B  pop ebx
 *   1880202C  pop ebp
 *   1880202D  ret */
void GuiBlitB::FrameRect16(uint8_t *dstBase, int32_t stride, int32_t x0, int32_t y0, int32_t xEnd, int32_t y1, uint16_t colour)
{
    uint32_t left = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(dstBase)) +
                    static_cast<uint32_t>(y0) * static_cast<uint32_t>(stride) + 2u * static_cast<uint32_t>(x0);
    uint32_t right = left + 2u * static_cast<uint32_t>(xEnd - x0);
    const auto put = [colour](uint32_t address) { *reinterpret_cast<uint16_t *>(static_cast<uintptr_t>(address)) = colour; };

    /* the top row, at least one pixel */
    uint32_t pixel = left;
    do {
        put(pixel);
        pixel += 2;
    } while (static_cast<int32_t>(pixel) <= static_cast<int32_t>(right));

    int32_t rows = static_cast<int32_t>(static_cast<uint32_t>(y1) - static_cast<uint32_t>(y0));
    if (rows == 0)
        return;
    /* the sides; with y1 < y0 one row, as in the original */
    do {
        right += static_cast<uint32_t>(stride);
        left += static_cast<uint32_t>(stride);
        put(left);
        put(right);
    } while (rows-- > 1);
    /* the bottom row */
    do {
        left += 2;
        put(left);
    } while (static_cast<int32_t>(left) < static_cast<int32_t>(right));
}

} /* namespace engine::guiengine::blit */
