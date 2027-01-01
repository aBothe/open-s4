/* CSavegame.hpp - functions of CSavegame.cpp */
#pragma once

#include "msvc6.h"

/* CSavegame.cpp */
bool  CC_CDECL    S4R_WriteSave(const msvc6::MsvcString *name); /* 0x4e5d10 */
bool  CC_CDECL    S4R_ReadSave(const msvc6::MsvcString *name); /* 0x4e55f0 */
