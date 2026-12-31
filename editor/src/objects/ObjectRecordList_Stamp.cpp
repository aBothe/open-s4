/* ObjectRecordList_Stamp.cpp - the constructor (0x414330), putting all records onto the map (0x414700), the border bits
 * (0x414910) and the pending cells (0x416660). */
#include "objects/ObjectRecordList.hpp"

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectGlobals.hpp"

namespace editor {
namespace objects {

namespace {

/* GfxEngine.dll, IGfxEngine, read from the editor's import table (stdcall, the engine first) */
using UpdateWorldPositionFunction = void(CC_STDCALL *)(void *engine, int32_t cell);
using SetDarkLandFunction = void(CC_STDCALL *)(void *engine, int32_t x, int32_t y, bool dark);

inline int32_t SlotOfKind(uint8_t kind) {
    return static_cast<int32_t>(mapsupport::RandomMapSetup::Instance().SlotFirstValue(kind));
}

/* 0x41EEA0 (cdecl, x, y, cell, ground type; not ported): nonzero when the cell may take that ground type (guess) */
inline int32_t CellAcceptsGround(int32_t x, int32_t y, int32_t cell, int32_t groundType) {
    return Original<int32_t(CC_CDECL *)(int32_t, int32_t, int32_t, int32_t)>(0x41EEA0)(x, y, cell, groundType);
}

} // namespace

ObjectRecordList *ObjectRecordList::Construct(uint32_t gridWidthValue) {
    enabled = 0;
    gridWidth = gridWidthValue;
    savedIndex = 0;
    counter180C = 0;
    originX = 0;
    originY = 0;
    count = 0;
    uint32_t width = static_cast<uint32_t>(mapsupport::MapWidth());
    int32_t square = static_cast<int32_t>(width * width);
    capacity = ((square + ((square >> 31) & 0xF)) >> 4) + 1;
    if (!AllocateRecords()) {
        /* 0x444624: _CxxThrowException (stdcall), here with no object */
        Original<void(CC_STDCALL *)(void *, void *)>(0x444624)(nullptr, nullptr);
    }
    return this;
}

void ObjectRecordList::PlaceAllRecords() {
    int32_t width = mapsupport::MapWidth();
    for (int32_t cell = 0; cell < width * width; ++cell) {
        if ((CellInfoGrid()[cell * 4 + 2] & 8) != 0) {
            CellInfoGrid()[cell * 4 + 2] = 0;
        }
        width = mapsupport::MapWidth();
    }

    for (int32_t index = 0; index < count; ++index) {
        if (SlotOfKind(records[index].kind) == 0xFF) {
            records[index].flags |= 1;
            continue;
        }
        {
            const ObjectRecord &record = records[index];
            uint8_t kind = record.kind;
            int32_t slot = SlotOfKind(kind);
            Original<void(CC_THISCALL *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x414B00)(
                this, record.x, record.y, record.variant, slot, kind);
        }
        {
            uint8_t kind = records[index].kind;
            int32_t slot = SlotOfKind(kind);
            CheckPlacement(records[index].variant, slot, kind, 0);
        }
        /* 0x4160B0 returns a bool in al; the first of the values 2, 4, 8, 12, 16 that passes the check is applied */
        static const int32_t kRuleValues[5] = {2, 4, 8, 0xC, 0x10};
        for (int32_t rule = 0; rule < 5; ++rule) {
            if (Original<bool(CC_THISCALL *)(void *, int32_t, int32_t, int32_t)>(0x4160B0)(
                    this, records[index].variant, kRuleValues[rule], 0)) {
                RunKindRule(records[index].variant, kRuleValues[rule]);
                break;
            }
        }
        StampPendingCells(SlotOfKind(records[index].kind) == 3);
    }

    /* 0x4169E0 changes the list when it answers nonzero: the scan then starts again */
    for (int32_t index = 0; index < count;) {
        const ObjectRecord &record = records[index];
        if ((record.flags & 1) != 0 &&
            RemoveRecordAt(record.x, record.y, 1) != 0) {
            index = 0;
            continue;
        }
        ++index;
    }
    ClearCounter180C();
}

void ObjectRecordList::MarkBorderCells() {
    int32_t size = static_cast<int32_t>(gridWidth);
    for (int32_t row = 0; row < size; ++row) {
        for (int32_t column = 0; column < size; ++column) {
            int32_t cell = size * row + column;
            const uint8_t *info = CellInfoGrid();
            int32_t width = mapsupport::MapWidth();
            uint8_t owner = info[cell * 4 + 1];
            bool allSame = true;
            auto inside = [width](int32_t value) { return value >= 0 && value < width; };
            /* the six neighbours; one outside the map counts as the same */
            if (inside(column - 1) && inside(row - 1) && info[(cell - size - 1) * 4 + 1] != owner) {
                allSame = false;
            }
            if (inside(column) && inside(row - 1) && info[(cell - size) * 4 + 1] != owner) {
                allSame = false;
            }
            if (inside(column - 1) && inside(row) && info[(cell - 1) * 4 + 1] != owner) {
                allSame = false;
            }
            if (inside(column + 1) && inside(row) && info[(cell + 1) * 4 + 1] != owner) {
                allSame = false;
            }
            if (inside(column) && inside(row + 1) && info[(cell + size) * 4 + 1] != owner) {
                allSame = false;
            }
            if (inside(column + 1) && inside(row + 1) && info[(cell + size + 1) * 4 + 1] != owner) {
                allSame = false;
            }
            uint8_t *ground = GroundGrid();
            if (!allSame && owner != 0) {
                ground[cell * 4 + 3] |= 0x80;
            } else {
                ground[cell * 4 + 3] &= 0x7F;
            }
            size = static_cast<int32_t>(gridWidth);
        }
    }
}

void ObjectRecordList::StampPendingCells(bool darkLand) {
    void **engine = &OriginalGlobal<void *>(0x46CE60);
    for (int32_t index = 0; index < static_cast<int32_t>(counter180C); ++index) {
        const StampCell &stamp = stampCells[index];
        UpdateWorldPositionFunction updateWorldPosition = OriginalGlobal<UpdateWorldPositionFunction>(0x445074);
        int32_t cell = (stamp.offsetY + originY) * mapsupport::MapWidth() + stamp.offsetX + originX;
        RecordChange(cell, 3, CellInfoGrid()[cell * 4 + 2]);
        switch (stamp.kind) {
        case 1:
            CellInfoGrid()[cell * 4 + 2] |= 1;
            CellInfoGrid()[cell * 4 + 2] |= 8;
            break;
        case 0:
        case 2:
        case 3:
        case 10:
        case 11:
        case 12:
            CellInfoGrid()[cell * 4 + 2] |= 8;
            break;
        case 5:
            CellInfoGrid()[cell * 4 + 2] = 0xA;
            break;
        default:
            break;
        }

        if (CellAcceptsGround(stamp.offsetX + originX, stamp.offsetY + originY, cell, 0x1C) != 0) {
            RecordChange(cell, 1, GroundGrid()[cell * 4 + 1]);
            GroundGrid()[cell * 4 + 1] = 0x1C;
            UpdateWorldAround(cell);
        }
        if (darkLand && *engine != nullptr) {
            OriginalGlobal<SetDarkLandFunction>(0x445078)(*engine, originX + stamp.offsetX, originY + stamp.offsetY, true);
            updateWorldPosition(*engine, cell);
        }
    }
}

ObjectRecordList *CC_THISCALL S4R_ObjectRecordList_Construct(ObjectRecordList *self, uint32_t gridWidthValue) {
    return self->Construct(gridWidthValue);
}

void CC_THISCALL S4R_ObjectRecordList_PlaceAllRecords(ObjectRecordList *self, uint32_t unused) { self->PlaceAllRecords(); }

void CC_THISCALL S4R_ObjectRecordList_MarkBorderCells(ObjectRecordList *self) { self->MarkBorderCells(); }

void CC_THISCALL S4R_ObjectRecordList_StampPendingCells(ObjectRecordList *self, uint32_t darkLand) {
    self->StampPendingCells(static_cast<uint8_t>(darkLand) != 0);
}

} // namespace objects
} // namespace editor
