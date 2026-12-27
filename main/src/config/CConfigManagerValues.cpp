/* config/CConfigManagerValues.cpp - the typed getters of CConfigManager (BaseLib configuration manager, vtable 0x604EF0):
 * GetInt (virtual slot 3, 0x598270), GetFloat (slot 4, 0x5985E0) and GetString (slot 5, 0x598950).
 *
 * The three originals have the same shape (the listings are the reference):
 *   1. a std::string of the section name; FindSection(name, create = true); the name is released;
 *   2. no section: the default is the result (GetInt, GetFloat) or a copy of it (GetString);
 *   3. a std::string of the key; the key map's find (0x599F90: out iterator, then the key; ecx = the map; ret 8); the key is released;
 *   4. the key is in the map and its element (the CConfigVar pointer at node +0x1C) is not 0: the element's virtual slot 0 (GetInt),
 *      slot 1 (GetFloat) or slot 2 (+8) with the out string (GetString) is the result;
 *   5. otherwise a second std::string of the key and the default are inserted into the section (ConfigSection::Insert, ecx = the
 *      section, two stack arguments, ret 8: 0x595920 for int, 0x595A30 for float, 0x595B40 for a string), and the default is the result.
 * The allocator byte that the original copies between the strings is an empty object here and is not reproduced. Their unwind actions
 * (the released temporaries) are UnwindGuards, as in LookupValue (CConfigManager.cpp).
 */
#include "s4.h"
#include "msvc6.h"
#include "msvc6_string.h"
#include "UnwindGuard.hpp"
#include "config/CConfigManager.hpp"
#include "config/CConfigVar.hpp"
#include "config/ConfigSection.hpp"

using config::CConfigManager;
using config::ConfigSection;
using msvc6::MsvcString;
using ValueNode = config::CConfigManager::ValueNode;

namespace {

/* the key map's head node (the end of the map) */
ValueNode *KeyMapHead(const ConfigSection *section)
{
    return reinterpret_cast<ValueNode *>(section->keys.head);
}

/* 0x599F90 (thiscall: ecx = the key map; stack: the out iterator, then the key (const std::string &); ret 8): std::map::find.
 * The out iterator is the node found, or the head of the map when there is none. */
ValueNode *FindKeyNode(ConfigSection *section, const MsvcString *key)
{
    ValueNode *node = nullptr;
    ((void (CC_THISCALL *)(void *, ValueNode **, const MsvcString *))0x00599F90)(&section->keys, &node, key);
    return node;
}

/* the element of a key node: the CConfigVar pointer at +0x1C (ValueNode::value holds it as a 32-bit word) */
void *ElementOf(const ValueNode *node)
{
    return reinterpret_cast<void *>(static_cast<uintptr_t>(static_cast<uint32_t>(node->value)));
}

} /* namespace */

/* 0x598270 (virtual slot 3; thiscall, three stack arguments: the section, the key and the default; ret 0xC; returns int) */
int32_t CConfigManager::GetIntValue(const char *sec, const char *key, int32_t def)
{
    ConfigSection *section = nullptr;
    {
        MsvcString name;
        name.Init(sec);
        msvc6::UnwindGuard release([&name] { name.Free(); });
        section = FindSection(&name, true);
    }
    if (section == nullptr)
        return def;

    void *element = nullptr;
    {
        MsvcString keyStr;
        keyStr.Init(key);
        msvc6::UnwindGuard release([&keyStr] { keyStr.ReleaseShared(); });
        ValueNode *node = FindKeyNode(section, &keyStr);
        if (node != KeyMapHead(section))
            element = ElementOf(node);
    }
    if (element != nullptr)
        return static_cast<config::CConfigVar *>(element)->IntValue();

    {
        MsvcString keyCopy;
        keyCopy.Init(key);
        msvc6::UnwindGuard release([&keyCopy] { keyCopy.ReleaseShared(); });
        ((void(CC_THISCALL *)(ConfigSection *, const MsvcString *, int32_t))0x00595920)(section, &keyCopy, def);
    }
    return def;
}

