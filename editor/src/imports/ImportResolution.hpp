/* ImportResolution.hpp - how the editor finds the functions of the game's DLLs (GfxEngine.dll, BB_Support.dll,
 * MapGenerator.dll). The Windows system DLLs are called directly and linked; these are resolved by their exported name the
 * first time they are used, and the address is kept in the caller's cache (0 until then). */
#pragma once

#include <stdint.h>

namespace editor::imports {

/* the address of the export `exportName` (the C++ name as the importing exe spells it) of `moduleName`; the module is loaded
 * if it is not in the process yet. Returns the cached address on later calls. */
uintptr_t ResolveExportAddress(uintptr_t &cache, const char *moduleName, const char *exportName);

/* the export as a function pointer of the given type; the caller casts nothing and keeps the cache in a static local */
template <class Function> Function ResolvedFunction(uintptr_t &cache, const char *moduleName, const char *exportName)
{
    return reinterpret_cast<Function>(ResolveExportAddress(cache, moduleName, exportName));
}

} // namespace editor::imports
