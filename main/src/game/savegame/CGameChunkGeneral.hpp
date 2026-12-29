/* game/savegame/CGameChunkGeneral.hpp - the GENERAL chunk of a save game (RTTI ".?AVCGameChunkGeneral@@", derived from IS4ChunkObject).
 *
 * The writer (0x4E6E90, S4R_SaveGeneral) fills an object of 0x858 bytes on its stack from the game's settings
 * and globals, and passes it with chunk id 0x82 to the chunk writer 0x404F80. The object's vtable slot 1 (the
 * serializer, 0x407AC0) writes the fields to the stream in a fixed order; the checksum at +0x840 is computed by
 * 0x407CE0 (a CRC-32 table over parts of the object, see CGameChunkGeneral.cpp) before the chunk is written.
 *
 * Offsets (the original's stack object; field names are guesses from the data they hold):
 *   +0x004 flags (bits for the game kind, add-ons, the players)      +0x008 campaign (one byte in the file)
 *   +0x00C mission, +0x010 game kind, +0x014..+0x020 four-byte values +0x024 wchar_t[32]: the name (from G+4)
 *   +0x064 char[256]: a text of the settings (G+0x14)               +0x164 char[26]: the date string
 *   +0x180 value (G+0x58), +0x184 player count, +0x188 8 entries of 0x54 bytes (see GeneralEntry)
 *   +0x428 value (G+0x4A0), +0x42C char[1024]: a directory string, +0x82C..+0x834: a byte, 7 bytes, a byte
 *   +0x838 value (or -1), +0x83C, +0x83D bytes, +0x840 checksum (16 bits), +0x844 byte
 *   +0x848 value (the getter 0x57A2E0), +0x84C, +0x850, +0x854 values
 */
#ifndef S4R_CGAMECHUNKGENERAL_HPP
#define S4R_CGAMECHUNKGENERAL_HPP

#include "msvc6.h"
#include "io/CMapFile.hpp"
#include "io/ISaveChunkObject.hpp"
#include "game/savegame/GeneralEntry.hpp"

namespace game::savegame {

class CGameChunkGeneral final : public io::ISaveChunkObject {
public:
    uint32_t    flags;           /* +0x004 */
    int32_t     campaign;        /* +0x008: 0 = no campaign; 5..10 need the Mission CD */
    int32_t     mission;         /* +0x00C */
    int32_t     kind;            /* +0x010: the game kind (game::CGameSettings +0x290) */
    uint32_t    f14;             /* +0x014 */
    uint32_t    f18;             /* +0x018 */
    uint32_t    f1c;             /* +0x01C */
    uint32_t    f20;             /* +0x020 */
    wchar_t     name[32];        /* +0x024 */
    char        text[256];       /* +0x064 */
    char        date[26];        /* +0x164: the text shown in the save list */
    uint8_t     pad17a[2];       /* +0x17A */
    uint32_t    f180;            /* +0x180 */
    uint32_t    count;           /* +0x184 */
    GeneralEntry entries[8];     /* +0x188 */
    uint32_t    f428;            /* +0x428 */
    char        dir[1024];       /* +0x42C: the text the loader keeps for the briefing screen */
    uint8_t     b82c;            /* +0x82C */
    uint8_t     misc82d[7];      /* +0x82D: a dword, a word, a byte */
    uint8_t     b834;            /* +0x834 */
    uint32_t    f838;            /* +0x838 */
    uint8_t     b83c;            /* +0x83C */
    uint8_t     b83d;            /* +0x83D */
    uint8_t     pad83e[2];       /* +0x83E */
    uint32_t    f840;            /* +0x840: the checksum */
    uint8_t     b844;            /* +0x844 */
    uint8_t     pad845[3];       /* +0x845 */
    uint32_t    f848;            /* +0x848 */
    uint32_t    f84c;            /* +0x84C */
    uint32_t    f850;            /* +0x850 */
    uint32_t    f854;            /* +0x854 */

