/*
 * BBSupportFileNames.hpp - engine::bbsupport::BBSupportFileNames: the path helpers of BB_Support.dll (image base 0x18000000).
 * No class owns these functions in the listing (no this, no fields); the name is a guess from what they do (file name part of a
 * path, module path, directory test). They are static members so that they can be hooked with the thunks below.
 */
#ifndef S4R_ENGINE_BBSUPPORT_BBSUPPORTFILENAMES_HPP
#define S4R_ENGINE_BBSUPPORT_BBSUPPORTFILENAMES_HPP

#include "msvc6.h"

namespace engine {
namespace bbsupport {

class BBSupportFileNames {
public:
    /* 0x18001C18 (stdcall, one argument: the path; ret 4): the part after the last '\' or '/'; the whole path when the only separator
       is at index 0 or there is none; null when the part would be empty (a separator at the last character or an empty path) */
    static const char *FileNamePart(const char *path);
    /* 0x18001C63 (stdcall, module, buffer, size; ret 0xC): GetModuleFileNameA into buffer, then cuts the file name off (the buffer
       keeps the separator); returns the length of the directory without the separator, 0 when the cut is not possible */
    static unsigned ModuleDirectory(void *module, char *buffer, unsigned size);
    /* 0x18001CBF (stdcall, module, buffer, size; ret 0xC): copies the file name of the module (without its directory) into buffer;
       returns its length, 0 when it does not fit or the module has no name */
    static unsigned ModuleBaseName(void *module, char *buffer, unsigned size);
    /* 0x18001D41 (stdcall, one argument: the path; ret 4): true when the path is an existing directory; keeps the last error */
    static bool IsExistingDirectory(const char *path);
};

/* the hook thunks: each keeps the calling convention and the ret N of its original entry */
const char *CC_STDCALL S4R_BBSupportFileNames_FileNamePart(const char *path);
unsigned CC_STDCALL S4R_BBSupportFileNames_ModuleDirectory(void *module, char *buffer, unsigned size);
unsigned CC_STDCALL S4R_BBSupportFileNames_ModuleBaseName(void *module, char *buffer, unsigned size);
bool CC_STDCALL S4R_BBSupportFileNames_IsExistingDirectory(const char *path);

} /* namespace bbsupport */
} /* namespace engine */

#endif
