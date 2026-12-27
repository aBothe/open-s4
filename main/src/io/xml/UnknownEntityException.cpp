/**
 * @file UnknownEntityException.cpp
 * @brief io::xml::UnknownEntityException::ConstructWithName (0x594080; see UnknownEntityException.hpp)
 * @details
 *   Function 0x594080 of S4_Main.exe (thiscall, one stack argument: const std::string& name; ret 4; returns this).
 *   The original copies the string with basic_string(const basic_string&, 0, npos) (inlined MSVC6 code, _Grow and memmove
 *   through the MSVCP60 imports), then writes the vtable 0x604D90. The copy is done with MsvcString::Assign, which is the
 *   same assign(other, 0, npos) call. The original's self-copy test (source equal to this->name) is not needed: a freshly
 *   allocated object is never its own source.
 */

#include "io/xml/UnknownEntityException.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable of the thrown object (the original writes it after the copy) */
constexpr uintptr_t kUnknownEntityExceptionVtable = 0x00604D90u;
} // namespace

/* 0x594080 (thiscall, one stack argument: the name; ret 4; returns this) */
UnknownEntityException *UnknownEntityException::ConstructWithName(const msvc6::MsvcString *source)
{
    name.InitEmpty();
    name.Assign(*source);
    vtable = reinterpret_cast<void *>(kUnknownEntityExceptionVtable);
    return this;
}

} // namespace xml
} // namespace io

io::xml::UnknownEntityException *CC_THISCALL S4R_UnknownEntityException_ConstructWithName(io::xml::UnknownEntityException *self,
                                                                                          const msvc6::MsvcString *source)
{
    io::xml::UnknownEntityException *const result = self->ConstructWithName(source);
    S4R_NO_TAIL_JUMP();
    return result;
}
