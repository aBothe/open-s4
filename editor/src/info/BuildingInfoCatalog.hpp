/* BuildingInfoCatalog.hpp - the table that GameData\buildingInfo.xml is read into (guess from the strings of 0x425890).
 * Its layout is not known yet; only the bytes that the reset clears are named. */
#ifndef EDITOR_INFO_BUILDINGINFOCATALOG_HPP
#define EDITOR_INFO_BUILDINGINFOCATALOG_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace info {

class BuildingInfoCatalog {
public:
    /* 0x425820 (thiscall, no arguments; ret; returns this in eax): clears the bytes 0x000 to 0x51B97. */
    BuildingInfoCatalog *Reset();
};

/* 0x425820 (thiscall, no arguments; ret; returns this in eax): hook entry of BuildingInfoCatalog::Reset. */
BuildingInfoCatalog *CC_THISCALL S4R_BuildingInfoCatalog_Reset(BuildingInfoCatalog *self);

} // namespace info
} // namespace editor

#endif
