/* io/xml/UnknownEntityException.hpp - the object thrown for an entity reference whose name is not predefined (namespace io::xml;
 * the class name is a guess from its use in XmlEntityReference::ConstructWithDefaultOwner, 0x590B40).
 *
 * Layout (from 0x594080; size 0x14):
 *   +0x00 vtable 0x604D90 (written last by the constructor)
 *   +0x04 name: a copy of the entity name (std::string, 16 bytes)
 *
 * Ported here:
 *   0x594080 ConstructWithName (thiscall, one stack argument: the name; ret 4; returns this): the name is copied, then the vtable is set.
 */
#ifndef S4R_IO_XML_UNKNOWNENTITYEXCEPTION_HPP
#define S4R_IO_XML_UNKNOWNENTITYEXCEPTION_HPP

#include "msvc6.h"
#include "msvc6_string.h"

namespace io {
namespace xml {

class UnknownEntityException {
public:
    /* 0x594080 (thiscall, one stack argument: the name; ret 4; returns this) */
    UnknownEntityException *ConstructWithName(const msvc6::MsvcString *source);

    void *vtable;             /* +0x00 */
    msvc6::MsvcString name;   /* +0x04 */
};

static_assert(offsetof(UnknownEntityException, name) == 0x04, "name");
static_assert(sizeof(UnknownEntityException) == 0x14, "size of the thrown object");

} // namespace xml
} // namespace io

/* thunk: the original calling convention (this in ecx, the name as the one stack argument; ret 4) */
io::xml::UnknownEntityException *CC_THISCALL S4R_UnknownEntityException_ConstructWithName(io::xml::UnknownEntityException *self,
                                                                                          const msvc6::MsvcString *source); /* 0x594080; ret 4 */

#endif
