/* EditingFileChecksum.cpp - 0x428C30 (cdecl, two arguments, ret). The buffer uses the editor's heap (malloc/free, the
 * same as its operator new and delete in Runtime.cpp). The checksum is the original's 0x411010, called through
 * Original<> because that code reads the editor's own CRC table. */
#include "editing/EditingFileChecksum.hpp"

#include <stdlib.h>
#include <windows.h>

#include "Original.hpp"

namespace editor {
namespace editing {

namespace {

constexpr uintptr_t kChecksumAddress = 0x411010;
constexpr DWORD kHeaderBytes = 8;

using ChecksumFunction = uint32_t(CC_CDECL *)(const uint8_t *data, int32_t length);

} // namespace

uint32_t CC_CDECL S4R_ReadFileBodyChecksum(void *file, uint32_t *failureFlag) {
    *failureFlag = 0;
    SetFilePointer(file, 0, nullptr, FILE_BEGIN);
    DWORD size = GetFileSize(file, nullptr);
    uint8_t *buffer = static_cast<uint8_t *>(malloc(size != 0 ? size : 1));
    if (buffer == nullptr) {
        *failureFlag = 1;
        return 0;
    }
    DWORD bytesRead = 0;
    ReadFile(file, buffer, size, &bytesRead, nullptr); /* the result is not checked by the original */
    uint32_t checksum = Original<ChecksumFunction>(kChecksumAddress)(buffer + kHeaderBytes,
                                                                     static_cast<int32_t>(size) - static_cast<int32_t>(kHeaderBytes));
    free(buffer);
    return checksum;
}

} // namespace editing
} // namespace editor
