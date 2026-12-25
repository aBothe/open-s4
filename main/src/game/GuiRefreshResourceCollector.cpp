/* game/GuiRefreshResourceCollector.cpp - GUI refresh of dialog 0x12 (0x52AF70; see GuiRefreshResourceCollector.hpp). The bytes read are the
   fields of the block at 0x793F20 that CFarmBuildingRole writes (its names are in CFarmBuildingRole.hpp; the block is the object of
   CResourceCollectorInfo). The helpers 0x5706B0 (image of the statistic), 0x571A90 (text of a type) and 0x572190 (image of a stat index) are
   not rebuilt and are called at their original addresses. The tooltip table at 0x5FAA0C has 20-byte records. */
#include "s4.h"
#include "game/GuiRefreshResourceCollector.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/roles/buildings/CFarmBuildingRole.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "Win32Imports.h"

using game::roles::buildings::CEyeCatcherRole;
using game::roles::buildings::CFarmBuildingRole;

namespace {

/* the dialog and its controls (the ids of the original's calls) */
constexpr int32_t kPanelDialog = 0x12;
constexpr int32_t kImageCtrl = 0x445;      /* the statistic image, SetImages(image, 0) */
constexpr int32_t kTypeTextCtrl = 0x43F;   /* the text of the type */
constexpr int32_t kCount1Ctrl = 0x440;     /* the count 1 as "%u" */
constexpr int32_t kCount0Ctrl = 0x441;     /* the count 0 as "+%u", visible when above 0 */
constexpr int32_t kByteACtrl = 0x446;      /* visibility from the byte 0x793F2A */
constexpr int32_t kSliderCtrl = 0x448;     /* slider, visible unless the byte 0x793F2E is 0xFF */
constexpr int32_t kEnableCtrl = 0x43C;     /* enable from the byte 0x793F2D */
constexpr int32_t kSelectCtrl = 0x43E;     /* selected when the byte 0x793F2C is 0; visible from the byte 0x793F2B */
constexpr int32_t kStatImageCtrl = 0x442;  /* the image and tooltip of the stat index 0x793F34 */
constexpr int32_t kStatTextCtrl = 0x443;   /* the value 0x793F35 as "%u" */

/* 0x660A44 = "+%u" (read-only data): the count 0x793F2F when it is above 0 */
const char *PlusUnsignedFormat() { return reinterpret_cast<const char *>(0x00660A44); }

/* the busy flag of the refresh functions (0xA094EC): 1 while this function runs; the other refresh functions set it the same way */
uint8_t &RefreshBusyFlag() { return GAME_VAR(uint8_t, 0x00A094EC); }

/* 0x5706B0 (cdecl; the caller pops three): the image of the statistic for the race and the type; the third argument is zero */
int32_t StatImage(int32_t race, int32_t type)
{
    return reinterpret_cast<int32_t (CC_CDECL *)(int32_t, int32_t, int32_t)>(0x005706B0u)(race, type, 0);
}

/* 0x571A90 (cdecl; the caller pops two): the text of the type for the race and the type */
const char *TypeText(int32_t race, int32_t type)
{
    return reinterpret_cast<const char *(CC_CDECL *)(int32_t, int32_t)>(0x00571A90u)(race, type);
}

/* 0x572190 (cdecl, one argument: the stat index; ret 0): the image id of the stat index (as CInfoPanel calls it). The original's extra
   zero push is the image2 argument of SetImages, which the port passes itself. */
int32_t StatImageOfIndex(int32_t index)
{
    return reinterpret_cast<int32_t (CC_CDECL *)(int32_t)>(0x00572190u)(index);
}

/* the tooltip table at 0x5FAA0C: the record of the index (signed, 20 bytes each); the two text ids are the dwords at +0 and +4 */
void TooltipOf(int32_t index, int32_t &text, int32_t &text2)
{
    const uintptr_t record = 0x005FAA0Cu + static_cast<uintptr_t>(static_cast<intptr_t>(index) * 20);
    text = GAME_VAR(int32_t, record);
    text2 = GAME_VAR(int32_t, record + 4);
}

} /* namespace */

