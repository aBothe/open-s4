#ifndef S4R_ENGINE_DLLHOOKS_HPP
#define S4R_ENGINE_DLLHOOKS_HPP

#include "engine/DllHook.hpp"

namespace engine {

/* writes "E9 rel32" over each entry of the loaded DLL, or nothing if the DLL is not at imageBase or any expected
   byte differs; honours S4REBUILD_SKIP=<tag>,<tag> */
bool InstallDllHooks(const char *dllName, uintptr_t imageBase, const DllHook *hooks, unsigned count);

/* Points the import slots of `module` (NULL: the game) that name dllName at other functions, in memory only.
   replacementOf gets the address the slot holds and returns the new one, or NULL to leave the slot; redirected is called
   for each slot that was changed. Returns the number of slots changed and stores the number of slots in *total. */
unsigned RedirectImports(const char *module, const char *dllName, void *(*replacementOf)(uintptr_t original, const void *context),
                         const void *context, void (*redirected)(uintptr_t original, const void *context), unsigned *total);

} /* namespace engine */

#endif
