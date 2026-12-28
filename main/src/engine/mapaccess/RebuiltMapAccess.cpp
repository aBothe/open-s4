/*
 * RebuiltMapAccess.cpp - the rebuilt exports and helpers of MapAccess.dll (engine::mapaccess::RebuiltMapAccess).
 * Each function keeps the listing's order of stores and reads. Windows and OLE functions are called directly; the DLL's own IAT slots are used for operator new and delete.
 */
#include "engine/ExeImage.hpp"
#include "engine/WinApi.hpp"
#include <windows.h>
#include <oleauto.h>
#include "engine/WinApi.hpp"
#include <oleauto.h>
#include <string.h>
#include "engine/mapaccess/RebuiltMapAccess.hpp"
#include "engine/mapaccess/MapCatalog.hpp"
#include "io/PackedDecoder.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* the DLL's import slots (MapAccess.dll, see its import table) */
const uintptr_t kIatOperatorDelete = 0x19C07104;      /* MSVCRT ??3@YAXPAX@Z */
const uintptr_t kIatOperatorNew = 0x19C07100;         /* MSVCRT ??2@YAPAXI@Z (0x19C06366 jumps through it) */

typedef void (CC_CDECL *OperatorDeleteFn)(void *block);
typedef void *(CC_CDECL *OperatorNewFn)(unsigned size);

/* 0x19C06366: operator new (through the IAT slot), used for the chunk buffer of CheckChunkCrc */
void *AllocBlock(unsigned size)
{
    return ((OperatorNewFn)IAT_PTR(kIatOperatorNew))(size);
}

/* 0x19C06360: operator delete (through the IAT slot), used for the five buffers */
void FreeBlock(void *block)
{
    if (block != NULL)
        ((OperatorDeleteFn)IAT_PTR(kIatOperatorDelete))(block);
}

/* the decoder's tables of the exe (PK_FIRST_GROUPS / PK_FIRST_SORTED in io/PackedDecoder.cpp) */
const uint32_t *FirstGroupTable() { return reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x00667B60)); }
const uint32_t *FirstSortedTable() { return reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x00667BE0)); }

/* 0x19C030D0 (the object, 0x98 bytes) and 0x19C052D0 (the state, as io::PackedDecoder::Construct): the window (0x10000 bytes, its
   last 0x100 zeroed), the counts (0x224 bytes, zeroed), the groups and the sorted symbols (the first table), an empty bit buffer.
   Allocation: the DLL's own (AllocBlock). Returns NULL when an allocation fails, with the earlier blocks freed */
io::PackedDecoder *NewPackedDecoder()
{
    io::PackedDecoder *dec = static_cast<io::PackedDecoder *>(AllocBlock(sizeof(io::PackedDecoder)));
    if (dec == NULL)
        return NULL;
    dec->window = static_cast<uint8_t *>(AllocBlock(0x10000));
    if (dec->window == NULL) {
        FreeBlock(dec);
        return NULL;
    }
    for (unsigned i = 0xFF00; i < 0x10000; i++)
        dec->window[i] = 0;
    dec->pos = 0;
    dec->counts = static_cast<uint16_t *>(AllocBlock(0x224));
    if (dec->counts == NULL) {
        FreeBlock(dec->window);
        FreeBlock(dec);
        return NULL;
    }
    for (unsigned i = 0; i < 0x224 / 4; i++)
        reinterpret_cast<uint32_t *>(dec->counts)[i] = 0;
    for (unsigned i = 0; i < 32; i++)
        dec->groups[i] = FirstGroupTable()[i];
    dec->sorted = static_cast<uint16_t *>(AllocBlock(0x224));
    if (dec->sorted == NULL) {
        FreeBlock(dec->counts);
        FreeBlock(dec->window);
        FreeBlock(dec);
        return NULL;
    }
    for (unsigned i = 0; i < 0x224 / 4; i++)
        reinterpret_cast<uint32_t *>(dec->sorted)[i] = FirstSortedTable()[i];
    dec->bits = 0;
    dec->nbits = 0;
    return dec;
}

