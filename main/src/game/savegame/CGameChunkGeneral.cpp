/**
 * @file CGameChunkGeneral.cpp
 * @brief CGameChunkGeneral
 * @details
 *   the GENERAL chunk of a save (class CGameChunkGeneral, 0x858 bytes): the writer (0x4E6E90) fills it from the settings and the globals and passes it to the chunk writer 0x404F80 as chunk 0x82; its serializer (vtable slot 1, 0x407AC0), its CRC-32 checksum at +0x840 (0x407CE0 with 0x407F80, 0x407F30, 0x407EF0) and the date string (0x4E2070, "Dec 7th, 2026, 04:55PM" or day first). The getter 0x57A2E0 (the original calls it with ECX = `[g_pNetGame+8]`) is read directly in the rebuild, as `*(*(host+0x14)+0x654)`. Checked: a save written with the rebuilt GENERAL (413681 bytes, the original's 414363 in the same state) loads in the rebuilt game with the mission on screen; the trace shows Saving and All done with no exception; the original game loads the same save (screen not compared in detail). The bugs 75-78 of `BUGS.md` are in this file
 */

/*
 * CGameChunkGeneral.cpp - the GENERAL chunk of a save game (game/savegame/CGameChunkGeneral.hpp): the writer 0x4E6E90,
 * the object's serializer (vtable slot 1, 0x407AC0), its checksum 0x407CE0 with the CRC helpers 0x407F80,
 * 0x407F30, 0x407EF0 (CRC-32 with the table at 0xA34120), and the date string 0x4E2070.
 *
 * Bugs and differences of the original, kept or noted:
 *  - the writer copies the settings' strings without a bound (the name, the text, the directory, the wide
 *    entry texts, the date); here each copy stops at its buffer's size. Only longer strings make a difference.
 *  - the directory buffer (+0x42C, 1024 bytes) is not cleared in the original: after the string the saved bytes
 *    are whatever was on the stack. Here it is cleared (zeros).
 *  - the object is cleared before it is filled; the original's padding bytes are not written anyway.
 */
#include "msvc6.h"
#include "game/savegame/CGameChunkGeneral.hpp"
#include "game/savegame/GeneralEntry.hpp"
#include "thrown/CBBException.hpp"
#include "CS4InvalidMapException.hpp"
#include "util/Crc32.hpp"
#include "BBSupportImports.h"
#include "msvc6_crt.h"
#include "io/stream/CMemStream.hpp"
#include "util/BoundedText.hpp"

using game::savegame::CGameChunkGeneral;
using game::savegame::GeneralEntry;
using msvc6::MsvcString;
using msvc6::MsvcTm;

namespace {
/* the month names of the day-first form (0x653F24, German) and of the 12-hour form (0x653EDC) */
constexpr char kMonthNamesDayFirst[12][6] = {
    "Jan", "Feb", "M\344r", "Apr", "Mai", "Jun",
    "Jul", "Aug", "Sep", "Okt", "Nov", "Dez",
};
constexpr char kMonthNamesEnglish[12][6] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec",
};
}

/* ---------- the CRC helpers (0x407F80, 0x407F30, 0x407EF0) ---------- */

/* 0x407F80: one byte into the CRC-32 state (thiscall, the state at ECX) */
void CC_THISCALL S4R_CrcByte(uint32_t *crc, uint32_t b)
{
    *crc = util::Crc32::Update(*crc, static_cast<uint8_t>(b));
}

/* 0x407F30: n bytes into the CRC-32 state (thiscall, two arguments) */
void CC_THISCALL S4R_CrcBuffer(uint32_t *crc, const uint8_t *p, uint32_t n)
{
    for (int i = 0; i < (int)n; i++)
        S4R_CrcByte(crc, p[i]);
}

/* 0x407EF0: the low 16 bits of the state, the first byte in the top byte of the result, the second below it
 * (fastcall, the state at ECX) */
uint32_t CC_FASTCALL S4R_CrcHigh16(uint32_t *crc)
{
    return util::Crc32::Swapped16(*crc) << 16;
}

static void CrcBytes(uint32_t *crc, const void *p, uint32_t n)
{
    S4R_CrcBuffer(crc, (const uint8_t *)p, n);
}

/* ---------- the serializer (vtable slot 1, 0x407AC0) ---------- */

/* the stream's virtual slots: 4 writes bytes, 5 and 6 write a dword (the stream is a CMemStream) */
static void WriteBytes(void *s, const void *p, uint32_t n)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->WriteBytes(p, n);
}
static void WriteDword5(void *s, uint32_t v)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->WriteDword(v);
}
static void WriteDword6(void *s, uint32_t v)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->WriteTag(v);
}

