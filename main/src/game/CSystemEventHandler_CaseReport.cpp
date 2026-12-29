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
 *   tracePath (0x104 bytes) = BBSupport trace file path; _mbsupr(tracePath); strstr(tracePath, "LOG") is kept as a pointer;
 *   the trace path is read again into tracePath; destination = "BugReport\\" + the text after that "LOG" + 4 characters;
 *   CopyFileA(tracePath, destination, FALSE);
 *   CreateProcessA("Exe\\Autoreport.exe", " Settlers4,\\..\\Bugreport,Message.txt,1,0", ...) with a zeroed STARTUPINFOA (cb 0x44,
 *   wShowWindow 6) and PROCESS_INFORMATION; when it fails, MessageBoxA(MainWindow, "Unable to launch Autoreport.exe!", "S4", 0x30);
 *   destination is freed after the launch.
 *
 * Bugs of the original kept:
 *   - the strstr result is not checked: without "LOG" in the trace path the copy reads from address 4 (access violation);
 *   - the process and thread handles of CreateProcessA are never closed.
 * The allocator byte of the original's std::string temporaries (copied from the slot's argument byte) is not read by the
 * rebuilt string code and is not reproduced.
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

using io::CFile;
using msvc6::CatchTypeFrame; /* CATCH_TYPE_TRY names it unqualified */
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
/* the trace path buffer of the original's frame (0x104 bytes: the BBSupport call's size argument) */
constexpr unsigned kTracePathSize = 0x104;
/* the trace path's "LOG" marker: the copy starts after it and after the 4 characters that follow */
constexpr const char *kTraceLogMarker = "LOG";
constexpr unsigned kTraceLogSkip = 4;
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

/* BBSupportGetTraceFilePath of BB_Support.dll (stdcall; the import slot 0x5C107C) */
using GetTraceFilePathFn = bool(CC_STDCALL *)(char *, unsigned);
bool GetTraceFilePath(char *destination, unsigned size)
{
    return reinterpret_cast<GetTraceFilePathFn>(IAT_PTR(0x005C107Cu))(destination, size);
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
    CFile file{};
    file.name.Init("test");
    file.delimiters.Init(" /\n\r\t");
    file.isTextMode = 1;
    file.msvcFile = 0;
    file.vptr = VTBL_CFile;

    volatile CatchTypeFrame frame;
    if (CATCH_TYPE_TRY(frame, CBBFILEEXCEPTION_TYPE)) {
        S4R_CFile_Open(&file, &ReportFileName(), kReportFileModeBits, FILE_H, 0);
        S4R_CFile_Write(&file, ReportDescription(), __builtin_strlen(ReportDescription()), 1, FILE_H, 0);
        S4R_CFile_Close(&file, FILE_H, 0);
        CatchType_End(frame);
        /* the CFile destructor: the vptr is stored again, then Close */
        file.vptr = VTBL_CFile;
        S4R_CFile_Close(&file, FILE_H, 0);
    } else {
        /* catch (CBBFileException &): the unwinder runs the CFile destructor's close; execution resumes after the try */
        S4R_CFile_Close(&file, FILE_H, 0);
    }
    file.delimiters.Free();
    file.name.Free();
}

/* 0x4EA2C8 onwards: copy the trace log to Bugreport\..., then start Autoreport.exe */
void StartAutoreport()
{
    char tracePath[kTracePathSize];
    GetTraceFilePath(tracePath, kTracePathSize);
    crt_mbsupr(reinterpret_cast<unsigned char *>(tracePath));
    const char *logMarker = crt_strstr(tracePath, kTraceLogMarker);
    GetTraceFilePath(tracePath, kTracePathSize);

    MsvcString destination;
    destination.Init("BugReport\\");
    /* bug of the original kept: logMarker is not checked for NULL, so without "LOG" this reads from address 4 */
    const char *afterLogMarker = reinterpret_cast<const char *>(reinterpret_cast<uintptr_t>(logMarker) + kTraceLogSkip);
    unsigned tailLength = static_cast<unsigned>(__builtin_strlen(afterLogMarker));
    if (tailLength != 0)
        msvcp_string_append(&destination, afterLogMarker, tailLength);
    CopyFileA(tracePath, destination.CStr(), FALSE);

    STARTUPINFOA startupInfo{};
    startupInfo.cb = sizeof(STARTUPINFOA);
    startupInfo.wShowWindow = kStartupShowWindow;
    PROCESS_INFORMATION processInformation{};
    /* bug of the original kept: the process and thread handles are never closed */
    if (CreateProcessA(kAutoreportApplication, const_cast<char *>(kAutoreportCommandLine), nullptr, nullptr, FALSE, 0, nullptr,
                       nullptr, &startupInfo, &processInformation) == 0)
        MessageBoxA(util::SAppGlobals::MainWindow(), kAutoreportFailureText, kMessageCaption, kMessageIconWarning);
    destination.Free();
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