/* 0x19C03110 + 0x19C05340: frees the sorted symbols, the counts and the window, then the object (as io::PackedDecoder::Destruct) */
void DeletePackedDecoder(io::PackedDecoder *dec)
{
    if (dec == NULL)
        return;
    FreeBlock(dec->sorted);
    FreeBlock(dec->counts);
    FreeBlock(dec->window);
    FreeBlock(dec);
}

/* MultiByteToWideChar(0, 1, src, -1, wide, 0x50) followed by SysAllocString(wide): the BSTR of an ANSI string (listing: the
   0x50-wide-character call in 0x19C01ED0 and the fallback calls). The return value of the conversion is not used. */
uint16_t *AnsiToBstr(const char *src, uint16_t *wide)
{
    engine::winapi::kernel32::MultiByteToWideChar(0, 1, src, -1, reinterpret_cast<LPWSTR>(wide), 0x50);
    return reinterpret_cast<uint16_t *>(engine::winapi::oleaut32::SysAllocString(reinterpret_cast<const OLECHAR *>(wide)));
}

/* words of the listing that ResetGlobals clears and that no other rebuilt function reads (names by use; no string or RTTI
 * names them, and the listing shows no reader of them in the rebuilt code) */
inline int &StateWord058() { return GAME_VAR(int, 0x19C0A058); }
inline int &StateWord060() { return GAME_VAR(int, 0x19C0A060); }
inline int &StateWord064() { return GAME_VAR(int, 0x19C0A064); }
inline int &StateWord068() { return GAME_VAR(int, 0x19C0A068); }
inline int &StateWordB4() { return GAME_VAR(int, 0x19C0A0B4); }

} /* namespace */

/* 0x19C01120 (stdcall, no arguments; ret 0): mov eax, 0x69 */
int RebuiltMapAccess::GetMapAccessInterfaceVersion()
{
    return 0x69;
}

/* 0x19C01E70 (stdcall, no arguments; ret 0): call 0x19C01090; jmp 0x19C01020 (which ends in ret) */
void RebuiltMapAccess::CloseMapFile()
{
    ReleaseBuffers();
    ResetGlobals();
}

/* 0x19C01E80 (stdcall, one argument; ret 4): *out = (open ? [0x19C0A074] : 0). neg/sbb turn the flag into a mask. */
void RebuiltMapAccess::GetNumberOfPlayers(int *out)
{
    *out = Open() != 0 ? NumberOfPlayers() : 0;
}

/* 0x19C01EA0 (stdcall, one argument; ret 4): if open, *out = the setup count of the catalog (0x19C029F0), else *out = 0 */
void RebuiltMapAccess::GetNumberOfSetups(int *out)
{
    if (Open() != 0)
        *out = static_cast<int>(MapCatalog::Instance().GetSetupCount());
    else
        *out = 0;
}

/* 0x19C02090 (stdcall, five arguments; ret 0x14). Success: a = [0x19C0A07C], b = [0x19C0A070], c = [0x19C0A084], d = [0x19C0A078],
   e = 1 when [0x19C0A0AC] and [0x19C0A0B0] are both zero, else 0. Not open: all five outputs are 0. */
void RebuiltMapAccess::GetMapData(int *a, int *b, int *c, int *d, int *e)
{
    if (Open() == 0) {
        *d = 0;
        *c = 0;
        *b = 0;
        *a = 0;
        *e = 0;
        return;
    }
    *a = MapDataA();
    *b = MapDataB();
    *c = MapDataC();
    *d = MapDataD();
    if (FlagAC() == 0 && FlagB0() == 0)
        *e = 1;
    else
        *e = 0;
}

/* 0x19C02130 (stdcall, three arguments; ret 0xC). If the raw preview buffer and [0x19C09030] are set: width = height = [0x19C09030],
   the VARIANT becomes a byref with vt 0x4012 (VT_BYREF | 0x12) pointing at the buffer (the union at +8). Else every output is 0. */