int32_t CC_THISCALL S4R_CConfigManager_GetInt(CConfigManager *self, const char *sec, const char *key, int32_t def)
{
    const int32_t value = self->GetIntValue(sec, key, def);
    S4R_NO_TAIL_JUMP();
    return value;
}

/* 0x5985E0 (virtual slot 4; thiscall, three stack arguments: the section, the key and the default; ret 0xC; returns float in st0) */
float CConfigManager::GetFloatValue(const char *sec, const char *key, float def)
{
    ConfigSection *section = nullptr;
    {
        MsvcString name;
        name.Init(sec);
        msvc6::UnwindGuard release([&name] { name.Free(); });
        section = FindSection(&name, true);
    }
    if (section == nullptr)
        return def;

    void *element = nullptr;
    {
        MsvcString keyStr;
        keyStr.Init(key);
        msvc6::UnwindGuard release([&keyStr] { keyStr.ReleaseShared(); });
        ValueNode *node = FindKeyNode(section, &keyStr);
        if (node != KeyMapHead(section))
            element = ElementOf(node);
    }
    if (element != nullptr)
        return static_cast<config::CConfigVar *>(element)->FloatValue();

    {
        MsvcString keyCopy;
        keyCopy.Init(key);
        msvc6::UnwindGuard release([&keyCopy] { keyCopy.ReleaseShared(); });
        ((void(CC_THISCALL *)(ConfigSection *, const MsvcString *, float))0x00595A30)(section, &keyCopy, def);
    }
    return def;
}

float CC_THISCALL S4R_CConfigManager_GetFloat(CConfigManager *self, const char *sec, const char *key, float def)
{
    const float value = self->GetFloatValue(sec, key, def);
    S4R_NO_TAIL_JUMP();
    return value;
}

/* 0x598950 (virtual slot 5; thiscall: the hidden result string, the section, the key and the default string (const std::string *);
 * ret 0x10; returns the result) */
MsvcString *CConfigManager::GetStringValue(MsvcString *out, const char *sec, const char *key, const MsvcString *def)
{
    ConfigSection *section = nullptr;
    {
        MsvcString name;
        name.Init(sec);
        msvc6::UnwindGuard release([&name] { name.Free(); });
        section = FindSection(&name, true);
    }
    if (section == nullptr) {
        out->InitEmpty();
        MSVCP60_AssignStr(out, def, 0, MSVCP60_npos);
        return out;
    }

    void *element = nullptr;
    {
        MsvcString keyStr;
        keyStr.Init(key);
        msvc6::UnwindGuard release([&keyStr] { keyStr.Free(); });
        ValueNode *node = FindKeyNode(section, &keyStr);
        if (node != KeyMapHead(section))
            element = ElementOf(node);
    }
    if (element != nullptr) {
        static_cast<config::CConfigVar *>(element)->DefaultString(out);
        return out;
    }

    {
        MsvcString keyCopy;
        keyCopy.Init(key);
        msvc6::UnwindGuard release([&keyCopy] { keyCopy.Free(); });
        ((void(CC_THISCALL *)(ConfigSection *, const MsvcString *, const MsvcString *))0x00595B40)(section, &keyCopy, def);
    }
    /* the result is a copy of the default: the result object is not constructed yet, so its fields are written directly */
    out->allocator = def->allocator;
    out->ptr       = nullptr;
    out->len       = 0;
    out->res       = 0;
    MSVCP60_AssignStr(out, def, 0, MSVCP60_npos);
    return out;
}

MsvcString *CC_THISCALL S4R_CConfigManager_GetString(CConfigManager *self, MsvcString *out, const char *sec, const char *key,
                                                     const MsvcString *def)
{
    MsvcString *result = self->GetStringValue(out, sec, key, def);
    S4R_NO_TAIL_JUMP();
    return result;
}

