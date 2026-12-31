/* ObjectRecordList_Building.cpp - the pending cells of a building (0x414B00), the fitting of the ground height under them
 * (0x4160B0) and the placing of a building (0x415C90). */
#include "objects/ObjectRecordList.hpp"

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/BuildingShape.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectKinds.hpp"
#include "settings/EditorSettings.hpp"
#include "tools/ToolEntryList8.hpp"
#include "views/ViewRecordTable.hpp"
#include "world/MapGrids.hpp"
#include "world/MapTerrain.hpp"

namespace editor {
namespace objects {

namespace {

constexpr int32_t kVariantCount = 0x53;
constexpr int32_t kSlotTypeCount = 5;
constexpr int32_t kStampCellCount = 0x400;

inline views::ViewRecordTable *ShapeTable() { return OriginalGlobal<views::ViewRecordTable *>(0x48DB04); }

/* 0x46CE54: the editor settings object that redraws through the two filled-copy calls; may be null */
inline settings::EditorSettings *Settings() { return OriginalGlobal<settings::EditorSettings *>(0x46CE54); }

inline void CopyShape(BuildingShape *shape, int32_t slotType, int32_t variant) {
    ShapeTable()->CopyRecord(reinterpret_cast<uint32_t *>(shape), slotType, variant);
}

} // namespace

/* 0x414B00 (thiscall: x, y, variant, slot type, owner; ret 0x14; returns al). The shape is copied before the arguments
 * are tested, as in the original. */
bool ObjectRecordList::SetPendingBuilding(int32_t x, int32_t y, int32_t variant, int32_t slotType, int32_t owner) {
    if (ShapeTable() == nullptr) {
        return false;
    }
    placementLock = 0;
    ClearCounter180C();
    originX = x;
    originY = y;
    BuildingShape shape;
    CopyShape(&shape, slotType, variant);
    const uint8_t *mapData = OriginalGlobal<uint8_t *>(0x48DB04);
    if (variant < 0 || variant >= kVariantCount || slotType < 0 || slotType >= kSlotTypeCount ||
        mapData[(slotType + 0xF8C) * 84 + variant] == 0) {
        counter180C = 0;
        if (Settings() != nullptr) {
            Settings()->BeginFilledCopy();
        }
        return false;
    }

    auto stampLayer = [&](const uint32_t *layer, uint8_t kind) {
        for (int32_t row = 0; row < shape.rows; ++row) {
            for (int32_t column = 0; column < 32; ++column) {
                if ((layer[row] & (1u << (31 - column))) == 0) {
                    continue;
                }
                int32_t offsetX = column - shape.hotColumn;
                int32_t offsetY = row - shape.hotRow;
                int32_t cellX = offsetX + x;
                int32_t cellY = y + offsetY;
                int32_t width = mapsupport::MapWidth();
                if (cellX < 0 || cellX >= width || cellY < 0 || cellY >= width) {
                    placementLock = 1;
                } else if (static_cast<int32_t>(counter180C) < kStampCellCount) {
                    int32_t cell = cellY * width + offsetX + x;
                    StampCell &stamp = stampCells[counter180C];
                    stamp.offsetX = static_cast<int8_t>(offsetX);
                    stamp.offsetY = static_cast<int8_t>(offsetY);
                    stamp.unknown5 = GroundGrid()[cell * 4 + 1];
                    stamp.unknown2[0] = GroundGrid()[cell * 4];
                    stamp.unknown2[1] = GroundGrid()[cell * 4 + 2];
                    stamp.kind = kind;
                    ++counter180C;
                }
            }
        }
    };

    if ((variant >= 0x34 && variant <= 0x3F) || (variant >= 0x4C && variant <= 0x4F)) {
        stampLayer(shape.layerKind10, 10);
        stampLayer(shape.layerKind11, 11);
        stampLayer(shape.layerKind12, 12);
    }
    stampLayer(shape.layerKind3, 3);
    stampLayer(shape.layerKind5, 5);
    stampLayer(shape.layerKind1, 1);

    if (Settings() == nullptr) {
        return false;
    }
    if (CheckPlacement(variant, slotType, owner, 0) != 0) {
        Settings()->EndFilledCopy();
        return true;
    }
    Settings()->BeginFilledCopy();
    return false;
}

/* 0x4160B0 (thiscall: variant, margin, apply read as a byte; ret 0xC; returns al). Smooths the heights of the window of
 * 2 * margin cells around the pending cells towards their average, and tells whether all pending cells on ground types
 * above 8 reach it. With apply 0 the heights are put back. */
bool ObjectRecordList::FitGround(int32_t variant, int32_t margin, uint32_t apply) {
    if (ObjectKinds::IsKindFrom14To18(variant)) {
        return true;
    }
    int32_t cellCount = static_cast<int32_t>(counter180C);
    int32_t lowX = 0x40;
    int32_t lowY = 0x40;
    int32_t highX = -0x40;
    int32_t highY = -0x40;
    int32_t average = 0;
    for (int32_t index = 0; index < cellCount; ++index) {
        const StampCell &stamp = stampCells[index];
        if (stamp.offsetX < lowX) {
            lowX = stamp.offsetX;
        }
        if (stamp.offsetY < lowY) {
            lowY = stamp.offsetY;
        }
        if (stamp.offsetX > highX) {
            highX = stamp.offsetX;
        }
        if (stamp.offsetY > highY) {
            highY = stamp.offsetY;
        }
        /* a cell on ground type 8 or below adds 1, not its height (as the original does) */
        average += stamp.unknown5 <= 8 ? 1 : stamp.unknown2[0];
    }
    if (counter180C != 0) {
        average /= static_cast<int32_t>(counter180C);
    }
    int32_t centerX = (highX - lowX) / 2 + lowX + 0x10;
    int32_t centerY = (highY - lowY) / 2 + lowY + 0x10;

    /* the heights of the 32 by 32 cells around the centre */
    uint8_t saved[32][32];
    for (int32_t row = 0; row < 32; ++row) {
        int32_t mapY = originY - centerY + row;
        if (mapY < 0 || mapY >= mapsupport::MapWidth()) {
            return false;
        }
        for (int32_t column = 0; column < 32; ++column) {
            int32_t mapX = originX - centerX + column;
            if (mapX < 0 || mapX >= mapsupport::MapWidth()) {
                return false;
            }
            saved[row][column] = GroundGrid()[(mapY * mapsupport::MapWidth() + mapX) * 4];
        }
    }

    bool applies = static_cast<uint8_t>(apply) != 0;
    int32_t first = 0x10 - margin;
    int32_t end = 0x10 + margin;
    bool changed;
    do {
        changed = false;
        for (int32_t row = first; row < end; ++row) {
            for (int32_t column = first; column < end; ++column) {
                int32_t cell = (originY - centerY + row) * mapsupport::MapWidth() - centerX + originX + column;
                if ((CellInfoGrid()[cell * 4 + 2] & 8) != 0 || GroundGrid()[cell * 4 + 1] <= 8) {
                    continue;
                }
                int32_t height = GroundGrid()[cell * 4];
                if (height == average) {
                    continue;
                }
                /* the pending cell is indexed by the row of the window, not by the cell: kept from the original */
                const StampCell &stamp = stampCells[row];
                int32_t stampX = stamp.offsetX + originX;
                int32_t stampY = stamp.offsetY + originY;
                uint8_t boundAbove = 0;
                uint8_t boundBelow = 0;
                if (height > average) {
                    world::MapTerrain::HighestNeighbourHeights(cell, stampX, stampY, &boundAbove, &boundBelow);
                    int32_t step = height - boundAbove + 7;
                    int32_t other = height - boundBelow + 5;
                    if (other < step) {
                        step = other;
                    }
                    if (step <= 0) {
                        continue;
                    }
                    if (height - step < average) {
                        step = height - average;
                    }
                    height -= step;
                    if (height < 1) {
                        height = 1;
                    }
                } else {
                    world::MapTerrain::LowestNeighbourHeights(cell, stampX, stampY, &boundAbove, &boundBelow);
                    int32_t step = boundAbove - height + 5;
                    int32_t other = boundBelow - height + 7;
                    if (other < step) {
                        step = other;
                    }
                    if (step <= 0) {
                        continue;
                    }
                    if (step + height > average) {
                        step = average - height;
                    }
                    height += step;
                    if (height > 0xE1) {
                        height = 0xE1;
                    }
                }
                uint8_t previous = GroundGrid()[cell * 4];
                if (height != previous) {
                    changed = true;
                }
                if (applies) {
                    RecordChange(cell, 0, previous);
                    GroundGrid()[cell * 4] = static_cast<uint8_t>(height);
                    UpdateWorldAround(cell);
                } else {
                    GroundGrid()[cell * 4] = static_cast<uint8_t>(height);
                }
            }
        }
    } while (changed);

    bool flat = true;
    for (int32_t index = 0; index < static_cast<int32_t>(counter180C); ++index) {
        const StampCell &stamp = stampCells[index];
        int32_t cell = (stamp.offsetY + originY) * mapsupport::MapWidth() + originX + stamp.offsetX;
        if (GroundGrid()[cell * 4 + 1] > 8 && GroundGrid()[cell * 4] != average) {
            flat = false;
            break;
        }
    }
    if (!applies) {
        for (int32_t row = 0; row < 32; ++row) {
            for (int32_t column = 0; column < 32; ++column) {
                int32_t cell = (originY - centerY + row) * mapsupport::MapWidth() - centerX + column + originX;
                GroundGrid()[cell * 4] = saved[row][column];
            }
        }
    }
    return flat;
}

/* 0x415C90 (thiscall: x, y, variant, slot type, owner, test only; ret 0x18; returns 1 or 0 in eax). */
int32_t ObjectRecordList::PlaceBuilding(int32_t x, int32_t y, int32_t variant, int32_t slotType, int32_t owner,
                                        int32_t testOnly) {
    if (count >= capacity) {
        return 0;
    }
    SetPendingBuilding(x, y, variant, slotType, owner);
    if (CheckPlacement(variant, slotType, owner, 0) == 0) {
        return 0;
    }
    if (testOnly != 0) {
        return 1;
    }

    static const int32_t kRuleValues[5] = {2, 4, 8, 0xC, 0x10};
    for (int32_t rule = 0; rule < 5; ++rule) {
        if (FitGround(variant, kRuleValues[rule], 0)) {
            RunKindRule(variant, kRuleValues[rule]);
            break;
        }
    }
    StampPendingCells(mapsupport::RandomMapSetup::Instance().SlotFirstValue(owner) == 3);

    savedIndex = count;
    enabled = 1;
    stagedAdded = 0;
    RecordChange(0, 5, 0);

    ObjectRecord &record = records[count];
    record.x = static_cast<uint16_t>(x);
    record.y = static_cast<uint16_t>(y);
    record.variant = static_cast<uint8_t>(variant);
    record.kind = OriginalGlobal<uint8_t>(0x46C8D4);
    record.reserved[0] = 0;
    record.reserved[1] = 0;
    record.reserved[2] = 0;
    record.flags = 0;
    record.footprint[0] = 1;
    for (int32_t index = 1; index < 9; ++index) {
        record.footprint[index] = 0;
    }
    record.placed = 1;
    ++count;
    RecordStampWords()[mapsupport::MapWidth() * y + x] = static_cast<uint16_t>(((owner + 0x2F) << 8) + variant);

    if (variant == 0x22 && slotType < 0xFF) {
        BuildingShape shape;
        CopyShape(&shape, slotType, variant);
        for (int32_t follower = 0; follower < 8; ++follower) {
            OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC)->Add(
                x + shape.followerOffsetX[follower], y + shape.followerOffsetY[follower], 7, 1, 1, 0);
        }
    }

