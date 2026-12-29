/* config/CConfigVarArray.hpp - a configuration variable derived from CConfigVar that owns a heap buffer at +8.
 *
 * GUESS: the name comes from its job (a variable that holds an array, like the TStaticConfigIntArray instances of the game).
 * The vtable 0x604F34 has no RTTI record in S4_Main.exe (the dword before it is not a COL pointer), so the class is
 * unnamed in the original. Its slot 0 and slot 1 are CConfigVar's defaults (0x431310, 0x431320).
 * The destructor body 0x599300: stores this vtable, frees the buffer at +8 (operator delete 0x5AFEF6), then runs the base
 * destructor body (CConfigVar::DtorBody, 0x5C5A40). Rename when the real class is known.
 */
#ifndef S4R_CCONFIGVARARRAY_HPP
#define S4R_CCONFIGVARARRAY_HPP

#include "msvc6.h"
#include "config/CConfigVar.hpp"

namespace config {
class CConfigVarArray final : public CConfigVar { /* no RTTI; the object holds a heap buffer at +8 */
public:
    /* writes no field: Construct fills the object */
    CConfigVarArray() : CConfigVar(KeepFields{}) {}
    /* 0x599BA0 (slot 3) and 0x599B90 (slot 4): the buffer at +8 */
    int32_t *ArrayStart() override { return static_cast<int32_t *>(m_buffer); }
    int32_t *ArrayAddress() override { return static_cast<int32_t *>(m_buffer); }
    /* 0x599300 (the body) and 0x5992E0 (slot 9): frees the buffer */
    ~CConfigVarArray() override;
    /* 0x599240 (thiscall, two stack arguments: the source dwords (null = zeros) and their count; ret 8): the constructor.
     * The caller allocates the object (0xC bytes) and calls this; the base constructor 0x599320 is not called. Stores
     * +4 = 0, +5 = 2 (this class; the other game variables have 1), +6 = count as a byte, +7 = 0, then allocates
     * count * 4 bytes into +8 and copies or zero-fills them. The unwind action of the original (state 0, 0x5C0430 jumps to
     * 0x5996F0) is CConfigVar::SetVtableOnly on this object. Returns this. */
    CConfigVarArray *Construct(const void *source, uint32_t count);

    void *m_buffer; /* +8: the heap buffer, freed by the destructor (operator delete 0x5AFEF6) */
};
}

/* hook thunks of the members above */
void CC_THISCALL S4R_CConfigVarArray_DestructBody(config::CConfigVarArray *self);
config::CConfigVarArray *CC_THISCALL S4R_CConfigVarArray_DeletingDestructor(config::CConfigVarArray *self, uint32_t flags);
void *CC_THISCALL S4R_CConfigVarArray_Buffer(config::CConfigVarArray *self);
config::CConfigVarArray *CC_THISCALL S4R_CConfigVarArray_Construct(config::CConfigVarArray *self, const void *source, uint32_t count);
config::CConfigVarArray *CC_THISCALL S4R_CConfigVarArray_DeletingDestructorVtableOnly(config::CConfigVarArray *self, uint32_t flags);

#endif
