/* game/CSystemEventHandler_CaseReport.cpp - case 0x0B of the event switch of CSystemEventHandler slot 0 (0x4E9F30): the report
 * command.
 *
 * Original, the case as the switch enters it at 0x4EA0C6 (the event is the slot's second stack argument, ebx):
 *   if (event.wParam != 0x70)                         -> default block (0x4EA51C); see CaseReport.hpp
 *   if ((event.lParam & 8) == 0)                      -> params = ""; ShowHtml(GetManualPath(), params); return true
 *   the problem report: dialog 0x79, Bugreport\Message.txt, a screenshot and Exe\Autoreport.exe
 *
 * The problem report is not rebuilt (docs/rebuild-differences.md): the case returns as after a cancelled dialog.
 */
#include "game/CGameSettings.hpp"
#include "msvc6.h"
#include "msvc6_string.h"
#include "game/CSystemEventHandler_CaseReport.hpp"
#include "game/states/CStateMainMenu.hpp"

using msvc6::MsvcString;

namespace game::system_event {

namespace {

/* the event's wParam that selects this case (the report command) */
constexpr uint32_t kReportCommand = 0x70;
/* the event's lParam bit: set = the problem report dialog is offered, clear = the manual page is shown (meaning a guess) */
constexpr uint32_t kReportDialogFlag = 0x8;

/* 0x4EA0C6 (manual page path): params = ""; ShowHtml(GetManualPath(), params); ShowHtml destroys both strings */
void OpenManualPage()
{
    MsvcString parameters;
    parameters.Init("");
    MsvcString file;
    S4R_GetManualPath(&file);
    S4R_ShowHtml(file, parameters);
}

} /* namespace */

/* Case 0x0B of 0x4E9F30 (the case's entry is 0x4EA0C6; see CaseReport.hpp for the return values) */
bool CaseReport(const engine::CEvn_Event *event)
{
    if (event->wParam != kReportCommand)
        return false;
    if ((event->lParam & kReportDialogFlag) == 0)
        OpenManualPage();
    return true;
}

} /* namespace game::system_event */
