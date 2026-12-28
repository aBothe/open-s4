/*
 * SoundEngineImports.hpp - the import slots and the original allocator entries that the voice chat classes of SoundEngine.dll
 * (image base 0x19000000) call. Slot addresses are the DLL's IAT cells; the loader writes the target into each cell, so the
 * cell is read at each call. Names of the Miles (mss32.dll) imports follow the import names in the DLL.
 */
#ifndef S4R_SOUNDENGINE_SOUNDENGINEIMPORTS_HPP
#define S4R_SOUNDENGINE_SOUNDENGINEIMPORTS_HPP

#include <stddef.h>
#include <stdint.h>
#include "msvc6.h"

namespace engine::soundengine {

/* the function behind an IAT cell */
template <typename Function>
Function ImportAt(uintptr_t slot)
{
    return reinterpret_cast<Function>(*reinterpret_cast<void *const *>(slot));
}

/* operator new (0x190046EE, cdecl) and operator delete (0x1900468C, cdecl) of the game */
inline void *AllocateBlock(size_t size) { return reinterpret_cast<void *(CC_CDECL *)(size_t)>(0x190046EE)(size); }
inline void FreeBlock(void *block) { reinterpret_cast<void(CC_CDECL *)(void *)>(0x1900468C)(block); }

} // namespace engine::soundengine

#endif
