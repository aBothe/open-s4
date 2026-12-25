/* game/GuiRefreshBuildings.cpp - GUI refresh of the eye catcher statistic (0x5281C0, dialog 0xF). The statistics block at 0x794648 is
   written by CEyeCatcherRole::Slot22 (0x42FB40); the bytes read here are the names of CEyeCatcherRole.hpp. The two helpers 0x5706B0
   (image of the statistic, a switch over 82 types) and 0x571A90 (text of the type, from the text manager) are not rebuilt yet and are
   called at their original addresses. */
#include "s4.h"
#include "game/GuiRefreshBuildings.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/roles/buildings/CEyeCatcherRole.hpp"
#include "Win32Imports.h"

using game::roles::buildings::CEyeCatcherRole;

namespace {

/* the dialog of the statistic and its controls (dialog 0xF; the controls are the ids of the original's calls) */
constexpr int32_t kStatDialog = 0x0F;
constexpr int32_t kStatImageCtrl = 0x1D6;
constexpr int32_t kStatTypeTextCtrl = 0x1D3;
constexpr int32_t kStatCount1Ctrl = 0x1D4;
constexpr int32_t kStatCount0Ctrl = 0x1D5;
constexpr int32_t kStatFlagCtrl = 0x1D7;
constexpr int32_t kStatFreeCtrl = 0x1D8;

/* the types (the low byte of the building's type word) whose free count is shown on kStatFreeCtrl */
constexpr uint8_t kFreeCountTypeA = 0x28;
constexpr uint8_t kFreeCountTypeB = 0x29;
constexpr uint8_t kFreeCountTypeC = 0x2A;

/* 0x660A44 = "+%u" (read-only data): the count 0x794657 when it is above 0 */
const char *PlusUnsignedFormat() { return reinterpret_cast<const char *>(0x00660A44); }

/* 0x5706B0 (cdecl; the caller pops three): the image of the statistic for the race and the type (the switch over the type with the
   race as first argument). The original pushes a fourth zero that stays on the stack and is the image2 argument of SetImages: zero. */
int32_t StatImage(int32_t race, int32_t type)
{
    return reinterpret_cast<int32_t(CC_CDECL *)(int32_t, int32_t, int32_t)>(0x005706B0u)(race, type, 0);
}

/* 0x571A90 (cdecl; the caller pops two): the text of the type, or the empty text when the text manager does not exist. The type is
   the second argument; the race is passed as the original does. */
const char *StatTypeText(int32_t race, int32_t type)
{
    return reinterpret_cast<const char *(CC_CDECL *)(int32_t, int32_t)>(0x00571A90u)(race, type);
}

} /* namespace */

/* 0x5281C0 (cdecl, no arguments; ret 0): see GuiRefreshBuildings.hpp. The GUI object is read once (the original reads it before each
   call; nothing in between changes it). */
void CC_CDECL S4R_RefreshEyeCatcherStats(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;

    /* the race and the type are read as signed bytes (movsx in the original) */
    const int32_t race = static_cast<int8_t>(CEyeCatcherRole::StatRace());
    const int32_t type = static_cast<int8_t>(CEyeCatcherRole::StatTypeLow());

    gui->SetImages(kStatDialog, kStatImageCtrl, StatImage(race, type), 0);
    gui->SetText(kStatDialog, kStatTypeTextCtrl, StatTypeText(race, type));

    char buf[0x100];

    /* count 1: a signed byte shown as "%u" (a negative value shows as its unsigned 32-bit form, as the original) */
    const int32_t count1 = static_cast<int8_t>(CEyeCatcherRole::StatCount1());
    winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(count1));
    gui->SetText(kStatDialog, kStatCount1Ctrl, buf);

    /* count 0: "+%u" and visible above 0; otherwise only hidden (no text change) */
    const int32_t count0 = static_cast<int8_t>(CEyeCatcherRole::StatCount0());
    if (count0 > 0) {
        winapi::user32::wsprintfA(buf, PlusUnsignedFormat(), static_cast<uint32_t>(count0));
        gui->SetText(kStatDialog, kStatCount0Ctrl, buf);
        gui->SetControlVisibility(kStatDialog, kStatCount0Ctrl, true);
    } else {
        gui->SetControlVisibility(kStatDialog, kStatCount0Ctrl, false);
    }

    /* the flag byte (cleared by the writer) gives the visibility of the flag control */
    gui->SetControlVisibility(kStatDialog, kStatFlagCtrl, CEyeCatcherRole::StatByteA() != 0);

    /* the free count, only for the three types 0x28, 0x29 and 0x2A */
    const uint8_t typeByte = CEyeCatcherRole::StatTypeLow();
    if (typeByte == kFreeCountTypeA || typeByte == kFreeCountTypeB || typeByte == kFreeCountTypeC) {
        winapi::user32::wsprintfA(buf, game::GuiStrings::PercentU(), static_cast<uint32_t>(CEyeCatcherRole::StatFreeCount()));
        gui->SetText(kStatDialog, kStatFreeCtrl, buf);
    }
}
