/* ObjectRecordList_Remove.cpp - 0x4169E0: takes the record at a position off the map and out of the list. */
#include "objects/ObjectRecordList.hpp"

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectKinds.hpp"
#include "views/ViewRecordTable.hpp"
#include "world/LandscapeSmoothing.hpp"
#include "tools/ToolEntryList8.hpp"
#include "tools/ToolEntryList6.hpp"

namespace editor {
namespace objects {

namespace {

constexpr uint8_t kVariantWithFollowers = 0x22; /* guess: a building around which 8 more things are removed */

/* the buffer that 0x425850 (thiscall on the map data, buffer, slot type, variant; ret 0xC) fills */
struct VariantData {
    uint8_t unknown000[0x30C];
    int8_t offsetX[8];
    int8_t offsetY[8];
};
static_assert(sizeof(VariantData) == 0x31C, "VariantData covers the original's stack buffer");

} // namespace

int32_t ObjectRecordList::RemoveRecordAt(int32_t x, int32_t y, int32_t keepOwner) {
    int32_t index = 0;
    for (; index < count; ++index) {
        if (records[index].x == x && records[index].y == y) {
            break;
        }
    }
    if (index >= count) {
        return 0;
    }

    int32_t slot = 0;
    if (records[index].kind != 0) {
        slot = static_cast<int32_t>(mapsupport::RandomMapSetup::Instance().SlotFirstValue(records[index].kind));
        if (slot == 0xFF) {
            return 0;
        }
    }
    SetPendingBuilding(x, y, records[index].variant, slot, records[index].kind);

    for (int32_t cellIndex = 0; cellIndex < static_cast<int32_t>(counter180C); ++cellIndex) {
        const StampCell &stamp = stampCells[cellIndex];
        int32_t cell = (stamp.offsetY + originY) * mapsupport::MapWidth() + stamp.offsetX + originX;
        RecordChange(cell, 3, CellInfoGrid()[cell * 4 + 2]);
        switch (stamp.kind) {
        case 1:
            CellInfoGrid()[cell * 4 + 2] &= 0xF6;
            break;
        case 0:
        case 2:
        case 3:
        case 10:
        case 11:
        case 12:
            CellInfoGrid()[cell * 4 + 2] &= 0xF7;
            break;
        case 5:
            CellInfoGrid()[cell * 4 + 2] &= 0xF5;
            break;
        default:
            break;
        }
        if (world::LandscapeSmoothing::NeighboursFit(
                stamp.offsetX + originX, stamp.offsetY + originY, cell, 0x10) != 0) {
            RecordChange(cell, 1, GroundGrid()[cell * 4 + 1]);
            GroundGrid()[cell * 4 + 1] = 0x10;
            UpdateWorldAround(cell);
        }
    }

    enabled = 1;
    stagedAdded = 1;
    RecordChange(0, 5, 0);
    staged = records[index];
    count -= 1;
    records[index] = records[count];
    RecordStampWords()[mapsupport::MapWidth() * y + x] = 0;

    if (staged.variant == kVariantWithFollowers) {
        int32_t followerSlot = static_cast<int32_t>(mapsupport::RandomMapSetup::Instance().SlotFirstValue(staged.kind));
        if (followerSlot < 0xFF) {
            followerSlot = static_cast<int32_t>(mapsupport::RandomMapSetup::Instance().SlotFirstValue(staged.kind));
            VariantData data;
            views::S4R_ViewRecordTable_CopyRecord(static_cast<views::ViewRecordTable *>(OriginalGlobal<void *>(0x48DB04)),
                                                  reinterpret_cast<uint32_t *>(&data), followerSlot, kVariantWithFollowers);
            for (int32_t follower = 0; follower < 8; ++follower) {
                int32_t followerY = data.offsetY[follower] + staged.y;
                int32_t followerX = staged.x + data.offsetX[follower];
                OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC)->Remove(followerX, followerY, 1);
            }
        }
    }

    if (ObjectKinds::IsKindFrom46To48(staged.variant) && keepOwner == 0) {
        /* 0x46CEE8: 0x425550 restarts the offsets, 0x425560 gives the next one (see SpreadOwnerAndCheck) */
        info::PointPairCursor *offsets = SpreadOffsetCursor();
        info::S4R_PointPairCursor_Rewind(offsets);
        for (int32_t tries = ObjectKinds::KindAmount(staged.variant); tries > 0; --tries) {
            int32_t cellX = info::S4R_PointPairCursor_NextValue(offsets);
            cellX += x;
            int32_t cellY = info::S4R_PointPairCursor_NextValue(offsets) + y;
            int32_t width = mapsupport::MapWidth();
            if (cellX >= 0 && cellX < width && cellY >= 0 && cellY < width) {
                int32_t cell = width * cellY + cellX;
                uint8_t owner = CellInfoGrid()[cell * 4 + 1];
                if (owner == staged.kind) {
                    RecordChange(cell, 4, owner);
                    CellInfoGrid()[cell * 4 + 1] = 0;
                }
            }
        }
        SpreadOwnerAndCheck();
        MarkBorderCells();
        static_cast<tools::ToolEntryList6 *>(OriginalGlobal<void *>(0x48DAF8))->RemoveEntriesOtherThanCellKind();
        static_cast<ObjectEntryLog *>(OriginalGlobal<void *>(0x48DB0C))->Reset();
    }
    return 1;
}

int32_t CC_THISCALL S4R_ObjectRecordList_RemoveRecordAt(ObjectRecordList *self, int32_t x, int32_t y, int32_t keepOwner) {
    return self->RemoveRecordAt(x, y, keepOwner);
}

} // namespace objects
} // namespace editor
