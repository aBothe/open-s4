/* game/GuiRefreshDialog38.cpp - GUI refresh function of dialog 0x38 (see GuiRefreshDialog38.hpp).
   The original is a loop over eight 16-byte records at 0x7941B0. Both values of a record are formatted with "%u" first; then a switch
   on the kind (cases 0..7, unsigned compare, anything else does nothing) sets value1 on control 0x3AC + kind and value2 on control
   0x3B4 + kind. The listing confirms each case: value1 is set before value2 in every case. */
#include "game/info/CMagicSpellSideBarInfo.hpp"
#include "s4.h"
#include "game/GuiRefreshDialog38.hpp"
#include "game/GuiStrings.hpp"
#include "engine/IGuiEngine.hpp"
#include "engine/WinApi.hpp"

namespace {

/* the dialog of the texts */
const uint32_t kDialog38 = 0x38;

/* the first control of value1 (kind 0) and of value2 (kind 0); each kind adds its number */
const uint32_t kValue1Ctrl = 0x3AC;
const uint32_t kValue2Ctrl = 0x3B4;

/* the eight records of 16 bytes at 0x7941B0: kind, value1, one unused dword, value2 (the loop of 0x552310 ends at 0x794220) */
const uint32_t kRecordBase = (reinterpret_cast<uintptr_t>(&::game::info::CMagicSpellSideBarInfo::s_instance) + 0x8u);
const uint32_t kRecordStride = 0x10;
const uint32_t kRecordCount = 8;
const uint32_t kKindOffset = 0x0;
const uint32_t kValue1Offset = 0x4;
const uint32_t kValue2Offset = 0xC;

/* the switch has eight cases (kinds 0..7); the buffers are as large as the original's frame slots */
const uint32_t kKindCount = 8;
const size_t kTextSize = 0x34;

/* the dword at an address of the record table (the records of 0x7941B0 and up) */
int32_t Int32At(uint32_t address)
{
    return GAME_VAR(int32_t, address);
}

} /* namespace */

/* 0x552310 (cdecl, no arguments; plain ret): dialog 0x38 texts (see GuiRefreshDialog38.hpp). */
void CC_CDECL S4R_RefreshDialog38Texts(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    if (gui == nullptr)
        return;
    for (uint32_t i = 0; i < kRecordCount; ++i) {
        const uint32_t record = kRecordBase + i * kRecordStride;
        const uint32_t kind = static_cast<uint32_t>(Int32At(record + kKindOffset));
        char value1Text[kTextSize];
        char value2Text[kTextSize];
        engine::winapi::user32::wsprintfA(value1Text, game::GuiStrings::PercentU(), Int32At(record + kValue1Offset));
        engine::winapi::user32::wsprintfA(value2Text, game::GuiStrings::PercentU(), Int32At(record + kValue2Offset));
        if (kind >= kKindCount)
            continue;
        gui->SetText(static_cast<int32_t>(kDialog38), static_cast<int32_t>(kValue1Ctrl + kind), value1Text);
        gui->SetText(static_cast<int32_t>(kDialog38), static_cast<int32_t>(kValue2Ctrl + kind), value2Text);
    }
}
