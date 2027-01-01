/* game/CMapCheck.cpp - CMapCheck (namespace game): the key hash (0x4F0510), slot 0 (0x4F04E0), the table fill (0x4F0470),
 * the table lookup (slot 1, 0x4F0570), and the object's construction (0x4F0660). See game/CMapCheck.hpp. */
#include "msvc6.h"
#include "game/CMapCheck.hpp"

namespace {

/* the object's storage (the original's global object, moved here): the constructor sets the vptr */
alignas(8) uint8_t s_mapCheckStorage[sizeof(game::CMapCheck)];

/* the four seed words of the table fill (names unknown; see FillTable). Their values are the exe's data words at
   0x65D500, 0x65D504, 0x65D514 and 0x65D518, which nothing writes. */
inline uint32_t SeedKeyWordA1() { return 0xE4B4B115u; }
inline uint32_t SeedKeyWordA2() { return 0x0003E7FCu; }
inline uint32_t SeedKeyWordB1() { return 0x2156DDABu; }
inline uint32_t SeedKeyWordB2() { return 0x0005D240u; }
/* the text "ao_settle1" that record 1 gets */
inline const char *SeedTextAoSettle1() { return "ao_settle1"; }
/* the table of 16-byte records (0x65D520; record 2 is the zeroed end). Record 0's text is the exe's initial one. */
game::CMapCheck::Record s_records[3] = {{"4 isles", 0, 0, 0}, {nullptr, 0, 0, 0}, {nullptr, 0, 0, 0}};
inline game::CMapCheck::Record *TableRecords() { return s_records; }

} /* namespace */

namespace game {

CMapCheck &CMapCheck::Instance()
{
    return *reinterpret_cast<CMapCheck *>(s_mapCheckStorage);
}

/* 0x4F0660 (cdecl, no arguments; ret 0): stores the class's vptr at the object, and nothing else */
void CMapCheck::ConstructInstance()
{
    new (&Instance()) CMapCheck;
}

/* 0x4F0510: the bit fields of the five arguments are packed into a key; the result keeps the upper
 * half of a mixed value and the first argument in the lower half */
uint32_t CMapCheck::KeyHash(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField)
{
    uint32_t key = ((fourthField & 0x3f) << 2) | (thirdField & 3);
    /* cdq/sar 6 on (secondField - 0x100): a truncating signed divide by 64 */
    int32_t  q = ((int32_t)secondField - 0x100) / 64;
    key = (key << 4) | ((uint32_t)q & 0xf);
    key = (key << 3) | ((firstField - 1) & 7);
    uint32_t mixed = ((key * 3u) << 16) ^ 0x23570000u;
    return (mixed & 0xffff0000u) ^ lowHalfValue;
}

/* 0x4F04E0 (slot 0): the same five arguments in the same order */
uint32_t CMapCheck::KeyHashSlot0(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField)
{
    return KeyHash(lowHalfValue, firstField, secondField, thirdField, fourthField);
}

/* 0x4F05D0: the name is copied (at most 1023 bytes) and lowercased in a 0x400-byte buffer; strstr looks for needle in it */
bool CMapCheck::Match(const char *name, const char *needle)
{
    if (name == nullptr || *name == '\0')
        return false;
    if (needle == nullptr || *needle == '\0')
        return true;
    char buf[0x400];
    strncpy(buf, name, 0x3ff);
    buf[0x3ff] = '\0';
    _strlwr(buf);
    return strstr(buf, needle) != nullptr;
}

/* 0x4F0470 (cdecl, no arguments; plain ret): the four data words 0x65D500, 0x65D504, 0x65D514 and 0x65D518 (names unknown)
 * become the keys of records 0 and 1 of the table at 0x65D520, record 1 gets the text at 0x65D508 ("ao_settle1"), the values
 * are 1 and 2, and the record at 0x65D540 is zeroed (the end of the table). Record 0's text is not written. */
void CMapCheck::FillTable()
{
    const uint32_t keyA1 = SeedKeyWordA1();
    const uint32_t keyA2 = SeedKeyWordA2();
    const uint32_t keyB1 = SeedKeyWordB1();
    const uint32_t keyB2 = SeedKeyWordB2();
    Record *table = TableRecords();
    table[0].key1 = keyA1;
    table[0].key2 = keyA2;
    table[0].value = 1;
    table[1].text = SeedTextAoSettle1();
    table[1].key1 = keyB1;
    table[1].key2 = keyB2;
    table[1].value = 2;
    table[2].text = nullptr;
    table[2].key1 = 0;
    table[2].key2 = 0;
    table[2].value = 0;
}

/* 0x4F0570 (slot 1): the table at 0x65D520 holds 16-byte records; a record's value is read at +0xC. The loop tests the value of
 * the next record before it enters it, so the records are read while their value is nonzero. */
uint32_t CMapCheck::Lookup(const char *name, uint32_t key1, uint32_t key2)
{
    const Record *table = TableRecords();
    if (table[0].value == 0)
        return 0;
    for (int i = 0;; ++i) {
        const Record &r = table[i];
        if (r.key1 == key1 && r.key2 == key2 && Match(name, r.text))
            return r.value;
        if (table[i + 1].value == 0)
            return 0;
    }
}

} /* namespace game */

/* the hook thunks (the original's calling conventions; the object is not read, so the thunks do not need one) */
void CC_CDECL S4R_CMapCheck_SetVtableOnly()
{
    game::CMapCheck::ConstructInstance();
    S4R_NO_TAIL_JUMP();
}

void CC_CDECL S4R_CMapCheck_FillTable()
{
    game::CMapCheck::FillTable();
    S4R_NO_TAIL_JUMP();
}

uint32_t CC_STDCALL S4R_CMapCheck_KeyHashSlot0(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField)
{
    return game::CMapCheck::KeyHash(lowHalfValue, firstField, secondField, thirdField, fourthField);
}

uint32_t CC_STDCALL S4R_CMapCheck_Lookup(const char *name, uint32_t key1, uint32_t key2)
{
    const uint32_t result = game::CMapCheck::Instance().Lookup(name, key1, key2);
    S4R_NO_TAIL_JUMP();
    return result;
}