/* 0x407AC0: the fields in the order of the file format (stdcall: the object, the stream) */
void CC_STDCALL CGameChunkGeneral::Save(io::stream::CMemStream &stream)
{
    CGameChunkGeneral *const self = this;
    void *const s = &stream;
    WriteDword6(s, 0x2D642B9B);
    WriteDword5(s, 8);
    WriteBytes(s, &self->flags, 4);
    WriteBytes(s, &self->kind, 4);
    WriteBytes(s, &self->f14, 4);
    WriteBytes(s, &self->f18, 4);
    WriteBytes(s, &self->f1c, 4);
    WriteBytes(s, &self->f20, 4);
    WriteBytes(s, self->name, 0x40);
    WriteBytes(s, self->text, 0x100);
    WriteBytes(s, self->date, 0x1A);
    WriteBytes(s, &self->f180, 4);
    WriteBytes(s, &self->count, 4);
    for (int k = 0; k < 8; k++) {
        GeneralEntry *e = &self->entries[k];
        uint32_t one = 1;
        WriteBytes(s, &one, 4);
        WriteBytes(s, &e->tag, 4);
        WriteBytes(s, e->text, 0x40);
        WriteBytes(s, &e->d44, 4);
        WriteBytes(s, &e->d48, 4);
        WriteBytes(s, &e->d4c, 4);
        WriteBytes(s, &e->b50, 1);
    }
    WriteBytes(s, &self->f428, 4);
    WriteBytes(s, &self->f838, 4);
    WriteBytes(s, &self->f848, 4);
    WriteBytes(s, &self->f84c, 4);
    WriteBytes(s, &self->campaign, 1);
    WriteBytes(s, &self->mission, 4);
    WriteDword6(s, 0x2D642B9C);
    WriteDword6(s, 0x7D642B9B);
    WriteBytes(s, self->dir, 0x400);
    WriteDword6(s, 0x8D642B9C);
    WriteDword6(s, 0x0D642B9B);
    WriteBytes(s, &self->b834, 1);
    WriteBytes(s, &self->b82c, 1);
    WriteBytes(s, self->misc82d, 7);
    WriteDword6(s, 0x1D642B9B);
    WriteBytes(s, &self->b83c, 1);
    WriteBytes(s, &self->b83d, 1);
    WriteBytes(s, &self->f840, 4);
    WriteDword6(s, 0x1D642B9D);
    WriteBytes(s, &self->b844, 1);
    WriteDword6(s, 0x1D642B9E);
    WriteDword5(s, self->f850);
    WriteDword5(s, self->f854);
    WriteDword6(s, 0x1D642B9F);
}

/* ---------- the loader (vtable slot 0, 0x4077C0) ---------- */

/* the stream's virtual slots: 0 reads bytes (stdcall: the stream, the buffer, the count), 2 reads a dword and returns
 * it, 3 checks a marker dword (stdcall: the stream, the marker; the result is not used) */
static void ReadBytes(void *s, void *p, uint32_t n)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->Read(p, n);
}
static uint32_t ReadDword(void *s)
{
    return reinterpret_cast<io::stream::CMemStream *>(s)->ReadDword();
}
static void ReadMarker(void *s, uint32_t marker)
{
    reinterpret_cast<io::stream::CMemStream *>(s)->ReadDwordExpect(marker);
}

/* 0x4077C0: the fields in the order of the file format, each block gated by the version (3 to 8). The object's
 * defaults (the directory cleared, the flags of the last blocks) are set before the reads. A version outside 1..8
 * raises the original's error: the log line and the exception 0x60C650 thrown through 0x5B0280. */
uint32_t CGameChunkGeneral::LoadVersion(void *s)
{
    for (uint32_t k = 0; k < 0x400; k++)
        dir[k] = 0;
    b834 = 0;
    b82c = 0;
    for (uint32_t k = 0; k < 7; k++)
        misc82d[k] = 0;
    b83c = 0xff;
    b83d = 0;
    f840 = 0;
    b844 = 0;
    f850 = 0x1BB7353;
    f854 = 0;

    ReadMarker(s, 0x2D642B9B);
    uint32_t version = 0;
    ReadBytes(s, &version, 4);
    if (version >= 3) {
        ReadBytes(s, &flags, 4);
        ReadBytes(s, &kind, 4);
        ReadBytes(s, &f14, 4);
        ReadBytes(s, &f18, 4);
        ReadBytes(s, &f1c, 4);
        ReadBytes(s, &f20, 4);
        ReadBytes(s, name, 0x40);
        ReadBytes(s, text, 0x100);
        ReadBytes(s, date, 0x1A);
        ReadBytes(s, &f180, 4);
        ReadBytes(s, &count, 4);
        for (int k = 0; k < 8; k++)
            entries[k].Load(s);
        ReadBytes(s, &f428, 4);
        ReadBytes(s, &f838, 4);
        ReadBytes(s, &f848, 4);
        ReadBytes(s, &f84c, 4);
        uint8_t small = 0;
        ReadBytes(s, &small, 1);
        if (small >= 0x19)
            small = 0;
        campaign = small;
        ReadBytes(s, &mission, 4);
        ReadMarker(s, 0x2D642B9C);
    }
    if (version >= 4) {
        ReadMarker(s, 0x7D642B9B);
        ReadBytes(s, dir, 0x400);
        ReadMarker(s, 0x8D642B9C);
    }
    if (version >= 5) {
        ReadMarker(s, 0x0D642B9B);
        ReadBytes(s, &b834, 1);
        ReadBytes(s, &b82c, 1);
        ReadBytes(s, misc82d, 7);
        ReadMarker(s, 0x1D642B9B);
    }
    if (version >= 6) {
        ReadBytes(s, &b83c, 1);
        ReadBytes(s, &b83d, 1);
        ReadBytes(s, &f840, 4);
        ReadMarker(s, 0x1D642B9D);
    }
    if (version >= 7) {
        ReadBytes(s, &b844, 1);
        ReadMarker(s, 0x1D642B9E);
    }
    if (version >= 8) {
        f850 = ReadDword(s);
        f854 = ReadDword(s);
        ReadMarker(s, 0x1D642B9F);
    }
    if (version < 1 || version > 8) {
        /* the original's error: the log line (3, 0x62675C), then the invalid-map exception */
        BBSupportTracePrintF(3, "Defect CGameChunkGeneral data!");
        CS4InvalidMapException::Throw();
    }
    return version;
}

