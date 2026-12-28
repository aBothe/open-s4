/* config/ConfigSection.hpp - one configuration section ([NAME] of a Config\*.cfg file): the 0x20-byte element of the section list
 * of CConfigManager (CConfigManager::list, see FindSection 0x598180). ConstructWithName (0x595370, rebuilt in
 * ConfigSection_Construct.cpp) copies the name into +0x00, sets the compare and alloc bytes of the key map at +0x10 and +0x11,
 * makes an empty key map there (head node allocated at +0x14, multi 0 at +0x18, size 0 at +0x1C).
 * The key map is a std::map<std::string, CConfigVar *>-like tree (the elements are configuration variables; GetInt 0x598270 calls
 * virtual slot 0 of the element). The type name is a guess. */
#ifndef S4R_CONFIG_CONFIGSECTION_HPP
#define S4R_CONFIG_CONFIGSECTION_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "msvc6_string.h"

namespace config {

class CConfigVar;

struct ConfigSection {
    msvc6::MsvcString name; /* +0x00: the section's name (std::string, copied by the constructor) */
    msvc6::Tree<msvc6::TreeNode<msvc6::Opaque<0x10>>> keys; /* +0x10: the std::map of the section's keys (0x10 bytes: head +0x14, size +0x1C) */

    /* 0x595370 (thiscall, one stack argument: the name, a const std::string * (the pointer itself); ret 4; returns this): the
     * constructor of a section block (ConfigSection_Construct.cpp). Called on a new 0x20-byte block by FindSection. */
    ConfigSection *ConstructWithName(const msvc6::MsvcString *sectionName);

    /* 0x595CF0 (thiscall, one stack argument: the file path; ret 4; bool in al): writes the section as text to the file (the
       header, the [name] line, one line per key, "}"). The key elements are CConfigVar pointers (ConfigSection_Write.cpp) */
    bool Write(const char *path);

    /* 0x595920 (thiscall, two stack arguments: the key (const std::string &) and the int; ret 8): the key's variable is set to the
     * value when the key holds a variable; otherwise a new int variable is inserted under the key (ConfigSection_Store.cpp) */
    void StoreInt(const msvc6::MsvcString *key, int32_t value);
    /* 0x595A30 (thiscall, two stack arguments: the key and the float; ret 8): the float twin of StoreInt */
    void StoreFloat(const msvc6::MsvcString *key, float value);
    /* 0x595B40 (thiscall, two stack arguments: the key and the string (const std::string &); ret 8): the string twin of StoreInt */
    void StoreString(const msvc6::MsvcString *key, const msvc6::MsvcString *value);
    /* 0x595810 (thiscall, three stack arguments: the key, the dwords (null = zeros) and their count; ret 0xC): the int array twin */
    void StoreIntArray(const msvc6::MsvcString *key, const int32_t *values, uint32_t count);
    /* 0x595C80 (thiscall, two stack arguments: the key and the variable; ret 8): the variable is stored under the key when the key has
     * no variable yet (lower bound with the key, then the insert of 0x599BB0) */
    void SetVariableIfMissing(const msvc6::MsvcString *key, CConfigVar *variable);
    /* 0x595610 (thiscall, no arguments; plain ret): the body of the destructor: the owned variables, the key map, the shared nil and the
     * name (ConfigSection_Destruct.cpp) */
    void DestructBody();
};

static_assert(sizeof(ConfigSection) == 0x20, "ConfigSection is 0x20 bytes");
static_assert(offsetof(ConfigSection, name) == 0x00, "ConfigSection::name");
static_assert(offsetof(ConfigSection, keys) == 0x10, "ConfigSection::keys");
static_assert(offsetof(ConfigSection, keys) + offsetof(msvc6::Tree<msvc6::TreeNode<msvc6::Opaque<0x10>>>, head) == 0x14, "keys head");
static_assert(offsetof(ConfigSection, keys) + offsetof(msvc6::Tree<msvc6::TreeNode<msvc6::Opaque<0x10>>>, size) == 0x1C, "keys size");

}

/* hook thunk of config::ConfigSection::Write (0x595CF0): thiscall, one stack argument (the path), ret 4; bool in al */
bool CC_THISCALL S4R_ConfigSection_Write(config::ConfigSection *self, const char *path);

/* 0x599BB0 (thiscall: ecx = the key map of a section, one stack argument: the key (const std::string &); ret 4; returns the address
 * of the element of the key, inserted when missing). Called on ConfigSection::keys (CConfigManagerValues.cpp). */
void *CC_THISCALL S4R_ConfigSection_KeyValue_599BB0(msvc6::Tree<msvc6::TreeNode<msvc6::Opaque<0x10>>> *keys, const msvc6::MsvcString *key);

/* hook thunk of config::ConfigSection::ConstructWithName (0x595370, ConfigSection_Construct.cpp): thiscall, one stack argument (the
 * name), ret 4; returns this */
config::ConfigSection *CC_THISCALL S4R_ConfigSection_ConstructWithName(config::ConfigSection *self, const msvc6::MsvcString *sectionName);

/* hook thunks of the stores above (ConfigSection_Store.cpp): thiscall, the stack arguments of each address */
void CC_THISCALL S4R_ConfigSection_StoreInt(config::ConfigSection *self, const msvc6::MsvcString *key, int32_t value); /* 0x595920 */
void CC_THISCALL S4R_ConfigSection_StoreFloat(config::ConfigSection *self, const msvc6::MsvcString *key, float value); /* 0x595A30 */
void CC_THISCALL S4R_ConfigSection_StoreString(config::ConfigSection *self, const msvc6::MsvcString *key, const msvc6::MsvcString *value); /* 0x595B40 */
void CC_THISCALL S4R_ConfigSection_StoreIntArray(config::ConfigSection *self, const msvc6::MsvcString *key, const int32_t *values, uint32_t count); /* 0x595810 */
void CC_THISCALL S4R_ConfigSection_SetVariableIfMissing(config::ConfigSection *self, const msvc6::MsvcString *key, config::CConfigVar *variable); /* 0x595C80 */
void CC_THISCALL S4R_ConfigSection_DestructBody(config::ConfigSection *self); /* 0x595610 */

#endif
