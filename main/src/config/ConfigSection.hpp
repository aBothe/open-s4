/* config/ConfigSection.hpp - one configuration section ([NAME] of a Config\*.cfg file): the 0x20-byte element of the section list
 * of CConfigManager (CConfigManager::list, see FindSection 0x598180). The constructor 0x595370 (not rebuilt, thiscall, one
 * argument: the name, const std::string &; ret 4; returns this) copies the name into +0x00, sets the compare and alloc bytes of
 * the key map at +0x10 and +0x11, makes an empty key map there (head node allocated at +0x14, multi 0 at +0x18, size 0 at +0x1C).
 * The key map is a std::map<std::string, CConfigVar *>-like tree (the elements are configuration variables; GetInt 0x598270 calls
 * virtual slot 0 of the element). The type name is a guess. */
#ifndef S4R_CONFIG_CONFIGSECTION_HPP
#define S4R_CONFIG_CONFIGSECTION_HPP

#include "msvc6.h"
#include "msvc6_map.h"
#include "msvc6_string.h"

namespace config {

struct ConfigSection {
    msvc6::MsvcString name; /* +0x00: the section's name (std::string, copied by the constructor) */
    msvc6::Tree<msvc6::TreeNode<msvc6::Opaque<0x10>>> keys; /* +0x10: the std::map of the section's keys (0x10 bytes: head +0x14, size +0x1C) */

    /* 0x595CF0 (thiscall, one stack argument: the file path; ret 4; bool in al): writes the section as text to the file (the
       header, the [name] line, one line per key, "}"). The key elements are CConfigVar pointers (ConfigSection_Write.cpp) */
    bool Write(const char *path);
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

#endif