/* 0x52AF70 (cdecl, no arguments; ret 0): see GuiRefreshResourceCollector.hpp. The GUI object is read once (the original reads it before
   each call; nothing in between changes it). */
void CC_CDECL S4R_RefreshResourceCollectorPanel(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    /* the race and the type are read as signed bytes (movsx in the original) */
    const int32_t race = static_cast<int8_t>(CFarmBuildingRole::StatRace());
    const int32_t type = static_cast<int8_t>(CFarmBuildingRole::StatTypeLow());

    RefreshBusyFlag() = 1;

    gui->SetImages(kPanelDialog, kImageCtrl, StatImage(race, type), 0);
    gui->SetText(kPanelDialog, kTypeTextCtrl, TypeText(race, type));

    char buf[0x34]; /* the frame size of the original (sub esp, 0x34) */

    /* count 1: a signed byte as "%u" (a negative value shows as its unsigned 32-bit form, as the original) */
    const int32_t count1 = static_cast<int8_t>(CFarmBuildingRole::StatCount1());
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(count1));
    gui->SetText(kPanelDialog, kCount1Ctrl, buf);

    /* count 0: "+%u" and visible when above 0, hidden otherwise. The original TESTS the byte 0x794657 (the count 0 of the eye catcher
       statistic, CEyeCatcherRole::StatCount0) but FORMATS the byte 0x793F2F (this panel's count 0). Both are kept as read. */
    if (static_cast<int8_t>(CEyeCatcherRole::StatCount0()) > 0) {
        const int32_t count0 = static_cast<int8_t>(CFarmBuildingRole::StatCount0());
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(count0));
        gui->SetText(kPanelDialog, kCount0Ctrl, buf);
        gui->SetControlVisibility(kPanelDialog, kCount0Ctrl, true);
    } else {
        gui->SetControlVisibility(kPanelDialog, kCount0Ctrl, false);
    }

    /* the byte A (the byte 0x793F2A) gives the visibility of control 0x446 */
    gui->SetControlVisibility(kPanelDialog, kByteACtrl, CFarmBuildingRole::StatByteA() != 0);

    /* the slider: its position is the byte E as a signed value, visible unless the byte is 0xFF */
    const uint8_t sliderByte = CFarmBuildingRole::StatByteE();
    const bool sliderVisible = sliderByte != 0xFF;
    if (sliderVisible)
        gui->SetSliderPosition(kPanelDialog, kSliderCtrl, static_cast<int8_t>(sliderByte));
    gui->SetControlVisibility(kPanelDialog, kSliderCtrl, sliderVisible);

    gui->EnableControl(kPanelDialog, kEnableCtrl, CFarmBuildingRole::StatByteD() != 0);
    gui->SelectControl(kPanelDialog, kSelectCtrl, CFarmBuildingRole::StatWorking() == 0);
    gui->SetControlVisibility(kPanelDialog, kSelectCtrl, CFarmBuildingRole::StatByteB() != 0);

    /* the stat index (the byte 0x793F34, signed): above 0 the value 0x793F35 as "%u", the image of the index, its tooltip, all visible;
       otherwise the two controls are hidden */
    const int32_t statIndex = static_cast<int8_t>(CFarmBuildingRole::StatSlot15());
    if (statIndex > 0) {
        const int32_t value = static_cast<int8_t>(CFarmBuildingRole::StatSlot10());
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(value));
        gui->SetText(kPanelDialog, kStatTextCtrl, buf);

        gui->SetImages(kPanelDialog, kStatImageCtrl, StatImageOfIndex(statIndex), 0);

        int32_t tooltipText = 0;
        int32_t tooltipText2 = 0;
        TooltipOf(statIndex, tooltipText, tooltipText2);
        gui->SetTooltipID(kPanelDialog, kStatImageCtrl, tooltipText, tooltipText2);

        gui->SetControlVisibility(kPanelDialog, kStatTextCtrl, true);
        gui->SetControlVisibility(kPanelDialog, kStatImageCtrl, true);
    } else {
        gui->SetControlVisibility(kPanelDialog, kStatTextCtrl, false);
        gui->SetControlVisibility(kPanelDialog, kStatImageCtrl, false);
    }

    RefreshBusyFlag() = 0;
}
