/**
 * @file XmlElement_ScalarDeletingDtor.cpp
 * @brief XmlElement: the scalar deleting destructor (0x591560; see XmlElement.hpp)
 */

#include "io/xml/XmlElement.hpp"

namespace io {
namespace xml {

namespace {
/* the flag bit of a scalar deleting destructor that frees the object */
constexpr uint32_t kDeleteFlag = 1u;
} // namespace

/* 0x591560 (thiscall, one stack argument: the flags; ret 4; returns this): the destructor body DestroyChildren (0x5915C0), then
 * operator delete when bit 0 of the flags is set. */
XmlElement *XmlElement::ScalarDeletingDtor(uint32_t flags)
{
    DestroyChildren();
    if ((flags & kDeleteFlag) != 0) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

XmlElement *CC_THISCALL S4R_XmlElement_ScalarDeletingDtor(XmlElement *self, uint32_t flags)
{
    XmlElement *const result = self->ScalarDeletingDtor(flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
