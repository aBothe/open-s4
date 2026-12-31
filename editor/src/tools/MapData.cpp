/* MapData.cpp - 0x417C70 and 0x417DB0. */
#include "tools/MapData.hpp"

#include <stdlib.h>

#include "Original.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

using ConstructorFunction = void *(CC_THISCALL *)(void *self);
using LoadFunction = bool(CC_THISCALL *)(void *self);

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
        data = Original<ConstructorFunction>(0x425820)(data);
    }
    MapDataObject() = data;
    if (data == nullptr) {
        return 0;
    }
    void *catalog = malloc(0x494);
    if (catalog != nullptr) {
        catalog = Original<ConstructorFunction>(0x4255A0)(catalog);
    }
    ObjectCatalogObject() = catalog;
    if (catalog == nullptr) {
        free(MapDataObject());
        MapDataObject() = nullptr;
        return 0;
    }
    /* 0x4255D0 loads the catalog, 0x425890 the map data (guesses) */
    if (!Original<LoadFunction>(0x4255D0)(catalog) || !Original<LoadFunction>(0x425890)(MapDataObject())) {
        FreeBoth();
        return 0;
    }
    return Original<int32_t(CC_CDECL *)(int32_t)>(0x41B790)(MapWidthGlobal());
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
    return Original<int32_t(CC_CDECL *)()>(0x41BAA0)();
}

} // namespace tools
} // namespace editor
