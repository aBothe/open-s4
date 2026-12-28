/* game/CMapCheck.cpp - the key hash (0x4F0510) and slot 0 (0x4F04E0), see game/CMapCheck.hpp */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "StoreVtable.hpp"
#include "game/CMapCheck.hpp"

namespace {

/* the four seed words of the table fill (names unknown; see FillTable) */
inline const uint32_t &SeedKeyWordA1() { return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0065D500)); }
inline const uint32_t &SeedKeyWordA2() { return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0065D504)); }
inline const uint32_t &SeedKeyWordB1() { return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0065D514)); }
inline const uint32_t &SeedKeyWordB2() { return *reinterpret_cast<const uint32_t *>(EXE_ADDRESS(0x0065D518)); }
/* the text "ao_settle1" that record 1 gets */
inline const char *SeedTextAoSettle1() { return reinterpret_cast<const char *>(EXE_ADDRESS(0x0065D508)); }
/* the table of 16-byte records at 0x65D520 (record 2 is the zeroed end) */
inline CMapCheck::Record *TableRecords() { return reinterpret_cast<CMapCheck::Record *>(EXE_ADDRESS(0x0065D520)); }

}

/* 0x004F0660 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
void CMapCheck::SetVtableOnly()
{
    StoreVtable(reinterpret_cast<void *>(CMapCheck::kInstance), reinterpret_cast<const void *>(CMapCheck::kVtable));
}

void CC_CDECL S4R_CMapCheck_SetVtableOnly()
{
    CMapCheck::SetVtableOnly();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F0510: the bit fields of the five arguments are packed into a key; the result keeps the upper
 * half of a mixed value and the first argument in the lower half */
uint32_t CC_CDECL CMapCheck::KeyHash(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField)
{
    uint32_t key = ((fourthField & 0x3f) << 2) | (thirdField & 3);
    /* cdq/sar 6 on (secondField - 0x100): a truncating signed divide by 64 */
    int32_t  q = ((int32_t)secondField - 0x100) / 64;
    key = (key << 4) | ((uint32_t)q & 0xf);
    key = (key << 3) | ((firstField - 1) & 7);
    uint32_t mixed = ((key * 3u) << 16) ^ 0x23570000u;
    return (mixed & 0xffff0000u) ^ lowHalfValue;
}

/* 0x4F04E0 (slot 0): the same five arguments in the same order, cleaned up by the callee */
uint32_t CC_STDCALL CMapCheck::KeyHashSlot0(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField)
{
    return KeyHash(lowHalfValue, firstField, secondField, thirdField, fourthField);
}

/* 0x4F05D0: the name is copied (at most 1023 bytes) and lowercased in a 0x400-byte buffer; strstr looks for needle in it */
bool CC_CDECL CMapCheck::Match(const char *name, const char *needle)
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
void CC_CDECL CMapCheck::FillTable()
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

void CC_CDECL S4R_CMapCheck_FillTable()
{
    CMapCheck::FillTable();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F0570 (slot 1): the table at 0x65D520 holds 16-byte records; a record's value is read at +0xC. The loop tests the value of
 * the next record before it enters it, so the records are read while their value is nonzero. */
uint32_t CC_STDCALL CMapCheck::Lookup(const char *name, uint32_t key1, uint32_t key2)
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