void RebuiltMapAccess::GetPreviewMapRawData(int *width, int *height, VARIANT *image)
{
    if (PreviewRaw() != NULL && PreviewSize() != 0) {
        *height = static_cast<int>(PreviewSize());
        *width = static_cast<int>(PreviewSize());
        image->byref = PreviewRaw();
        image->vt = 0x4012;
        return;
    }
    image->byref = NULL;
    image->vt = 0;
    *height = 0;
    *width = 0;
}

/* 0x19C02210 (stdcall, one argument; ret 4): *out = [0x19C0A0A0] */
void RebuiltMapAccess::IsEditorMap(int *out)
{
    *out = IsEditor();
}

/* 0x19C02220 (stdcall, one argument; ret 4): *out = [0x19C0A0A8] */
void RebuiltMapAccess::IsCampaignMap(int *out)
{
    *out = IsCampaign();
}

/* 0x19C02230 (stdcall, index and out; ret 8). index 0..3 with the open flag and a text pointer: the ANSI text (cb -1, 0x4000 wide
   characters) is converted; else the fallback text (0x50 wide characters). The result is a new BSTR in *out.
   The listing's jump table at 0x19C022D0 maps index n to the text at 0x19C0A090 + 4 * n. */
void RebuiltMapAccess::GetDescriptionText(int index, uint16_t **out)
{
    uint16_t wide[0x4000];
    const char *src = NULL;
    if (Open() != 0 && index >= 0 && index <= 3)
        src = DescriptionText(static_cast<unsigned>(index));
    if (src != NULL)
        engine::winapi::kernel32::MultiByteToWideChar(0, 1, src, -1, reinterpret_cast<LPWSTR>(wide), 0x4000);
    else
        engine::winapi::kernel32::MultiByteToWideChar(0, 1, FallbackText(), -1, reinterpret_cast<LPWSTR>(wide), 0x50);
    *out = reinterpret_cast<uint16_t *>(engine::winapi::oleaut32::SysAllocString(reinterpret_cast<const OLECHAR *>(wide)));
}

/* 0x19C022E0 (stdcall, two arguments; ret 8). Open: a = the word at 0x19C0A05A (zero-extended), b = [0x19C0A05C] & 0xFFFF.
   Not open: both 0. */
void RebuiltMapAccess::GetDataChecksums(int *checksumA, int *checksumB)
{
    if (Open() != 0) {
        *checksumA = static_cast<int>(ChecksumA());
        *checksumB = static_cast<int>(ChecksumB() & 0xFFFF);
        return;
    }
    *checksumB = 0;
    *checksumA = 0;
}

/* 0x19C01090 (cdecl, no arguments; ret 0): clears [0x19C0A0A0], [0x19C0A0A8] and the open flag, then frees and clears the
   five buffers in the order 0x19C0A08C, 0x19C0A090, 0x19C0A094, 0x19C0A098, 0x19C0A09C */
void RebuiltMapAccess::ReleaseBuffers()
{
    IsEditor() = 0;
    IsCampaign() = 0;
    Open() = 0;
    FreeBlock(PreviewRaw());
    PreviewRaw() = NULL;
    for (unsigned i = 0; i < 4; i++) {
        FreeBlock(DescriptionText(i));
        DescriptionText(i) = NULL;
    }
}

/* 0x19C02330 (stdcall, two arguments; ret 8). The listing (below) reads the selector: 1 and 2 and the default all end with the same
   store, so the value written to *out is always [0x19C0A0A4]. The stores that come before it (1 or 0xFFFFFFFF, and the flag tests of
   selector 2) are overwritten and have no effect; they are not copied. */
