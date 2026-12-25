/**
 * @file XmlElement.cpp
 * @brief XmlElement: the element node of the XML reader (guess; see XmlElement.hpp)
 * @details
 *   Functions 0x591900 (slot 3 of vtable 0x604D94), 0x591520, 0x591580, 0x5915C0 and 0x5919B0 of S4_Main.exe.
 */

#include "io/xml/XmlElement.hpp"

namespace io {
namespace xml {

namespace {
/* the DOM node type of an element (ELEMENT_NODE) */
constexpr uint32_t kXmlElementKind = 1u;

/* the vtable the constructors write (over the base's 0x604D18) */
constexpr uintptr_t kXmlElementVtable = 0x00604D94u;
/* the global that holds the default owner list (see XmlNode::DefaultOwnerList) */
constexpr uintptr_t kDefaultOwnerListAddr = 0x00A32A60u;
/* the result of a failed search of FindAttribute: the address of a global of the original, returned as it is */
constexpr uintptr_t kNotFoundSentinelAddr = 0x00A32B30u;
/* the base constructor (COwnedObjectList, thiscall, owner and source; ret 8) and destructor body (thiscall; ret 0) */
constexpr uintptr_t kBaseConstructorAddr = 0x0058F6E0u;
constexpr uintptr_t kBaseDestructorAddr = 0x0058F740u;

/* the attribute protocol (see COwnedObjectList): slot 0 is the deleting destructor, called with flag 1 */
constexpr unsigned kAttributeSlotDelete = 0;
constexpr uint32_t kDeleteFlag = 1u;
/* the attribute's name (MsvcString) follows its vtable */
constexpr uintptr_t kAttributeNameOffset = 4;

typedef void(CC_THISCALL *AttributeDeleteFn)(void *, uint32_t);
typedef void(CC_THISCALL *BaseConstructFn)(void *, game::COwnedObjectList *, const msvc6::MsvcString *);
typedef void(CC_THISCALL *BaseDestructFn)(void *);
} // namespace

/* 0x591900 (slot 3): kind == 1. The original returns al; the other path returns the false of 0x58F100. */
bool XmlElement::IsKind(uint32_t kind)
{
    return kind == kXmlElementKind;
}

bool CC_THISCALL S4R_XmlElement_IsKind(XmlElement *self, uint32_t kind)
{
    (void)self;
    return XmlElement::IsKind(kind);
}

/* 0x591520 (thiscall, one stack argument: the source; ret 4; returns this). The original pushes the source, then the global
 * default owner list, calls the base constructor 0x58F6E0, then stores the low byte of the source at +0x2C. */
XmlElement *XmlElement::ConstructDefault(const msvc6::MsvcString *source)
{
    game::COwnedObjectList *const owner = *reinterpret_cast<game::COwnedObjectList **>(kDefaultOwnerListAddr);
    return Construct(owner, source);
}

/* 0x591580 (thiscall, two stack arguments: the owner, the source; ret 8; returns this). The base constructor is called by its
 * original address (it is still original); the flag and the attributes are written after it, the vtable last. */
XmlElement *XmlElement::Construct(game::COwnedObjectList *owner, const msvc6::MsvcString *source)
{
    reinterpret_cast<BaseConstructFn>(kBaseConstructorAddr)(this, owner, source);
    flag2C = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(source) & 0xFFu);
    attributeBegin = nullptr;
    attributeEnd = nullptr;
    attributeCapEnd = nullptr;
    flag3C = 0;
    vtable = reinterpret_cast<void *>(kXmlElementVtable);
    return this;
}

/* 0x5915C0 (thiscall, no arguments; ret 0): the vtable is written first; each non-null attribute is deleted through its slot 0
 * with flag 1 (the end is read again after every attribute, as the original does); the attribute buffer is released (operator delete,
 * 0x5AFEF6); the three pointers are cleared; then the base destructor 0x58F740 runs last. */
void XmlElement::DestroyChildren()
{
    vtable = reinterpret_cast<void *>(kXmlElementVtable);
    for (void **slot = attributeBegin; slot < attributeEnd; ++slot) {
        void *const attribute = *slot;
        if (attribute != nullptr) {
            reinterpret_cast<AttributeDeleteFn>(VFUNC(attribute, kAttributeSlotDelete))(attribute, kDeleteFlag);
        }
    }
    msvc6::OperatorDelete(attributeBegin);
    attributeBegin = nullptr;
    attributeEnd = nullptr;
    attributeCapEnd = nullptr;
    reinterpret_cast<BaseDestructFn>(kBaseDestructorAddr)(this);
}

/* 0x5919B0 (thiscall, one stack argument: the name; ret 4): each attribute, from the first to the end (the end is read again on
 * every step), is compared with the name (the MSVCP60 string equality with a C string, cdecl) on its name at attribute +4. The first
 * equal attribute is returned; when none is equal the original returns the address 0xA32B30 (the sentinel is kept as it is). */
void *XmlElement::FindAttribute(const char *name)
{
    for (void **slot = attributeBegin; slot < attributeEnd; ++slot) {
        void *const attribute = *slot;
        const msvc6::MsvcString *attributeName =
            reinterpret_cast<const msvc6::MsvcString *>(static_cast<uint8_t *>(attribute) + kAttributeNameOffset);
        if (MSVCP60_EqCStr(attributeName, name)) {
            return attribute;
        }
    }
    return reinterpret_cast<void *>(kNotFoundSentinelAddr);
}

XmlElement *CC_THISCALL S4R_XmlElement_ConstructDefault(XmlElement *self, const msvc6::MsvcString *source)
{
    return self->ConstructDefault(source);
}

XmlElement *CC_THISCALL S4R_XmlElement_Construct(XmlElement *self, game::COwnedObjectList *owner,
                                                 const msvc6::MsvcString *source)
{
    return self->Construct(owner, source);
}

void CC_THISCALL S4R_XmlElement_DestroyChildren(XmlElement *self)
{
    self->DestroyChildren();
    S4R_NO_TAIL_JUMP();
}

void *CC_THISCALL S4R_XmlElement_FindAttribute(XmlElement *self, const char *name)
{
    return self->FindAttribute(name);
}

} // namespace xml
} // namespace io
