/*
 * MapCatalog.hpp - engine::mapaccess::MapCatalog, the static object of MapAccess.dll at 0x19C09CF8 (image base 0x19C00000).
 *
 * The object is built by the static initialiser of the DLL (0x19C028A0 / 0x19C028B0, which run before any hook is installed,
 * so they are not hooked). Layout, from the listing of the record helpers (0x19C02A00 .. 0x19C02D90):
 *   +0x11D + 45 * k   Record k, k = 0..8. AddRecord (0x19C02A00) writes slot count + 1, so slot 0 is never written by it.
 *   +0x2B0 + 16 * s + 2 * p   the two player-cell bytes of setup s and player p (p = 1..8): Flag2 at +0 (0x19C02D70 / D30),
 *                             Flag1 at +1 (0x19C02D50 / D10). The init of a setup (0x19C02AA0) sets Flag1 = 1 and Flag2 = 0.
 *   +0x000 + 33 * s   the name of setup s (33 bytes, 0x19C02C20 / C70). It overlaps the start of the object, as in the original.
 *   +0x354 recordCount, +0x358 setupCount.
 * The cell bytes overlap the last two name bytes of Record 8 (+0x2B0..+0x2B1), as the listing does. The names of setups 8 and 9
 * overlap slot 0 and the start of the records. These overlaps are the original's layout, not a port error.
 * Rebuilt: AddRecord (0x19C02A00), InitSetup (0x19C02AA0), RemoveRecord (0x19C02AF0), CopyRecords (0x19C02D90) and
 * CopySetup (0x19C02E40), and the file reader ReadRecords (0x19C02DD0). The accessors 0x19C02B40, 0x19C02BA0 .. 0x19C02C70,
 * 0x19C02D10 .. 0x19C02D70 (MapCatalog_RecordAccess.cpp, MapCatalog_SetupAccess.cpp), and the player helpers 0x19C02950 and
 * 0x19C02F70 (MapCatalog_PlayerCells.cpp) are rebuilt too. Not rebuilt yet: 0x19C02630 (std::string work through MSVCP60),
 * the codec helpers and the static initialiser.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPCATALOG_HPP
#define S4R_ENGINE_MAPACCESS_MAPCATALOG_HPP

#include "msvc6.h"

namespace engine {
namespace mapaccess {

class MapCatalog {
public:
    /* one record of 45 bytes (the listing's stride). The name is a NUL-terminated ANSI string, copied with its NUL (0x19C02C30). */
#pragma pack(push, 1)
    struct Record {
        uint32_t a;        /* +0x00: read by 0x19C02BA0 */
        uint32_t b;        /* +0x04: read by 0x19C02BC0 */
        uint32_t c;        /* +0x08: read by 0x19C02BE0 */
        char name[33];     /* +0x0C: returned as a pointer by 0x19C02C00 */
    };