/* original listing of MA_GetMapProperty (MapAccess.dll, 0x19c02330..0x19c023c0, nops omitted):
  19c02330  mov    eax, dword ptr [esp + 4]
  19c02334  dec    eax
  19c02335  je     0x19c0238a
  19c02337  dec    eax
  19c02338  je     0x19c0234f
  19c0233a  mov    eax, dword ptr [esp + 8]
  19c0233e  mov    dword ptr [eax], 0xffffffff
  19c02344  mov    ecx, dword ptr [0x19c0a0a4]
  19c0234a  mov    dword ptr [eax], ecx
  19c0234c  ret    8
  19c0234f  test   byte ptr [0x19c0a084], 0x40
  19c02356  je     0x19c02377
  19c02358  mov    al, byte ptr [0x19c0a088]
  19c0235d  test   al, al
  19c0235f  je     0x19c02377
  19c02361  mov    ecx, dword ptr [esp + 8]
  19c02365  mov    eax, 1
  19c0236a  mov    dword ptr [ecx], eax
  19c0236c  mov    edx, dword ptr [0x19c0a0a4]
  19c02372  mov    dword ptr [ecx], edx
  19c02374  ret    8
  19c02377  mov    ecx, dword ptr [esp + 8]
  19c0237b  xor    eax, eax
  19c0237d  mov    dword ptr [ecx], eax
  19c0237f  mov    edx, dword ptr [0x19c0a0a4]
  19c02385  mov    dword ptr [ecx], edx
  19c02387  ret    8
  19c0238a  mov    eax, dword ptr [0x19c0a0a4]
  19c0238f  test   eax, eax
  19c02391  je     0x19c023b1
  19c02393  mov    al, byte ptr [0x19c0a088]
  19c02398  test   al, al
  19c0239a  je     0x19c023b1
  19c0239c  mov    ecx, dword ptr [esp + 8]
  19c023a0  mov    eax, 1
  19c023a5  mov    dword ptr [ecx], eax
  19c023a7  mov    eax, dword ptr [0x19c0a0a4]
  19c023ac  mov    dword ptr [ecx], eax
  19c023ae  ret    8
  19c023b1  mov    ecx, dword ptr [esp + 8]
  19c023b5  xor    eax, eax
  19c023b7  mov    dword ptr [ecx], eax
  19c023b9  mov    eax, dword ptr [0x19c0a0a4]
  19c023be  mov    dword ptr [ecx], eax
  19c023c0  ret    8
 */
void RebuiltMapAccess::GetMapProperty(int which, int *out)
{
    (void)which;
    *out = MapProperty();
}

/* 0x19C01ED0 (stdcall, ten arguments; ret 0x28). Arguments as the listing reads them: arg1 player p, arg2 setup s, arg3 *a (dword),
   arg4 *b, arg5 *c, arg6 **playerName (BSTR), arg7 **setupName (BSTR), arg8 *flag1 (int), arg9 *isFull (int), arg10 *flag2 (int).
   Open and 1 <= p <= recordCount and 0 <= s < setupCount: the record's a, b, c; flag1 = Flag1(p, s) (0x19C02D50, byte 0x2B1 + 2p + 16s);
   isFull = (Flag2(p, s) == 0xFF) (0x19C02D70 at 0x2B0 + 2p + 16s); flag2 = Flag2(p, s); playerName = BSTR of the record name (0x19C02C00,
   the name at +0x0C); setupName = BSTR of the setup name (0x19C02C20, this + 33 * s). Both BSTRs come from a 0x50-wide-character
   conversion (MultiByteToWideChar with cb -1). Otherwise (fallback): *isFull, *flag1, *c, *b and *a become *flag2 (read before any store),
   both BSTRs are made from the fallback text 0x19C0A0B8, and *flag2 is not written.
   Frame: the listing reserves 0x280 bytes; its two wide buffers are at the bottom of the frame (0x00 and 0x140, 0xA0 bytes each).
   These two buffers are the locals of this port (the rest of the frame is the compiler's). */
