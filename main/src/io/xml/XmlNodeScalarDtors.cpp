/**
 * @file XmlNodeScalarDtors.cpp
 * @brief Scalar deleting destructors of three XML node classes whose names are not known yet (guesses; see XmlNodeScalarDtors.hpp)
 */

#include "io/xml/XmlNodeScalarDtors.hpp"

namespace io {
namespace xml {

namespace {
/* the flag bit of a scalar deleting destructor that frees the object */
constexpr uint32_t kDeleteFlag = 1u;
/* the body of 0x590DB0 (thiscall, no arguments; ret 0), an original function that is not rebuilt yet */
constexpr uintptr_t kBody590BE0Addr = 0x00590BE0u;

typedef void(CC_THISCALL *PlainBodyFn)(void *);

/* the pattern of 0x590890 and 0x590BC0: the body (XmlNode::DestroyBase), then operator delete when bit 0 of the flags is set */
XmlNode *DestroyNodeThenDelete(XmlNode *self, uint32_t flags)
{
    self->DestroyBase();
    if ((flags & kDeleteFlag) != 0) {
        msvc6::OperatorDelete(self);
    }
    return self;
}
} // namespace

} // namespace xml
} // namespace io

/* 0x590890 (thiscall, the flags; ret 4; returns this) */
io::xml::XmlNode *CC_THISCALL S4R_XmlNodeSub_ScalarDeletingDtor_590890(io::xml::XmlNode *self, uint32_t flags)
{
    io::xml::XmlNode *const result = io::xml::DestroyNodeThenDelete(self, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x590BC0 (thiscall, the flags; ret 4; returns this): the same pattern as 0x590890 */
io::xml::XmlNode *CC_THISCALL S4R_XmlNodeSub_ScalarDeletingDtor_590BC0(io::xml::XmlNode *self, uint32_t flags)
{
    io::xml::XmlNode *const result = io::xml::DestroyNodeThenDelete(self, flags);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x590DB0 (thiscall, the flags; ret 4; returns this): the body 0x590BE0 is called by its address, then the delete */
void *CC_THISCALL S4R_XmlNodeSub_ScalarDeletingDtor_590DB0(void *self, uint32_t flags)
{
    reinterpret_cast<io::xml::PlainBodyFn>(io::xml::kBody590BE0Addr)(self);
    if ((flags & io::xml::kDeleteFlag) != 0) {
        msvc6::OperatorDelete(self);
    }
    S4R_NO_TAIL_JUMP();
    return self;
}
