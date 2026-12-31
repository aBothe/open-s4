/* VictoryConditionPages.cpp - 0x42B7C0 (with its tail at 0x42BB50), 0x42BF30, 0x42C370, 0x42C600, 0x42CB40 and 0x42D180;
 * see VictoryConditionPages.hpp. */
#include "editing/VictoryConditionPages.hpp"

#include <windows.h>

#include "controls/VictoryAreasControl.hpp"
#include "controls/VictoryBuildingsControl.hpp"
#include "controls/VictoryGoodsControl.hpp"
#include "controls/VictoryTimeControl.hpp"
#include "editing/EditingComboStrings.hpp"
#include "editing/EditingRecordCopy.hpp"
#include "editing/VictoryConditionRecord.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"

namespace editor {
namespace editing {

namespace {

constexpr int32_t kApplyCode = -202; /* PSN_APPLY */

/* the three string ids of one LoadTextBuffers call, in its argument order */
struct StringTriple {
    uint16_t first;
    uint16_t second;
    uint16_t third;
};

const StringTriple kBuildingTypeNames[] = {
    {247, 249, 248}, {267, 258, 257}, {525, 253, 251}, {252, 256, 255}, {261, 526, 265}, {264, 263, 268},
    {269, 270, 243}, {266, 527, 244}, {274, 392, 280}, {528, 392, 392}, {277, 458, 279}, {276, 250, 530},
    {531, 484, 485}, {238, 239, 240}, {286, 285, 245}, {234, 235, 236}, {532, 533, 534}, {850, 826, 825},
};
const StringTriple kGoodsNames[] = {
    {209, 259, 283}, {312, 306, 331}, {321, 316, 324}, {301, 308, 327}, {334, 303, 305},
    {325, 342, 311}, {490, 302, 304}, {323, 491, 329}, {313, 328, 318}, {314, 319, 483},
    {310, 322, 307}, {315, 535, 74},  {326, 829, 830}, {831, 832, 833},
};

template <int32_t count>
void FillCombo(void *dialog, int32_t controlId, const StringTriple (&names)[count]) {
    HWND combo = GetDlgItem(static_cast<HWND>(dialog), controlId);
    for (int32_t i = 0; i < count; ++i) {
        mainwindow::LoadTextBuffers(names[i].first, names[i].second, names[i].third);
        SendMessageA(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(mainwindow::MessageTextBuffer()));
        SendMessageA(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(mainwindow::MessageCaptionBuffer()));
        SendMessageA(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(mainwindow::ThirdTextBuffer()));
    }
}

/* the WM_NOTIFY of every page */
void ApplyOnNotify(uint32_t lParam) {
    if (reinterpret_cast<const NMHDR *>(static_cast<uintptr_t>(lParam))->code != static_cast<UINT>(kApplyCode))
        return;
    S4R_CopyRecordMapEightToFf(reinterpret_cast<const uint8_t *>(&WorkingVictoryConditions()),
                               reinterpret_cast<uint8_t *>(&AppliedVictoryConditions()));
    VictoryConditionsAccepted() = 1;
}

uint8_t IsChecked(HWND dialog, int32_t controlId) { return IsDlgButtonChecked(dialog, controlId) == BST_CHECKED ? 1 : 0; }

uint16_t ReadNumber(HWND dialog, int32_t controlId) {
    return static_cast<uint16_t>(GetDlgItemInt(dialog, controlId, nullptr, FALSE));
}

uint8_t ReadSelection(HWND dialog, int32_t controlId) {
    return static_cast<uint8_t>(SendMessageA(GetDlgItem(dialog, controlId), CB_GETCURSEL, 0, 0));
}

void Select(HWND dialog, int32_t controlId, int32_t index) {
    SendMessageA(GetDlgItem(dialog, controlId), CB_SETCURSEL, static_cast<WPARAM>(index), 0);
}

} // namespace

void CC_CDECL S4R_FillBuildingTypeCombo(void *dialog, int32_t controlId) {
    FillCombo(dialog, controlId, kBuildingTypeNames);
}

void CC_CDECL S4R_FillGoodsCombo(void *dialog, int32_t controlId) { FillCombo(dialog, controlId, kGoodsNames); }

int32_t CC_STDCALL S4R_VictoryBuildingsPage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam) {
    HWND window = static_cast<HWND>(dialog);
    VictoryConditionRecord &record = WorkingVictoryConditions();
    constexpr int32_t count = VictoryConditionRecord::kBuildingCount;
    /* the party and type boxes alternate: 0x51B, 0x51C, 0x51D, ... */
    if (message == WM_NOTIFY) {
        ApplyOnNotify(lParam);
    } else if (message == WM_INITDIALOG) {
        CheckDlgButton(window, VictoryBuildingsControl::BuildingsEnable, record.destroyBuildingsEnabled);
        for (int32_t i = 0; i < count; ++i)
            S4R_FillBuildingTypeCombo(dialog, VictoryBuildingsControl::BuildingType1 + 2 * i);
        for (int32_t i = 0; i < count; ++i)
            Select(window, VictoryBuildingsControl::BuildingType1 + 2 * i, record.buildings[i].buildingType - 1);
        for (int32_t i = 0; i < count; ++i)
            S4R_FillComboFromStringGroups(dialog, VictoryBuildingsControl::Party1 + 2 * i);
        for (int32_t i = 0; i < count; ++i)
            Select(window, VictoryBuildingsControl::Party1 + 2 * i, record.buildings[i].party);
    } else if (message == WM_COMMAND) {
        int32_t id = static_cast<int32_t>(wParam & 0xFFFF);
        if (id == VictoryBuildingsControl::BuildingsEnable) {
            record.destroyBuildingsEnabled = IsChecked(window, id);
        } else if (id >= VictoryBuildingsControl::Party1 && id <= VictoryBuildingsControl::BuildingType10) {
            int32_t offset = id - VictoryBuildingsControl::Party1;
            VictoryConditionRecord::Building &building = record.buildings[offset / 2];
            if (offset % 2 == 0)
                building.party = static_cast<int8_t>(ReadSelection(window, id));
            else
                building.buildingType = static_cast<int8_t>(ReadSelection(window, id) + 1);
        }
    }
    return 0;
}

int32_t CC_STDCALL S4R_VictoryAreasPage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam) {
    HWND window = static_cast<HWND>(dialog);
    VictoryConditionRecord &record = WorkingVictoryConditions();
    constexpr int32_t count = VictoryConditionRecord::kAreaCount;
    /* each area has three controls in a row from 0x518: enable, x, y */
    constexpr int32_t stride = VictoryAreasControl::Area2Enable - VictoryAreasControl::Area1Enable;
    if (message == WM_NOTIFY) {
        ApplyOnNotify(lParam);
    } else if (message == WM_INITDIALOG) {
        CheckDlgButton(window, VictoryAreasControl::AreasEnable, record.areasEnabled);
        for (int32_t i = 0; i < count; ++i)
            CheckDlgButton(window, VictoryAreasControl::Area1Enable + stride * i, record.areas[i].enabled);
        for (int32_t i = 0; i < count; ++i) {
            SetDlgItemInt(window, VictoryAreasControl::Area1X + stride * i, record.areas[i].x, FALSE);
            SetDlgItemInt(window, VictoryAreasControl::Area1Y + stride * i, record.areas[i].y, FALSE);
        }
    } else if (message == WM_COMMAND) {
        int32_t id = static_cast<int32_t>(wParam & 0xFFFF);
        if (id == VictoryAreasControl::AreasEnable) {
            record.areasEnabled = IsChecked(window, id);
        } else if (id >= VictoryAreasControl::Area1Enable && id <= VictoryAreasControl::Area5Y) {
            int32_t offset = id - VictoryAreasControl::Area1Enable;
            VictoryConditionRecord::Area &area = record.areas[offset / stride];
            if (offset % stride == 0)
                area.enabled = IsChecked(window, id);
            else if (offset % stride == 1)
                area.x = ReadNumber(window, id);
            else
                area.y = ReadNumber(window, id);
        }
    }
    return 0;
}