#pragma pack(pop)

    /* +0x000..+0x11C: the setup names and the start of the object (not rebuilt as members, see the comment above) */
    uint8_t  unrebuilt000[0x11D];
    /* +0x11D: the record slots 0..8 (45 bytes each) */
    Record   records[9];
    /* +0x2B2..+0x353: the rest of the player cells and unrebuilt data */
    uint8_t  unrebuilt2B2[0x354 - 0x2B2];
    /* +0x354: the number of records (incremented by the record insert at 0x19C02A00, which is not rebuilt) */
    uint32_t recordCount;
    /* +0x358: the setup count (MA_GetNumberOfSetups returns it) */
    uint32_t setupCount;

    /* the object at 0x19C09CF8 */
    static MapCatalog &Instance() { return GAME_VAR(MapCatalog, 0x19C09CF8); }

    /* 0x19C029E0 (thiscall, no arguments; ret 0): recordCount */
    unsigned GetRecordCount() const;
    /* 0x19C029F0 (thiscall, no arguments; ret 0): setupCount */
    unsigned GetSetupCount() const;

    /* 0x19C02A00 (thiscall, four arguments a, b, c, name; ret 0x10). While recordCount < 8: the record at slot recordCount + 1 gets
       a (+0), b (+4), c (+8) and the name (+0x0C), copied with its NUL as strlen + 1 bytes (the listing copies that many bytes, so a
       name of 33 or more characters runs into the next record, as the original does). Then recordCount is incremented.
       Returns 1, or 0 when the catalog is full (recordCount >= 8, nothing is written). */
    int AddRecord(uint32_t a, uint32_t b, uint32_t c, const char *name);

    /* 0x19C02AA0 (thiscall, no arguments; ret 0). While setupCount < 10: for players p = 1..8 of setup s = setupCount, Flag1(p, s) = 1
       and Flag2(p, s) = 0; then setupCount is incremented. Returns 1, or 0 when setupCount >= 10 (nothing is written). */
    int InitSetup();

    /* 0x19C02AF0 (thiscall, one argument k; ret 4). While recordCount >= 2: the record in slot recordCount (the last one, 45 bytes) is
       copied to slot k, then recordCount is decremented. Returns 1, or 0 when recordCount < 2 (nothing is written). */
    int RemoveRecord(unsigned k);

    /* 0x19C02D90 (thiscall, one argument dst; ret 4). Copies records 1..recordCount (45 bytes each, from +0x14A) to dst and
       returns 45 * recordCount (the listing calls GetRecordCount for the count and again for the result) */
    unsigned CopyRecords(uint8_t *dst);

    /* 0x19C02DD0 (thiscall, eight arguments; ret 0x20). Arguments as the listing reads them: buffer (a1), file (a2), a3 (not read),
       count (a4), inSize (a5), a6 and a7 (not read), recordCount (a8). Order: recordCount = a8 (stored before the read), ReadFile(file,
       buffer, count) through the DLL's import, RebuiltMapAccess::UnpackInPlace(buffer, count, inSize) (its result is not tested, the listing ignores it),
       then 45 * recordCount bytes of buffer to records[1]. Returns the ReadFile result (eax = ebp) */
    int ReadRecords(void *buffer, void *file, uint32_t unusedFirstArgument, unsigned count, int inSize, uint32_t unusedSecondArgument,
                    uint32_t unusedThirdArgument, unsigned recordCountFromFile);

    /* 0x19C02E40 (thiscall, two arguments dst, s; ret 8). Copies the 33-byte name of setup s to dst, then 2 * recordCount bytes
       of the player cells of setup s (from +0x2B2 + 16 * s) to dst + 33. Returns 33 + 2 * recordCount */
    unsigned CopySetup(uint8_t *dst, unsigned s);

    /* 0x19C02BA0 (thiscall, one argument k; ret 4): records[k].a */
    uint32_t RecordA(unsigned k) const;
    /* 0x19C02BC0 (thiscall, one argument k; ret 4): records[k].b */
    uint32_t RecordB(unsigned k) const;
    /* 0x19C02BE0 (thiscall, one argument k; ret 4): records[k].c */
    uint32_t RecordC(unsigned k) const;
    /* 0x19C02C00 (thiscall, one argument k; ret 4): the address of records[k].name (33 bytes, not copied) */
    char *RecordName(unsigned k);
    /* 0x19C02C30 (thiscall, two arguments k, source; ret 8): copies source to records[k].name with its NUL (strlen + 1 bytes,
       rep movsd then movsb, so an overlapping copy behaves as in the original) */
    void SetRecordName(unsigned k, const char *source);
    /* 0x19C02C70 (thiscall, two arguments s, source; ret 8): copies source to the name of setup s, with its NUL (strlen + 1 bytes) */
    void SetSetupName(unsigned s, const char *source);
    /* 0x19C02B40 (thiscall, one argument s; ret 4). While setupCount >= 2: the eight words at +0x2A2 + 16 * setupCount
       (the cells of the last setup) are copied to +0x2B2 + 16 * s, then setupCount is decremented. Returns 1, or 0 when setupCount < 2. The name of the function is a guess: the listing shows only the copy and
       the decrement */
    int ShrinkSetups(unsigned s);
    /* 0x19C02950 (thiscall, two arguments sourcePlayer, targetPlayer; ret 8). Does nothing when both are equal. Otherwise the
       record of sourcePlayer is copied to targetPlayer (b, c, a, then the name through SetRecordName), and for setups s = 0..9 the
       two cell bytes Flag1 and Flag2 of sourcePlayer are copied to targetPlayer (Flag1 first, then Flag2). Name is a guess */
    void CopyPlayer(unsigned sourcePlayer, unsigned targetPlayer);
    /* 0x19C02F70 (thiscall, no arguments; ret 0; returns 1 or 0 in eax). For each setup s < setupCount: the player cells
       Flag2(p, s) for p = 1..recordCount are read; 0xFF means none, any other value must be below recordCount and marks counts[value].
       The marks of a setup must be a prefix of ones with counts[0] set, otherwise the result is 0. Returns 1 when all setups pass.
       Name is a guess (the listing only checks the cells). counts has 8 entries as in the listing */
    int CheckSetupPlayerCells();

    /* the copy of a NUL-terminated string as the listing does it: strlen + 1 bytes, dwords first, then bytes (0x19C02C30, 0x19C02C70) */
    static void CopyStringWithNul(char *destination, const char *source);

    /* record k (k = 0..8), the slot at +0x11D + 45 * k */
    Record &RecordAt(unsigned k) { return records[k]; }

    /* the name of setup s: 33 bytes at +0x33 * s (0x19C02C20 returns this + 33 * s) */
    char *SetupName(unsigned s) { return reinterpret_cast<char *>(this) + 33 * s; }

    /* the player cell of setup s and player p: Flag2 (0x19C02D70 / 0x19C02D30) at +0x2B0 + 16 * s + 2 * p,
       Flag1 (0x19C02D50 / 0x19C02D10) at the byte after it (+0x2B1 + 16 * s + 2 * p) */
    uint8_t &Flag2(unsigned p, unsigned s) { return *(reinterpret_cast<uint8_t *>(this) + 0x2B0 + 16 * s + 2 * p); }
    uint8_t &Flag1(unsigned p, unsigned s) { return *(reinterpret_cast<uint8_t *>(this) + 0x2B1 + 16 * s + 2 * p); }
};

