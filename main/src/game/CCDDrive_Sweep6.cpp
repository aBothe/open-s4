/* game/CCDDrive_Sweep6.cpp - CCDDrive::DefaultCacheValue (0x4DFE00), see game/CCDDrive.hpp */
#include "msvc6.h"
#include "game/CCDDrive.hpp"

/* 0x4DFE00 (cdecl, no arguments; ret 0; returns -1 in eax): the value DriveType stores in the cache when it is zero */
int32_t CC_CDECL CCDDrive::DefaultCacheValue()
{
    return -1;
}
