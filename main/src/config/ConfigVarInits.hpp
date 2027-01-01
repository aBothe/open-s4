/* ConfigVarInits.hpp - the initialisers of the configuration variables (CConfigVar.cpp) */
#pragma once

#include "msvc6.h"

#define CONFIG_VAR(n, thunk, bytes, name, section, key, def) void CC_CDECL S4R_ConfigVarInit_##n();
#include "config/configvars.inc"
#undef CONFIG_VAR
