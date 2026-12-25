/* config/ConfigSectionLookup.hpp - hook thunks of CConfigManager's section lookup (ConfigSectionLookup.cpp). */
#ifndef S4R_CONFIG_CONFIGSECTIONLOOKUP_HPP
#define S4R_CONFIG_CONFIGSECTIONLOOKUP_HPP

#include "config/CConfigManager.hpp"
#include "config/ConfigSection.hpp"

/* 0x598180 (thiscall, two stack arguments: the name (const std::string &) and the create flag; ret 8; returns the section or 0) */
config::ConfigSection *CC_THISCALL S4R_CConfigManager_FindSection(config::CConfigManager *self, const msvc6::MsvcString *name, bool create);
/* 0x598E50 (virtual slot 10 of VTBL_ConfigManager; thiscall, one stack argument: the section name; ret 4; returns the key count) */
int32_t CC_THISCALL S4R_CConfigManager_SectionKeyCount(config::CConfigManager *self, const char *sec);

#endif
