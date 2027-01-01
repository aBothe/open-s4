/* CGuiEventHandler_Shortcut.cpp - CGuiEventHandler::OnShortcut (0x561B70; thiscall, one stack argument: the message; ret 4;
 * returns bool in al). Called by HandleEvent for message 0x0D, and by the message's wParam (a key, 0x41..0x7A) for the
 * menu shortcuts. The original's exception frame only restores fs:[0]; the event objects have no destructor, so nothing is
 * left to unwind.
 *
 * Order of the original:
 *   - wParam 0x0D with lParam bits 2 and 3 clear, outside a network game (netGame = 0), and with the event engine
 *     (0xA32A10) present: a CEvn_Event 0x269 (wParam 0, lParam 0, the extra word of the engine's current target) is sent,
 *     then ShowMenuRows3 (0x562AD0). The two paths of the original that send it differ only in their unwind state; the read of
 *     the game type's byte +0x64 that picks between them is therefore not made here.
 *   - every other path: nothing in a network game (netGame != 0 returns false). Otherwise wParam 0x41..0x7A is looked up in
 *     KeyGroupTable (13 = no group, false). The groups select controls of the menu dialogs (see OnShortcut below).
 */
#include "game/unnamed/StaticStringsAt7B43D8.hpp"
#include "msvc6.h"
#include "CGuiEventHandler.hpp"
#include "engine/IEventEngine.hpp"
#include "engine/IGuiEngine.hpp"
#include "game/CGameType.hpp"
#include "engine/GuiDialog.hpp"

