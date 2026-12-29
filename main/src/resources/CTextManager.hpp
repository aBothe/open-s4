/* resources/CTextManager.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_CTEXTMANAGER_HPP
#define S4R_CTEXTMANAGER_HPP

#include "msvc6.h"
#include "util/CStringEngineEx.hpp"

/* the language text table: the string engine of the game (its vptr, the table at +4 come from util::CStringEngineEx) */
namespace resources {
class CTextManager final : public util::CStringEngineEx {
public:
    /* g_pTextManager (0xA32A3C): the pointer variable of the language text table (reference: the game assigns it) */
    static CTextManager * &Current() { static CTextManager *value{}; return value; } /* 0xA32A3C */
    const char *GetText(int id) { return Lookup(id); }

    /* 0x4F4ED0 (thiscall, one argument: the language; ret 4; returns this): loads the language's text files. The object is
       built in place by the caller (S4R_CreateTextManager), which runs the constructor first. Its EH frame is not reproduced. */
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
    char **FillMissingWithKeyNames();
};

static_assert(sizeof(CTextManager) == 8, "CTextManager is the string engine: the vptr and the table");
}

/* the hook entries (thiscall, ret 4) */
bool CC_THISCALL S4R_CTextManager_ExtractStrings(resources::CTextManager *self, const uint8_t *data, int32_t length, bool append); /* 0x4F5090 */
bool CC_THISCALL S4R_CTextManager_Load(resources::CTextManager *self, const char *path, bool append); /* 0x4F5250 */
char **CC_THISCALL S4R_CTextManager_FillMissingWithKeyNames(resources::CTextManager *self); /* 0x4F5580 */

#endif
