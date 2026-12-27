/* io/xml/XmlComment.hpp - the comment node of the XML reader (namespace io::xml; GUESS from the DOM node type 8, COMMENT_NODE).
 *
 * Derived from XmlNode. Vtable 0x604DAC. Its constructors are ported here (0x5927C0 and 0x592680, which name the node "#comment");
 * the kind check is ported too: the slot 3 of the vtable 0x604DAC. The class is a guess until the RTTI name is found.
 *
 * Layout, from the constructors 0x5927C0 and 0x592680 and the destructor 0x58E700:
 *   +0x00..+0x17 XmlNode (vtable, name at +0x04, ownerList at +0x14)
 *   +0x18 value, a MsvcString (16 bytes); released by DestroyBody. Its meaning is a guess (the text of the comment).
 *
 * Ported here:
 *   0x5927A0 ScalarDeletingDtor (thiscall, one stack argument: the flags; ret 4; returns this in eax): DestroyBody, then
 *            operator delete when bit 0 of the flags is set. Called from the vtable 0x604DAC, slot 0.
 *   0x58E700 DestroyBody (thiscall, no arguments; ret 0): releases value (ReleaseShared, cleared), then XmlNode::DestroyBase.
 *   0x592B50 IsKind (slot 3 of vtable 0x604DAC; thiscall, one stack argument: the kind; ret 4): kind == 8 (COMMENT_NODE).
 *            The original's other path calls 0x58F100, which only returns false.
 */
#ifndef S4R_IO_XML_XMLCOMMENT_HPP
#define S4R_IO_XML_XMLCOMMENT_HPP

#include "msvc6.h"
#include "msvc6_string.h"
#include "io/xml/XmlNode.hpp"
#include "io/xml/XmlTextWriter.hpp"

namespace io {
namespace xml {

class XmlComment : public XmlNode {
public:
    /* 0x5927C0 (thiscall, two stack arguments: the owner list, the value; ret 8; returns this): the name "#comment" is built in a
     * temporary and passed to the base constructor 0x58EF50; then the value is copied and the vtable 0x604DAC is written. */
    void ConstructComment(game::COwnedObjectList *owner, const msvc6::MsvcString *source);

    /* 0x592680 (thiscall, one stack argument: the value; ret 4; returns this): the same, with the owner list of the global 0x00A32A60
     * (XmlNode::DefaultOwnerList). */
    void ConstructCommentWithDefaultOwner(const msvc6::MsvcString *source);

    /* 0x592B70 (vtable 0x604DAC slot 4, reached through the thunk 0x592C20; thiscall, one stack argument: the owner list; ret 4;
     * returns the new comment, or null when the allocation returns null). The copy takes the value of this node through the
     * value's virtual slot 1 (CopyValue), and the name "#comment" comes from ConstructComment. */
    XmlComment *CloneWithOwner(game::COwnedObjectList *owner);

    /* 0x58E700 (thiscall, no arguments; ret 0): the derived part of the destructor, then the base part (DestroyBase). */
    void DestroyBody();

    /* 0x592B50 (slot 3; thiscall, one stack argument: the kind; ret 4): kind == 8 */
    static bool IsKind(uint32_t kind);

    /* 0x5A22D0 (vtable 0x604DAC slot 5; thiscall, one stack argument: the XML text writer; ret 4): writes "<!--", the value,
     * "-->" to the writer's output. Enters a level of the writer first, and after the text runs the writer's line feed
     * (FlushPending) and its level-leave (MarkLevelLeft). */
    void Write(io::xml::XmlTextWriter *writer);

    msvc6::MsvcString value; /* +0x18 (guess: the text of the comment) */
};

static_assert(offsetof(XmlComment, value) == 0x18, "value");

/* thunk: the original calling convention (this in ecx, the kind as the one stack argument; ret 4) */
bool CC_THISCALL S4R_XmlComment_IsKind(XmlComment *self, uint32_t kind); /* 0x592B50; ret 4 */
XmlComment *CC_THISCALL S4R_XmlComment_ConstructComment(XmlComment *self, game::COwnedObjectList *owner,
                                                        const msvc6::MsvcString *source); /* 0x5927C0; ret 8 */
XmlComment *CC_THISCALL S4R_XmlComment_ConstructCommentWithDefaultOwner(XmlComment *self,
                                                                        const msvc6::MsvcString *source); /* 0x592680; ret 4 */
XmlComment *CC_THISCALL S4R_XmlComment_CloneWithOwner(XmlComment *self, game::COwnedObjectList *owner); /* 0x592B70; ret 4 */
void CC_THISCALL S4R_XmlComment_Write(XmlComment *self, io::xml::XmlTextWriter *writer); /* 0x5A22D0; ret 4 */
/* thunks of the destructor: the scalar deleting destructor returns this in eax */
XmlComment *CC_THISCALL S4R_XmlComment_ScalarDeletingDtor(XmlComment *self, uint32_t flags); /* 0x5927A0; ret 4 */
void CC_THISCALL S4R_XmlComment_DestroyBody(XmlComment *self);                               /* 0x58E700 */

} // namespace xml
} // namespace io

#endif
