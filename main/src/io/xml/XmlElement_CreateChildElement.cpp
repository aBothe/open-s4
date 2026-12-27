/**
 * @file XmlElement_CreateChildElement.cpp
 * @brief XmlElement::CreateChildElement (0x591920): the body of vtable 0x604D94 slot 4 (see XmlElement.hpp)
 * @details
 *   Function 0x591920 of S4_Main.exe (thiscall, one stack argument: the owner; ret 4; returns the child in eax):
 *     storage = operator new(0x40)                              (0x5B0242, cdecl)
 *     child   = storage != 0 ? XmlElement::Construct(storage, owner, &name) : 0   (0x591580)
 *     owned   = (child != 0)                                    (OwnedNodePtr, see OwnedNodePtr.hpp)
 *     PushResultsTo(child)                                      (0x58F860, thiscall, this element)
 *     owned is released on the normal path: the child is returned
 *   On a throw: before the child is owned, the storage is freed (operator delete 0x5AFEF6); after it, the child is deleted
 *   through its slot 0 with flag 1 (the original's state-1 unwind action at 0x58DEC0, the OwnedNodePtr destructor).
 */

#include "io/xml/XmlElement.hpp"
#include "io/xml/OwnedNodePtr.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the size of an XmlElement object (the operator new argument of the original) */
constexpr uint32_t kXmlElementSize = 0x40u;
} // namespace

/* 0x591920 (thiscall, one stack argument: the owner; ret 4; returns the child in eax, or null) */
XmlElement *XmlElement::CreateChildElement(game::COwnedObjectList *owner)
{
    void *const storage = msvc6::OperatorNew(kXmlElementSize);
    /* frees the storage when the construction throws (the original's state-0 unwind action) */
    msvc6::UnwindGuard releaseStorage([&] { msvc6::OperatorDelete(storage); });
    XmlElement *child = nullptr;
    if (storage != nullptr) {
        child = reinterpret_cast<XmlElement *>(storage)->Construct(owner, &name);
    }
    releaseStorage.Dismiss();

    /* the child is owned while the results are pushed to it; the normal path hands it to the caller */
    OwnedNodePtr ownedChild;
    ownedChild.Set(child);
    PushResultsTo(child);
    ownedChild.Release();
    return child;
}

/* 0x591920 is reached through the thunk of vtable slot 4 (0x5919A0, original): this thunk is the hook entry */
XmlElement *CC_THISCALL S4R_XmlElement_CreateChildElement(XmlElement *self, game::COwnedObjectList *owner)
{
    XmlElement *const result = self->CreateChildElement(owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
