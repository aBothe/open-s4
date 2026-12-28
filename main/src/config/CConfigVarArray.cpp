/* config/CConfigVarArray.cpp - CConfigVarArray, see CConfigVarArray.hpp (a guess at the class; vtable 0x604F34) */
#include "engine/ExeImage.hpp"
#include "config/CConfigVarArray.hpp"
#include "UnwindGuard.hpp"

namespace config {

/* The VTBL_ of the class (0x604F34): stored by the destructor before the buffer is freed. */
#define VTBL_ConfigVarArray ((const void *)EXE_ADDRESS(0x00604F34))

/* 0x599300: stores this class's vtable, deletes the buffer at +8, then runs the base destructor body (which stores
 * the CConfigVar vtable). The original order is kept. */
void CConfigVarArray::DestructBody()
{
    m_vptr = VTBL_ConfigVarArray;
    msvc6::OperatorDelete(m_buffer);
    CConfigVar::DtorBody();
}

/* 0x5992E0: the body, then the object is deleted when flags bit 0 is set (the same pattern as CConfigVar's 0x431350) */
CConfigVarArray *CConfigVarArray::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if (flags & 1)
        operator delete(this);
    return this;
}

/* 0x599BA0 and 0x599B90 (mov eax, [ecx+8]; ret): the buffer */
void *CConfigVarArray::Buffer() const
{
    return m_buffer;
}

/* 0x599240: the flags, the state-0 guard and the vptr are stored in the original's order; then count * 4 bytes are allocated
 * and filled from the source (rep movsd), or zeroed when the source is null (rep stosd). The guard is the unwind action of
 * state 0 (0x5C0430 -> 0x5996F0): CConfigVar::SetVtableOnly on this object, when a throw leaves the body. */
CConfigVarArray *CConfigVarArray::Construct(const void *source, uint32_t count)
{
    m_valid = 0;
    m_flag5 = 2;
    m_flag6 = static_cast<uint8_t>(count);
    m_flag7 = 0;
    msvc6::UnwindGuard onThrow([this] { CConfigVar::SetVtableOnly(); });
    m_vptr = VTBL_ConfigVarArray;
    m_buffer = msvc6::OperatorNew(count * 4);
    uint32_t *dst = static_cast<uint32_t *>(m_buffer);
    if (source != nullptr) {
        const uint32_t *src = static_cast<const uint32_t *>(source);
        for (uint32_t i = 0; i < count; ++i)
            dst[i] = src[i];
    } else {
        for (uint32_t i = 0; i < count; ++i)
            dst[i] = 0;
    }
    onThrow.Dismiss();
    return this;
}

/* 0x599390 (slot 19): CConfigVar::SetVtableOnly (0x599C90), then the object is deleted when flags bit 0 is set */
CConfigVarArray *CConfigVarArray::DeletingDestructorVtableOnly(uint32_t flags)
{
    CConfigVar::SetVtableOnly();
    if (flags & 1)
        operator delete(this);
    return this;
}

}

/* thiscall thunks of the members above */
void CC_THISCALL S4R_CConfigVarArray_DestructBody(config::CConfigVarArray *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

config::CConfigVarArray *CC_THISCALL S4R_CConfigVarArray_DeletingDestructor(config::CConfigVarArray *self, uint32_t flags)
{
    config::CConfigVarArray *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

void *CC_THISCALL S4R_CConfigVarArray_Buffer(config::CConfigVarArray *self)
{
    const void *result = self->Buffer();
    S4R_NO_TAIL_JUMP();
    return const_cast<void *>(result);
}

config::CConfigVarArray *CC_THISCALL S4R_CConfigVarArray_Construct(config::CConfigVarArray *self, const void *source, uint32_t count)
{
    config::CConfigVarArray *result = self->Construct(source, count);
    S4R_NO_TAIL_JUMP();
    return result;
}

config::CConfigVarArray *CC_THISCALL S4R_CConfigVarArray_DeletingDestructorVtableOnly(config::CConfigVarArray *self, uint32_t flags)
{
    config::CConfigVarArray *result = self->DeletingDestructorVtableOnly(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