namespace {

/* the message's wParam of the menu message and the lParam bits that bar it */
constexpr unsigned kMessageMenu = 0x0D;
constexpr unsigned kLParamBlockMask = 0x0C;
constexpr unsigned kLParamSelectMenu = 0x10; /* lParam bit 4: the second pair of selections for key 0x51 */

/* the event sent for the menu message: CEvn_Event 0x269 */
constexpr unsigned kEventMenuOpen = 0x269;
/* the event sent for key group 4: CEvn_Logic 0x1E5 (wParam 0, lParam 0, player 0) */
constexpr unsigned kEventKeyLogic = 0x1E5;

/* the keys 0x41..0x7A and their group (the byte table at 0x5620C8; index = key - 0x41, 13 = no group) */
constexpr unsigned kKeyFirst = 0x41;
constexpr unsigned kKeyLast = 0x7A;
const uint8_t kKeyGroupTable[kKeyLast - kKeyFirst + 1] = {
    0, 13, 1, 2, 3, 4, 13, 13, 13, 13, 13, 13, 5, 13, 13, 13, 6, 7, 8, 9, 13, 13, 10, 11, 12, 12, 13, 13, 13, 13, 13, 13,
    0, 13, 1, 2, 3, 4, 13, 13, 13, 13, 13, 13, 5, 13, 13, 13, 6, 7, 8, 9, 13, 13, 10, 11, 12, 12,
};

/* the dialogs and the controls the groups select (the menu dialog is 8, the main dialog 0) */
constexpr engine::GuiDialog kDialogMain = engine::GuiDialog::Dialog00;
constexpr engine::GuiDialog kDialogMenu = engine::GuiDialog::Dialog08;
constexpr engine::GuiDialog kDialog3 = engine::GuiDialog::Dialog03;
constexpr engine::GuiDialog kDialog4 = engine::GuiDialog::Dialog04;
constexpr engine::GuiDialog kDialog5 = engine::GuiDialog::Dialog05;

/* the flag at 0x7B4404 (name not decoded): when it is set, group 5 selects its controls without the mode test */
uint32_t &ShortcutFlag() { return reinterpret_cast<uint32_t &>(::game::unnamed::StaticStringsAt7B43D8::Instance().stringAt24.len); } /* the length of the briefing's subtitle */
/* the game type's mode index (CGameType +0x50); group 5 selects its controls when it is 3 */
constexpr int kModeThree = 3;

/* the event engine's message to the menu: CEvn_Event 0x269, wParam 0, lParam 0 */
void SendMenuOpen()
{
    engine::CEvn_Event ev(kEventMenuOpen, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* the event of key group 4: CEvn_Logic 0x1E5 (wParam 0, lParam 0, player 0), only when the event engine exists */
void SendKeyLogic()
{
    if (engine::IEventEngine::Current() == nullptr)
        return;
    engine::CEvn_Logic ev(kEventKeyLogic, 0, 0);
    engine::IEventEngine::Current()->SendAMessage(ev);
}

/* SelectControl(dialog, control, true) on the GUI engine (0xA32A0C); the original's result is not read */
void Select(engine::GuiDialog dialog, int32_t control)
{
    engine::IGuiEngine::Current()->SelectControl(dialog, control, true);
}

} // namespace

/* 0x561B70 (thiscall, one stack argument: the message; ret 4; returns bool). See the file comment. The groups:
 *   0: controls 0x25F of dialog 0 and 0x2EB of dialog 4        1: 0x260 of 0 and 0x42C of 5
 *   2: 0x25F of 0 and 0x2E9 of 4                                3: 0x25E of 0 and 0x21A of 3
 *   4: 0x25F of 0, then the CEvn_Logic 0x1E5 (when the engine exists)
 *   5: when the flag 0x7B4404 is set or the mode is 3: 0x263 of 0 and 0x3A1 of 8
 *   6: lParam bit 4 set: 0x263 of 0 and 0x3A2 of 8; else 0x25E of 0 and 0x218 of 3
 *   7: 0x25E of 0 and 0x21B of 3                                8: 0x25F of 0 and 0x2EA of 4
 *   9: 0x25E of 0 and 0x21C of 3                               10: 0x25E of 0 and 0x219 of 3
 *  11: 0x260 of 0 and 0x42B of 5                               12: 0x260 of 0 and 0x42D of 5 (keys 0x59 and 0x5A)
 */
uint8_t CGuiEventHandler::OnShortcut(const engine::CEvn_Event &message)
{
    const unsigned key = message.wParam;
    if (key == kMessageMenu && (message.lParam & kLParamBlockMask) == 0) {
        if (netGame != 0)
            return 0;
        if (engine::IEventEngine::Current() != nullptr) {
            SendMenuOpen();
            ShowMenuRows3();
            return 1;
        }
    }
    if (netGame != 0)
        return 0;
    if (key < kKeyFirst || key > kKeyLast)
        return 0;
    const uint8_t group = kKeyGroupTable[key - kKeyFirst];
    switch (group) {
    case 0:
        Select(kDialogMain, 0x25F);
        Select(kDialog4, 0x2EB);
        break;
    case 1:
        Select(kDialogMain, 0x260);
        Select(kDialog5, 0x42C);
        break;
    case 2:
        Select(kDialogMain, 0x25F);
        Select(kDialog4, 0x2E9);
        break;
    case 3:
        Select(kDialogMain, 0x25E);
        Select(kDialog3, 0x21A);
        break;
    case 4:
        Select(kDialogMain, 0x25F);
        SendKeyLogic();
        break;
    case 5:
        if (ShortcutFlag() != 0 || game::CGameType::Current()->modeIndex == kModeThree) {
            Select(kDialogMain, 0x263);
            Select(kDialogMenu, 0x3A1);
        }
        break;
    case 6:
        if ((message.lParam & kLParamSelectMenu) != 0) {
            Select(kDialogMain, 0x263);
            Select(kDialogMenu, 0x3A2);
        } else {
            Select(kDialogMain, 0x25E);
            Select(kDialog3, 0x218);
        }
        break;
    case 7:
        Select(kDialogMain, 0x25E);
        Select(kDialog3, 0x21B);
        break;
    case 8:
        Select(kDialogMain, 0x25F);
        Select(kDialog4, 0x2EA);
        break;
    case 9:
        Select(kDialogMain, 0x25E);
        Select(kDialog3, 0x21C);
        break;
    case 10:
        Select(kDialogMain, 0x25E);
        Select(kDialog3, 0x219);
        break;
    case 11:
        Select(kDialogMain, 0x260);
        Select(kDialog5, 0x42B);
        break;
    case 12:
        Select(kDialogMain, 0x260);
        Select(kDialog5, 0x42D);
        break;
    default:
        return 0; /* group 13: no group */
    }
    return 1;
}

/* the hook of OnShortcut: the thiscall thunk of the original address 0x561B70 */
uint8_t CC_THISCALL S4R_CGuiEventHandler_OnShortcut(CGuiEventHandler *self, const engine::CEvn_Event *message)
{
    const uint8_t handled = self->OnShortcut(*message);
    S4R_NO_TAIL_JUMP();
    return handled;
}
