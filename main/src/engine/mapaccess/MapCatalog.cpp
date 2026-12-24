/*
 * MapCatalog.cpp - the two getters of MapAccess.dll's catalog object (engine::mapaccess::MapCatalog).
 */
#include "engine/mapaccess/MapCatalog.hpp"

namespace engine {
namespace mapaccess {

/* 0x19C029E0: mov eax, [ecx+0x354]; ret (thiscall, ret 0) */
unsigned MapCatalog::GetRecordCount() const { return recordCount; }

/* 0x19C029F0: mov eax, [ecx+0x358]; ret (thiscall, ret 0) */
unsigned MapCatalog::GetSetupCount() const { return setupCount; }

} /* namespace mapaccess */
} /* namespace engine */
