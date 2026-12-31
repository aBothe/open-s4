/* CursorCheck.cpp - 0x417DF0 with 0x417F00, and 0x4106A0. */
#include "objects/CursorCheck.hpp"

#include <stdlib.h>

#include "Original.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "mapsupport/MapSupportGlobals.hpp"
#include "mainwindow/ObjectRecordTable.hpp"
#include "mapsupport/RandomMapSetup.hpp"
#include "objects/ObjectEntryLog.hpp"
#include "objects/ObjectGlobals.hpp"
#include "objects/ObjectRecordList.hpp"
#include "settings/EditorSettings.hpp"
#include "views/CursorPreview.hpp"
#include "tools/MapObjectCells.hpp"
#include "tools/ToolEntryList6.hpp"
#include "tools/ToolEntryList8.hpp"
#include "world/WorldRecords.hpp"

namespace editor {
namespace objects {

namespace {

/* the tables at 0x4455A8 and 0x445B08 of the exe, which hold the same values; indexed by 0x46C8B4 (guess: the brush
 * size step) */
constexpr int32_t kBrushSizes[12] = {6, 10, 14, 18, 24, 30, 38, 48, 1, 1, 1, 8};

/* 0x46CE54: the editor settings object; may be null */
inline settings::EditorSettings *Settings() { return OriginalGlobal<settings::EditorSettings *>(0x46CE54); }

inline ObjectRecordList *Records() { return OriginalGlobal<ObjectRecordList *>(0x48DB00); }

/* 0x46C8D4: the chosen player */
inline int32_t ChosenPlayer() { return OriginalGlobal<int32_t>(0x46C8D4); }

/* 0x4571A4: a started flag, 1 in the exe until CursorCheck::Show clears it (guess: the first call only) */
inline int32_t &ShowStartedFlag() { static int32_t flag = 1; return flag; }
/* 0x4571A8: the result of the last cell check of CursorCheck::Show (guess; 1 in the exe) */
inline int32_t &AllowedFlag() { static int32_t flag = 1; return flag; }
/* the record of the selected tool: 0x44F0C0 + 56 * index (the index is not checked, as in the original) */
inline mainwindow::ObjectRecordTableEntry &SelectedRecord(int32_t selected) {
    return mainwindow::ObjectRecordTable::At(static_cast<uint32_t>(selected));
}

/* 0x420420 (cdecl: kind, index; -1 is the current record) */
inline int32_t RecordValue(int32_t kind) { return world::S4R_RecordValueOfKind(kind, -1); }

/* the variants that command 1 tries one after another when the chosen one does not fit (mines; guess) */
inline int32_t NextVariant(int32_t variant, bool firstGroup) {
    if (firstGroup) {
        switch (variant) {
        case 0x34:
        case 0x35:
        case 0x36:
        case 0x37:
        case 0x38:
            return variant + 1;
        case 0x39:
            return 0x4E;
        case 0x4E:
            return 0x4F;
        case 0x4F:
            return 0x34;
        default:
            return variant;
        }
    }
    switch (variant) {
    case 0x3A:
    case 0x3B:
    case 0x3C:
    case 0x3D:
    case 0x3E:
    case 0x4C:
        return variant + 1;
    case 0x3F:
        return 0x4C;
    case 0x4D:
        return 0x3A;
    default:
        return variant;
    }
}

} // namespace

void CursorCheck::SetCursorState(bool allowed) {
    if (allowed) {
        Settings()->EndFilledCopy();
    } else {
        Settings()->BeginFilledCopy();
    }
}

int32_t CursorCheck::ShowBuilding(int32_t x, int32_t y) {
    int32_t slot = static_cast<int32_t>(mapsupport::RandomMapSetup::Instance().SlotFirstValue(ChosenPlayer()));
    if (slot == 0xFF) {
        if (Settings() != nullptr) {
            Settings()->BeginFilledCopy();
        }
        return 0;
    }
    ShowStartedFlag() = 0;
    int32_t variant = RecordValue(1);

    if (!((variant >= 0x34 && variant <= 0x3F) || (variant >= 0x4C && variant <= 0x4F))) {
        int32_t owner = ChosenPlayer();
        variant = RecordValue(1);
        bool fits = Records()->SetPendingBuilding(x, y, variant, slot, owner);
        if (Settings() != nullptr) {
            SetCursorState(fits);
        }
        return 1;
    }

    bool firstGroup = (variant >= 0x34 && variant <= 0x39) || variant == 0x4E || variant == 0x4F;
    int32_t tries = 8;
    bool fits = Records()->SetPendingBuilding(x, y, variant, slot, ChosenPlayer());
    while (!fits) {
        int32_t left = tries--;
        if (left < 0) {
            break;
        }
        variant = NextVariant(variant, firstGroup);
        /* the value word of the current record (stride 56) takes the variant */
        int32_t selected = OriginalGlobal<int16_t>(0x46CB2C);
        SelectedRecord(selected).variant = static_cast<uint16_t>(variant);
        fits = Records()->SetPendingBuilding(x, y, variant, slot, ChosenPlayer());
    }

    if (Settings() == nullptr) {
        return 1;
    }
    if (static_cast<uint8_t>(fits) != OriginalGlobal<uint8_t>(0x48DB30)) {
        int32_t selected = OriginalGlobal<int16_t>(0x46CB2C);
        OriginalGlobal<uint8_t>(0x48DB30) = fits;
        /* 0x428EC0: the same object, seen with the fields of the cursor picture */
        reinterpret_cast<views::CursorPreview *>(Settings())->Draw(
            OriginalGlobal<void *>(0x46CDAC), OriginalGlobal<uint8_t>(0x46CB2F),
            SelectedRecord(selected).variant, SelectedRecord(selected).allowedSlotTypes,
            SelectedRecord(selected).category, slot,
            kBrushSizes[OriginalGlobal<int32_t>(0x46C8B4)], 0);
    }
    SetCursorState(fits);
    return 1;
}

int32_t CC_CDECL CursorCheck::Show(int32_t x, int32_t y, int32_t command) {
    OriginalGlobal<ObjectEntryLog *>(0x48DB0C)->MarkBufferedAtNextIndex();
    if (command == 1) {
        return ShowBuilding(x, y);
    }
    int32_t &started = ShowStartedFlag();
    if (started == 0) {
        started = 1;
        Records()->ClearCounter180C();
        return 1;
    }

    int32_t &allowed = AllowedFlag();
    int32_t width = mapsupport::MapWidth();
    if (x < 0 || x >= width || y < 0 || y >= width) {
        allowed = 0;
    } else if (command >= 1000) {
        int32_t owner = ChosenPlayer();
        int32_t value = RecordValue(command);
        allowed = OriginalGlobal<tools::ToolEntryList6 *>(0x48DAF8)->Add(x, y, value, owner, 1);
    } else if (command >= 501) {
        int32_t value = RecordValue(command);
        allowed = OriginalGlobal<tools::MapObjectCells *>(0x48DAF4)->AddObject(x, y, value, 1);
    } else if (command >= 400) {
        int32_t value = RecordValue(command);
        allowed = OriginalGlobal<tools::ToolEntryList8 *>(0x48DAFC)->Add(x, y, value, 8, 0, 1);
    } else if (command >= 300) {
        int8_t ground = static_cast<int8_t>(GroundGrid()[(y * width + x) * 4 + 1]);
        bool fits = (ground >= 0 && ground <= 7 && command == 300) ||
                    (ground == 0x20 && command < 310 && command > 300);
        allowed = fits ? 1 : 0;
    }

    if (Settings() != nullptr) {
        SetCursorState(allowed != 0);
    }
    return 0;
}

/* 0x4106A0. The exception frame of the original, which frees the block if the constructor throws, is left out. */
void CC_CDECL CursorCheck::RecreatePicture(void *window) {
    HWND handle = static_cast<HWND>(window);
    settings::EditorSettings *&settingsObject = OriginalGlobal<settings::EditorSettings *>(0x46CE54);
    if (settingsObject != nullptr) {
        settingsObject->HideGuiSurface();
        application::InvalidateClientArea(handle);
        settings::EditorSettings *previous = settingsObject;
        if (previous != nullptr) {
            previous->ReleaseOwnedObject();
            /* operator delete of the editor's runtime (cdecl) */
            free(previous);
        }
        settingsObject = nullptr;
    }

    int32_t slot = static_cast<int32_t>(mapsupport::RandomMapSetup::Instance().SlotFirstValue(ChosenPlayer()));
    if (slot == 0xFF) {
        slot = 0;
    }
    /* operator new of the editor's runtime (cdecl): 0x80058 bytes */
    auto *picture = static_cast<views::CursorPreview *>(malloc(0x80058));
    if (picture != nullptr) {
        int32_t selected = OriginalGlobal<int16_t>(0x46CB2C);
        picture = picture->Construct(
            window, OriginalGlobal<uint8_t>(0x46CB2F), SelectedRecord(selected).variant,
            SelectedRecord(selected).allowedSlotTypes, SelectedRecord(selected).category, slot,
            kBrushSizes[OriginalGlobal<int32_t>(0x46C8B4)]);
    }
    settingsObject = reinterpret_cast<settings::EditorSettings *>(picture);
    if (settingsObject != nullptr) {
        settingsObject->FitGuiSurfaceToOutput(OriginalGlobal<int32_t>(0x46CD98), OriginalGlobal<int32_t>(0x46CD9C),
                                              false);
        settingsObject->HideGuiSurface();
    }
    application::InvalidateClientArea(handle);
}

} // namespace objects
} // namespace editor