/* original listing of MA_GetPlayerData (MapAccess.dll, 0x19c01ed0..0x19c02080, nops omitted):
  19c01ed0  mov    al, byte ptr [0x19c0a088]
  19c01ed5  sub    esp, 0x280
  19c01edb  test   al, al
  19c01edd  push   esi
  19c01ede  push   edi
  19c01edf  je     0x19c01fe7
  19c01ee5  mov    esi, dword ptr [esp + 0x28c]
  19c01eec  test   esi, esi
  19c01eee  jle    0x19c01fe7
  19c01ef4  mov    ecx, 0x19c09cf8
  19c01ef9  call   0x19c029e0
  19c01efe  cmp    esi, eax
  19c01f00  jg     0x19c01fe7
  19c01f06  mov    edi, dword ptr [esp + 0x290]
  19c01f0d  test   edi, edi
  19c01f0f  jl     0x19c01fe7
  19c01f15  mov    ecx, 0x19c09cf8
  19c01f1a  call   0x19c029f0
  19c01f1f  cmp    edi, eax
  19c01f21  jge    0x19c01fe7
  19c01f27  push   esi
  19c01f28  mov    ecx, 0x19c09cf8
  19c01f2d  call   0x19c02ba0
  19c01f32  push   esi
  19c01f33  mov    ecx, dword ptr [esp + 0x298]
  19c01f3a  mov    dword ptr [ecx], eax
  19c01f3c  mov    ecx, 0x19c09cf8
  19c01f41  call   0x19c02bc0
  19c01f46  push   esi
  19c01f47  mov    ecx, 0x19c09cf8
  19c01f4c  mov    edx, dword ptr [esp + 0x29c]
  19c01f53  mov    dword ptr [edx], eax
  19c01f55  call   0x19c02be0
  19c01f5a  push   edi
  19c01f5b  push   esi
  19c01f5c  mov    ecx, dword ptr [esp + 0x2a4]
  19c01f63  mov    dword ptr [ecx], eax
  19c01f65  mov    ecx, 0x19c09cf8
  19c01f6a  call   0x19c02d50
  19c01f6f  push   edi
  19c01f70  push   esi
  19c01f71  mov    edx, dword ptr [esp + 0x2b0]
  19c01f78  mov    ecx, 0x19c09cf8
  19c01f7d  mov    dword ptr [edx], eax
  19c01f7f  call   0x19c02d70
  19c01f84  xor    ecx, ecx
  19c01f86  cmp    eax, 0xff
  19c01f8b  mov    edx, dword ptr [esp + 0x2ac]
  19c01f92  push   edi
  19c01f93  sete   cl
  19c01f96  mov    dword ptr [edx], ecx
  19c01f98  push   esi
  19c01f99  mov    ecx, 0x19c09cf8
  19c01f9e  call   0x19c02d70
  19c01fa3  lea    edx, [esp + 8]
  19c01fa7  push   0x50
  19c01fa9  mov    ecx, dword ptr [esp + 0x2b4]
  19c01fb0  push   edx
  19c01fb1  push   -1
  19c01fb3  push   esi
  19c01fb4  mov    dword ptr [ecx], eax
  19c01fb6  mov    ecx, 0x19c09cf8
  19c01fbb  call   0x19c02c00
  19c01fc0  mov    esi, dword ptr [0x19c07010]   ; KERNEL32.dll!MultiByteToWideChar
  19c01fc6  push   eax
  19c01fc7  push   1
  19c01fc9  push   0
  19c01fcb  call   esi
  19c01fcd  lea    eax, [esp + 0x148]
  19c01fd4  push   0x50
  19c01fd6  push   eax
  19c01fd7  push   -1
  19c01fd9  push   edi
  19c01fda  mov    ecx, 0x19c09cf8
  19c01fdf  call   0x19c02c20
  19c01fe4  push   eax
  19c01fe5  jmp    0x19c02048
  19c01fe7  mov    edx, dword ptr [esp + 0x2b0]
  19c01fee  mov    ecx, dword ptr [esp + 0x2ac]
  19c01ff5  mov    esi, dword ptr [0x19c07010]   ; KERNEL32.dll!MultiByteToWideChar
  19c01ffb  push   0x50
  19c01ffd  mov    eax, dword ptr [edx]
  19c01fff  mov    edx, dword ptr [esp + 0x2ac]
  19c02006  mov    dword ptr [ecx], eax
  19c02008  mov    ecx, dword ptr [esp + 0x2a0]
  19c0200f  mov    dword ptr [edx], eax
  19c02011  mov    edx, dword ptr [esp + 0x29c]
  19c02018  mov    dword ptr [ecx], eax
  19c0201a  mov    ecx, dword ptr [esp + 0x298]
  19c02021  mov    dword ptr [edx], eax
  19c02023  lea    edx, [esp + 0xc]
  19c02027  push   edx
  19c02028  push   -1
  19c0202a  push   0x19c0a0b8
  19c0202f  push   1
  19c02031  push   0
  19c02033  mov    dword ptr [ecx], eax
  19c02035  call   esi
  19c02037  lea    eax, [esp + 0x148]
  19c0203e  push   0x50
  19c02040  push   eax
  19c02041  push   -1
  19c02043  push   0x19c0a0b8
  19c02048  push   1
  19c0204a  push   0
  19c0204c  call   esi
  19c0204e  mov    esi, dword ptr [0x19c07110]   ; OLEAUT32.dll!SysAllocString
  19c02054  lea    ecx, [esp + 8]
  19c02058  push   ecx
  19c02059  call   esi
  19c0205b  mov    edx, dword ptr [esp + 0x2a0]
  19c02062  mov    dword ptr [edx], eax
  19c02064  lea    eax, [esp + 0x148]
  19c0206b  push   eax
  19c0206c  call   esi
  19c0206e  pop    edi
  19c0206f  pop    esi
  19c02070  mov    ecx, dword ptr [esp + 0x29c]
  19c02077  mov    dword ptr [ecx], eax
  19c02079  add    esp, 0x280
  19c0207f  ret    0x28
 */
