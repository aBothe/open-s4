/* config/CConfigVarString.cpp - CConfigVarString, see CConfigVarString.hpp (a guess at the class; vtable 0x604E5C) */
#include "engine/ExeImage.hpp"
#include "config/CConfigVarString.hpp"

namespace config {

/* The vtable of the class (0x604E5C): stored by the destructor before the string is released. */
static const void *ConfigVarStringVtable() { return reinterpret_cast<const void *>(EXE_ADDRESS(0x00604E5C)); }

/* 0x599B40: stores this class's vtable, releases the std::string at +8 (the release of 0x594380 / ReleaseShared: the
 * reference count byte before the buffer, or the buffer itself is freed), then runs the base destructor body, which stores
 * the CConfigVar vtable. The original order is kept. */
void CConfigVarString::DestructBody()
{
    m_vptr = ConfigVarStringVtable();
    m_text.ReleaseShared();
    CConfigVar::DtorBody();
}

/* 0x599B20: the body, then the object is deleted when flags bit 0 is set (the same pattern as CConfigVarArray's 0x5992E0) */
CConfigVarString *CConfigVarString::DeletingDestructor(uint32_t flags)
{
    DestructBody();
    if (flags & 1)
        operator delete(this);
    return this;
}

}

/* thiscall thunks of the members above */
void CC_THISCALL S4R_CConfigVarString_DestructBody(config::CConfigVarString *self)
{
    self->DestructBody();
    S4R_NO_TAIL_JUMP();
}

config::CConfigVarString *CC_THISCALL S4R_CConfigVarString_DeletingDestructor(config::CConfigVarString *self, uint32_t flags)
{
    config::CConfigVarString *result = self->DeletingDestructor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}
