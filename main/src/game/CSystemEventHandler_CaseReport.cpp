/* game/CSystemEventHandler_CaseReport.cpp - case 0x0B of the event switch of CSystemEventHandler slot 0 (0x4E9F30): the problem report.
 *
 * Original, the case as the switch enters it at 0x4EA0C6 (the event is the slot's second stack argument, ebx):
 *   if (event.wParam != 0x70)                         -> default block (0x4EA51C); see CaseReport.hpp
 *   if ((event.lParam & 8) == 0)                      -> params = ""; ShowHtml(GetManualPath(), params); return true
 *   result = DialogBoxParamA(instance, 0x79, MainWindow, ProblemReportDialogProc, 0)
 *   if (result == 0)                                  -> return true
 *   if (result == 2) { IGfxEngine.ShowFrame(); SaveJpegScreenshot("Bugreport\\screenshot%2d.jpg"); }
 *   WriteReportFile()  (below), then StartAutoreport() (below); return true
 *
 * WriteReportFile (frame states 1-8, the try block of CBBFileException):
 *   CFile file: name "test", delimiters " /\n\r\t", isTextMode = 1, msvcFile = 0
 *   try { file.Open("Bugreport\\Message.txt" (0x7B8E80), mode 9); file.Write(description (0x7B45A4), strlen, 1); file.Close();
 *         the CFile destructor: vptr reset, Close again }
 *   catch (CBBFileException &) { the unwinder closes the file; execution resumes after the try (0x4EA2C8) }
 *   delimiters and name are freed on both paths.
 *
 * StartAutoreport (0x4EA2C8 onwards):
 *   the original copies BB_Support's trace file (import 0x5C107C) into BugReport\ here; there is no trace file
 *   CreateProcessA("Exe\\Autoreport.exe", " Settlers4,\\..\\Bugreport,Message.txt,1,0", ...) with a zeroed STARTUPINFOA (cb 0x44,
 *   wShowWindow 6) and PROCESS_INFORMATION; when it fails, MessageBoxA(MainWindow, "Unable to launch Autoreport.exe!", "S4", 0x30);
 *   destination is freed after the launch.
 *
 * Bug of the original kept:
 *   - the process and thread handles of CreateProcessA are never closed.
 */
#include "util/StaticStrings.hpp"
#include <windows.h>
#include "s4.h"
#include "msvc6.h"
#include "msvc6_crt.h"
#include "msvc6_msvcp.h"
#include "msvc6_string.h"
#include "io/CFile.hpp"
#include "util/SAppGlobals.hpp"
#include "engine/IGfxEngine.hpp"
#include "game/CSystemEventHandler_CaseReport.hpp"
#include "game/states/CStateMainMenu.hpp"
#include "game/states/ProblemReportDialog.hpp"
#include "util/SAppGlobals.hpp"
#include "thrown/CBBFileException.hpp"

using io::CFile;
using msvc6::MsvcString;

extern char S4R_ProblemDescription[0x2000]; /* ProblemReportDialog.cpp */

