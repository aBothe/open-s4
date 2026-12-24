/*
 * MapCatalog.hpp - engine::mapaccess::MapCatalog, the static object of MapAccess.dll at 0x19C09CF8 (image base 0x19C00000).
 *
 * The object is built by the static initialiser of the DLL (0x19C028A0 / 0x19C028B0, which run before any hook is installed,
 * so they are not hooked). Only the two counters used by the rebuilt exports are named here: recordCount (+0x354, GetRecordCount at
 * 0x19C029E0) and setupCount (+0x358, GetSetupCount at 0x19C029F0, read by MA_GetNumberOfSetups). The name setupCount is a guess
 * from the export name. The 45-byte records and the 16-byte player slots that come before +0x354 are not rebuilt yet.
 */
#ifndef S4R_ENGINE_MAPACCESS_MAPCATALOG_HPP
#define S4R_ENGINE_MAPACCESS_MAPCATALOG_HPP

#include "msvc6.h"

namespace engine {
namespace mapaccess {

class MapCatalog {
public:
    /* +0x000..+0x353: the records and the player slots (not rebuilt) */
    uint8_t  unrebuilt000[0x354];
    /* +0x354: the number of records (incremented by the record insert at 0x19C02A00, which is not rebuilt) */
    uint32_t recordCount;
    /* +0x358: the setup count (MA_GetNumberOfSetups returns it) */
    uint32_t setupCount;

    /* the object at 0x19C09CF8 */
    static MapCatalog &Instance() { return GAME_VAR(MapCatalog, 0x19C09CF8); }

    /* 0x19C029E0 (thiscall, no arguments; ret 0): recordCount */
    unsigned GetRecordCount() const;
    /* 0x19C029F0 (thiscall, no arguments; ret 0): setupCount */
    unsigned GetSetupCount() const;
};

static_assert(offsetof(MapCatalog, recordCount) == 0x354, "MapCatalog::recordCount");
static_assert(offsetof(MapCatalog, setupCount) == 0x358, "MapCatalog::setupCount");

} /* namespace mapaccess */
} /* namespace engine */

#endif