void RebuiltMapAccess::GetPlayerData(int player, int setup, int *a, int *b, int *c, uint16_t **playerName, uint16_t **setupName,
                                     int *flag1, int *isFull, int *flag2)
{
    uint16_t playerWide[0x50];
    uint16_t setupWide[0x50];
    MapCatalog &catalog = MapCatalog::Instance();
    if (Open() != 0 && player > 0 && player <= static_cast<int>(catalog.GetRecordCount()) && setup >= 0 &&
        setup < static_cast<int>(catalog.GetSetupCount())) {
        const unsigned p = static_cast<unsigned>(player);
        const unsigned s = static_cast<unsigned>(setup);
        MapCatalog::Record &record = catalog.RecordAt(p);
        *a = static_cast<int>(record.a);
        *b = static_cast<int>(record.b);
        *c = static_cast<int>(record.c);
        *flag1 = catalog.Flag1(p, s);
        *isFull = catalog.Flag2(p, s) == 0xFF ? 1 : 0;
        *flag2 = catalog.Flag2(p, s);
        *playerName = AnsiToBstr(record.name, playerWide);
        *setupName = AnsiToBstr(catalog.SetupName(s), setupWide);
        return;
    }
    /* fallback: the listing reads *flag2 once and writes it to *isFull, *flag1, *c, *b and *a */
    const int value = *flag2;
    *isFull = value;
    *flag1 = value;
    *c = value;
    *b = value;
    *a = value;
    *playerName = AnsiToBstr(RebuiltMapAccess::FallbackText(), playerWide);
    *setupName = AnsiToBstr(RebuiltMapAccess::FallbackText(), setupWide);
}


/* 0x19C025C0 (cdecl, ret 0). Listing: ecx = 0; for each of the length bytes b: edx = (ecx & 0xFF) ^ b; ecx = (ecx >> 8) ^ table[edx]
   (table at 0x19C0A100, dwords). Then ecx &= 0xFFFF and the low word is reversed: eax = ((ecx & 0xFF) << 8) | (ecx >> 8).
   The loop is signed (jle): a length <= 0 gives 0. */
