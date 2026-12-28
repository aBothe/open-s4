/* config/ConfigSection_Store.cpp - the stores of one configuration section (ConfigSection): StoreInt (0x595920), StoreFloat
 * (0x595A30), StoreString (0x595B40), StoreIntArray (0x595810) and SetVariableIfMissing (0x595C80).
 *
 * The keys are the section's std::map (ConfigSection::keys, its elements are ValueNode). A node's value is the CConfigVar pointer.
 * The map operations are the MSVCP60 code the original inlines or calls: find (0x599F90), lower bound (0x59AB60), insert-or-find
 * (0x59A150, the out node, then the key copy) and the insert of 0x599BB0 (the address of the node's value). They are called by
 * address, as the other configuration code does. The key is copied before the insert (allocator byte copied, then assign), and the
 * copy is released after it.
 *
 * The four typed stores share one shape (the listings are the reference):
 *   1. find the key. When it has a variable (not null), that variable's virtual slot sets the value:
 *        int: slot 8 (0x599720), float: slot 7 (0x5997B0, the bits), string: slot 5 (0x5999E0), int array: the buffer of slot 4 is
 *        copied when the variable is an int array (kind 2) with the same count; nothing else happens.
 *   2. otherwise a new variable is built (0xC bytes for int and float, 0x18 for a string, 0xC for an array) and inserted under the key.
 *      The variable is freed when a throw leaves before the insert (the string: after SetVtableOnly; the array: a plain delete).
 * The key lookup of the int, float and string stores is the find of 0x599F90; the array store and SetVariableIfMissing differ and
 * are written as their listings read.
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "util/GameHeap.hpp"
#include "config/CConfigVar.hpp"
#include "config/CConfigVarInt.hpp"
#include "config/CConfigVarFloat.hpp"
#include "config/CConfigVarArray.hpp"
#include "config/CConfigVarString.hpp"
#include "config/CConfigManager.hpp"
#include "config/ConfigSection.hpp"

using config::CConfigVar;
using config::CConfigVarArray;
using config::CConfigVarFloat;
using config::CConfigVarInt;
using config::CConfigVarString;
using config::ConfigSection;
using msvc6::MsvcString;
using ValueNode = config::CConfigManager::ValueNode;

namespace {

/* the vtables of the variables built here (no RTTI records). The string variable is built with 0x604E84 and the class's vtable
 * is stored when its text is complete. The int array is built by CConfigVarArray::Construct (which stores its own vtable). */
const uintptr_t kVtableInt = EXE_ADDRESS(0x00604E0C);
const uintptr_t kVtableFloat = EXE_ADDRESS(0x00604E34);
const uintptr_t kVtableStringBuilding = EXE_ADDRESS(0x00604E84);
const uintptr_t kVtableString = EXE_ADDRESS(0x00604E5C);

/* the kind (byte +5) of each variable; the count (byte +6) is 1 for the scalars */
constexpr uint8_t kKindInt = 1;
constexpr uint8_t kKindIntArray = 2;
constexpr uint8_t kKindFloat = 3;
constexpr uint8_t kKindString = 4;
constexpr uint8_t kScalarCount = 1;

/* 0x599F90 (thiscall: ecx = the key map; stack: the out node, then the key (const std::string &); ret 8): std::map::find. The out
 * node is the node found, or the head of the map when there is none. */
ValueNode *FindKeyNode(ConfigSection *section, const MsvcString *key)
{
    ValueNode *node = nullptr;
    ((void (CC_THISCALL *)(void *, ValueNode **, const MsvcString *))EXE_ADDRESS(0x00599F90))(&section->keys, &node, key);
    return node;
}

/* 0x59AB60 (thiscall: ecx = the key map; one stack argument: the key; ret 4): std::map::lower_bound (the head when none) */
ValueNode *LowerBoundKeyNode(ConfigSection *section, const MsvcString *key)
{
    return ((ValueNode * (CC_THISCALL *)(void *, const MsvcString *))EXE_ADDRESS(0x0059AB60))(&section->keys, key);
}

/* the head node of the map: the end of the iteration */
ValueNode *KeyMapHead(const ConfigSection *section)
{
    return reinterpret_cast<ValueNode *>(section->keys.head);
}

/* the variable of a key node: its value holds the CConfigVar pointer as a 32-bit word */
CConfigVar *ElementOf(const ValueNode *node)
{
    return reinterpret_cast<CConfigVar *>(static_cast<uintptr_t>(static_cast<uint32_t>(node->value)));
}