    void CC_STDCALL Load(io::stream::CMemStream &stream) override; /* slot 0: LoadVersion */
    void CC_STDCALL Save(io::stream::CMemStream &stream) override; /* 0x407AC0 (slot 1; ret 8) */
    uint32_t LoadVersion(void *stream);  /* 0x4077C0 (slot 0, stdcall: the object, the stream; ret 8; returns the version) */
    /* zeroes every field; the vptr stays */
    void ClearFields() { __builtin_memset(reinterpret_cast<uint8_t *>(this) + sizeof(void *), 0, sizeof(*this) - sizeof(void *)); }
};

static_assert(__builtin_offsetof(CGameChunkGeneral, flags) == 0x004, "flags");
static_assert(__builtin_offsetof(CGameChunkGeneral, campaign) == 0x008, "campaign");
static_assert(__builtin_offsetof(CGameChunkGeneral, kind) == 0x010, "kind");
static_assert(__builtin_offsetof(CGameChunkGeneral, f20) == 0x020, "f20");
static_assert(__builtin_offsetof(CGameChunkGeneral, name) == 0x024, "name");
static_assert(__builtin_offsetof(CGameChunkGeneral, text) == 0x064, "text");
static_assert(__builtin_offsetof(CGameChunkGeneral, date) == 0x164, "date");
static_assert(__builtin_offsetof(CGameChunkGeneral, f180) == 0x180, "f180");
static_assert(__builtin_offsetof(CGameChunkGeneral, entries) == 0x188, "entries");
static_assert(__builtin_offsetof(CGameChunkGeneral, f428) == 0x428, "f428");
static_assert(__builtin_offsetof(CGameChunkGeneral, dir) == 0x42C, "dir");
static_assert(__builtin_offsetof(CGameChunkGeneral, b82c) == 0x82C, "b82c");
static_assert(__builtin_offsetof(CGameChunkGeneral, misc82d) == 0x82D, "misc82d");
static_assert(__builtin_offsetof(CGameChunkGeneral, b834) == 0x834, "b834");
static_assert(__builtin_offsetof(CGameChunkGeneral, f838) == 0x838, "f838");
static_assert(__builtin_offsetof(CGameChunkGeneral, b83c) == 0x83C, "b83c");
static_assert(__builtin_offsetof(CGameChunkGeneral, f840) == 0x840, "f840");
static_assert(__builtin_offsetof(CGameChunkGeneral, b844) == 0x844, "b844");
static_assert(__builtin_offsetof(CGameChunkGeneral, f848) == 0x848, "f848");
static_assert(__builtin_offsetof(CGameChunkGeneral, f854) == 0x854, "f854");
static_assert(sizeof(CGameChunkGeneral) == 0x858, "CGameChunkGeneral");

}

/* hook entry points (original addresses in the comments) */
void CC_CDECL S4R_SaveGeneral(io::CMapFile *f);                                  /* 0x4E6E90: the GENERAL chunk */
void CC_STDCALL S4R_CGameChunkGeneral_Save(void *self, void *stream);            /* 0x407AC0: vtable slot 1 */
uint32_t CC_STDCALL S4R_CGameChunkGeneral_Load(void *self, void *stream);            /* 0x4077C0: vtable slot 0 */
void CC_FASTCALL S4R_CGameChunkGeneral_Crc(void *self);                          /* 0x407CE0: the checksum at +0x840 */
void CC_THISCALL S4R_CrcByte(uint32_t *crc, uint32_t b);                         /* 0x407F80 */
void CC_THISCALL S4R_CrcBuffer(uint32_t *crc, const uint8_t *p, uint32_t n);     /* 0x407F30 */
uint32_t CC_FASTCALL S4R_CrcHigh16(uint32_t *crc);                               /* 0x407EF0 */
msvc6::MsvcString *CC_CDECL S4R_DateString(msvc6::MsvcString *out, int shortForm); /* 0x4E2070 */

#endif