static_assert(sizeof(MapCatalog::Record) == 45, "MapCatalog::Record is 45 bytes");
static_assert(offsetof(MapCatalog, records) == 0x11D, "MapCatalog::records");
static_assert(offsetof(MapCatalog, recordCount) == 0x354, "MapCatalog::recordCount");
static_assert(offsetof(MapCatalog, setupCount) == 0x358, "MapCatalog::setupCount");

/* hook entry points of the record field setters (original addresses in the comments): each writes one dword of
   records[k] (k unsigned, no range check, as the original) */
void CC_THISCALL S4R_MapCatalog_SetRecordA(MapCatalog *self, unsigned k, uint32_t value); /* 0x19C02CF0 (thiscall, ret 8): a */
void CC_THISCALL S4R_MapCatalog_SetRecordB(MapCatalog *self, unsigned k, uint32_t value); /* 0x19C02CB0 (thiscall, ret 8): b */
void CC_THISCALL S4R_MapCatalog_SetRecordC(MapCatalog *self, unsigned k, uint32_t value); /* 0x19C02CD0 (thiscall, ret 8): c */

/* 0x19C02EA0 (thiscall, eight stack arguments; ret 0x20; returns the ReadFile result). Reads one setup of the file: the setup index is
   the high word of the third argument (the low word is not read); when it is 10 or more nothing is read and 0 is returned. Otherwise
   buffer receives count bytes (ReadFile), UnpackInPlace(buffer, count, inSize) runs (its result is not tested), the 33-byte name
   of the setup is copied from buffer, setupCount = index + 1 when that is larger, and 2 * recordCount bytes from buffer + 33 go to the
   player cells of the setup (+0x2B2 + 16 * index). The fourth argument is count, the fifth inSize; the sixth to eighth are not read. */
int CC_THISCALL S4R_MapCatalog_ReadSetup(MapCatalog *self, uint8_t *buffer, void *file, uint32_t indexDword, unsigned count, int inSize,
                                         uint32_t unusedSixth, uint32_t unusedSeventh, uint32_t unusedEighth);

/* hook entry points of the catalog accessors (original addresses in the comments, conventions as the listings) */
uint32_t CC_THISCALL S4R_MapCatalog_RecordA(MapCatalog *self, unsigned k);               /* 0x19C02BA0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_MapCatalog_RecordB(MapCatalog *self, unsigned k);               /* 0x19C02BC0 (thiscall, ret 4) */
uint32_t CC_THISCALL S4R_MapCatalog_RecordC(MapCatalog *self, unsigned k);               /* 0x19C02BE0 (thiscall, ret 4) */
char *CC_THISCALL S4R_MapCatalog_RecordName(MapCatalog *self, unsigned k);              /* 0x19C02C00 (thiscall, ret 4) */
char *CC_THISCALL S4R_MapCatalog_SetupName(MapCatalog *self, unsigned s);               /* 0x19C02C20 (thiscall, ret 4) */
void CC_THISCALL S4R_MapCatalog_SetRecordName(MapCatalog *self, unsigned k, const char *source); /* 0x19C02C30 (thiscall, ret 8) */
void CC_THISCALL S4R_MapCatalog_SetSetupName(MapCatalog *self, unsigned s, const char *source);  /* 0x19C02C70 (thiscall, ret 8) */
uint32_t CC_THISCALL S4R_MapCatalog_GetFlag1(MapCatalog *self, unsigned p, unsigned s); /* 0x19C02D50 (thiscall, ret 8) */
void CC_THISCALL S4R_MapCatalog_SetFlag1(MapCatalog *self, unsigned p, unsigned s, uint32_t value); /* 0x19C02D10 (thiscall, ret 0xC) */
uint32_t CC_THISCALL S4R_MapCatalog_GetFlag2(MapCatalog *self, unsigned p, unsigned s); /* 0x19C02D70 (thiscall, ret 8) */
void CC_THISCALL S4R_MapCatalog_SetFlag2(MapCatalog *self, unsigned p, unsigned s, uint32_t value); /* 0x19C02D30 (thiscall, ret 0xC) */
int CC_THISCALL S4R_MapCatalog_ShrinkSetups(MapCatalog *self, unsigned s);              /* 0x19C02B40 (thiscall, ret 4) */
void CC_THISCALL S4R_MapCatalog_CopyPlayer(MapCatalog *self, unsigned sourcePlayer, unsigned targetPlayer); /* 0x19C02950 (thiscall, ret 8) */
int CC_THISCALL S4R_MapCatalog_CheckSetupPlayerCells(MapCatalog *self);                 /* 0x19C02F70 (thiscall, ret 0) */

} /* namespace mapaccess */
} /* namespace engine */

#endif