int32_t CC_STDCALL S4R_VictoryTimePage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam) {
    HWND window = static_cast<HWND>(dialog);
    VictoryConditionRecord &record = WorkingVictoryConditions();
    constexpr int32_t count = VictoryConditionRecord::kPartyCount;
    if (message == WM_NOTIFY) {
        ApplyOnNotify(lParam);
    } else if (message == WM_INITDIALOG) {
        CheckDlgButton(window, VictoryTimeControl::TimeEnable, record.timeEnabled);
        for (int32_t i = 0; i < count; ++i)
            SetDlgItemInt(window, VictoryTimeControl::MinutesParty1 + i, record.minutes[i], FALSE);
    } else if (message == WM_COMMAND) {
        int32_t id = static_cast<int32_t>(wParam & 0xFFFF);
        if (id == VictoryTimeControl::TimeEnable)
            record.timeEnabled = IsChecked(window, id);
        else if (id >= VictoryTimeControl::MinutesParty1 && id <= VictoryTimeControl::MinutesParty8)
            record.minutes[id - VictoryTimeControl::MinutesParty1] = ReadNumber(window, id);
    }
    return 0;
}

int32_t CC_STDCALL S4R_VictoryGoodsPage(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam) {
    HWND window = static_cast<HWND>(dialog);
    VictoryConditionRecord &record = WorkingVictoryConditions();
    constexpr int32_t count = VictoryConditionRecord::kGoodsCount;
    if (message == WM_NOTIFY) {
        ApplyOnNotify(lParam);
    } else if (message == WM_INITDIALOG) {
        CheckDlgButton(window, VictoryGoodsControl::GoodsEnable, record.goodsEnabled);
        for (int32_t i = 0; i < count; ++i)
            S4R_FillGoodsCombo(dialog, VictoryGoodsControl::Good1 + i);
        for (int32_t i = 0; i < count; ++i)
            Select(window, VictoryGoodsControl::Good1 + i, record.goods[i].good - 1);
        for (int32_t i = 0; i < count; ++i)
            SetDlgItemInt(window, VictoryGoodsControl::Amount1 + i, record.goods[i].amount, FALSE);
    } else if (message == WM_COMMAND) {
        int32_t id = static_cast<int32_t>(wParam & 0xFFFF);
        if (id == VictoryGoodsControl::GoodsEnable)
            record.goodsEnabled = IsChecked(window, id);
        else if (id >= VictoryGoodsControl::Good1 && id <= VictoryGoodsControl::Good3)
            record.goods[id - VictoryGoodsControl::Good1].good = static_cast<int8_t>(ReadSelection(window, id) + 1);
        else if (id >= VictoryGoodsControl::Amount1 && id <= VictoryGoodsControl::Amount3)
            record.goods[id - VictoryGoodsControl::Amount1].amount = ReadNumber(window, id);
    }
    return 0;
}

} // namespace editing
} // namespace editor
