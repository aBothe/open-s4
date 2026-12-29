/* resources/CTextManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CTEXTMANAGER_HPP
#define S4R_CTEXTMANAGER_HPP

#include "msvc6.h"

/* language text table: vfunc 1 = text of a text id */
namespace resources {
class CTextManager {
public:
    /* g_pTextManager (0xA32A3C): the pointer variable of the language text table (reference: the game assigns it) */
    static CTextManager * &Current() { static CTextManager *value{}; return value; } /* 0xA32A3C */
    const char *GetText(int id) { return ((const char *(CC_THISCALL *)(CTextManager *, int))VFUNC(this, 1))(this, id); }

    /* 0x4F4ED0 (thiscall, one argument: the language; ret 4; returns this): the constructor (CTextManager.cpp). Its EH frame
       is not reproduced. */
    CTextManager *Construct(int language);

    /* 0x4F5250 (thiscall, two arguments: the file name and the append flag; ret 8; returns al): reads a text file into the
       table (CTextManager.cpp). The original's catch of a BaseLib file exception returns false. */
    bool Load(const char *path, bool append);

    /* 0x4F5090 (thiscall, three arguments: the data, its length and the append flag; ret 0xC): splits the text dat data into
       the table. Each record is an int length and that many bytes; a missing record gets an empty string unless append is set.
       Returns false after a trace line for a bad argument, a wrong version, a short record or a count mismatch. */
    bool ExtractStrings(const uint8_t *data, int32_t length, bool append);

    /* 0x4F5580 (thiscall, no arguments; ret 0; returns the table in eax): every null entry of the table becomes "<key>", the key
       being the config key name of its id (CTextManager_FillMissingKeys.cpp). A null table is returned as it is. */
    uint32_t *FillMissingWithKeyNames();

    const void *vtbl;   /* +0x00: 0x5F4DA0 */
    uint32_t *table;    /* +0x04: the text table, allocated by Load */
};
}

/* the hook entry (thiscall, ret 4) */
resources::CTextManager *CC_THISCALL S4R_CTextManager_Construct(resources::CTextManager *self, int language); /* 0x4F4ED0 */
bool CC_THISCALL S4R_CTextManager_ExtractStrings(resources::CTextManager *self, const uint8_t *data, int32_t length, bool append); /* 0x4F5090 */
bool CC_THISCALL S4R_CTextManager_Load(resources::CTextManager *self, const char *path, bool append); /* 0x4F5250 */
uint32_t *CC_THISCALL S4R_CTextManager_FillMissingWithKeyNames(resources::CTextManager *self); /* 0x4F5580 */

#endif
