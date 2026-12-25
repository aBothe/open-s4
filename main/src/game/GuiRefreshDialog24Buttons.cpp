/* game/GuiRefreshDialog24Buttons.cpp - 0x564DD0 (see GuiRefreshDialog24Buttons.hpp). A free function: the owner of dialog 0x24 is a guess.
   The fields of the game state that the panel reads are not named in CStateGame.hpp yet; they are read here by their offsets (accessor
   names below), as the original reads them. The enable arguments are passed as bool (the original passes the byte; the flags are 0 or 1). */
#include "s4.h"
#include "game/GuiRefreshDialog24Buttons.hpp"
#include "game/states/CStateGame.hpp"
#include "engine/IGuiEngine.hpp"

namespace {

/* the dialog of the buttons */
constexpr int32_t kDialog = 0x24;

/* the busy flag of the refresh (0xA30CA0) */
uint8_t &BusyFlag() { return GAME_VAR(uint8_t, 0x00A30CA0); }

/* the game state (0xA32A04) and its fields (offsets as the original reads them; unnamed in CStateGame.hpp) */
uint8_t GameByte(uintptr_t offset) { return *reinterpret_cast<const uint8_t *>(reinterpret_cast<const char *>(game::states::game::CStateGame::Current()) + offset); }
int32_t GameDword(uintptr_t offset) { return *reinterpret_cast<const int32_t *>(reinterpret_cast<const char *>(game::states::game::CStateGame::Current()) + offset); }

constexpr uintptr_t kFieldF4 = 0xF4;
constexpr uintptr_t kFieldF5 = 0xF5;
constexpr uintptr_t kFieldF0 = 0xF0;
constexpr uintptr_t kFieldFC = 0xFC;
constexpr uintptr_t kFieldFD = 0xFD;
constexpr uintptr_t kFieldF8 = 0xF8;
constexpr uintptr_t kFieldE8 = 0xE8;
constexpr uintptr_t kFieldEC = 0xEC;
constexpr uintptr_t kField100 = 0x100;
constexpr uintptr_t kField104 = 0x104;
constexpr uintptr_t kField105 = 0x105;
constexpr uintptr_t kField108 = 0x108;
constexpr uintptr_t kField10C = 0x10C;
constexpr uintptr_t kField10D = 0x10D;

void Enable(int32_t ctrl, bool enable)
{
    engine::IGuiEngine::Current()->EnableControl(kDialog, ctrl, enable);
}

void Select(int32_t ctrl)
{
    engine::IGuiEngine::Current()->SelectControl(kDialog, ctrl, true);
}

void ResetRadio(int32_t ctrl)
{
    engine::IGuiEngine::Current()->ResetRadioGroup(kDialog, ctrl);
}

} /* namespace */

/* 0x564DD0 (cdecl, no arguments; ret 0): see GuiRefreshDialog24Buttons.hpp. The GUI engine is read at each call (as the original does). */
void CC_CDECL S4R_RefreshDialog24Buttons(void)
{
    if (engine::IGuiEngine::Current() == nullptr)
        return;

    BusyFlag() = 1;

    Enable(0x490, GameByte(kFieldF5) != 0);
    Enable(0x491, GameByte(kFieldF4) != 0);
    Enable(0x494, GameByte(kFieldFD) != 0);
    Enable(0x495, GameByte(kFieldFC) != 0);
    Enable(0x492, GameByte(kField105) != 0);
    Enable(0x493, GameByte(kField104) != 0);
    Enable(0x496, (GameByte(kField10D) & GameByte(kField10C)) != 0);
    Enable(0x485, GameByte(kFieldF5) != 0);
    Enable(0x484, GameByte(kFieldF4) != 0);
    Enable(0x48B, GameByte(kFieldFD) != 0);
    Enable(0x48A, GameByte(kFieldFC) != 0);
    Enable(0x488, GameByte(kField105) != 0);
    Enable(0x487, GameByte(kField104) != 0);

    if (GameDword(kFieldEC) < 3) {
        Enable(0x483, false);
        Enable(0x48F, false);
    }
    if (GameDword(kFieldEC) < 2) {
        Enable(0x482, false);
        Enable(0x48E, false);
    }
    if (GameDword(kFieldEC) < 1) {
        Enable(0x481, false);
        Enable(0x48D, false);
    }

    ResetRadio(0x48E);
    switch (GameDword(kFieldE8)) {
    case 2: Select(0x48E); break;
    case 3: Select(0x48F); break;
    default: Select(0x48D); break;
    }

    /* from here the original calls SelectControl (its register holds 0x5C12B8 after the switch), not EnableControl */
    ResetRadio(0x494);
    Select(GameDword(kFieldF8) != 0 ? 0x495 : 0x494);
    engine::IGuiEngine::Current()->SelectControl(kDialog, 0x496, GameDword(kField108) != 0);
    ResetRadio(0x490);
    Select(GameDword(kFieldF0) != 0 ? 0x491 : 0x490);
    ResetRadio(0x492);
    Select(GameDword(kField100) != 0 ? 0x493 : 0x492);

    BusyFlag() = 0;
}
