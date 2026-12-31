/* ObjectInfoCatalog.hpp - the object table that GameData\objectInfo.xml is read into (guess from the strings of
 * 0x4255D0). Its layout is not known yet; only the bytes that the reset clears are named. */
#ifndef EDITOR_INFO_OBJECTINFOCATALOG_HPP
#define EDITOR_INFO_OBJECTINFOCATALOG_HPP

#include <stdint.h>

#include "msvc6.h"

namespace editor {
namespace info {

class ObjectInfoCatalog {
public:
    /* 0x4255A0 (thiscall, no arguments; ret; returns this in eax): clears the bytes 0x000 to 0x48F and the dword at 0x490.
     * Only the reset is ported; the loader 0x4255D0 (SEH frame) is not. */
    ObjectInfoCatalog *Reset();
};

/* 0x4255A0 (thiscall, no arguments; ret; returns this in eax): hook entry of ObjectInfoCatalog::Reset. */
ObjectInfoCatalog *CC_THISCALL S4R_ObjectInfoCatalog_Reset(ObjectInfoCatalog *self);

} // namespace info
} // namespace editor

#endif
