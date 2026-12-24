/*
 * RebuiltMapAccess.hpp - engine::mapaccess::RebuiltMapAccess, the rebuilt parts of MapAccess.dll (image base 0x19C00000).
 *
 * The exports are static members, the internal helpers are static too (they take no this). The state is the DLL's own globals
 * (0x19C09030, 0x19C0A058..0x19C0A0B8), read through the accessors below; each accessor is the address of one listing operand.
 * The DLL's globals are shared with the original code, so the rebuilt and the original functions see the same state.
 *
 * Rebuilt for the open path: the CRC (0x19C025C0) and the chunk check (0x19C02190). MA_OpenMapFile (0x19C01130, SEH frame and file reads)
 * is not rebuilt yet; its callees 0x19C023D0, 0x19C02630 (SEH frame), 0x19C02D90, 0x19C02DD0 and 0x19C030D0 are not rebuilt either.
 * MA_GetPlayerData and MA_GetMapProperty are rebuilt (see below).
 */
#ifndef S4R_ENGINE_MAPACCESS_REBUILTMAPACCESS_HPP
#define S4R_ENGINE_MAPACCESS_REBUILTMAPACCESS_HPP

#include "msvc6.h"

namespace engine {
namespace mapaccess {

class RebuiltMapAccess {
public:
    /* 0x19C01120 (stdcall, no arguments; ret 0): the interface version, 0x69 */
    static int GetMapAccessInterfaceVersion();

    /* 0x19C01E70 (stdcall, no arguments; ret 0): ReleaseBuffers, then ResetGlobals */
    static void CloseMapFile();

    /* 0x19C01E80 (stdcall, one argument: int *out; ret 4): *out = open ? numberOfPlayers : 0 */
    static void GetNumberOfPlayers(int *out);

    /* 0x19C01EA0 (stdcall, one argument: int *out; ret 4): *out = open ? MapCatalog::setupCount : 0 */
    static void GetNumberOfSetups(int *out);

    /* 0x19C02090 (stdcall, five arguments: int *; ret 0x14): the four map data words and the "no flags" flag */
    static void GetMapData(int *a, int *b, int *c, int *d, int *e);

    /* 0x19C02130 (stdcall, three arguments: int *, int *, VARIANT *; ret 0xC): the preview raw data (a byref VARIANT) */
    static void GetPreviewMapRawData(int *width, int *height, VARIANT *image);

    /* 0x19C02210 (stdcall, one argument: int *out; ret 4): *out = isEditor */
    static void IsEditorMap(int *out);

    /* 0x19C02220 (stdcall, one argument: int *out; ret 4): *out = isCampaign */
    static void IsCampaignMap(int *out);

    /* 0x19C02230 (stdcall, int index and a BSTR * out; ret 8): the description text index 0..3 as a BSTR;
       a fallback string (0x19C0A0B8) when the file is closed, the index is out of range or the text is missing */
    static void GetDescriptionText(int index, uint16_t **out);

    /* 0x19C022E0 (stdcall, two arguments: int *, int *; ret 8): the two checksums */
    static void GetDataChecksums(int *checksumA, int *checksumB);

    /* 0x19C02330 (stdcall, two arguments: int which, int *out; ret 8). *out = [0x19C0A0A4] for every value of which (see the comment at the function) */
    static void GetMapProperty(int which, int *out);

    /* 0x19C01ED0 (stdcall, ten arguments; ret 0x28). Player p (1-based, <= record count) and setup s (0-based, < setup count) while open:
       a, b, c = the record's three dwords, playerName / setupName = new BSTRs (the record name, the setup name), flag1 = Flag1(p, s),
       flag2 = Flag2(p, s), isFull = (flag2 == 0xFF). Otherwise the fallback text is used and isFull, flag1, c, b, a get *flag2 */
    static void GetPlayerData(int player, int setup, int *a, int *b, int *c, uint16_t **playerName, uint16_t **setupName,
                              int *flag1, int *isFull, int *flag2);

    /* 0x19C025C0 (cdecl, two arguments: data, length; ret 0). CRC-16 over length bytes with the table at 0x19C0A100 (256 dwords);
       the result is the low 16 bits of the CRC with their two bytes swapped (the listing's shr eax, 16 after the byte loop).
       length <= 0 gives 0 */
    static uint32_t Crc16Swapped(const uint8_t *data, int length);

