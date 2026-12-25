/* config/ConfigMapKey.hpp - the destructor of the key string of a node of the configuration maps (0x59AE70).
 * The element is the std::string at the start of a map element (the key at node +0x0C); the name of the element type is a guess. */
#ifndef S4R_CONFIG_CONFIGMAPKEY_HPP
#define S4R_CONFIG_CONFIGMAPKEY_HPP

#include "msvc6.h"
#include "msvc6_string.h"

/* 0x59AE70 (thiscall, one stack argument: the flags; ret 4; returns this): releases the string, then deletes the block when
 * bit 0 of the flags is set. Hook thunk; the body is in ConfigMapKey.cpp. */
msvc6::MsvcString *CC_THISCALL S4R_ConfigMapKey_Destruct(msvc6::MsvcString *self, uint8_t flags);

#endif
