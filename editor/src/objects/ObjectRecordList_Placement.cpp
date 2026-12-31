/* ObjectRecordList_Placement.cpp - 0x415750: whether a building may stand where the pending cells lie. */
#include "objects/ObjectRecordList.hpp"

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectKinds.hpp"

namespace editor {
namespace objects {

namespace {

constexpr int32_t kVariantCount = 0x53;
constexpr int32_t kSlotTypeCount = 5;

/* the mines (guess): buildings whose cells are tested by the kind of each cell */
inline bool IsMineVariant(int32_t variant) {
    return (variant >= 0x34 && variant <= 0x3F) || (variant >= 0x4C && variant <= 0x4F);
}

/* ground types 8, 0x10, 0x12, 0x18, 0x1C, 0x1D and 0x30 */
inline bool IsBuildingGround(uint8_t ground) {
    return ground == 0x10 || ground == 0x18 || ground == 0x12 || ground == 0x30 || ground == 0x1D || ground == 0x1C ||
           ground == 8;
}

/* 0x485130: one byte of flags per ground type */
inline uint8_t GroundFlags(uint8_t ground) { return (&OriginalGlobal<uint8_t>(0x485130))[ground]; }

/* whether a cell of a mine of the given cell kind may lie on the ground type */
bool MineCellAccepts(uint8_t cellKind, uint8_t ground) {
    switch (cellKind) {
    case 3:
        return IsBuildingGround(ground);
    case 10:
        return ground >= 4 && ground <= 7;
    case 11:
        return ground <= 8 || ground == 0x10 || ground == 0x12 || ground == 0x18 || ground == 0x1C || ground == 0x1D ||
               ground == 0x30;
    case 12:
        return ground <= 7;
    default:
        return true;
    }
}

} // namespace

int32_t ObjectRecordList::CheckPlacement(int32_t variant, int32_t slotType, int32_t owner, uint32_t ignoreAllowed) {
    const uint8_t *mapData = OriginalGlobal<uint8_t *>(0x48DB04);
    if (mapData == nullptr || variant < 0 || variant >= kVariantCount || slotType < 0 || slotType >= kSlotTypeCount) {
        return 0;
    }
    /* one record of 84 bytes per slot type from index 0xF8C: nonzero when the variant exists for it (guess) */
    if (mapData[(slotType + 0xF8C) * 84 + variant] == 0) {
        return 0;
    }
    if (static_cast<uint8_t>(ignoreAllowed) == 0) {
        int32_t selected = OriginalGlobal<int16_t>(0x46CB2C);
        uint8_t allowed = (&OriginalGlobal<uint8_t>(0x44F0C5))[selected * 56] & 0x1F;
        if ((allowed & static_cast<uint8_t>(1u << (slotType & 0x1F))) == 0) {
            return 0;
        }
    }
    if (placementLock != 0) {
        return 0;
    }
    int32_t cellCount = static_cast<int32_t>(counter180C);
    if (cellCount <= 0) {
        return 0;
    }

    int32_t accepted = 1;
    if (IsMineVariant(variant)) {
        for (int32_t index = 0; index < cellCount; ++index) {
            const StampCell &stamp = stampCells[index];
            int32_t width = mapsupport::MapWidth();
            int32_t cell = (stamp.offsetY + originY) * width + originX + stamp.offsetX;
            if (cell < 0 || cell >= width * width) {
                return 0;
            }
            /* a cell on the wrong ground is reported only when the next cell is looked at, or after the loop */
            if (accepted == 0) {
                return 0;
            }
            const uint8_t *info = CellInfoGrid() + cell * 4;
            if (info[0] > 0 || OriginalGlobal<uint8_t *>(0x48DB20)[cell] != 0 || (info[2] & 8) != 0) {
                return 0;
            }
            if (info[1] != owner && (stamp.kind == 3 || info[1] != 0)) {
                return 0;
            }
            if (!MineCellAccepts(stamp.kind, GroundGrid()[cell * 4 + 1])) {
                accepted = 0;
            }
        }
    } else {
        for (int32_t index = 0; index < static_cast<int32_t>(counter180C); ++index) {
            const StampCell &stamp = stampCells[index];
            int32_t width = mapsupport::MapWidth();
            int32_t cell = (stamp.offsetY + originY) * width + stamp.offsetX + originX;
            if (cell < 0 || cell >= width * width) {
                return 0;
            }
            const uint8_t *info = CellInfoGrid() + cell * 4;
            if (info[0] > 0 || OriginalGlobal<uint8_t *>(0x48DB20)[cell] != 0 || info[2] != 0) {
                return 0;
            }
            if (slotType != 3) {
                if (ObjectKinds::IsKindFrom46To48(variant)) {
                    if (info[1] != owner && info[1] != 0) {
                        return 0;
                    }
                } else if (info[1] != owner) {
                    return 0;
                }
            }
            uint8_t ground = GroundGrid()[cell * 4 + 1];
            bool fits = IsBuildingGround(ground);
            if (!fits && slotType == 3) {
                fits = (GroundFlags(ground) & 0x10) == 0 && (ground & 0x20) == 0;
            } else if (!fits) {
                if ((slotType == 2 || slotType == 4) && (ground == 0x40 || ground == 0x41 || ground == 0x14)) {
                    fits = true;
                } else if ((slotType == 1 || slotType == 4) && (ground == 0x90 || ground == 0x91 || ground == 0x17)) {
                    fits = true;
                }
            }
            if (!fits && !ObjectKinds::IsKindFrom14To18(variant)) {
                return 0;
            }
            if (ObjectKinds::IsKindFrom14To18(variant)) {
                int32_t originCell = originY * mapsupport::MapWidth() + originX;
                if (GroundGrid()[originCell * 4 + 1] != 0x20) {
                    accepted = 0;
                }
            }
        }
    }
    if (accepted == 0) {
        return 0;
    }

    static const int32_t kRuleValues[5] = {2, 4, 8, 0xC, 0x10};
    int32_t result = 0;
    for (int32_t rule = 0; rule < 5 && result == 0; ++rule) {
        /* 0x4160B0 (thiscall, variant, value, flag; ret 0xC; returns al; not ported) */
        result = Original<bool(__attribute__((thiscall)) *)(void *, int32_t, int32_t, int32_t)>(0x4160B0)(
                     this, variant, kRuleValues[rule], 0)
                     ? 1
                     : 0;
    }
    return result;
}

int32_t CC_THISCALL S4R_ObjectRecordList_CheckPlacement(ObjectRecordList *self, int32_t variant, int32_t slotType,
                                                        int32_t owner, uint32_t ignoreAllowed) {
    return self->CheckPlacement(variant, slotType, owner, ignoreAllowed);
}

} // namespace objects
} // namespace editor
