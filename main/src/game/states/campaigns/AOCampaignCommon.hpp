/* game/states/campaigns/AOCampaignCommon.hpp - what the six Add-On campaign screens share (the helper of the
 * CStateAOCampaign* files, not a state): the start of a screen, its frame, its events and its dialog. The screens
 * differ in their constants only, which each .cpp file keeps in its own table (ScreenLayout). */
#ifndef S4R_AOCAMPAIGNCOMMON_HPP
#define S4R_AOCAMPAIGNCOMMON_HPP

#include "msvc6.h"
#include "engine/IGuiEngine.hpp"
#include "engine/IEventEngine.hpp"
#include "game/states/CGameState.hpp"

/* the menu id of the screen (the Mission CD and Add-On campaign screens all set it) */
#define g_aoCampaignMenu GAME_VAR(int, 0x007B44F0)

namespace game::states::addons {
namespace aocampaign {

/* what a click on a button of the dialog does: the mission index (0..n-1) or back; the other values are "no action" */
#define AO_ACTION_BACK 0xFE
#define AO_ACTION_NONE 0xFF

/* SetText(dialog, ctrl, GetText(text)) of the dialog's opening */
struct ButtonText {
    int ctrl;
    int text;
};

/* EnableControl(dialog, ctrl, progress >= progress of the enable) of the dialog's opening */
struct ButtonEnable {
    int ctrl;
    int progress;
};

/* the constants of one campaign screen (see the .cpp file of each screen) */
struct ScreenLayout {
    int dialog;               /* the dialog of the screen (ShowStartScreen and OpenDialog) */
    int titleCtrl;            /* the title control and its text */
    int titleText;
    const ButtonText *texts;  /* the mission button texts, after the title, in the original's order */
    int textCount;
    const ButtonEnable *enables; /* the mission buttons enabled by the progress */
    int enableCount;
    int firstClickCtrl;       /* click table: control firstClickCtrl + i has the action clickActions[i] */
    const uint8_t *clickActions;
    int clickCount;
    int escCommand;           /* the command Esc sends (not always handled by HandleEvent, see the screens) */
    int missionCommand;       /* the command of a mission button: wParam = the mission */
    int backCommand;          /* the command of the back button (HandleEvent: back to the Add-On campaigns menu) */
    int campaign;             /* the campaign number: the progress argument and the low word of the briefing's param */
    bool introOnFirstMission; /* Trojan only: mission 0 plays the intro video first when ShowVideos is 1 */
};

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
