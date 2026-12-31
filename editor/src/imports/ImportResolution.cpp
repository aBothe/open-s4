/* ImportResolution.cpp - see ImportResolution.hpp. */
#include "imports/ImportResolution.hpp"

#include <windows.h>

namespace editor::imports {

uintptr_t ResolveExportAddress(uintptr_t &cache, const char *moduleName, const char *exportName)
{
    if (cache == 0) {
        HMODULE module = GetModuleHandleA(moduleName);
        if (module == nullptr) {
            module = LoadLibraryA(moduleName);
        }
        cache = reinterpret_cast<uintptr_t>(GetProcAddress(module, exportName));
    }
    return cache;
}

} // namespace editor::imports