    /* 0x19C02190 (cdecl, two arguments: file HANDLE, int *failed; ret 0). Rewinds the file, reads its size, allocates a buffer of that
       size (operator new through the IAT), reads the whole file into it and returns Crc16Swapped(buf + 8, size - 8), then frees the
       buffer. *failed = 0 at the start and 1 when the allocation fails (the return value is then 0). The ReadFile result is not checked */
    static uint32_t CheckChunkCrc(void *file, int *failed);

    /* 0x19C023D0 (cdecl, three arguments: data, packedSize, unpackedSize; ret 0): unpacks a packed record in place.
       unpackedSize == -1 means the record is not packed: true at once. Otherwise the first max(packedSize, unpackedSize)
       bytes of data are copied to a scratch buffer, and io::PackedDecoder decodes from the copy back into data until the
       packed bytes are used up. Returns the last decode result; false when an allocation fails (the original would call
       the decoder with a null object there). */
    static bool UnpackInPlace(uint8_t *data, int packedSize, int unpackedSize);

    /* 0x19C01090 (cdecl, no arguments; ret 0): clears the editor and campaign flags and the open flag, frees the five buffers
       (operator delete through the IAT slot 0x19C07104), and clears their pointers */
    static void ReleaseBuffers();

    /* 0x19C01020 (cdecl, no arguments; ret 0): the initial state. Sets the preview size to 0x100 and clears the open flag,
       the buffer pointers and the flags */
    static void ResetGlobals();

    /* the DLL's globals (the addresses of the listing) */
    static uint32_t &PreviewSize() { return GAME_VAR(uint32_t, 0x19C09030); }   /* guess: the preview's width and height */
    static uint8_t &Open() { return GAME_VAR(uint8_t, 0x19C0A088); }            /* the map open flag (0x19C0A088) */
    static void *&PreviewRaw() { return GAME_VAR(void *, 0x19C0A08C); }        /* the raw preview buffer, 0x2001 bytes */
    /* the description texts of the open map: index 0..3 at 0x19C0A090 + 4 * index */
    static char *&DescriptionText(unsigned index) { return GAME_VAR(char *, 0x19C0A090 + 4 * index); }
    static int &IsEditor() { return GAME_VAR(int, 0x19C0A0A0); }
    static int &IsCampaign() { return GAME_VAR(int, 0x19C0A0A8); }
    /* the value MA_GetMapProperty returns (0x19C0A0A4; cleared by ResetGlobals and by the open at 0x19C01186; name is a guess) */
    static int &MapProperty() { return GAME_VAR(int, 0x19C0A0A4); }
    /* two flags that GetMapData tests (guess: the map has no setup data when both are zero) */
    static int &FlagAC() { return GAME_VAR(int, 0x19C0A0AC); }
    static int &FlagB0() { return GAME_VAR(int, 0x19C0A0B0); }
    /* the four words written by GetMapData (names are guesses, the order is the listing's) */
    static int &MapDataA() { return GAME_VAR(int, 0x19C0A07C); }
    static int &MapDataB() { return GAME_VAR(int, 0x19C0A070); }
    static int &MapDataC() { return GAME_VAR(int, 0x19C0A084); }
    static int &MapDataD() { return GAME_VAR(int, 0x19C0A078); }
    /* the number of players (read by GetNumberOfPlayers) */
    static int &NumberOfPlayers() { return GAME_VAR(int, 0x19C0A074); }
    /* the checksums (GetDataChecksums): the word at 0x19C0A05A and the dword at 0x19C0A05C */
    static uint16_t &ChecksumA() { return GAME_VAR(uint16_t, 0x19C0A05A); }
    static uint32_t &ChecksumB() { return GAME_VAR(uint32_t, 0x19C0A05C); }
    /* the CRC table of 256 dwords at 0x19C0A100 (filled by the DLL's own init, 0x19C027C0) */
    static uint32_t CrcTable(unsigned index) { return GAME_VAR(uint32_t, 0x19C0A100 + 4 * index); }
    /* the fallback text of GetDescriptionText, an ANSI string of up to 0x50 characters */
    static const char *FallbackText() { return (const char *)(uintptr_t)0x19C0A0B8; }
};

} /* namespace mapaccess */
} /* namespace engine */

#endif
