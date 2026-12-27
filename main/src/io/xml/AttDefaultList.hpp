/*
 * AttDefaultList: the list that holds the quoted default value of an attribute definition (guess; the vtable 0x604D30 has no
 * RTTI name). Derived from game::COwnedObjectList: it adds no fields (size 0x2C, as the list storage of AttDefaultValue::Read).
 *
 * Ported here:
 *   0x590490 Construct (thiscall, two stack arguments: the owner, the source; ret 8; returns this): the base constructor
 *            COwnedObjectList::Construct, then the vtable 0x604D30.
 *   0x5904B0 ScalarDeletingDtor (thiscall, one stack argument: the flags; ret 4; returns this): DestroyBody (the original
 *            0x58C4B0 is a jump to the base body 0x58F740), then operator delete when bit 0 of the flags is set.
 *   0x5904D0 ForwardSlot2 (slot 1 of the vtable 0x604D30; thiscall, one stack argument; ret 4): calls slot 2 of the vtable
 *            with the same argument and returns that argument.
 *   0x5906B0 CreateChildList (the body of slot 4, reached through the original thunk 0x590730; thiscall, one stack argument:
 *            the owner; ret 4; returns the child or null). The name of the slot's role is a guess.
 *   0x5A1A80 Write (slot 5 of the vtable 0x604D30; thiscall, one stack argument: the writer; ret 4), in AttDefaultList_Write.cpp.
 */
#ifndef S4R_IO_XML_ATTDEFAULTLIST_HPP
#define S4R_IO_XML_ATTDEFAULTLIST_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "game/COwnedObjectList.hpp"
#include "io/xml/XmlTextWriter.hpp"

namespace io {
namespace xml {

class AttDefaultList : public game::COwnedObjectList {
public:
    /* 0x590490 (thiscall, two stack arguments: the owner, the source; ret 8; returns this) */
    AttDefaultList *Construct(game::COwnedObjectList *owner, const msvc6::MsvcString *source);

    /* 0x5904B0 (thiscall, one stack argument: the flags; ret 4; returns this) */
    AttDefaultList *ScalarDeletingDtor(uint32_t flags);

    /* 0x5904D0 (slot 1 of vtable 0x604D30; thiscall, one stack argument; ret 4; returns the argument) */
    uint32_t ForwardSlot2(uint32_t argument);

    /* 0x5906B0 (thiscall, one stack argument: the owner; ret 4; returns the child in eax, or null) */
    AttDefaultList *CreateChildList(game::COwnedObjectList *owner);

    /* 0x5A1A80 (vtable 0x604D30 slot 5; thiscall, one stack argument: the XML text writer; ret 4): writes the name, `="`, the
     * children through their slot 5 (CallElementsSlot5), then `"`. */
    void Write(io::xml::XmlTextWriter *writer);

    /* 0x590690 (vtable 0x604D30 slot 3; thiscall, one stack argument: the node kind; ret 4; bool in al): kind == 2, the DOM
     * ATTRIBUTE_NODE type. The original's other path calls 0x58F100, which only returns false. */
    static bool IsKind(uint32_t kind);
};

/* thunks: the original calling conventions (this in ecx; the stack arguments as the original; the callee pops them) */
AttDefaultList *CC_THISCALL S4R_AttDefaultList_Construct(AttDefaultList *self, game::COwnedObjectList *owner,
                                                         const msvc6::MsvcString *source); /* 0x590490; ret 8 */
AttDefaultList *CC_THISCALL S4R_AttDefaultList_ScalarDeletingDtor(AttDefaultList *self, uint32_t flags); /* 0x5904B0; ret 4 */
uint32_t CC_THISCALL S4R_AttDefaultList_ForwardSlot2(AttDefaultList *self, uint32_t argument);          /* 0x5904D0; ret 4 */
AttDefaultList *CC_THISCALL S4R_AttDefaultList_CreateChildList(AttDefaultList *self, game::COwnedObjectList *owner); /* 0x5906B0; ret 4 */
bool CC_THISCALL S4R_AttDefaultList_IsKind(AttDefaultList *self, uint32_t kind); /* 0x590690; ret 4 */
void CC_THISCALL S4R_AttDefaultList_Write(AttDefaultList *self, io::xml::XmlTextWriter *writer); /* 0x5A1A80; ret 4 */

} // namespace xml
} // namespace io

#endif
