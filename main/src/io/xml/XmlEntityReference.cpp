/**
 * @file XmlEntityReference.cpp
 * @brief XmlEntityReference: the entity reference node of the XML reader (guess; see XmlEntityReference.hpp)
 * @details
 *   Functions 0x590B40 (ConstructWithDefaultOwner), 0x590E30 (CreateChild) and 0x5914A0 (ResolvePredefinedCharacter).
 *   Not ported and called by address: 0x590740 (XmlNamedNode::Construct, ported), 0x594FF0 (the map's lower bound, an STL instance).
 *   The thrown object is UnknownEntityException (0x594080, ported). 0x591110 (PredefinedEntityTable::Initialize) is ported.
 */

#include "io/xml/XmlEntityReference.hpp"
#include "io/xml/PredefinedEntityTable.hpp"
#include "io/xml/UnknownEntityException.hpp"
#include "io/xml/XmlNode.hpp"
#include "UnwindGuard.hpp"

namespace io {
namespace xml {

namespace {
/* the vtable of the entity reference node */
constexpr uint32_t kXmlEntityReferenceVtable = 0x00604D78u;
/* the size of an XmlEntityReference object (the operator new argument of the original, 0x590E30) */
constexpr uint32_t kXmlEntityReferenceSize = 0x1Cu;

/* the STL lower bound of the predefined entity map (thiscall: the map in ecx, the key on the stack; ret 4; returns the node) */
constexpr uintptr_t kEntityMapLowerBoundAddress = 0x00594FF0u;
using EntityMapLowerBoundFn = PredefinedEntityTable::Node *(CC_THISCALL *)(void *map, const msvc6::MsvcString *key);

/* the throw info of the thrown UnknownEntityException (_CxxThrowException, 0x5B0280) */
constexpr uintptr_t kEntityExceptionThrowInfoAddress = 0x0061D400u;
} // namespace

/* 0x590B40 (thiscall, one stack argument: the name; ret 4; returns this). The original, in order:
 *   XmlNamedNode::Construct(DefaultOwnerList, name); character = 0; vtable = 0x604D78;
 *   if (!ResolvePredefinedCharacter()) throw the exception built from name (0x594080, _CxxThrowException 0x5B0280).
 * A throw destroys the base part (0x590780, XmlNode::DestroyBase). */
XmlEntityReference *XmlEntityReference::ConstructWithDefaultOwner(const msvc6::MsvcString *name)
{
    XmlNamedNode::Construct(XmlNode::DefaultOwnerList(), name);
    msvc6::UnwindGuard destroyBase([&] { DestroyBase(); });
    character = 0;
    vtable = reinterpret_cast<void *>(kXmlEntityReferenceVtable);
    if (!ResolvePredefinedCharacter()) {
        UnknownEntityException exception;
        exception.ConstructWithName(name);
        msvc6::CxxThrowException(&exception, reinterpret_cast<const void *>(kEntityExceptionThrowInfoAddress));
    }
    destroyBase.Dismiss();
    return this;
}

/* 0x590E30 (thiscall, one stack argument: the owner, not read by the original; ret 4; returns the child in eax, or null).
 * The original, in order: storage = operator new(0x1C); if storage != 0: child = ConstructWithDefaultOwner(storage, &name);
 * then child->character = this->character. A throw frees the storage (state 0, 0x5BFA80). */
XmlEntityReference *XmlEntityReference::CreateChild(game::COwnedObjectList *owner)
{
    (void)owner;
    void *const storage = msvc6::OperatorNew(kXmlEntityReferenceSize);
    msvc6::UnwindGuard releaseStorage([&] { msvc6::OperatorDelete(storage); });
    XmlEntityReference *child = nullptr;
    if (storage != nullptr) {
        child = reinterpret_cast<XmlEntityReference *>(storage)->ConstructWithDefaultOwner(&name);
    }
    releaseStorage.Dismiss();
    /* bug of the original kept: when the allocation returned null the original still writes the flag at address 0x18 */
    *reinterpret_cast<uint8_t *>(reinterpret_cast<uintptr_t>(child) + 0x18u) = character;
    return child;
}

/* 0x5914A0 (thiscall, no arguments; ret 0; bool in al). The original, in order:
 *   if (map.size == 0) PredefinedEntityTable::Initialize();
 *   node = lower_bound(map, name);
 *   found = node != map.head && !(name < node->name);   (operator< is the cdecl import at 0x5C1518)
 *   if found: character = node->character;  return found. */
bool XmlEntityReference::ResolvePredefinedCharacter()
{
    msvc6::Tree<PredefinedEntityTable::Node> &entities = PredefinedEntityTable::Map();
    if (entities.size == 0) {
        PredefinedEntityTable::Initialize();
    }
    PredefinedEntityTable::Node *const node =
        reinterpret_cast<EntityMapLowerBoundFn>(kEntityMapLowerBoundAddress)(&entities, &name);
    if (node == entities.head) {
        return false;
    }
    if (msvcp_string_less(&name, &node->name)) {
        return false;
    }
    character = node->character;
    return true;
}

XmlEntityReference *CC_THISCALL S4R_XmlEntityReference_ConstructWithDefaultOwner(XmlEntityReference *self,
                                                                                 const msvc6::MsvcString *name)
{
    self->ConstructWithDefaultOwner(name);
    S4R_NO_TAIL_JUMP();
    return self; /* the original returns this in eax */
}

XmlEntityReference *CC_THISCALL S4R_XmlEntityReference_CreateChild(XmlEntityReference *self, game::COwnedObjectList *owner)
{
    XmlEntityReference *const child = self->CreateChild(owner);
    S4R_NO_TAIL_JUMP();
    return child;
}

bool CC_THISCALL S4R_XmlEntityReference_ResolvePredefinedCharacter(XmlEntityReference *self)
{
    const bool found = self->ResolvePredefinedCharacter();
    S4R_NO_TAIL_JUMP();
    return found;
}

} // namespace xml
} // namespace io
