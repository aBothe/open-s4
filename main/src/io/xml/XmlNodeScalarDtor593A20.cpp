/**
 * @file XmlNodeScalarDtor593A20.cpp
 * @brief Scalar deleting destructor 0x593A20 of an XML node class (owner not identified; see the header)
 * @details
 *   Original code (thiscall, the flags in one stack argument; ret 4):
 *     push esi; mov esi, ecx
 *     call 0x593A40                ; the body, thiscall, no arguments
 *     test byte [flags], 1; je done
 *     push esi; call 0x5AFEF6; add esp, 4   ; operator delete
 *   done: mov eax, esi; pop esi; ret 4
 */

#include "io/xml/XmlNodeScalarDtor593A20.hpp"

namespace io {
namespace xml {

namespace {

/* the flag bit of a scalar deleting destructor that frees the object */
constexpr uint32_t kDeleteFlag = 1u;

/* the body 0x593A40 (thiscall, no arguments; plain ret), an original function that is not rebuilt yet */
constexpr uintptr_t kBody593A40Addr = 0x00593A40u;

typedef void(CC_THISCALL *PlainBodyFn)(void *);

} // namespace

void *CC_THISCALL S4R_XmlNodeScalarDtor593A20(void *self, uint32_t flags)
{
    reinterpret_cast<PlainBodyFn>(kBody593A40Addr)(self);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::OperatorDelete(self);
    }
    S4R_NO_TAIL_JUMP();
    return self;
}

} // namespace xml
} // namespace io
