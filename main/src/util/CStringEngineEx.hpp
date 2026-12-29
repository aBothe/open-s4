/* util/CStringEngineEx.hpp - the string table of the game (RTTI CStringEngineEx, vtable 0x5F4DA0; its base is CStringEngine,
   vtable 0x5F4DAC). Layout: +0 the vptr, +4 the table of string pointers (0xEFC entries, indexed by the id). The empty string at
   0x7D20B4 is returned for a missing id. CTextManager is the object of this class in the game. */
#ifndef S4R_CSTRINGENGINEEX_HPP
#define S4R_CSTRINGENGINEEX_HPP

#include "msvc6.h"
#include "util/CStringEngine.hpp"

namespace util {

class CStringEngineEx : public CStringEngine {
public:
    CStringEngineEx() : table(nullptr) {}
    /* frees every non-null string of the table (0xEFC entries) and the table (the original's destructor body 0x4F5030) */
    ~CStringEngineEx() override;

    /* the empty string returned for a missing or out-of-range id */
    static const char *EmptyString() { return ""; }

    /* 0x4F5620 (thiscall, one argument: the id; ret 4; slot 1 of the vtable). Returns the string of the id when the id is in
     * 0..0xEFB and its table entry is not null; otherwise the empty string. */
    const char *Lookup(int32_t index) override;

    char **table; /* +4: the table of string pointers, allocated by the loader */
};

static_assert(sizeof(CStringEngineEx) == 8, "CStringEngineEx is the vptr and the table");
static_assert(offsetof(CStringEngineEx, table) == 4, "CStringEngineEx::table must be at +4");

}

/* the hook entry (thiscall) */
const char *CC_THISCALL S4R_CStringEngineEx_Lookup(util::CStringEngineEx *self, int32_t index); /* 0x4F5620 */

#endif