void SetElementOf(ValueNode *node, const void *element)
{
    node->value = static_cast<int32_t>(reinterpret_cast<uintptr_t>(element));
}

/* the key is copied as the original does: the allocator byte, then an assign of the whole key. The copy is released by the caller. */
void CopyKey(const MsvcString *key, MsvcString *copy)
{
    copy->allocator = key->allocator;
    copy->ptr = nullptr;
    copy->len = 0;
    copy->res = 0;
    copy->Assign(*key);
}

/* 0x59A150 (thiscall: ecx = the key map; stack: the out node, then the key copy; ret 8): insert-or-find of the copy. The copy is
 * released after the insert, also when the insert throws. Returns the node (the map's node of the key). */
ValueNode *InsertKeyNode(ConfigSection *section, const MsvcString *key)
{
    ValueNode *node = nullptr;
    MsvcString keyCopy;
    CopyKey(key, &keyCopy);
    msvc6::UnwindGuard release([&keyCopy] { keyCopy.ReleaseShared(); });
    ((void (CC_THISCALL *)(void *, ValueNode **, const MsvcString *))EXE_ADDRESS(0x0059A150))(&section->keys, &node, &keyCopy);
    return node;
}

/* the 32-bit pattern of a float argument, as the slot stores it */
int32_t FloatBits(float value)
{
    int32_t bits = 0;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

} /* namespace */

/* 0x595920 (thiscall, two stack arguments: the key (const std::string &) and the int; ret 8) */
void ConfigSection::StoreInt(const MsvcString *key, int32_t value)
{
    ValueNode *found = FindKeyNode(this, key);
    if (found != KeyMapHead(this) && found->value != 0) {
        CConfigVar *variable = ElementOf(found);
        /* virtual slot 8 of the int variable: stores the int (0x599720) */
        ((void (CC_THISCALL *)(void *, int32_t))VFUNC(variable, 8))(variable, value);
        return;
    }

    CConfigVarInt *variable = util::NewBytes<CConfigVarInt>(0xC);
    if (variable != nullptr) {
        variable->m_vptr = reinterpret_cast<const void *>(kVtableInt);
        variable->m_valid = 0;
        variable->m_flag5 = kKindInt;
        variable->m_flag6 = kScalarCount;
        variable->m_flag7 = 0;
        variable->m_value = value;
    }
    ValueNode *node = InsertKeyNode(this, key);
    SetElementOf(node, variable);
}

/* 0x595A30 (thiscall, two stack arguments: the key and the float; ret 8) */
void ConfigSection::StoreFloat(const MsvcString *key, float value)
{
    ValueNode *found = FindKeyNode(this, key);
    if (found != KeyMapHead(this) && found->value != 0) {
        CConfigVar *variable = ElementOf(found);
        /* virtual slot 7 of the float variable: stores the four bytes (0x5997B0) */
        ((void (CC_THISCALL *)(void *, int32_t))VFUNC(variable, 7))(variable, FloatBits(value));
        return;
    }

    CConfigVarFloat *variable = util::NewBytes<CConfigVarFloat>(0xC);
    if (variable != nullptr) {
        variable->m_vptr = reinterpret_cast<const void *>(kVtableFloat);
        variable->m_valid = 0;
        variable->m_flag5 = kKindFloat;
        variable->m_flag6 = kScalarCount;
        variable->m_flag7 = 0;
        variable->m_value = value;
    }
    ValueNode *node = InsertKeyNode(this, key);
    SetElementOf(node, variable);
}

