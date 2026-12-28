/*
 * BBSupportFileNames.cpp - bodies of the BB_Support.dll path helpers (engine::bbsupport::BBSupportFileNames). See the header.
 */
#include "msvc6.h"
#include "engine/bbsupport/BBSupportFileNames.hpp"
#include "engine/bbsupport/BBSupportImports.hpp"

namespace engine {
namespace bbsupport {

/* 0x18001C18 (stdcall, ret 4): scans the path for the last '\' or '/' (ebx = its index), then returns path + ebx + 1; the path itself
   when ebx is 0; null when ebx is not before the last character */
const char *BBSupportFileNames::FileNamePart(const char *path)
{
    if (path == nullptr) {
        return nullptr;
    }
    int32_t lastSeparatorIndex = 0;
    int32_t index = 0;
    for (char character = path[0]; character != '\0'; character = path[++index]) {
        if (character == '\\' || character == '/') {
            lastSeparatorIndex = index;
        }
    }
    /* the original decrements the index of the terminator: the last character */
    int32_t lastCharacterIndex = index - 1;
    if (lastSeparatorIndex >= lastCharacterIndex) {
        return nullptr;
    }
    if (lastSeparatorIndex == 0) {
        return path;
    }
    return path + lastSeparatorIndex + 1;
}

/* 0x18001C63 (stdcall, ret 0xC): the directory part of the module path (see the header) */
unsigned BBSupportFileNames::ModuleDirectory(void *module, char *buffer, unsigned size)
{
    unsigned length = 0;
    if (buffer != nullptr && size != 0) {
        buffer[0] = '\0';
        if (::GetModuleFileNameA(static_cast<HMODULE>(module), buffer, size) != 0) {
            const char *baseName = FileNamePart(buffer);
            if (baseName != nullptr) {
                unsigned offsetOfBaseName = static_cast<unsigned>(baseName - buffer);
                if (offsetOfBaseName > 2 && offsetOfBaseName < size) {
                    buffer[offsetOfBaseName] = '\0';
                    length = offsetOfBaseName - 1;
                } else {
                    buffer[0] = '\0';
                }
            }
        }
    }
    return length;
}

/* 0x18001CBF (stdcall, ret 0xC): the file name of the module into buffer (see the header) */
unsigned BBSupportFileNames::ModuleBaseName(void *module, char *buffer, unsigned size)
{
    unsigned length = 0;
    if (buffer != nullptr && size != 0) {
        buffer[0] = '\0';
        char modulePath[0x104];
        if (::GetModuleFileNameA(static_cast<HMODULE>(module), modulePath, 0x104) != 0) {
            const char *baseName = FileNamePart(modulePath);
            if (baseName != nullptr) {
                size_t baseNameLength = BB_strlen(baseName);
                if (baseNameLength > 0 && baseNameLength + 1 < size) {
                    BB_memcpy(buffer, baseName, baseNameLength + 1);
                    length = static_cast<unsigned>(baseNameLength);
                }
            }
        }
    }
    return length;
}

/* 0x18001D41 (stdcall, ret 4): GetFileAttributesA, the directory bit 0x10; the last error is saved and restored */
bool BBSupportFileNames::IsExistingDirectory(const char *path)
{
    bool isDirectory = false;
    if (path != nullptr && path[0] != '\0') {
        DWORD savedLastError = ::GetLastError();
        DWORD attributes = ::GetFileAttributesA(path);
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            isDirectory = true;
        }
        ::SetLastError(savedLastError);
    }
    return isDirectory;
}

/* ---- hook thunks ---- */

const char *CC_STDCALL S4R_BBSupportFileNames_FileNamePart(const char *path)
{
    const char *result = BBSupportFileNames::FileNamePart(path);
    S4R_NO_TAIL_JUMP();
    return result;
}

unsigned CC_STDCALL S4R_BBSupportFileNames_ModuleDirectory(void *module, char *buffer, unsigned size)
{
    unsigned result = BBSupportFileNames::ModuleDirectory(module, buffer, size);
    S4R_NO_TAIL_JUMP();
    return result;
}

unsigned CC_STDCALL S4R_BBSupportFileNames_ModuleBaseName(void *module, char *buffer, unsigned size)
{
    unsigned result = BBSupportFileNames::ModuleBaseName(module, buffer, size);
    S4R_NO_TAIL_JUMP();
    return result;
}

bool CC_STDCALL S4R_BBSupportFileNames_IsExistingDirectory(const char *path)
{
    bool result = BBSupportFileNames::IsExistingDirectory(path);
    S4R_NO_TAIL_JUMP();
    return result;
}

} /* namespace bbsupport */
} /* namespace engine */
