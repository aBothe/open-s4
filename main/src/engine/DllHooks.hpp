#ifndef S4R_ENGINE_DLLHOOKS_HPP
#define S4R_ENGINE_DLLHOOKS_HPP

#include "engine/DllHook.hpp"

namespace engine {

/* writes "E9 rel32" over each entry of the loaded DLL, or nothing if the DLL is not at imageBase or any expected
   byte differs; honours S4REBUILD_SKIP=<tag>,<tag> */
bool InstallDllHooks(const char *dllName, uintptr_t imageBase, const DllHook *hooks, unsigned count);

} /* namespace engine */

#endif
