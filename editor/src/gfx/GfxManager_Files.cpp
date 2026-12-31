/* GfxManager_Files.cpp - reading a whole file (LoadFile, 0x403A80) and mapping one (0x4042D0) through BaseLib's CFileEx
 * (common\io). The game's CGfxManager::LoadFile and MapFile do the same, after a CanOpenFile test the editor does not have.
 * The error message box (0x403950, the game's CGfxManager::ShowError) is ShowErrorBox. */
#include "gfx/GfxManager.hpp"

#include <windows.h>

#include "Original.hpp"
#include "gfx/GfxLoadHelpers.hpp"
#include "io/CFileEx.hpp"
#include "thrown/CBBFileException.hpp"

using msvc6::MsvcString;

namespace editor {
namespace {

/* the path of BaseLib's header as this exe has it (0x456A4C) */
constexpr char kFileExHeader[] = ".\\..\\BaseLib\\Include\\FileEx.h";

/* 0x463784: the wrong-version message box is shown once. Only the two functions of this file use it. */
bool s_versionWarned = false;

/* 0x403950 (the game's CGfxManager::ShowError, thiscall: the object is not read; a std::string by value, ret 0x10): the message
 * box with the text, then the callee frees its copy. The listing's edits of the copy after the box are not seen by anybody. */
void ShowErrorBox(msvc6::MsvcString text)
{
    MessageBoxA(GetActiveWindow(), text.CStr(), "Error!", MB_ICONEXCLAMATION);
    ReleaseString(text);
}

} // namespace

/* errorText = intro + name + "\"!" and the message box with it, inlined in 0x403A80 and 0x4042D0 */
void GfxManager::ShowFileError(const char *intro, const MsvcString &name)
{
    errorText.Assign(intro);
    MsvcString tail;
    MsvcString::Concatenate(&tail, &name, "\"!");
    errorText.Append(tail);
    ReleaseString(tail);
    ShowErrorBox(PassedCopy(errorText));
}

/* 0x403A80 (thiscall, six dwords: the name (std::string by value, 0x10 bytes), the size out pointer (may be null), the
 * version (-1: any); ret 0x18; returns the block, or null). The version is the dword at +0x10 of the file. */
uint8_t *GfxManager::LoadFile(MsvcString name, uint32_t *size, int version)
{
    uint8_t *data = nullptr;
    try {
        io::CFileEx file;
        file.OpenByName(name.CStr(), 6, false, kGfxManagerSourceFile, 0x70D);
        const int32_t length = static_cast<int32_t>(file.GetSize());
        if (length <= 0) {
            GfxTrace("CGfxManager::LoadFile : Couldn't get size of : %s", name.CStr());
        } else {
            data = static_cast<uint8_t *>(::operator new(static_cast<size_t>(length)));
            file.Read(data, 1, length, kGfxManagerSourceFile, 0x722);
            file.Close(kFileExHeader, 0x92);
            if (size != nullptr)
                *size = static_cast<uint32_t>(length);
        }
    } catch (::CBBFileException &) {
        /* bug of the original kept: a block already allocated (the read failed) is not freed */
        GfxTrace("File %s could not be opened!", name.CStr());
        ReleaseString(name);
        return nullptr;
    }
    if (data == nullptr) {
        ReleaseString(name);
        return nullptr;
    }
    const int32_t fileVersion = *reinterpret_cast<const int32_t *>(data + 0x10);
    if (version != -1 && fileVersion != version) {
        GfxTrace("Version incorrect for file \"%s\"!\nNeeded: %d, Got: %d !", name.CStr(), version, fileVersion);
        if (!s_versionWarned) {
            ShowFileError("Wrong version of file \"", name);
            s_versionWarned = true;
        }
    }
    ReleaseString(name);
    return data;
}

/* 0x4042D0 (thiscall, five dwords: the name (std::string by value, 0x10 bytes), the version (-1: any); ret 0x14; returns
 * the new CFileEx with the file mapped, or null) */
io::CFileEx *GfxManager::MapFile(MsvcString name, int version)
{
    io::CFileEx *const file = new io::CFileEx();
    try {
        file->OpenByName(name.CStr(), 6, true, kGfxManagerSourceFile, 0x75E);
    } catch (::CBBFileException &) {
        /* bug of the original kept: the file object is not freed */
        ReleaseString(name);
        return nullptr;
    }
    const uint8_t *const data = file->GetData();
    if (data == nullptr) {
        const DWORD error = GetLastError();
        GfxTrace("Unable map view of file %s. LastError was: %d", name.CStr(), error);
        file->Close(kFileExHeader, 0x92);
        delete file;
        ShowFileError("Unable to open file \"", name);
        ReleaseString(name);
        return nullptr;
    }
    const int32_t fileVersion = *reinterpret_cast<const int32_t *>(data + 0x10);
    if (version != -1 && fileVersion != version) {
        GfxTrace("Version incorrect for file \"%s\"!\nNeeded: %d, Got: %d !", name.CStr(), version, fileVersion);
        if (!s_versionWarned) {
            ShowFileError("Wrong version of file \"", name);
            s_versionWarned = true;
        }
    }
    ReleaseString(name);
    return file;
}

/* hook entry points */
uint8_t *CC_THISCALL S4R_GfxManager_LoadFile(GfxManager *self, MsvcString name, uint32_t *size, int version)
{
    return self->LoadFile(name, size, version);
}

io::CFileEx *CC_THISCALL S4R_GfxManager_MapFile(GfxManager *self, MsvcString name, int version)
{
    return self->MapFile(name, version);
}

} // namespace editor
