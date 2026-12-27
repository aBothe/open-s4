/**
 * @file AttDefaultList_IsKind.cpp
 * @brief AttDefaultList::IsKind (0x590690): slot 3 of vtable 0x604D30 (see AttDefaultList.hpp)
 * @details
 *   Function 0x590690 of S4_Main.exe (thiscall, one stack argument: the node kind; ret 4; bool in al):
 *     if (kind == 2) return true;  else return 0x58F100(kind)   (0x58F100 is stdcall and returns false)
 *   The result is therefore kind == 2.
 */

#include "io/xml/AttDefaultList.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of an attribute (ATTRIBUTE_NODE) */
constexpr uint32_t kAttributeNodeKind = 2u;
} // namespace

/* 0x590690 (slot 3; thiscall, one stack argument: the kind; ret 4; bool in al) */
bool AttDefaultList::IsKind(uint32_t kind)
{
    return kind == kAttributeNodeKind;
}

bool CC_THISCALL S4R_AttDefaultList_IsKind(AttDefaultList *self, uint32_t kind)
{
    (void)self;
    const bool result = AttDefaultList::IsKind(kind);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
