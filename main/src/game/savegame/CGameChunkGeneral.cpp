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
#include "s4.h"
#include "game/savegame/CGameChunkGeneral.hpp"

#define GAME_SETTINGS  GAME_VAR(char *, 0x007B65C0)     /* g_pGameSettingsObj (the settings object) */
#define CRC_TABLE      ((const uint32_t *)0x00A34120)
#define DATE_TABLE_DAY ((const char *)0x00653F24)      /* the month names of the day-first form, 6 bytes each */
#define DATE_TABLE_EN  ((const char *)0x00653EDC)      /* the month names of the 12-hour form */

/* ---------- the CRC helpers (0x407F80, 0x407F30, 0x407EF0) ---------- */

/* 0x407F80: one byte into the CRC-32 state (thiscall, the state at ECX) */
void CC_THISCALL S4R_CrcByte(uint32_t *crc, uint32_t b)
{
    *crc = CRC_TABLE[(*crc & 0xff) ^ (b & 0xff)] ^ (*crc >> 8);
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
    uint32_t lo = *crc & 0xffff;
    return ((lo & 0xff) << 24) | (((lo >> 8) & 0xff) << 16);
}

static void CrcBytes(uint32_t *crc, const void *p, uint32_t n)
{
    S4R_CrcBuffer(crc, (const uint8_t *)p, n);
}

/* ---------- the serializer (vtable slot 1, 0x407AC0) ---------- */

/* the stream's virtual slots: 4 writes bytes, 5 and 6 write a dword (the stream is a CMemStream) */
static void WriteBytes(void *s, const void *p, uint32_t n)
{
    ((void (CC_STDCALL *)(void *, const void *, uint32_t))VFUNC(s, 4))(s, p, n);
}
static void WriteDword5(void *s, uint32_t v)
{
    ((void (CC_STDCALL *)(void *, uint32_t))VFUNC(s, 5))(s, v);
}
static void WriteDword6(void *s, uint32_t v)
{
    ((void (CC_STDCALL *)(void *, uint32_t))VFUNC(s, 6))(s, v);
}

/* 0x407AC0: the fields in the order of the file format (stdcall: the object, the stream) */
void CC_STDCALL S4R_CGameChunkGeneral_Save(void *selfp, void *s)
{
    CGameChunkGeneral *self = (CGameChunkGeneral *)selfp;
    WriteDword6(s, 0x2D642B9B);
    WriteDword5(s, 8);
    WriteBytes(s, &self->flags, 4);
    WriteBytes(s, &self->f10, 4);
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
    WriteBytes(s, &self->f08, 1);
    WriteBytes(s, &self->f0c, 4);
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

/* ---------- the checksum (0x407CE0, fastcall: the object at ECX) ---------- */

/* sets +0x840: the CRC-32 state (from zero) over the fields in this order, then its low 16 bits swapped */
void CC_FASTCALL S4R_CGameChunkGeneral_Crc(void *selfp)
{
    CGameChunkGeneral *self = (CGameChunkGeneral *)selfp;
    uint32_t crc = 0;
    CrcBytes(&crc, &self->flags, 4);
    CrcBytes(&crc, &self->f10, 4);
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

static void CopyNarrow(char *dst, unsigned cap, const char *src)
{
    if (!src)
        src = "";
    unsigned n = 0;
    while (src[n] != 0)
        n++;
    if (n > cap)
        n = cap;
    for (unsigned i = 0; i < n; i++)
        dst[i] = src[i];
}

static void CopyWide(wchar_t *dst, unsigned cap, const wchar_t *src)
{
    if (!src)
        src = L"";
    unsigned n = 0;
    while (src[n] != 0)
        n++;
    if (n > cap - 1)
        n = cap - 1;
    for (unsigned i = 0; i < n; i++)
        dst[i] = src[i];
    dst[n] = 0;
}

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
        crt_sprintf(buf, "%s %dth, %d, %02i:%02i%s", DATE_TABLE_EN + 6 * tm->mon, tm->mday, tm->year + 1900,
                    tm->hour, tm->min, suffix);
    } else {
        crt_sprintf(buf, "%d. %s, %d, %02i:%02i", tm->mday, DATE_TABLE_DAY + 6 * tm->mon, tm->year + 1900,
                    tm->hour, tm->min);
    }
    out->InitEmpty();
    out->Assign(buf);
    return out;
}

/* ---------- the writer (0x4E6E90, cdecl: the chunk file, returns true) ---------- */

#define GF(T, off) (*(T *)(G + (off)))

