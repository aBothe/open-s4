/* MapObjectCells_Add.cpp - adding a map object (0x413460) and removing one (0x413EF0, 0x4140C0). */
#include "tools/MapObjectCells.hpp"

#include "Original.hpp"
#include "objects/ObjectGlobals.hpp"
#include "tools/NeighbourCells.hpp"
#include "tools/ToolGlobals.hpp"

namespace editor {
namespace tools {

namespace {

/* 0x48DB08: the catalog of map objects; three signed bytes per object id from +0, and one byte per id from +0x36C */
inline const uint8_t *Catalog() { return OriginalGlobal<uint8_t *>(0x48DB08); }

constexpr int32_t kCatalogObjectCount = 0x123;

inline int32_t CatalogByte(int32_t objectId, int32_t field) {
    if (objectId < 0 || objectId >= kCatalogObjectCount) {
        return 0;
    }
    return reinterpret_cast<const int8_t *>(Catalog())[objectId * 3 + field];
}

inline bool Between(int32_t value, int32_t first, int32_t last) { return value >= first && value <= last; }

/* the table of object replacements at 0x456718: 8-byte entries (first dword, second dword); a first dword of 0 ends it */
constexpr uintptr_t kReplacementPairTable = 0x456718;

/* 0x401000 (cdecl, one argument; plain ret): the second dword of the entry whose first dword is the argument, 0 if none */
int32_t ReplacementOfObject(int32_t objectId) {
    for (uintptr_t entry = kReplacementPairTable; OriginalGlobal<int32_t>(entry) != 0; entry += 8) {
        if (OriginalGlobal<int32_t>(entry) == objectId) {
            return OriginalGlobal<int32_t>(entry + 4);
        }
    }
    return 0;
}

/* 0x401040 (cdecl, one argument; plain ret): the first dword of the entry whose second dword is the argument, 0 if none */
int32_t ObjectOfReplacement(int32_t replacement) {
    for (uintptr_t entry = kReplacementPairTable; OriginalGlobal<int32_t>(entry) != 0; entry += 8) {
        if (OriginalGlobal<int32_t>(entry + 4) == replacement) {
            return OriginalGlobal<int32_t>(entry);
        }
    }
    return 0;
}

/* the ids that only stand on ground whose byte 2 has one of the bits 0xC0 (the byte tables 0x413938, 0x413A28 and
 * 0x413FD8 of the original; guess: objects of the water or the shore) */
bool IsIdForMarkedGround(int32_t id) {
    return Between(id, 0x17, 0x28) || Between(id, 0x5D, 0x6A) || Between(id, 0x6F, 0x72) || Between(id, 0x89, 0x97) ||
           Between(id, 0xD4, 0xD6) || Between(id, 0xE9, 0xFE);
}

/* The switch over the ground type of 0x413460 (tables 0x413B10/0x413B30 and the per-group id tables). Returns whether
 * the object may stand on that type; skipInfoFlagTest tells that byte 2 of the cell info is not tested. */
bool GroundTypeAccepts(uint8_t groundType, int32_t id, bool *skipInfoFlagTest) {
    *skipInfoFlagTest = false;
    if (groundType > 0x80) {
        return false;
    }
    switch (groundType) {
    case 0x10:
    case 0x11:
    case 0x12:
    case 0x13:
    case 0x18:
    case 0x19:
    case 0x20:
    case 0x21:
        return Between(id, 0x1, 0x14) || Between(id, 0x17, 0x20) || id == 0x29 || Between(id, 0x2B, 0x33) ||
               id == 0x36 || Between(id, 0x38, 0x5D) || Between(id, 0x63, 0x65) || Between(id, 0x67, 0x6A) ||
               Between(id, 0x6F, 0x72) || id == 0x74 || Between(id, 0x78, 0x96) || Between(id, 0x98, 0xC0) ||
               Between(id, 0xD4, 0xD6) || Between(id, 0xDA, 0xDE) || Between(id, 0xE6, 0xFC) || id == 0xFE;
    case 0x50:
    case 0x51:
        return id == 0x5C;
    case 0x14:
    case 0x40:
    case 0x41:
        return Between(id, 0xB, 0xC) || id == 0x32 || Between(id, 0x34, 0x36) || Between(id, 0x38, 0x4B) ||
               id == 0x74 || Between(id, 0x78, 0x7A) || Between(id, 0x89, 0x95) || Between(id, 0x98, 0x9F) ||
               Between(id, 0xA3, 0xB4) || id == 0xC0 || Between(id, 0xDA, 0xDC) || Between(id, 0xE8, 0xFC) ||
               id == 0xFE;
    case 0x30:
        return Between(id, 0xB, 0xC) || id == 0x37 || Between(id, 0xA3, 0xAD);
    case 0x80:
        *skipInfoFlagTest = true;
        return id == 0x97 || id == 0xD7;
    case 0x08:
        *skipInfoFlagTest = true;
        return Between(id, 0xA3, 0xAD);
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
        *skipInfoFlagTest = true;
        return id == 0x37 || Between(id, 0x6B, 0x6E) || Between(id, 0xA3, 0xA8) || Between(id, 0xAB, 0xAD);
    default:
        return false;
    }
}

} // namespace

/* 0x413460 (thiscall: x, y, object id, test only; ret 0x10; returns 1 or 0 in eax). */
int32_t MapObjectCells::AddObject(int32_t x, int32_t y, int32_t objectId, int32_t testOnly) {
    if (!IsOnMap(x, y) || count >= capacity || Catalog() == nullptr || objectId < 0 ||
        objectId >= kCatalogObjectCount || Catalog()[objectId + 0x36C] == 0) {
        return 0;
    }
    int32_t width = MapWidthGlobal();
    int32_t cell = y * width + x;

    const uint8_t *ground = objects::GroundGrid();
    bool marked = (ground[cell * 4 + 2] & 0xC0) != 0;
    if (marked != IsIdForMarkedGround(objectId)) {
        return 0;
    }
    bool skipInfoFlagTest;
    if (!GroundTypeAccepts(ground[cell * 4 + 1], objectId, &skipInfoFlagTest)) {
        return 0;
    }
    if (!skipInfoFlagTest && CellInfoGlobal()[cell * 4 + 2] != 0) {
        return 0;
    }
    if (CellFlagsGlobal()[cell] != 0 || CellInfoGlobal()[cell * 4] != 0) {
        return 0;
    }

    int32_t innerSize = reinterpret_cast<const int8_t *>(Catalog())[objectId * 3];
    int32_t outerSize = reinterpret_cast<const int8_t *>(Catalog())[objectId * 3 + 1];
    int32_t size = innerSize + outerSize;
    int32_t offsetX;
    int32_t offsetY;
    if (size > 0) {
        NextCellOffset(&offsetX, &offsetY, 1);
        int32_t cells = CellCountOfSize(size);
        for (int32_t step = 0; step < cells; ++step) {
            int32_t otherX = x + offsetX;
            int32_t otherY = y + offsetY;
            if (!IsOnMap(otherX, otherY)) {
                return 0;
            }
            int32_t other = cell + MapWidthGlobal() * offsetY + offsetX;
            if (CellInfoGlobal()[other * 4 + 2] != 0 && !skipInfoFlagTest) {
                return 0;
            }
            if (CellInfoGlobal()[other * 4] != 0 || CellFlagsGlobal()[other] != 0) {
                return 0;
            }
            NextCellOffset(&offsetX, &offsetY, 0);
        }
    }
    if (testOnly != 0) {
        return 1;
    }

    if (innerSize > 0) {
        NextCellOffset(&offsetX, &offsetY, 1);
        int32_t cells = CellCountOfSize(innerSize);
        for (int32_t step = 0; step < cells; ++step) {
            if (IsOnMap(x + offsetX, y + offsetY)) {
                int32_t other = cell + MapWidthGlobal() * offsetY + offsetX;
                RecordUndoChange(other, 3, CellInfoGlobal()[other * 4 + 2]);
                CellInfoGlobal()[other * 4 + 2] |= 1;
            }
            NextCellOffset(&offsetX, &offsetY, 0);
        }
    }
    if (size > 0) {
        NextCellOffset(&offsetX, &offsetY, 1);
        int32_t cells = CellCountOfSize(size);
        for (int32_t step = 0; step < cells; ++step) {
            if (IsOnMap(x + offsetX, y + offsetY)) {
                int32_t other = cell + MapWidthGlobal() * offsetY + offsetX;
                RecordUndoChange(other, 8, CellFlagsGlobal()[other]);
                CellFlagsGlobal()[other] |= 2;
            }
            NextCellOffset(&offsetX, &offsetY, 0);
        }
    }

    cell = MapWidthGlobal() * y + x;
    ++count;
    RecordUndoChange(cell, 8, CellFlagsGlobal()[cell]);
    CellFlagsGlobal()[cell] |= 2;
    RecordUndoChange(cell, 2, 0);
    CellInfoGlobal()[cell * 4] = static_cast<uint8_t>(objectId);
    /* the signed remainder of the original */
    CellWordsGlobal()[cell] = static_cast<uint16_t>((((x + y) % 16) << 8) + objectId);
    return 1;
}

/* 0x4140C0 (thiscall: x, y; ret 8; returns 1 or 0 in eax). The position is not checked against the map. */
int32_t MapObjectCells::RemoveObjectAt(int32_t x, int32_t y) {
    int32_t cell = MapWidthGlobal() * y + x;
    int32_t objectId = CellInfoGlobal()[cell * 4];
    if (objectId == 0) {
        return 0;
    }
    int32_t innerSize = CatalogByte(objectId, 0);
    RecordUndoChange(cell, 8, CellFlagsGlobal()[cell]);
    CellFlagsGlobal()[cell] &= 0xFD;

    int32_t offsetX;
    int32_t offsetY;
    if (innerSize > 0) {
        NextCellOffset(&offsetX, &offsetY, 1);
        int32_t cells = CellCountOfSize(innerSize);
        for (int32_t step = 0; step < cells; ++step) {
            if (IsOnMap(x + offsetX, y + offsetY)) {
                int32_t other = cell + MapWidthGlobal() * offsetY + offsetX;
                RecordUndoChange(other, 3, CellInfoGlobal()[other * 4 + 2]);
                CellInfoGlobal()[other * 4 + 2] &= 0xFE;
                if ((GroundTypeFlagByte(objects::GroundGrid()[other * 4 + 1]) & 0x10) != 0) {
                    CellInfoGlobal()[other * 4 + 2] |= 1;
                }
            }
            NextCellOffset(&offsetX, &offsetY, 0);
        }
    }

    /* the id is read again, as in the original */
    objectId = CellInfoGlobal()[cell * 4];
    int32_t size = CatalogByte(objectId, 0) + CatalogByte(objectId, 1);
    if (size > 0) {
        NextCellOffset(&offsetX, &offsetY, 1);
        int32_t cells = CellCountOfSize(size);
        for (int32_t step = 0; step < cells; ++step) {
            if (IsOnMap(x + offsetX, y + offsetY)) {
                int32_t other = cell + MapWidthGlobal() * offsetY + offsetX;
                RecordUndoChange(other, 8, CellFlagsGlobal()[other]);
                CellFlagsGlobal()[other] &= 0xFD;
            }
            NextCellOffset(&offsetX, &offsetY, 0);
        }
    }

    --count;
    RecordUndoChange(cell, 2, CellInfoGlobal()[cell * 4]);
    CellInfoGlobal()[cell * 4] = 0;
    CellWordsGlobal()[cell] = 0;
    unknownC = 1;
    return 1;
}

/* 0x413EF0 (thiscall: x, y, flag; ret 0xC; returns 1 or 0 in eax). The object is replaced by the one that the pair
 * table 0x456718 gives (0x401000 with a nonzero flag, 0x401040 with 0); without one it is removed, for the ids of
 * IsIdForMarkedGround only with flag 0 and for the others only with a nonzero flag. Only a replacement returns 1. */
int32_t MapObjectCells::RemoveObject(int32_t x, int32_t y, int32_t flag) {
    if (!IsOnMap(x, y)) {
        return 0;
    }
    int32_t cell = MapWidthGlobal() * y + x;
    int32_t objectId = CellInfoGlobal()[cell * 4];
    if (objectId == 0) {
        return 0;
    }
    RecordUndoChange(cell, 2, objectId);
    int32_t replacement = flag != 0 ? ReplacementOfObject(objectId) : ObjectOfReplacement(objectId);
    if (replacement != 0) {
        CellInfoGlobal()[cell * 4] = static_cast<uint8_t>(replacement);
        CellWordsGlobal()[cell] = static_cast<uint16_t>(replacement);
        return 1;
    }
    bool remove = IsIdForMarkedGround(objectId) ? flag == 0 : flag != 0;
    if (remove) {
        RemoveObjectAt(x, y);
    }
    return 0;
}

int32_t CC_THISCALL S4R_MapObjectCells_AddObject(MapObjectCells *self, int32_t x, int32_t y, int32_t objectId,
                                                 int32_t testOnly) {
    return self->AddObject(x, y, objectId, testOnly);
}

int32_t CC_THISCALL S4R_MapObjectCells_RemoveObjectAt(MapObjectCells *self, int32_t x, int32_t y) {
    return self->RemoveObjectAt(x, y);
}

int32_t CC_THISCALL S4R_MapObjectCells_RemoveObject(MapObjectCells *self, int32_t x, int32_t y, int32_t flag) {
    return self->RemoveObject(x, y, flag);
}

} // namespace tools
} // namespace editor