/* 0x595B40 (thiscall, two stack arguments: the key and the string (const std::string &); ret 8) */
void ConfigSection::StoreString(const MsvcString *key, const MsvcString *value)
{
    ValueNode *found = FindKeyNode(this, key);
    if (found != KeyMapHead(this) && found->value != 0) {
        CConfigVar *variable = ElementOf(found);
        /* virtual slot 5 of the string variable: SetString (0x5999E0) */
        ((void (CC_THISCALL *)(void *, const MsvcString *))VFUNC(variable, 5))(variable, value);
        return;
    }

    CConfigVarString *variable = util::NewBytes<CConfigVarString>(0x18);
    /* a throw before the insert frees the variable: its vtable is reset to the base part first (SetVtableOnly) */
    msvc6::UnwindGuard discardVariable([variable] {
        if (variable != nullptr) {
            variable->SetVtableOnly();
            msvc6::OperatorDelete(variable);
        }
    });
    if (variable != nullptr) {
        variable->m_vptr = reinterpret_cast<const void *>(kVtableStringBuilding);
        variable->m_valid = 0;
        variable->m_flag5 = kKindString;
        variable->m_flag6 = kScalarCount;
        variable->m_flag7 = 0;
        variable->m_text.allocator = value->allocator;
        variable->m_text.ptr = nullptr;
        variable->m_text.len = 0;
        variable->m_text.res = 0;
        variable->m_text.Assign(*value);
        variable->m_vptr = reinterpret_cast<const void *>(kVtableString);
    }

    MsvcString keyCopy;
    CopyKey(key, &keyCopy);
    msvc6::UnwindGuard releaseKey([&keyCopy] { keyCopy.ReleaseShared(); });
    discardVariable.Dismiss();
    ValueNode *node = nullptr;
    ((void (CC_THISCALL *)(void *, ValueNode **, const MsvcString *))EXE_ADDRESS(0x0059A150))(&keys, &node, &keyCopy);
    SetElementOf(node, variable);
}

/* 0x595810 (thiscall, three stack arguments: the key, the dwords (null = zeros) and their count; ret 0xC) */
void ConfigSection::StoreIntArray(const MsvcString *key, const int32_t *values, uint32_t count)
{
    ValueNode *found = FindKeyNode(this, key);
    if (found != KeyMapHead(this) && found->value != 0) {
        CConfigVar *variable = ElementOf(found);
        if (variable->m_flag5 == kKindIntArray && variable->m_flag6 == count) {
            int32_t *buffer = variable->ArrayAddress();
            if (buffer != nullptr) {
                if (values != nullptr)
                    __builtin_memcpy(buffer, values, count * sizeof(int32_t));
                else
                    __builtin_memset(buffer, 0, count * sizeof(int32_t));
            }
        }
        return;
    }

    CConfigVarArray *array = util::NewBytes<CConfigVarArray>(0xC);
    /* a throw while the array is constructed frees the object (a plain delete) */
    msvc6::UnwindGuard discardArray([array] {
        if (array != nullptr)
            msvc6::OperatorDelete(array);
    });
    CConfigVarArray *variable = array != nullptr ? array->Construct(values, count) : nullptr;
    discardArray.Dismiss();
    ValueNode *node = InsertKeyNode(this, key);
    SetElementOf(node, variable);
}

/* 0x595C80 (thiscall, two stack arguments: the key and the variable; ret 8): the lower bound of the key is the node when the key is
 * not less than it; the variable is stored under the key only when that node has no variable (or the key is missing). */
void ConfigSection::SetVariableIfMissing(const MsvcString *key, CConfigVar *variable)
{
    ValueNode *lower = LowerBoundKeyNode(this, key);
    /* operator< of std::string (cdecl, the import the lookup of CConfigManager uses) */
    const auto less = reinterpret_cast<bool (CC_CDECL *)(const MsvcString *, const MsvcString *)>(IAT_PTR(EXE_ADDRESS(0x005C1518)));
    ValueNode *const head = KeyMapHead(this);
    ValueNode *found = (lower != head && !less(key, &lower->key)) ? lower : head;
    if (found != head && ElementOf(found) != nullptr)
        return;

    void *const value = S4R_ConfigSection_KeyValue_599BB0(&keys, key);
    *static_cast<int32_t *>(value) = static_cast<int32_t>(reinterpret_cast<uintptr_t>(variable));
}

/* hook thunks (thiscall; the stack arguments of each address, ret as the listing) */
void CC_THISCALL S4R_ConfigSection_StoreInt(ConfigSection *self, const MsvcString *key, int32_t value)
{
    self->StoreInt(key, value);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_ConfigSection_StoreFloat(ConfigSection *self, const MsvcString *key, float value)
{
    self->StoreFloat(key, value);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_ConfigSection_StoreString(ConfigSection *self, const MsvcString *key, const MsvcString *value)
{
    self->StoreString(key, value);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_ConfigSection_StoreIntArray(ConfigSection *self, const MsvcString *key, const int32_t *values, uint32_t count)
{
    self->StoreIntArray(key, values, count);
    S4R_NO_TAIL_JUMP();
}

void CC_THISCALL S4R_ConfigSection_SetVariableIfMissing(ConfigSection *self, const MsvcString *key, CConfigVar *variable)
{
    self->SetVariableIfMissing(key, variable);
    S4R_NO_TAIL_JUMP();
}
