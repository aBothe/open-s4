/* util/CStringEngineEx.hpp - the CStringEngineEx class (RTTI CStringEngineEx, vtable 0x5F4DA0; its base is CStringEngine, vtable
   0x5F4DAC, which is not rebuilt). Layout: +0 the vtable, +4 the table of string pointers (0xEFC entries, indexed by the id). The
   empty string at 0x7D20B4 is returned for a missing id. */
#ifndef S4R_CSTRINGENGINEEX_HPP
#define S4R_CSTRINGENGINEEX_HPP

#include "msvc6.h"

class CStringEngineEx {
public:
    /* the vtable pointer (0x5F4DA0 for CStringEngineEx itself) */
    uintptr_t vtable;
    /* +4: the table of string pointers */
    const char **table;

    /* the empty string returned for a missing or out-of-range id */
    static const char *EmptyString() { return reinterpret_cast<const char *>(static_cast<uintptr_t>(EXE_ADDRESS(0x007D20B4u))); }

    /* 0x4F5620 (thiscall, one argument: the id; ret 4; slot 1 of the vtable). Returns the string of the id when the id is in 0..0xEFB
       and its table entry is not null; otherwise the empty string. */
    const char *Lookup(int32_t index);

    /* 0x4F5030 (thiscall, no arguments; ret): the destructor body. Stores the CStringEngineEx vtable (0x5F4DA0), frees every
       non-null string of the table (0xEFC entries) and the table, and leaves the base vtable (0x5F4DAC, CStringEngine) in place. */
    void DtorBody();

    /* 0x4F5010 (thiscall, one argument: the flags; ret 4; slot 0 of the vtable): the scalar deleting destructor. Runs DtorBody, then
       frees the object (0x5AFEF6) when bit 0 of the flags is set. Returns this. */
    CStringEngineEx *DeletingDestructor(uint32_t flags);
};

static_assert(offsetof(CStringEngineEx, table) == 4, "CStringEngineEx::table must be at +4");

/* the hook entry (thiscall) */
const char *CC_THISCALL S4R_CStringEngineEx_Lookup(CStringEngineEx *self, int32_t index);
void CC_THISCALL S4R_CStringEngineEx_DtorBody(CStringEngineEx *self);
CStringEngineEx *CC_THISCALL S4R_CStringEngineEx_DeletingDestructor(CStringEngineEx *self, uint32_t flags);

#endif
