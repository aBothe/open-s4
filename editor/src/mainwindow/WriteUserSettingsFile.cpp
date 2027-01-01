/* WriteUserSettingsFile.cpp - 0x40D920, see MainWindowLargeFunctions.hpp. */
#include "mainwindow/MainWindowLargeFunctions.hpp"

#include <string.h>

#include "editing/EditingRegistryRecord.hpp"
#include "mainwindow/ObjectRecordTable.hpp"
#include "settings/EditorSettings.hpp"
#include "util/BoundedText.hpp"

namespace editor::mainwindow {

void WriteUserSettingsFile(UserSettingsBlock *settings)
{
    const uint32_t magic = 0x1DEC0027;
    SetCurrentDirectoryA(settings->directory);

    /* the registry record on the stack: 0x429E00 fills its value names, 0x42A0A0 reads value 0x514 into its start */
    editing::RegistryRecord record;
    settings::S4R_EditorSettings_CopyDefaultRegistryNames(reinterpret_cast<settings::EditorSettings *>(&record));
    const editing::RegistryRecord *found = record.ReadTextValue(record.textValueName514);
    if (found == nullptr)
        return;

    char path[MAX_PATH];
    util::CopyText(path, found->text);
    util::AppendText(path, "S4Editor.uif");
    const HANDLE file = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD written;
        WriteFile(file, &magic, sizeof(magic), &written, nullptr);
        /* the file is shared with S4Editor.exe, whose tool table ends before the added records: they are not stored, the
         * default tool is stored in their place */
        UserSettingsBlock stored = *settings;
        if (stored.selectedTool >= ObjectRecordTable::kOriginalEntryCount)
            stored.selectedTool = 1;
        WriteFile(file, &stored, sizeof(stored), &written, nullptr);
    }
    CloseHandle(file); /* also for INVALID_HANDLE_VALUE, as the original */
}

} // namespace editor::mainwindow