void CC_CDECL S4R_SaveGeneral(io::CMapFile *f)
{
    CGameChunkGeneral obj;
    memset(&obj, 0, sizeof obj);
    obj.vptr = (const void *)0x005D91B0;
    char *G = GAME_SETTINGS;
    const char *A = GAME_VAR(const char *, 0x00A326C0);

    /* the date, taken into the object's date field (26 bytes) */
    MsvcString date;
    S4R_DateString(&date, GAME_VAR(int32_t, 0x007B8D48) == 1);
    CopyNarrow(obj.date, sizeof obj.date, date.CStr());
    date.Free();

    /* the flags: the game kind, the players and the add-ons */
    uint32_t flags = 8;
    if (GF(uint8_t, 0x361)) {
        int32_t v = GF(int32_t, 0x2B4);
        if (v >= 5) {
            if (v < 0x0B)
                flags = 0x10008;
            else if (v < 0x11)
                flags = 0x20008;
            else if (v < 0x15)
                flags = 0x400008;
            else if (v < 0x19)
                flags = 0x800008;
        }
    }
    int32_t n = GAME_VAR(int32_t, 0x007D207C);
    if (1 < n) {
        const char *p = (const char *)0x007D19E4; /* records of 0x30 bytes (add ecx, 0x30), the first dword a kind */
        int i = 1;
        do {
            if (*(const uint32_t *)p == 4) {
                flags |= 0x40000;
                break;
            }
            i++;
            p += 0x30;
        } while (i < n);
    }
    if (GF(uint8_t, 0x4AF))
        flags |= 0x80000;
    if (GF(uint8_t, 0x4B0))
        flags |= 0x100000;
    if (GF(uint8_t, 0x4B1))
        flags |= 0x200000;
    obj.flags = flags;

    obj.f08 = GF(uint32_t, 0x2B4);
    obj.f0c = GF(uint32_t, 0x2B8);
    obj.f10 = GF(uint32_t, 0x290);
    obj.f14 = GAME_VAR(uint32_t, 0x00A32694);
    obj.f18 = GAME_VAR(uint32_t, 0x00A32698);
    obj.f1c = GAME_VAR(uint32_t, 0x00A3269C);
    obj.f20 = *(const uint32_t *)(A + 8);

    CopyWide(obj.name, 32, GF(const wchar_t *, 0x04));
    CopyNarrow(obj.text, sizeof obj.text, GF(const char *, 0x14));
    obj.f180 = GF(uint32_t, 0x58);
    obj.count = (uint32_t)n;

    for (int k = 0; k < 8; k++) {
        GeneralEntry *e = &obj.entries[k];
        e->tag = *(const uint32_t *)(G + 0x5C + 4 * k);
        CopyWide(e->text, 32, *(const wchar_t *const *)(G + 0x384 + 0x10 * k));
        e->d44 = *(const uint32_t *)(G + 0x134 + 4 * k);
        e->d48 = *(const uint32_t *)(G + 0xEC + 4 * k);
        e->d4c = *(const uint32_t *)(G + 0x110 + 4 * k);
        e->b50 = *(const uint8_t *)(G + 0x80 + 4 * k);
    }

    obj.f428 = GF(uint32_t, 0x4A0);
    obj.f84c = GF(uint32_t, 0x27C);
    /* 0x4E6FD8-0x4E6FF9: the getter 0x57A2E0 (mov eax,[ecx+0x14]; mov eax,[eax+0x654]) is called with ECX =
     * [g_pNetGame+8] (the CGameHost), not with the game type object */
    const char *netGame = GAME_VAR(const char *, 0x00A32A38);
    const char *host = *(const char *const *)(netGame + 8);
    obj.f848 = *(const uint32_t *)(*(const char *const *)(host + 0x14) + 0x654);
    obj.f838 = A[0x34] == 0 ? 0xFFFFFFFFu : *(const uint32_t *)(A + 0x38);
    obj.b83c = GF(uint8_t, 0x4A5);
    obj.b83d = GF(uint8_t, 0x4A6);
    obj.b844 = GF(uint8_t, 0x4AC);
    *(uint32_t *)&obj.misc82d[0] = GF(uint32_t, 0x2D4);
    *(uint16_t *)&obj.misc82d[4] = GF(uint16_t, 0x2D8);
    obj.misc82d[6] = GF(uint8_t, 0x2DA);
    obj.b834 = GF(uint8_t, 0x30C);
    obj.b82c = 7;
    obj.f850 = *(const uint32_t *)(A + 0x2C);
    obj.f854 = *(const uint32_t *)(A + 0x30);
    CopyNarrow(obj.dir, sizeof obj.dir, GAME_VAR(const char *, 0x007B4400));

    S4R_CGameChunkGeneral_Crc(&obj);
    S4R_CMapFile_WriteObject(f, 0x82, 0, &obj, 0);
}
