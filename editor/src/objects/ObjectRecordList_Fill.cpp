/* ObjectRecordList_Fill.cpp - the random ground owner around the buildings of variant 46 to 48 (0x416E40) and the test of
 * a record's pending cells (0x416F90). */
#include "objects/ObjectRecordList.hpp"

#include "Original.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectKinds.hpp"

namespace editor {
namespace objects {

namespace {

/* 0x46CEE8: an object with two unported thiscall functions: 0x425550 restarts it, 0x425560 returns the next offset
 * (guess: a random spread around a point) */
inline void RestartOffsets() {
    Original<void(__attribute__((thiscall)) *)(void *)>(0x425550)(reinterpret_cast<void *>(uintptr_t(0x46CEE8)));
}
inline int32_t NextOffset() {
    return Original<int32_t(__attribute__((thiscall)) *)(void *)>(0x425560)(reinterpret_cast<void *>(uintptr_t(0x46CEE8)));
}

inline int32_t SlotOfKind(uint8_t kind) {
    return static_cast<int32_t>(mapsupport::RandomMapSetup::Instance().SlotFirstValue(kind));
}

} // namespace

void ObjectRecordList::SpreadOwnerAndCheck() {
    for (int32_t index = 0; index < count; ++index) {
        if (!ObjectKinds::IsKindFrom46To48(records[index].variant)) {
            continue;
        }
        RestartOffsets();
        for (int32_t tries = ObjectKinds::KindAmount(records[index].variant); tries > 0; --tries) {
            int32_t x = NextOffset();
            x += records[index].x;
            int32_t y = NextOffset();
            y += records[index].y;
            int32_t width = mapsupport::MapWidth();
            if (x >= 0 && x < width && y >= 0 && y < width) {
                int32_t cell = width * y + x;
                if (CellInfoGrid()[cell * 4 + 1] == 0) {
                    RecordChange(cell, 4, 0);
                    CellInfoGrid()[cell * 4 + 1] = records[index].kind;
                }
            }
        }
    }

    /* remove the records whose cells another owner took; after each removal start again */
    for (int32_t index = 0; index < count;) {
        if (IsOnOwnGround(index) == 0 && SlotOfKind(records[index].kind) != 3 &&
            RemoveRecordAt(records[index].x, records[index].y, 0) != 0) {
            index = 0;
            continue;
        }
        ++index;
    }
    static_cast<ObjectEntryLog *>(OriginalGlobal<void *>(0x48DB0C))->Reset();
}

int32_t ObjectRecordList::IsOnOwnGround(int32_t index) {
    int32_t slot = SlotOfKind(records[index].kind);
    if (slot == 0xFF) {
        return 0;
    }
    const ObjectRecord &record = records[index];
    Original<void(__attribute__((thiscall)) *)(void *, int32_t, int32_t, int32_t, int32_t, int32_t)>(0x414B00)(
        this, record.x, record.y, record.variant, slot, record.kind);

    int32_t cellCount = static_cast<int32_t>(counter180C);
    if (cellCount > 0) {
        uint8_t owner = records[index].kind;
        for (int32_t cellIndex = 0; cellIndex < cellCount; ++cellIndex) {
            const StampCell &stamp = stampCells[cellIndex];
            int32_t cell = (stamp.offsetY + originY) * mapsupport::MapWidth() + originX + stamp.offsetX;
            if (CellInfoGrid()[cell * 4 + 1] != owner) {
                return 0;
            }
        }
    }
    return 1;
}

void CC_THISCALL S4R_ObjectRecordList_SpreadOwnerAndCheck(ObjectRecordList *self) { self->SpreadOwnerAndCheck(); }

int32_t CC_THISCALL S4R_ObjectRecordList_IsOnOwnGround(ObjectRecordList *self, int32_t index) {
    return self->IsOnOwnGround(index);
}

} // namespace objects
} // namespace editor
