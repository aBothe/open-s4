/**
 * @file XmlDocumentFactory.cpp
 * @brief XmlDocumentFactory: creates a document object and hands it to the owner's list (see XmlDocumentFactory.hpp)
 * @details
 *   Function 0x593FD0 of S4_Main.exe. Original code (thiscall, the owner in ecx; plain ret):
 *     obj = operator new(0x58)                      (0x5B0242)
 *     doc = obj != 0 ? ctor(obj) : 0                (0x593850, thiscall; its eax is the document)
 *     owned = (doc != 0)                            (the unwind action deletes an owned document)
 *     owner->PushResultsTo(doc)                     (0x58F860, thiscall, the owner in ecx; the document is pushed)
 *     owned = 0 is never written on the normal path: the document is returned (eax = doc)
 *   The original clears nothing before its ret; on a throw the owned document is deleted by its slot 0 (flag 1).
 */

#include "io/xml/XmlDocumentFactory.hpp"
#include "io/xml/OwnedNodePtr.hpp"

namespace io {
namespace xml {

namespace {

/* the document object is 0x58 bytes (operator new of the original) */
constexpr uint32_t kDocumentSize = 0x58u;

/* 0x593850 (the document's constructor): thiscall, no stack arguments; returns the object in eax */
using DocumentCtorFn = void *(CC_THISCALL *)(void *);
constexpr uintptr_t kDocumentCtorAddr = 0x00593850u;

/* 0x58F860 (the owner's PushResultsTo): thiscall (the owner in ecx), one stack argument (the target); ret 4. Called by address. */
using PushResultsFn = void(CC_THISCALL *)(void *, void *);
constexpr uintptr_t kPushResultsAddr = 0x0058F860u;

} // namespace

void *XmlDocumentFactory::Create(void *owner)
{
    void *doc = nullptr;
    void *const obj = msvc6::OperatorNew(kDocumentSize);
    if (obj != nullptr) {
        doc = reinterpret_cast<DocumentCtorFn>(kDocumentCtorAddr)(obj);
    }

    OwnedNodePtr owned;
    owned.Set(doc);
    reinterpret_cast<PushResultsFn>(kPushResultsAddr)(owner, doc);
    /* the normal path keeps the document: it is handed to the caller, so it is not deleted */
    owned.Release();
    return doc;
}

void *CC_THISCALL S4R_XmlDocumentFactory_Create(void *owner)
{
    void *const result = XmlDocumentFactory::Create(owner);
    S4R_NO_TAIL_JUMP();
    return result;
}

} // namespace xml
} // namespace io
