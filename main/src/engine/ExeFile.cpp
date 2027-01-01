/* engine/ExeFile.cpp - see ExeFile.hpp */
#include "engine/ExeFile.hpp"
#include "util/BoundedText.hpp"

namespace {

constexpr DWORD    kCdDirectoryRva = 0x1DA928;
constexpr unsigned kCdDirectorySize = 8;
constexpr unsigned kMaximumSections = 16;

uint32_t timeDateStamp;
char     cdDirectory[kCdDirectorySize];
char     exePath[MAX_PATH];

bool ReadAt(HANDLE file, DWORD offset, void *out, DWORD size)
{
    DWORD read = 0;
    return SetFilePointer(file, offset, nullptr, FILE_BEGIN) != INVALID_SET_FILE_POINTER &&
           ReadFile(file, out, size, &read, nullptr) && read == size;
}

bool ReadExe(HANDLE file)
{
    IMAGE_DOS_HEADER   dos;
    IMAGE_NT_HEADERS32 nt;
    if (!ReadAt(file, 0, &dos, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE ||
        !ReadAt(file, dos.e_lfanew, &nt, sizeof nt) || nt.Signature != IMAGE_NT_SIGNATURE)
        return false;
    IMAGE_SECTION_HEADER sections[kMaximumSections];
    const unsigned       count = nt.FileHeader.NumberOfSections;
    const DWORD          table = dos.e_lfanew + FIELD_OFFSET(IMAGE_NT_HEADERS32, OptionalHeader) + nt.FileHeader.SizeOfOptionalHeader;
    if (count > kMaximumSections || !ReadAt(file, table, sections, count * sizeof sections[0]))
        return false;
    for (unsigned n = 0; n < count; n++) {
        const DWORD offset = kCdDirectoryRva - sections[n].VirtualAddress;
        if (kCdDirectoryRva < sections[n].VirtualAddress || offset + kCdDirectorySize > sections[n].SizeOfRawData)
            continue;
        if (!ReadAt(file, sections[n].PointerToRawData + offset, cdDirectory, kCdDirectorySize))
            return false;
        cdDirectory[kCdDirectorySize - 1] = '\0';
        timeDateStamp = nt.FileHeader.TimeDateStamp;
        return true;
    }
    return false;
}

} // namespace

bool engine::ExeFile::Load(const char *path)
{
    if (lstrlenA(path) >= MAX_PATH)
        return false;
    util::CopyText(exePath, path);
    const HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                    FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    const bool read = ReadExe(file);
    CloseHandle(file);
    return read;
}

const char *engine::ExeFile::Path() { return exePath; }

uint32_t engine::ExeFile::TimeDateStamp() { return timeDateStamp; }

const char *engine::ExeFile::CdDirectory() { return cdDirectory; }
