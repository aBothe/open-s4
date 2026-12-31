/* MapData.cpp - 0x417C70 and 0x417DB0. */
#include "tools/MapData.hpp"

#include <stdlib.h>

#include "Original.hpp"
#include "info/BuildingInfoCatalog.hpp"
#include "info/ObjectInfoCatalog.hpp"
#include "tools/ToolGlobals.hpp"
#include "world/MapGrids.hpp"
#include "xml/BuildingInfoTable.hpp"
#include "xml/ObjectInfoTable.hpp"

namespace editor {
namespace tools {

namespace {

inline void *&MapDataObject() { return OriginalGlobal<void *>(0x48DB04); }
inline void *&ObjectCatalogObject() { return OriginalGlobal<void *>(0x48DB08); }

void FreeBoth() {
    free(MapDataObject());
    MapDataObject() = nullptr;
    free(ObjectCatalogObject());
    ObjectCatalogObject() = nullptr;
}

} // namespace

int32_t CC_CDECL MapData::Create() {
    void *data = malloc(0x51B98);
    if (data != nullptr) {
        data = info::S4R_BuildingInfoCatalog_Reset(static_cast<info::BuildingInfoCatalog *>(data));
    }
    MapDataObject() = data;
    if (data == nullptr) {
        return 0;
    }
    void *catalog = malloc(0x494);
    if (catalog != nullptr) {
        catalog = info::S4R_ObjectInfoCatalog_Reset(static_cast<info::ObjectInfoCatalog *>(catalog));
    }
    ObjectCatalogObject() = catalog;
    if (catalog == nullptr) {
        free(MapDataObject());
        MapDataObject() = nullptr;
        return 0;
    }
    /* 0x4255D0 loads the catalog, 0x425890 the map data (guesses) */
    if (!xml::S4R_ObjectInfoTable_Load(static_cast<xml::ObjectInfoTable *>(catalog)) ||
        !xml::S4R_BuildingInfoTable_Load(static_cast<xml::BuildingInfoTable *>(MapDataObject()))) {
        FreeBoth();
        return 0;
    }
    return world::MapGrids::Allocate(MapWidthGlobal());
}

int32_t CC_CDECL MapData::Release() {
    if (MapDataObject() != nullptr) {
        free(MapDataObject());
        MapDataObject() = nullptr;
    }
    if (ObjectCatalogObject() != nullptr) {
        free(ObjectCatalogObject());
        ObjectCatalogObject() = nullptr;
    }
    return world::MapGrids::Release();
}

} // namespace tools
} // namespace editor