namespace {

/* the section of a name: the name is built, FindSection(name, create = true) finds or creates the section, and the name is
 * released (inline in the original, after the call) */
ConfigSection *FindSectionNamed(CConfigManager *manager, const char *sec)
{
    MsvcString name;
    name.Init(sec);
    msvc6::UnwindGuard release([&name] { name.ReleaseShared(); });
    return manager->FindSection(&name, true);
}

} /* namespace */

/* 0x598F30 (virtual slot 11; thiscall, two stack arguments: the section and the key; ret 8; bool in al): a null section is false
 * and is tested before the key; a null key is true (the original tests it after the section); otherwise the key's element
 * is not null. The key is released after the lookup. */
bool CConfigManager::HasKey(const char *sec, const char *key)
{
    ConfigSection *section = FindSectionNamed(this, sec);
    if (section == nullptr)
        return false;
    if (key == nullptr)
        return true;

    void *element = nullptr;
    {
        MsvcString keyStr;
        keyStr.Init(key);
        msvc6::UnwindGuard release([&keyStr] { keyStr.ReleaseShared(); });
        ValueNode *node = FindKeyNode(section, &keyStr);
        if (node != KeyMapHead(section))
            element = ElementOf(node);
    }
    return element != nullptr;
}

/* 0x596790 (virtual slot 6; thiscall, two stack arguments: the section and the key; ret 8; returns the element or null). The
 * key is not tested for null: the original passes it to strlen (the same crash). */
config::CConfigVar *CConfigManager::FindVar(const char *sec, const char *key)
{
    ConfigSection *section = FindSectionNamed(this, sec);
    if (section == nullptr)
        return nullptr;

    void *element = nullptr;
    {
        MsvcString keyStr;
        keyStr.Init(key);
        msvc6::UnwindGuard release([&keyStr] { keyStr.ReleaseShared(); });
        ValueNode *node = FindKeyNode(section, &keyStr);
        if (node != KeyMapHead(section))
            element = ElementOf(node);
    }
    return static_cast<config::CConfigVar *>(element);
}

/* 0x598F30 (thiscall, two stack arguments; ret 8; bool in al) */
bool CC_THISCALL S4R_CConfigManager_HasKey(CConfigManager *self, const char *sec, const char *key)
{
    const bool result = self->HasKey(sec, key);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x596790 (thiscall, two stack arguments; ret 8; returns the element) */
config::CConfigVar *CC_THISCALL S4R_CConfigManager_FindVar(CConfigManager *self, const char *sec, const char *key)
{
    config::CConfigVar *const result = self->FindVar(sec, key);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* 0x599BB0 (thiscall: ecx = the key map; one stack argument: the key (const std::string &); ret 4; returns the address of the
 * element): a copy of the key is made (its allocator byte copied from the argument, the other fields empty, then assign), the map's
 * insert-or-find (0x59A150: the out iterator, then the key; ecx = the map) is called with it, the copy is released and the element
 * (+0x1C of the node) is the result. The copy is an UnwindGuard, as the original's EH frame releases it. */
void *CC_THISCALL S4R_ConfigSection_KeyValue_599BB0(msvc6::Tree<msvc6::TreeNode<msvc6::Opaque<0x10>>> *keys, const MsvcString *key)
{
    ValueNode *node = nullptr;
    {
        MsvcString keyCopy;
        keyCopy.allocator = key->allocator;
        keyCopy.ptr = nullptr;
        keyCopy.len = 0;
        keyCopy.res = 0;
        keyCopy.Assign(*key);
        msvc6::UnwindGuard release([&keyCopy] { keyCopy.ReleaseShared(); });
        ((void(CC_THISCALL *)(void *, ValueNode **, const MsvcString *))0x0059A150)(keys, &node, &keyCopy);
    }
    void *const value = static_cast<void *>(&node->value);
    S4R_NO_TAIL_JUMP();
    return value;
}
