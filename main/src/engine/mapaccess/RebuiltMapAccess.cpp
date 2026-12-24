/*
 * RebuiltMapAccess.cpp - the rebuilt exports and helpers of MapAccess.dll (engine::mapaccess::RebuiltMapAccess).
 * Each function keeps the listing's order of stores and reads. The DLL's own IAT slots are used for the CRT and OLE calls.
 */
#include "engine/mapaccess/RebuiltMapAccess.hpp"
#include "engine/mapaccess/MapCatalog.hpp"

namespace engine {
namespace mapaccess {

namespace {

/* the DLL's import slots (MapAccess.dll, see its import table) */
const uintptr_t kIatMultiByteToWideChar = 0x19C07010; /* KERNEL32 */
const uintptr_t kIatOperatorDelete = 0x19C07104;      /* MSVCRT ??3@YAXPAX@Z */
const uintptr_t kIatSysAllocString = 0x19C07110;      /* OLEAUT32 */

typedef int (CC_STDCALL *MultiByteToWideCharFn)(unsigned codePage, unsigned flags, const char *src, int srcLen, uint16_t *dst, int dstLen);
typedef void *(CC_STDCALL *SysAllocStringFn)(const uint16_t *text);
typedef void (CC_CDECL *OperatorDeleteFn)(void *block);

/* 0x19C06360: operator delete (through the IAT slot), used for the five buffers */
void FreeBlock(void *block)
{
    if (block != NULL)
        ((OperatorDeleteFn)IAT_PTR(kIatOperatorDelete))(block);
}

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
        ((MultiByteToWideCharFn)IAT_PTR(kIatMultiByteToWideChar))(0, 1, src, -1, wide, 0x4000);
    else
        ((MultiByteToWideCharFn)IAT_PTR(kIatMultiByteToWideChar))(0, 1, FallbackText(), -1, wide, 0x50);
    *out = static_cast<uint16_t *>(((SysAllocStringFn)IAT_PTR(kIatSysAllocString))(wide));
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

/* 0x19C01020 (cdecl, no arguments; ret 0): the initial state. [0x19C09030] = 0x100 and every other global of the listing is cleared.
   The listing clears these words too (not used by the rebuilt exports): 0x19C0A058, 0x19C0A05C, 0x19C0A060, 0x19C0A064, 0x19C0A068,
   0x19C0A0A4 and 0x19C0A0B4. */
void RebuiltMapAccess::ResetGlobals()
{
    PreviewSize() = 0x100;
    Open() = 0;
    PreviewRaw() = NULL;
    for (unsigned i = 0; i < 4; i++)
        DescriptionText(i) = NULL;
    IsEditor() = 0;
    GAME_VAR(int, 0x19C0A0A4) = 0;
    IsCampaign() = 0;
    GAME_VAR(int, 0x19C0A0B4) = 0;
    FlagB0() = 0;
    FlagAC() = 0;
    GAME_VAR(int, 0x19C0A058) = 0;
    ChecksumB() = 0;
    GAME_VAR(int, 0x19C0A060) = 0;
    GAME_VAR(int, 0x19C0A064) = 0;
    GAME_VAR(int, 0x19C0A068) = 0;
}

} /* namespace mapaccess */
} /* namespace engine */