void CC_STDCALL CGameChunkGeneral::Load(io::stream::CMemStream &stream)
{
    LoadVersion(&stream);
}

void CC_STDCALL S4R_CGameChunkGeneral_Save(void *self, void *stream)
{
    static_cast<CGameChunkGeneral *>(self)->CGameChunkGeneral::Save(*static_cast<io::stream::CMemStream *>(stream));
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_STDCALL S4R_CGameChunkGeneral_Load(void *selfp, void *s)
{
    uint32_t version = static_cast<CGameChunkGeneral *>(selfp)->LoadVersion(s);
    S4R_NO_TAIL_JUMP();
    return version;
}

/* ---------- the checksum (0x407CE0, fastcall: the object at ECX) ---------- */

/* sets +0x840: the CRC-32 state (from zero) over the fields in this order, then its low 16 bits swapped */
void CC_FASTCALL S4R_CGameChunkGeneral_Crc(void *selfp)
{
    CGameChunkGeneral *self = (CGameChunkGeneral *)selfp;
    uint32_t crc = 0;
    CrcBytes(&crc, &self->flags, 4);
    CrcBytes(&crc, &self->kind, 4);
    CrcBytes(&crc, &self->f14, 4);
    CrcBytes(&crc, &self->f18, 4);
    CrcBytes(&crc, &self->f1c, 4);
    CrcBytes(&crc, &self->f20, 4);
    CrcBytes(&crc, &self->f428, 4);
    CrcBytes(&crc, self->name, 0x40);
    CrcBytes(&crc, &self->f180, 4);
    CrcBytes(&crc, &self->count, 4);
    CrcBytes(&crc, &self->f848, 4);
    CrcBytes(&crc, &self->f84c, 4);
    for (uint32_t k = 0; k < self->count; k++) {
        GeneralEntry *e = &self->entries[k];
        CrcBytes(&crc, &e->tag, 4);
        CrcBytes(&crc, &e->d44, 4);
        CrcBytes(&crc, &e->b50, 1);
        CrcBytes(&crc, e->text, 0x40);
    }
    CrcBytes(&crc, &self->f850, 4);
    CrcBytes(&crc, &self->f854, 4);
    self->f840 = S4R_CrcHigh16(&crc) >> 16;
}

/* ---------- the date string (0x4E2070, cdecl: the string out, the form) ---------- */

/* 0x4E2070: "Dec 7th, 2026, 04:55PM" (dayFirst == 0: the month name, the day with its suffix, the year, the
 * 12-hour time with AM or PM) or "7. Dez, 2026, 16:55" (dayFirst != 0: day first, the 24-hour time). The out
 * string is constructed here (the caller frees it). The time is the local time of the machine. */
MsvcString *CC_CDECL S4R_DateString(MsvcString *out, int dayFirst)
{
    int32_t now = 0;
    crt_time(&now);
    MsvcTm *tm = crt_localtime(&now);
    char buf[256];
    if (dayFirst == 0) {
        const char *suffix = tm->hour > 12 ? "PM" : "AM";
        if (tm->hour > 12)
            tm->hour -= 12;
        if (tm->hour == 0)
            tm->hour = 12;
        util::FormatText(buf, "%s %dth, %d, %02i:%02i%s", kMonthNamesEnglish[tm->mon], tm->mday, tm->year + 1900,
                    tm->hour, tm->min, suffix);
    } else {
        util::FormatText(buf, "%d. %s, %d, %02i:%02i", tm->mday, kMonthNamesDayFirst[tm->mon], tm->year + 1900,
                    tm->hour, tm->min);
    }
    out->InitEmpty();
    out->Assign(buf);
    return out;
}