    if (ObjectKinds::IsKindFrom46To48(variant)) {
        /* 0x46CEE8: 0x425550 restarts the offsets, 0x425560 gives the next one (see SpreadOwnerAndCheck) */
        void *offsets = reinterpret_cast<void *>(uintptr_t(0x46CEE8));
        Original<void(CC_THISCALL *)(void *)>(0x425550)(offsets);
        auto nextOffset = Original<int32_t(CC_THISCALL *)(void *)>(0x425560);
        for (int32_t tries = ObjectKinds::KindAmount(variant); tries > 0; --tries) {
            int32_t otherX = nextOffset(offsets) + x;
            int32_t otherY = nextOffset(offsets) + y;
            int32_t width = mapsupport::MapWidth();
            if (otherX >= 0 && otherX < width && otherY >= 0 && otherY < width) {
                int32_t cell = width * otherY + otherX;
                if (CellInfoGrid()[cell * 4 + 1] == 0) {
                    RecordChange(cell, 4, 0);
                    CellInfoGrid()[cell * 4 + 1] = OriginalGlobal<uint8_t>(0x46C8D4);
                }
            }
        }
        MarkBorderCells();
    }

    counter180C = 0;
    world::MapGrids::Fixup(mapsupport::MapWidth(), 1);
    SetPendingBuilding(x, y, variant, slotType, owner);
    return 1;
}

bool CC_THISCALL S4R_ObjectRecordList_SetPendingBuilding(ObjectRecordList *self, int32_t x, int32_t y, int32_t variant,
                                                         int32_t slotType, int32_t owner) {
    return self->SetPendingBuilding(x, y, variant, slotType, owner);
}

bool CC_THISCALL S4R_ObjectRecordList_FitGround(ObjectRecordList *self, int32_t variant, int32_t margin,
                                                uint32_t apply) {
    return self->FitGround(variant, margin, apply);
}

int32_t CC_THISCALL S4R_ObjectRecordList_PlaceBuilding(ObjectRecordList *self, int32_t x, int32_t y, int32_t variant,
                                                       int32_t slotType, int32_t owner, int32_t testOnly) {
    return self->PlaceBuilding(x, y, variant, slotType, owner, testOnly);
}

} // namespace objects
} // namespace editor
