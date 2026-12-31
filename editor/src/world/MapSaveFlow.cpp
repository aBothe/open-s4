/* MapSaveFlow.cpp - 0x4107E0 (see MapSaveFlow.hpp). The original's exception frame only releases the check report string:
 * here that string is a local msvc6::MsvcString whose release runs when the scope is left, also for a throw. */
#include "world/MapSaveFlow.hpp"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "Original.hpp"
#include "UnwindGuard.hpp"
#include "application/EditorApplicationGlobals.hpp"
#include "dialogs/EditorDialogGlobals.hpp"
#include "dialogs/EditorDialogProcs.hpp"
#include "dialogs/EditorTextDialogProcs.hpp"
#include "editing/EditingRegistryRecord.hpp"
#include "gfx/GfxRenderGlobals.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/MainWindowLargeGlobals.hpp"
#include "msvc6_string.h"
#include "settings/EditorSettings.hpp"
#include "world/MapFile.hpp"

namespace editor {
namespace world {

namespace {

/* the size of each path part and of the path buffers of the original's frame (MAX_PATH) */
constexpr size_t kPathPartSize = 0x104;

/* 0x420480 (cdecl, two arguments: the report string and 1; returns eax: below 0 an error, above 0 a report to show, 0 none).
 * Guess: the report of the map check; its argument and result are read from the listing of 0x4107E0. */
using MapCheckFunction = int32_t(CC_CDECL *)(msvc6::MsvcString *report, int32_t mode);

/* 0x46C8D8: saved, cleared while the copy of the map is written, then restored. Its meaning is not known here. */
int32_t &FlagAroundMapCopyWrite() { return OriginalGlobal<int32_t>(0x46C8D8); }

/* the path gets the extension .edm: its drive, directory and file name, then ".edm" (the start of 0x4107E0) */
void SetEdmExtension(char *path)
{
    char drive[kPathPartSize];
    char directory[kPathPartSize];
    char fileName[kPathPartSize];
    char extension[kPathPartSize];
    _splitpath(path, drive, directory, fileName, extension);
    sprintf(path, "%s%s%s%s", drive, directory, fileName, ".edm");
}

/* the title of the map window: "<class name> - [<map file name>]" (built inline by the original) */
void SetMapWindowTitle(HWND window)
{
    char title[0x208];
    strcpy(title, application::FirstWindowClassName());
    strcat(title, " - [");
    strcat(title, mainwindow::UserSettings().mapFileName);
    strcat(title, "]");
    SetWindowTextA(GetParent(window), title);
}

/* the copy of the map in the user's map directory of the registry, after a check without a report. Returns the result of
 * the copy's save, or 0 when the registry has no directory (with an error message). */
int32_t SaveCopyInUserMapDirectory(HWND window, const char *path)
{
    editing::RegistryRecord record;
    /* the record has the layout of the editor settings object that 0x429E00 fills with the registry value names */
    reinterpret_cast<settings::EditorSettings *>(&record)->CopyDefaultRegistryNames();
    editing::RegistryRecord *userMapDirectory = record.ReadTextValue(record.textValueName208);
    if (userMapDirectory == nullptr) {
        mainwindow::LoadTextBuffers(0x198, 2, 0);
        MessageBoxA(window, mainwindow::MessageTextBuffer(), mainwindow::MessageCaptionBuffer(), MB_ICONHAND);
        return 0;
    }

    char drive[kPathPartSize];
    char directory[kPathPartSize];
    char fileName[kPathPartSize];
    char extension[kPathPartSize];
    _splitpath(path, drive, directory, fileName, extension);
    char copyPath[kPathPartSize];
    sprintf(copyPath, "%s%s.map", userMapDirectory->text, fileName);

    int32_t &flag = FlagAroundMapCopyWrite();
    const int32_t previousFlag = flag;
    flag = 0;
    const int32_t copySaved = MapFile::Save(copyPath, 0, 0);
    flag = previousFlag;

    if (copySaved != 0 && dialogs::CheckBox533Value() != 0 && gfx::GfxInhibited() == 0)
        DialogBoxParamA(mainwindow::LanguageModule(), MAKEINTRESOURCEA(0xF5), window, dialogs::CheckBoxDialogProc, 0);
    return copySaved;
}

} // namespace

int32_t MapSaveFlow::Save(char *path, HWND window, int32_t runMapCheck, int32_t keepPathAndTitle)
{
    if (keepPathAndTitle == 0) {
        SetEdmExtension(path);
        memmove(mainwindow::UserSettings().mapFileName, path, strlen(path) + 1);
    }
    const int32_t saved = MapFile::Save(path, 1, 0);
    if (keepPathAndTitle == 0)
        SetMapWindowTitle(window);
    if (saved == 0 || runMapCheck == 0)
        return saved;

    /* the report starts as the copy of the current name (0x463788) */
    msvc6::MsvcString report;
    report.InitEmpty();
    msvc6::UnwindGuard releaseReport([&] { report.Free(); });
    const char *currentName = mainwindow::CurrentNameText();
    const unsigned currentNameLength = msvc6::MsvcString::Length(currentName);
    if (report.Grow(currentNameLength, true)) {
        memcpy(report.ptr, currentName, currentNameLength);
        report.Eos(currentNameLength);
    }

    const int32_t checkResult = Original<MapCheckFunction>(0x420480)(&report, 1);
    if (checkResult < 0) {
        mainwindow::LoadTextBuffers(7, 2, 0);
        MessageBoxA(window, mainwindow::MessageTextBuffer(), mainwindow::MessageCaptionBuffer(),
                    MB_ICONHAND | MB_TASKMODAL);
        return 0;
    }
    if (checkResult > 0) {
        DialogBoxParamA(mainwindow::LanguageModule(), MAKEINTRESOURCEA(0xF1), window, dialogs::EditTextDialogProc,
                        reinterpret_cast<LPARAM>(&report));
        return saved;
    }
    return SaveCopyInUserMapDirectory(window, path);
}

} // namespace world
} // namespace editor
