/* game/CMapCheck.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CMAPCHECK_HPP
#define S4R_CMAPCHECK_HPP

#include "msvc6.h"
#include "WrapperTrace.hpp"

/* CMapCheck (RTTI vtable 0x5E894C). Rebuilt here: the key hash (0x4F0510, cdecl, five arguments) and
 * its slot 0 (0x4F04E0, stdcall, ret 0x14), which passes its five arguments to the hash in the same order.
 * The table compare (slot 1, 0x4F0570) stays original; the table filler (0x4F0470) is rebuilt as FillTable. */
/* hook thunk of CMapCheck::SetVtableOnly (0x004F0660) */
void CC_CDECL S4R_CMapCheck_SetVtableOnly();

class CMapCheck {
public:
    static inline const uint32_t kVtable = EXE_ADDRESS(0x005E894C); /* stored at +0x00 of the object */
    static inline const uint32_t kInstance = EXE_ADDRESS(0x007B93F4); /* the global object (its owner is not named in the repo) */
    /* the global object: the pointer CGameSettings::MapChecksumObject (0x65D550) holds it from the start and no code writes that
     * pointer; the vptr 0x5E894C is stored only by SetVtableOnly, and both slots have one body (vtcmp: DIRECT) */
    static CMapCheck *Instance() { return reinterpret_cast<CMapCheck *>(kInstance); }

    /* 0x004F0660 (cdecl, no arguments; ret 0): stores the vptr at the global object, and nothing else */
    static void SetVtableOnly();
    /* one 16-byte record of the table at 0x65D520 (filled by FillTable); the record with value 0 ends the table */
    struct Record {
        const char *text;
        uint32_t key1;
        uint32_t key2;
        uint32_t value;
    };

    /* vtable slot 0 (KeyHashSlot0; stdcall, five stack arguments, the object is not read; ret 0x14): the hash of the map checksum.
     * Direct unless S4REBUILD_SKIP names the wrapper. */
    static uint32_t CallKeyHash(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField)
    {
        S4R_COUNT_WRAPPER(CMapCheck_KeyHashSlot0);
        if (S4R_WRAPPER_VIRTUAL(CMapCheck_KeyHashSlot0))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t)>(VFUNC(Instance(), 0))(
                Instance(), lowHalfValue, firstField, secondField, thirdField, fourthField);
        return KeyHashSlot0(lowHalfValue, firstField, secondField, thirdField, fourthField);
    }
    /* vtable slot 1 (Lookup; stdcall, three stack arguments, the object is not read; ret 0xc): the value of the record for the name */
    static uint32_t CallLookup(const char *name, uint32_t key1, uint32_t key2)
    {
        S4R_COUNT_WRAPPER(CMapCheck_Lookup);
        if (S4R_WRAPPER_VIRTUAL(CMapCheck_Lookup))
            return reinterpret_cast<uint32_t (CC_THISCALL *)(void *, const char *, uint32_t, uint32_t)>(VFUNC(Instance(), 1))(
                Instance(), name, key1, key2);
        return Lookup(name, key1, key2);
    }
    /* 0x4F0510 */
    static uint32_t CC_CDECL KeyHash(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField);
    /* 0x4F04E0 (slot 0) */
    static uint32_t CC_STDCALL KeyHashSlot0(uint32_t lowHalfValue, uint32_t firstField, uint32_t secondField, uint32_t thirdField, uint32_t fourthField);
    /* 0x4F05D0 (cdecl): false for an empty name, true for an empty needle; otherwise a lowercase copy of name (at most 1023
     * bytes) is searched with strstr for needle (needle is used as it is) */
    static bool CC_CDECL Match(const char *name, const char *needle);
    /* 0x4F0570 (slot 1, stdcall, ret 0xc): the value of the first record whose key1 and key2 equal the arguments and whose text
     * matches name by Match; 0 when none does */
    static uint32_t CC_STDCALL Lookup(const char *name, uint32_t key1, uint32_t key2);
    /* 0x4F0470 (cdecl, no arguments; plain ret; static): writes the table at 0x65D520: record 0 (key1 from the data word
     * 0x65D500, key2 from 0x65D504, value 1; its text at 0x65D520 is not written), record 1 (text "ao_settle1" at 0x65D508,
     * key1 from 0x65D514, key2 from 0x65D518, value 2), and the zero record at 0x65D540 that ends the table */
    static void CC_CDECL FillTable();
};

/* the hook entries */
void CC_CDECL S4R_CMapCheck_FillTable();   /* 0x4F0470 (cdecl, plain ret) */

#endif
