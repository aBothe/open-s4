/* GarrisonDialog.cpp - 0x40DB30, see LargeDialogProcs.hpp. */
#include "dialogs/LargeDialogProcs.hpp"

#include <commctrl.h>

#include "WindowMessage.hpp"
#include "controls/GarrisonControl.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "objects/ObjectFootprint.hpp"
#include "objects/ObjectRecordList.hpp"
#include "world/WorldMapGlobals.hpp"

namespace editor::dialogs {

namespace {

constexpr int32_t kSpins[9] = {
    GarrisonControl::Spin1, GarrisonControl::Spin2, GarrisonControl::Spin3, GarrisonControl::Spin4, GarrisonControl::Spin5,
    GarrisonControl::Spin6, GarrisonControl::Spin7, GarrisonControl::Spin8, GarrisonControl::Spin9,
};

constexpr int32_t kCounts[9] = {
    GarrisonControl::Count1, GarrisonControl::Count2, GarrisonControl::Count3, GarrisonControl::Count4, GarrisonControl::Count5,
    GarrisonControl::Count6, GarrisonControl::Count7, GarrisonControl::Count8, GarrisonControl::Count9,
};

/* the fewest soldiers, and the most for each of the building variants 46, 47 and 48 */
constexpr objects::ObjectFootprint kMinimumGarrison = {{1, 0, 0, 0, 0, 0, 0, 0, 0}};
constexpr objects::ObjectFootprint kMaximumOfVariant46 = {{1, 2, 0, 0, 0, 0, 0, 0, 0}};
constexpr objects::ObjectFootprint kMaximumOfVariant47 = {{0, 0, 0, 3, 3, 0, 0, 0, 0}};
constexpr objects::ObjectFootprint kMaximumOfVariant48 = {{0, 0, 0, 0, 0, 0, 4, 5, 0}};

int32_t BuildingVariant()
{
    return world::BuildingList()->records[mainwindow::GarrisonBuildingIndex()].variant;
}

void SetSpinPositions(HWND dialog)
{
    for (int index = 0; index < 9; ++index)
        SendMessageA(GetDlgItem(dialog, kSpins[index]), UDM_SETPOS, 0,
                     static_cast<LPARAM>(mainwindow::EditedGarrison().values[index] & 0xFFFF));
}

void ShowCounts(HWND dialog)
{
    for (int index = 0; index < 9; ++index)
        SetDlgItemInt(dialog, kCounts[index], static_cast<UINT>(mainwindow::EditedGarrison().values[index]), FALSE);
}

void Initialize(HWND dialog, int32_t buildingIndex)
{
    mainwindow::GarrisonBuildingIndex() = buildingIndex;
    world::BuildingList()->ReadFootprint(&mainwindow::EditedGarrison(), buildingIndex);
    for (int index = 0; index < 9; ++index)
        SendMessageA(GetDlgItem(dialog, kSpins[index]), UDM_SETBUDDY,
                     reinterpret_cast<WPARAM>(GetDlgItem(dialog, kCounts[index])), 0);
    for (int index = 0; index < 9; ++index)
        SendMessageA(GetDlgItem(dialog, kSpins[index]), UDM_SETRANGE, 0, MAKELPARAM(8, 0));
    SetSpinPositions(dialog);
    ShowCounts(dialog);
}

/* a click on one of the up-down controls: the change is refused when the garrison would not fit the building */
void SpinClicked(HWND dialog, NMUPDOWN &notification)
{
    mainwindow::TrialGarrison() = mainwindow::EditedGarrison();
    if (notification.hdr.code == static_cast<UINT>(UDN_DELTAPOS)) {
        for (int index = 0; index < 9; ++index) {
            if (notification.hdr.idFrom != static_cast<UINT_PTR>(kSpins[index]))
                continue;
            const int32_t value = notification.iPos + notification.iDelta;
            mainwindow::TrialGarrison().values[index] = value;
            if (objects::ObjectFootprint::FitsKind(&mainwindow::TrialGarrison(), BuildingVariant()) && value >= 0) {
                mainwindow::EditedGarrison() = mainwindow::TrialGarrison();
                SetDlgItemInt(dialog, kCounts[index], static_cast<UINT>(value), FALSE);
            } else {
                notification.iDelta = 0;
                mainwindow::TrialGarrison() = mainwindow::EditedGarrison();
            }
        }
    }
    const int32_t *values = mainwindow::EditedGarrison().values;
    const int32_t soldiers = values[0] + values[1] + values[3] + values[4] + values[6] + values[7];
    EnableWindow(GetDlgItem(dialog, IDOK), soldiers > 0);
}

/* "Min. Besetzen" and "Max. Besetzen" */
void Fill(HWND dialog, int32_t controlId)
{
    if (controlId == GarrisonControl::MinimumGarrison) {
        mainwindow::EditedGarrison() = kMinimumGarrison;
    } else {
        switch (BuildingVariant()) {
        case 46:
            mainwindow::EditedGarrison() = kMaximumOfVariant46;
            break;
        case 47:
            mainwindow::EditedGarrison() = kMaximumOfVariant47;
            break;
        case 48:
            mainwindow::EditedGarrison() = kMaximumOfVariant48;
            break;
        default:
            break;
        }
    }
    SetSpinPositions(dialog);
    ShowCounts(dialog);
    const int32_t *values = mainwindow::EditedGarrison().values;
    EnableWindow(GetDlgItem(dialog, IDOK), values[0] + values[3] + values[6] > 0);
}

} // namespace

INT_PTR WINAPI GarrisonDialogProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message) {
    case WM_CLOSE:
        EndDialog(dialog, 1);
        return 1;
    case WindowMessage::Notify:
        SpinClicked(dialog, *reinterpret_cast<NMUPDOWN *>(lParam));
        return 1;
    case WindowMessage::InitDialog:
        Initialize(dialog, static_cast<int32_t>(lParam));
        return 1;
    case WindowMessage::Command: {
        const int32_t controlId = LOWORD(wParam);
        if (controlId == IDOK) {
            world::BuildingList()->WriteFootprint(&mainwindow::EditedGarrison(), mainwindow::GarrisonBuildingIndex());
            EndDialog(dialog, 1);
        } else if (controlId == IDCANCEL) {
            EndDialog(dialog, 1); /* 1 as for OK, as the original does */
        } else if (controlId == GarrisonControl::MinimumGarrison || controlId == GarrisonControl::MaximumGarrison) {
            Fill(dialog, controlId);
        }
        return 1;
    }
    default:
        return 0;
    }
}

} // namespace editor::dialogs
