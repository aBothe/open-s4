/* LoadUserSettings.cpp - 0x406DA0, see MainWindowLargeFunctions.hpp. */
#include "mainwindow/MainWindowLargeFunctions.hpp"

#include <string.h>

#include "Original.hpp"
#include "application/EditorApplicationFunctions.hpp"
#include "editing/EditingRegistryRecord.hpp"
#include "mainwindow/MainWindowFunctions.hpp"
#include "mainwindow/MainWindowGlobals.hpp"
#include "mainwindow/ObjectRecordTable.hpp"
#include "settings/EditorSettings.hpp"
#include "util/BoundedText.hpp"

namespace editor::mainwindow {

namespace {

constexpr uint32_t kFileMagic = 0x1DEC0027;
constexpr int32_t kStartZoomLevel = 4; /* "Zoom Level 4", the default: 24 pixels per field, 1:1 */

void LoadEmptyObjectNames()
{
    ObjectRecordTableEntry *entries = ObjectRecordTable::Entries();
    for (int index = 0; index < static_cast<int>(ObjectRecordTable::kEntryCount); ++index) {
        ObjectRecordTableEntry &entry = entries[index];
        if (strlen(entry.name) != 0)
            continue;
        LoadTextBuffers(entry.nameStringId, 0, 0);
        strncpy(entry.name, MessageTextBuffer(), 43);
        entry.name[44] = '\0';
    }
}

void SetDefaults(UserSettingsBlock &settings)
{
    settings.mainWindowLeft = GetSystemMetrics(SM_CXSCREEN) / 2 - 200;
    settings.mainWindowTop = GetSystemMetrics(SM_CYSCREEN) / 2 - 150;
    settings.mainWindowWidth = 400;
    settings.mainWindowHeight = 300;
    settings.mainWindowMaximized = 0;
    settings.toolWindowLeft = settings.mainWindowLeft + 400;
    settings.toolWindowTop = settings.mainWindowTop;
    settings.toolWindowWidth = 0xE4;
    settings.toolWindowHeight = 400;
    settings.value0x024 = 1;
    settings.miniMapLeft = 400;
    settings.miniMapTop = 300;
    settings.value0x030 = 1;
    settings.toolSizeIndex = 4;
    settings.sprayActive = 0;
    settings.value0x03C = 1;
    settings.value0x040 = 1;
    settings.value0x044 = 1;
    settings.toolSettingsLeft = settings.mainWindowLeft + 50;
    settings.toolSettingsTop = settings.mainWindowTop + 80;
    settings.value0x050 = 1;
    settings.activeParty = 1;
    settings.value0x058 = 0;
    settings.value0x05C = 1;
    settings.speckle = 1;
    settings.value0x064 = 1;
    settings.value0x068 = 1;
    settings.value0x06C = 1;
    settings.value0x070 = 0;
    settings.value0x074 = 1;
    settings.value0x078 = 0;
    settings.value0x07C = 0;
    settings.value0x080 = 2;
    settings.value0x084 = 0;
    settings.value0x088 = 1;
    settings.value0x090 = 0;
    settings.value0x094 = 50;
    settings.value0x098 = 1;
    settings.value0x09C = 10;
    settings.value0x0A0 = 1;
    settings.value0x0A4 = 0;
    memset(settings.brushes, 0, sizeof(settings.brushes));
    settings.brushNumber = 0;
    settings.selectedTool = 1;
    settings.sprayDensity = 8;
    settings.toolWidth = 1;
    settings.value0x2B0 = 0;
    settings.miniMapBuildings = 0;
    settings.miniMapSettlers = 1;
    settings.miniMapObjects = 0;
    settings.miniMapPiles = 1;
    util::CopyText(settings.mapFileName, "576_Demo.edm");
}

} // namespace

void LoadUserSettings(UserSettingsBlock *settings)
{
    application::LoadEditorStringTable(); /* 0x4050E0 */
    LoadEmptyObjectNames();

    editing::RegistryRecord record;
    settings::S4R_EditorSettings_CopyDefaultRegistryNames(reinterpret_cast<settings::EditorSettings *>(&record));

    /* without the registry value the path stays the one character of CurrentNameText() */
    char path[MAX_PATH] = {};
    path[0] = CurrentNameText()[0];
    const editing::RegistryRecord *found = record.ReadTextValue(record.textValueName514);
    if (found != nullptr) {
        util::CopyText(path, found->text);
        util::AppendText(path, "S4Editor.uif");
    }

    const HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    DWORD read;
    uint32_t magic = 0;
    ReadFile(file, &magic, sizeof(magic), &read, nullptr);
    if (file != INVALID_HANDLE_VALUE && magic == kFileMagic)
        ReadFile(file, settings, sizeof(*settings), &read, nullptr);
    else
        SetDefaults(*settings);
    CloseHandle(file);
    /* not in the original, which starts at the zoom level of the last run: every start is at the default level */
    settings->toolSizeIndex = kStartZoomLevel;
    GetCurrentDirectoryA(sizeof(settings->directory), settings->directory);
}

} // namespace editor::mainwindow