uint32_t RebuiltMapAccess::Crc16Swapped(const uint8_t *data, int length)
{
    uint32_t crc = 0;
    for (int i = 0; i < length; i++) {
        const uint32_t index = ((crc & 0xFF) ^ data[i]) & 0xFF;
        crc = (crc >> 8) ^ CrcTable(index);
    }
    crc &= 0xFFFF;
    return ((crc & 0xFF) << 8) | (crc >> 8);
}

/* 0x19C02190 (cdecl, ret 0). Listing: *failed = 0; SetFilePointer(file, 0, NULL, FILE_BEGIN); size = GetFileSize(file, NULL);
   buf = operator new(size); if buf is NULL: *failed = 1 and return 0; ReadFile(file, buf, size, &read, NULL) (its result is not checked);
   crc = Crc16Swapped(buf + 8, size - 8) (the size is signed after the subtraction); operator delete(buf); return crc. */
uint32_t RebuiltMapAccess::CheckChunkCrc(void *file, int *failed)
{
    *failed = 0;
    engine::winapi::kernel32::SetFilePointer(file, 0, NULL, 0);
    const unsigned size = engine::winapi::kernel32::GetFileSize(file, NULL);
    uint8_t *buf = static_cast<uint8_t *>(AllocBlock(size));
    if (buf == NULL) {
        *failed = 1;
        return 0;
    }
    DWORD read = 0;
    engine::winapi::kernel32::ReadFile(file, buf, size, &read, NULL);
    const uint32_t crc = Crc16Swapped(buf + 8, static_cast<int>(size - 8));
    FreeBlock(buf);
    return crc;
}

/* 0x19C01020 (cdecl, no arguments; ret 0): the initial state. [0x19C09030] = 0x100 and every other global of the listing is cleared.
   The other words it clears: 0x19C0A058, 0x19C0A05C, 0x19C0A060, 0x19C0A064, 0x19C0A068, 0x19C0A0A4 (read by GetMapProperty)
   and 0x19C0A0B4. */
void RebuiltMapAccess::ResetGlobals()
{
    PreviewSize() = 0x100;
    Open() = 0;
    PreviewRaw() = NULL;
    for (unsigned i = 0; i < 4; i++)
        DescriptionText(i) = NULL;
    IsEditor() = 0;
    MapProperty() = 0;
    IsCampaign() = 0;
    StateWordB4() = 0;
    FlagB0() = 0;
    FlagAC() = 0;
    StateWord058() = 0;
    ChecksumB() = 0;
    StateWord060() = 0;
    StateWord064() = 0;
    StateWord068() = 0;
}

/* 0x19C023D0: see the header. The decoder is io::PackedDecoder (the exe's code: 0x19C030D0 / 0x19C052D0 / 0x19C053A0 /
   0x19C05340 / 0x19C03110 match 0x589230 / 0x5A0C10 / 0x5A0CE0 / 0x5A0C80 / 0x589270). The object, the window and the two
   tables come from the DLL's own allocator. The call is Core(decoder, data + done, &room, scratch + used, &left): the
   caller's buffer is the output and the scratch copy is the input, and the loop runs until the input is used up. */
bool RebuiltMapAccess::UnpackInPlace(uint8_t *data, int packedSize, int unpackedSize)
{
    if (unpackedSize == -1)
        return true;
    const int copySize = packedSize > unpackedSize ? packedSize : unpackedSize;
    uint8_t *scratch = static_cast<uint8_t *>(AllocBlock(static_cast<unsigned>(copySize)));
    if (scratch == NULL)
        return false;
    memcpy(scratch, data, static_cast<unsigned>(copySize));
    io::PackedDecoder *dec = NewPackedDecoder();
    if (dec == NULL) {
        FreeBlock(scratch);
        return false;
    }
    int room = unpackedSize;
    int left = packedSize;
    bool ok = false;
    do {
        ok = dec->Decode(data + (unpackedSize - room), static_cast<unsigned>(room), scratch + (packedSize - left),
                         static_cast<unsigned>(left), &room, &left);
    } while (left != 0 && ok);
    DeletePackedDecoder(dec);
    FreeBlock(scratch);
    return ok;
}

} /* namespace mapaccess */
} /* namespace engine */
