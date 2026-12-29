/* game/GuiRefreshDialog36Flags.cpp - GUI refresh of dialog 0x36 (see GuiRefreshDialog36Flags.hpp). Free functions: the owner is not known. The
   names are guesses from the reads: the rows are the 16-byte records of 0xA17E78 (key, ctrlA, ctrlB, value; the same rows as
   S4R_RefreshDialog36Rows in GuiRefreshDialogs.cpp). The flag bytes at 0xA17E58 + 8k and the busy flag 0xA18128 are not named. */
#include "game/info/CPortGoodsTradeBarInfo.hpp"
#include "s4.h"
#include "game/GuiRefreshDialog36Flags.hpp"
#include "game/CPlayerManager.hpp"
#include "game/info/CPlayerInfo.hpp"
#include "engine/IGuiEngine.hpp"

namespace {

/* the dialog of the controls */
const int kDialog36 = 0x36;

/* the busy flag (0xA18128): 1 while this refresh runs; its meaning is not known */

/* the current key of dialog 0x36 (0xA18130) */

/* the rows: 43 records of 16 bytes from 0xA17E78 (row r at 0xA17E78 + 16r). The fields are the key (+0), ctrlA (+4), ctrlB (+8, -1 when the row
   has no second control) and the value (+0xC: the rule byte, sign-extended, written by this refresh). */
const uintptr_t kRowBase = 0x00A17E78u;
int32_t RowKey(int32_t r) { return GAME_VAR(int32_t, kRowBase + 16u * static_cast<uint32_t>(r)); }
int32_t RowCtrlA(int32_t r) { return GAME_VAR(int32_t, kRowBase + 16u * static_cast<uint32_t>(r) + 4u); }
int32_t &RowValue(int32_t r) { return GAME_VAR(int32_t, kRowBase + 16u * static_cast<uint32_t>(r) + 12u); }

/* the rule bytes of the rows (0x794B29 + r, read as signed bytes: a row is active when the rule is above 0) */
int8_t RowRule(int32_t r) { return static_cast<int8_t>(GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortGoodsTradeBarInfo::s_instance) + 0x11u) + static_cast<uint32_t>(r))); }

/* the flag bytes of the keys: one byte per key at 0xA17E58 + 8k (cleared by an active row of the key k; 1 at the start) */
uint8_t &KeyFlag(int32_t key) { return GAME_VAR(uint8_t, 0x00A17E58u + 8u * static_cast<uint32_t>(key)); }

/* the nine player entries: the control of entry k (dwords at 0x6615C0 + 4k, read-only data) */
int32_t PlayerControl(int32_t k) { return GAME_VAR(int32_t, 0x006615C0u + 4u * static_cast<uint32_t>(k)); }

/* the colour of player k + 1 (CPlayerInfo::colour at +0x14 of the record 0x7D19B0 + 0x30 * (k + 1); the address is 0x7D19F4 + 0x30k). It is the
   index of the pair table below. */
int32_t PlayerColour(int32_t k) { return static_cast<int32_t>(game::CPlayerManager::Info(k + 1).colour); }

/* the pairs of 8 bytes at 0x6615E0 (image2 at +0, image at +4) */
int32_t PairImage2(int32_t index) { return GAME_VAR(int32_t, 0x006615E0u + 8u * static_cast<uint32_t>(index)); }
int32_t PairImage(int32_t index) { return GAME_VAR(int32_t, 0x006615E4u + 8u * static_cast<uint32_t>(index)); }

/* the rule byte of player entry k (0x794B21 + k) */
uint8_t PlayerRule(int32_t k) { return GAME_VAR(uint8_t, (reinterpret_cast<uintptr_t>(&::game::info::CPortGoodsTradeBarInfo::s_instance) + 0x9u) + static_cast<uint32_t>(k)); }

/* the player count (0x7D207C, signed) and the local player (0x7D2080, one-based) */
int32_t PlayerCount() { return game::CPlayerManager::NumPlayers(); }
int32_t LocalPlayer() { return game::CPlayerManager::LocalPlayer(); }

} /* namespace */

/* 0x5502F0 (cdecl, no arguments; ret 0): see GuiRefreshDialog36Flags.hpp. The order of the calls is the original's. The GUI object is read
   once: nothing in the function changes it. */
void CC_CDECL S4R_RefreshDialog36Flags(void)
{
    engine::IGuiEngine *const gui = engine::IGuiEngine::Current();
    ::GuiRefreshDialog36Flags::Dialog36BusyFlag() = 1;
    for (int32_t k = 0; k < 4; ++k)
        KeyFlag(k) = 1;

    /* the rows 1..42 (row 0 is not visited by this refresh) */
    const int32_t key = ::GuiRefreshDialog36Flags::Dialog36Key();
    for (int32_t r = 1; r < 43; ++r) {
        const bool active = RowRule(r) > 0;
        const int32_t rowKey = RowKey(r);
        if (active) {
            KeyFlag(rowKey) = 0;
            RowValue(r) = static_cast<int32_t>(RowRule(r));
        }
        if (rowKey != key)
            continue;

        const int32_t ctrlA = RowCtrlA(r);
        if (!active) {
            gui->SetControlVisibility(kDialog36, ctrlA, false);
            continue;
        }
        const int32_t value = RowValue(r);
        if ((value & 4) != 0)
            gui->SetImages(kDialog36, ctrlA, 0xA1, 0);
        else if (value == 8)
            gui->SetImages(kDialog36, ctrlA, 0xA0, 0);
        gui->SetControlVisibility(kDialog36, ctrlA, true);
    }

    /* the four option controls 0x346 .. 0x349 are shown when their flag is 0 */
    for (int32_t k = 0; k < 4; ++k)
        gui->SetControlVisibility(kDialog36, 0x346 + k, KeyFlag(k) == 0);

    /* the nine player entries: shown with their images when k is below the player count and is not the local player (k + 1) */
    for (int32_t k = 0; k < 9; ++k) {
        const int32_t ctrl = PlayerControl(k);
        if (k < PlayerCount() && LocalPlayer() != k + 1) {
            const int32_t index = PlayerColour(k);
            gui->SetImages(kDialog36, ctrl, PairImage(index), PairImage2(index));
            gui->SelectControl(kDialog36, ctrl, PlayerRule(k) != 0);
            gui->SetControlVisibility(kDialog36, ctrl, true);
        } else {
            gui->SetControlVisibility(kDialog36, ctrl, false);
        }
    }

    ::GuiRefreshDialog36Flags::Dialog36BusyFlag() = 0;
}
