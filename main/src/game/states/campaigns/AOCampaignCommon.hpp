/* game/states/campaigns/AOCampaignCommon.hpp - what the six Add-On campaign screens share (the helper of the
 * CStateAOCampaign* files, not a state): the start of a screen, its frame, its events and its dialog. The screens
 * differ in their constants only, which each .cpp file keeps in its own table (ScreenLayout). */
#ifndef S4R_AOCAMPAIGNCOMMON_HPP
#define S4R_AOCAMPAIGNCOMMON_HPP

#include "msvc6.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"
#include "game/states/campaigns/ScreenLayout.hpp"

/* the menu id of the screen (the Mission CD and Add-On campaign screens all set it) */
#define g_aoCampaignMenu GAME_VAR(int, 0x007B44F0)

namespace game::states::addons {
namespace aocampaign {

/* what a click on a button of the dialog does: the mission index (0..n-1) or back; the other values are "no action" */
#define AO_ACTION_BACK 0xFE
#define AO_ACTION_NONE 0xFF

/* the screen is started: the Add-On's start screen of the dialog is shown (through the add-on object), the menu id is
 * set and the campaign progress is read. Returns the progress. */
int EnterScreen(int dialog, GuiDialogProc proc, int menuId, int campaign);
/* OpenDialog(dialog, proc) */
void OpenScreen(int dialog, GuiDialogProc proc);
/* CloseDialog(dialog) */
void CloseScreen(int dialog);
/* a frame at most every 30 ms (the first call starts the clock); the flag and the time are the screen's own globals */
bool RunFrame(uint8_t &initFlag, DWORD &lastRender);
/* the events of a screen: Esc (the escape command is sent by the screen), the mission and back commands */
bool HandleEvent(const engine::CEvn_Event *ev, const ScreenLayout &layout);
/* the title, the mission texts and the enabled mission buttons */
void InitTexts(const ScreenLayout &layout, int progress);
/* the dialog procedure of a screen: open (texts), hover, click (table), tooltips */
bool DialogProc(int event, int ctrl, int param, const ScreenLayout &layout, int progress);

}
}

#endif
