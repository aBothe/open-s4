/**
 * @file XmlFlaggedNamedNode.cpp
 * @brief XmlFlaggedNamedNode: an XmlNamedNode with one flag byte (guess; see XmlFlaggedNamedNode.hpp)
 * @details
 *   Functions 0x5908C0 (constructor) and 0x590AC0 (factory, vtable slot 4) of S4_Main.exe. The base constructor 0x590740 is
 *   XmlNamedNode::Construct. The temporary name is built from RunTimeName() and released right after the base constructor.
 */

#include "io/xml/XmlFlaggedNamedNode.hpp"
#include "io/xml/XmlRunTimeName.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable of the flagged node */
constexpr uint32_t kXmlFlaggedNamedNodeVtable = 0x00604D60u;
/* the size of an XmlFlaggedNamedNode object (the operator new argument of the original, 0x590AC0) */
constexpr uint32_t kXmlFlaggedNamedNodeSize = 0x1Cu;
} // namespace

/* 0x5908C0 (thiscall, two stack arguments: the owner list, the flag; ret 8; returns this). The original, in order:
 *   temp = string(RunTimeName()); XmlNamedNode base constructor(owner, temp); release temp;
 *   flag = low byte of the argument; vtable = 0x604D60. */
XmlFlaggedNamedNode *XmlFlaggedNamedNode::ConstructFlagged(game::COwnedObjectList *owner, uint8_t flagValue)
{
    msvc6::MsvcString name;
    name.Init(RunTimeName());
    msvc6::UnwindGuard releaseName([&] { name.ReleaseShared(); });
    XmlNamedNode::Construct(owner, &name);
    releaseName.Dismiss();
    name.ReleaseShared();

    flag = flagValue;
    vtable = reinterpret_cast<void *>(kXmlFlaggedNamedNodeVtable);
    return this;
}

/* 0x590AC0 (vtable 0x604D60 slot 4; thiscall, one stack argument: the owner list; ret 4; returns the child or null). The original:
 *   storage = operator new(0x1C); if storage != 0: child = ConstructFlagged(storage, owner, this->flag), else null.
 *   A throw frees the storage (the state-0 action 0x5BFA00 is operator delete). */
XmlFlaggedNamedNode *XmlFlaggedNamedNode::CreateChild(game::COwnedObjectList *owner)
{
    void *const storage = msvc6::OperatorNew(kXmlFlaggedNamedNodeSize);
    msvc6::UnwindGuard releaseStorage([&] { msvc6::OperatorDelete(storage); });
    XmlFlaggedNamedNode *child = nullptr;
    if (storage != nullptr) {
        child = reinterpret_cast<XmlFlaggedNamedNode *>(storage)->ConstructFlagged(owner, flag);
    }
    releaseStorage.Dismiss();
    return child;
}

XmlFlaggedNamedNode *CC_THISCALL S4R_XmlFlaggedNamedNode_ConstructFlagged(XmlFlaggedNamedNode *self, game::COwnedObjectList *owner,
                                                                          uint32_t flag)
{
    XmlFlaggedNamedNode *result = self->ConstructFlagged(owner, static_cast<uint8_t>(flag));
    S4R_NO_TAIL_JUMP();
    return result;
}

XmlFlaggedNamedNode *CC_THISCALL S4R_XmlFlaggedNamedNode_CreateChild(XmlFlaggedNamedNode *self, game::COwnedObjectList *owner)
{
    XmlFlaggedNamedNode *result = self->CreateChild(owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
