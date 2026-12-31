/* VictoryConditionSheet.cpp - 0x42AFF0; see VictoryConditionSheet.hpp. COMCTL32 is not on the DLL's link line, so its two
 * functions are called through the editor's import slots. The structures are those of the old comctl32, whose sizes
 * the original passes. */
#include <windows.h>
#include <commctrl.h>
#include "editing/VictoryConditionSheet.hpp"

#include <string.h>

#include "editing/EditingCheckboxDialog.hpp"
#include "editing/EditingEditPairDialog.hpp"
#include "editing/EditingRecordCopy.hpp"
#include "editing/VictoryConditionPages.hpp"
#include "editing/VictoryConditionScript.hpp"

namespace editor {

namespace {

/* 0x461EA4 of the exe: the name of the first page (copied; see the bug note at the start page below) */
constexpr char kStartPageName[] = "IDD_DIALOG_VICTORY_SHEET1";

} // namespace
namespace editing {

namespace {

constexpr int32_t kPageCount = 7;
constexpr uint32_t kTextBytes = 0x2000;
constexpr uint32_t kScriptBytes = 0xFFFE;
constexpr DWORD kUseTitle = 0x8;      /* PSP_USETITLE */
constexpr DWORD kNoApplyButton = 0x80; /* PSH_NOAPPLYNOW */
constexpr uintptr_t kSheetCaption = 0x16D;

using PageProcedure = int32_t(CC_STDCALL *)(void *dialog, uint32_t message, uint32_t wParam, uint32_t lParam);

struct SheetPage {
    DWORD size;
    DWORD flags;
    HINSTANCE instance;
    uintptr_t dialogTemplate;
    HICON icon;
    uintptr_t title;
    PageProcedure procedure;
    LPARAM parameter;
    void *callback;
    UINT *referenceCount;
    const char *headerTitle;
    const char *headerSubtitle;
};
static_assert(sizeof(SheetPage) == 0x30, "SheetPage size");

struct SheetHeader {
    DWORD size;
    DWORD flags;
    HWND owner;
    HINSTANCE instance;
    HICON icon;
    uintptr_t caption;
    UINT pageCount;
    uintptr_t startPage;
    void **pages;
    void *callback;
    HBITMAP watermark;
    HPALETTE palette;
    HBITMAP header;
};
static_assert(sizeof(SheetHeader) == 0x34, "SheetHeader size");

struct PageEntry {
    uintptr_t dialogTemplate;
    uintptr_t title;
    PageProcedure procedure;
};

} // namespace

int32_t CC_CDECL S4R_ShowVictoryConditionSheet(HWND owner, HINSTANCE resources, VictoryConditionRecord *record,
                                               char *firstText, char *secondText, char *thirdText, char *fourthText,
                                               char *script) {
    char *texts[4] = {firstText, secondText, thirdText, fourthText};
    char *const buffers[4] = {&OriginalGlobal<char>(0x49274C), &OriginalGlobal<char>(0x4A47A4),
                              &OriginalGlobal<char>(0x4A67A4), &OriginalGlobal<char>(0x49074C)};
    char *scriptBuffer = &OriginalGlobal<char>(0x49474C);
    for (int32_t i = 0; i < 4; ++i)
        strncpy(buffers[i], texts[i], kTextBytes);
    strncpy(scriptBuffer, script, kScriptBytes);

    VictoryConditionsAccepted() = 0;
    AppliedVictoryConditions() = *record;
    S4R_CopyRecordMapFfToEight(reinterpret_cast<uint8_t *>(&WorkingVictoryConditions()),
                               reinterpret_cast<const uint8_t *>(&AppliedVictoryConditions()));

    const PageEntry entries[kPageCount] = {
        {0xE7, 0x16E, S4R_CheckboxDialogProc},
        {0xEC, 0x16F, S4R_VictoryBuildingsPage},
        {0xE8, 0x170, S4R_VictoryAreasPage},
        {0xEB, 0x171, S4R_VictoryTimePage},
        {0xE9, 0x172, S4R_VictoryGoodsPage},
        {0xEF, 0xE0, S4R_EditPairDialog_NameAndNote},
        {0xF9, 0x205, S4R_EditPairDialog_SecondPair},
    };
    SheetPage pages[kPageCount] = {};
    void *handles[kPageCount];
    for (int32_t i = 0; i < kPageCount; ++i) {
        pages[i].size = sizeof(SheetPage);
        pages[i].flags = kUseTitle;
        pages[i].instance = resources;
        pages[i].dialogTemplate = entries[i].dialogTemplate;
        pages[i].title = entries[i].title;
        pages[i].procedure = entries[i].procedure;
    }
    for (int32_t i = 0; i < kPageCount; ++i)
        handles[i] = CreatePropertySheetPageA(reinterpret_cast<LPCPROPSHEETPAGEA>(&pages[i]));

    SheetHeader header = {};
    header.size = sizeof(SheetHeader);
    header.flags = kNoApplyButton;
    header.owner = owner;
    header.instance = resources;
    header.caption = kSheetCaption;
    header.pageCount = kPageCount;
    /* bug of the original kept: a name ("IDD_DIALOG_VICTORY_SHEET1") where the start page's index belongs */
    header.startPage = reinterpret_cast<uintptr_t>(kStartPageName);
    header.pages = handles;
    PropertySheetA(reinterpret_cast<LPCPROPSHEETHEADERA>(&header));

    *record = AppliedVictoryConditions();
    if (VictoryConditionsAccepted() != 0) {
        S4R_WriteVictoryConditionScript(&AppliedVictoryConditions());
        for (int32_t i = 0; i < 4; ++i)
            strncpy(texts[i], buffers[i], kTextBytes);
        strncpy(script, scriptBuffer, kScriptBytes);
    }
    return VictoryConditionsAccepted();
}

} // namespace editing
} // namespace editor