namespace game::system_event {

namespace {

/* the event's wParam that selects this case (the report command) */
constexpr uint32_t kReportCommand = 0x70;
/* the event's lParam bit: set = the problem report dialog is offered, clear = the manual page is shown (meaning a guess) */
constexpr uint32_t kReportDialogFlag = 0x8;
/* the dialog template of the problem report (dialog 0x79) */
constexpr int kReportDialogTemplate = 0x79;
/* the dialog result that asks for a screenshot */
constexpr INT_PTR kDialogResultScreenshot = 2;
/* the mode bits the original opens the report file with */
constexpr int kReportFileModeBits = 9;
/* the command line and the image of Autoreport */
constexpr const char *kAutoreportApplication = "Exe\\Autoreport.exe";
constexpr const char *kAutoreportCommandLine = " Settlers4,\\..\\Bugreport,Message.txt,1,0";
constexpr const char *kAutoreportFailureText = "Unable to launch Autoreport.exe!";
constexpr const char *kMessageCaption = "S4";
/* MB_ICONWARNING */
constexpr UINT kMessageIconWarning = 0x30;
/* STARTUPINFOA.wShowWindow (SW_MINIMIZE); dwFlags is zero, so the original ignores it */
constexpr WORD kStartupShowWindow = 6;

/* the instance handle used by the original as DialogBoxParamA's hInstance (0xA325A8; the name is a guess from that use) */
HINSTANCE ApplicationInstance()
{
    return util::SAppGlobals::Instance();
}

/* the 0x2000-byte description text the report dialog writes at 0x7B45A4 (ProblemReportDialog.cpp) */
const char *ReportDescription()
{
    return S4R_ProblemDescription;
}

/* the report file name "Bugreport\Message.txt": the static string at 0x7B8E80 (StaticStrings.hpp) */
MsvcString &ReportFileName()
{
    return ::util::BugreportFileNameString();
}

/* 0x4EA0C6 (manual page path): params = ""; ShowHtml(GetManualPath(), params); ShowHtml destroys both strings */
void OpenManualPage()
{
    MsvcString parameters;
    parameters.Init("");
    MsvcString file;
    S4R_GetManualPath(&file);
    S4R_ShowHtml(file, parameters);
}

/* states 1-8 of the original's frame: the report description goes to the file Bugreport\Message.txt */
void WriteReportFile()
{
    /* the CFile destructor runs at the return: its close, then the delimiters and the name are released. In the catch
       (catch (CBBFileException &)) the file is closed there too, and execution resumes after the try */
    CFile file;

    try {
        S4R_CFile_Open(&file, &ReportFileName(), kReportFileModeBits, FILE_H, 0);
        S4R_CFile_Write(&file, ReportDescription(), __builtin_strlen(ReportDescription()), 1, FILE_H, 0);
        S4R_CFile_Close(&file, FILE_H, 0);
    } catch (::CBBFileException &) {
    }
}

/* 0x4EA2C8 onwards: start Autoreport.exe (the original first copies BB_Support's trace file into BugReport\) */
void StartAutoreport()
{
    STARTUPINFOA startupInfo{};
    startupInfo.cb = sizeof(STARTUPINFOA);
    startupInfo.wShowWindow = kStartupShowWindow;
    PROCESS_INFORMATION processInformation{};
    /* bug of the original kept: the process and thread handles are never closed */
    if (CreateProcessA(kAutoreportApplication, const_cast<char *>(kAutoreportCommandLine), nullptr, nullptr, FALSE, 0, nullptr,
                       nullptr, &startupInfo, &processInformation) == 0)
        MessageBoxA(util::SAppGlobals::MainWindow(), kAutoreportFailureText, kMessageCaption, kMessageIconWarning);
}

} /* namespace */

/* Case 0x0B of 0x4E9F30 (the case's entry is 0x4EA0C6; see CaseReport.hpp for the return values) */
bool CaseReport(const engine::CEvn_Event *event)
{
    if (event->wParam != kReportCommand)
        return false;
    if ((event->lParam & kReportDialogFlag) == 0) {
        OpenManualPage();
        return true;
    }

    INT_PTR result = DialogBoxParamA(ApplicationInstance(), MAKEINTRESOURCEA(kReportDialogTemplate),
                                     util::SAppGlobals::MainWindow(), S4R_ProblemReportDialogProc, 0);
    if (result == 0)
        return true;
    if (result == kDialogResultScreenshot) {
        engine::IGfxEngine::Current()->ShowFrame();
        MsvcString screenshotName;
        screenshotName.Init("Bugreport\\screenshot%2d.jpg");
        S4R_SaveJpegScreenshot(screenshotName);
    }

    WriteReportFile();
    StartAutoreport();
    return true;
}

} /* namespace game::system_event */
