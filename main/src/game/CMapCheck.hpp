/* game/CMapCheck.hpp - CMapCheck (RTTI vtable 0x5E894C in the original): the map checksum and the table of the map
 * names that the checksum test looks up. The one object is kept in DLL storage (Instance()); the original's pointer at
 * 0x65D550 (CGameSettings) is not written by any code, so the object is only reached through Instance().
 *
 * Virtual methods, in the original's vtable order: slot 0 KeyHashSlot0 (0x4F04E0, stdcall, five stack arguments, ret 0x14),
 * slot 1 Lookup (0x4F0570, stdcall, three stack arguments, ret 0xC). Neither body reads the object. There is no destructor.
 * ConstructInstance (0x4F0660) stores the class's own vptr and nothing else. Namespace game. */
#ifndef S4R_CMAPCHECK_HPP
#define S4R_CMAPCHECK_HPP

#include "msvc6.h"

namespace game {

class CMapCheck {
public:
    /* one 16-byte record of the table at 0x65D520 (filled by FillTable); the record with value 0 ends the table */
    struct Record {
        const char *text;
        uint32_t key1;
        uint32_t key2;
        uint32_t value;
    };

    /* vtable slot 0 (0x4F04E0; thiscall, five stack arguments, the object is not read; ret 0x14): the hash of the map checksum */
    virtual uint32_t KeyHashSlot0(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField);

    /* vtable slot 1 (0x4F0570; thiscall, three stack arguments, the object is not read; ret 0xC): the value of the record for the name */
    virtual uint32_t Lookup(const char *name, uint32_t key1, uint32_t key2);

    /* the one object, in DLL storage */
    static CMapCheck &Instance();

    /* 0x4F0660 (cdecl, no arguments; ret 0): constructs the object at Instance(); the start-up code runs it once */
    static void ConstructInstance();

    /* 0x4F0510 (cdecl, five arguments; ret 0): the bit fields of the arguments are packed into a key, mixed with the first argument */
    static uint32_t KeyHash(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField);

    /* 0x4F05D0 (cdecl): false for an empty name, true for an empty needle; otherwise a lowercase copy of name (at most 1023
     * bytes) is searched with strstr for needle (needle is used as it is) */
    static bool Match(const char *name, const char *needle);

    /* 0x4F0470 (cdecl, no arguments; plain ret; static): writes the table at 0x65D520: record 0 (key1 from the data word
     * 0x65D500, key2 from 0x65D504, value 1; its text at 0x65D520 is not written), record 1 (text "ao_settle1" at 0x65D508,
     * key1 from 0x65D514, key2 from 0x65D518, value 2), and the zero record at 0x65D540 that ends the table */
    static void FillTable();
};
static_assert(sizeof(CMapCheck) == 4, "CMapCheck is the vtable pointer only");
static_assert(sizeof(CMapCheck::Record) == 0x10, "CMapCheck::Record is 16 bytes");

} /* namespace game */

/* the hook entries (CMapCheck.cpp) */
void CC_CDECL S4R_CMapCheck_SetVtableOnly();  /* 0x4F0660 (cdecl, no arguments; ret 0) */
void CC_CDECL S4R_CMapCheck_FillTable();      /* 0x4F0470 (cdecl, plain ret) */
uint32_t CC_STDCALL S4R_CMapCheck_KeyHashSlot0(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField); /* 0x4F04E0 (slot 0, ret 0x14) */
uint32_t CC_STDCALL S4R_CMapCheck_Lookup(const char *name, uint32_t key1, uint32_t key2); /* 0x4F0570 (slot 1, ret 0xC) */

#endif
