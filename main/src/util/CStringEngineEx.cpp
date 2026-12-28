/**
 * @file CStringEngineEx.cpp
 * @brief CStringEngineEx (lookup 0x4F5620)
 */

#include "engine/ExeImage.hpp"
#include "engine/ForBuild.hpp"
#include "s4.h"
#include "util/CStringEngineEx.hpp"

/* 0x4F5620 (thiscall, one argument: the id; ret 4; slot 1). An id outside 0..0xEFB, a missing table or a null entry gives the empty
   string at 0x7D20B4. */
const char *CStringEngineEx::Lookup(int32_t index)
{
    if (table == nullptr || index < 0 || index >= engine::ForBuild<int32_t>(0xEFC, 0xEAA)) {
        return EmptyString();
    }
    const char *entry = table[index];
    if (entry == nullptr) {
        return EmptyString();
    }
    return entry;
}

/* 0x4F5030 (thiscall, no arguments; ret): the destructor body. The strings are freed with the CRT free at 0x5AFEF6 (cdecl, one
   argument), the table last. The vtable ends as the CStringEngine base (0x5F4DAC) in both cases. */
void CStringEngineEx::DtorBody()
{
    vtable = static_cast<uintptr_t>(EXE_ADDRESS(0x005F4DA0u));
    if (table != nullptr) {
        const int32_t entryCount = engine::ForBuild<int32_t>(0xEFC, 0xEAA);
        for (int32_t i = 0; i < entryCount; ++i) {
            if (table[i] != nullptr) {
                msvc6::OperatorDelete(const_cast<char *>(table[i]));
                table[i] = nullptr;
            }
        }
        msvc6::OperatorDelete(table);
        table = nullptr;
    }
    vtable = static_cast<uintptr_t>(EXE_ADDRESS(0x005F4DACu));
}

const char *CC_THISCALL S4R_CStringEngineEx_Lookup(CStringEngineEx *self, int32_t index)
{
    const char *result = self->Lookup(index);
    S4R_NO_TAIL_JUMP();
    return result;
}

void CC_THISCALL S4R_CStringEngineEx_DtorBody(CStringEngineEx *self)
{
    self->DtorBody();
    S4R_NO_TAIL_JUMP();
}

/* 0x4F5010 (thiscall, one argument: the flags; ret 4): the body runs first; the object is freed when bit 0 of the flags is set. */
CStringEngineEx *CStringEngineEx::DeletingDestructor(uint32_t flags)
{
    DtorBody();
    if ((flags & 1u) != 0u) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

CStringEngineEx *CC_THISCALL S4R_CStringEngineEx_DeletingDestructor(CStringEngineEx *self, uint32_t flags)
{
    CStringEngineEx *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    __asm__ __volatile__("" ::: "memory");
    return r;
}
