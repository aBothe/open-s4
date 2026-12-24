/*
 * ISoundEngine.hpp - the exported ISoundEngine interface of SoundEngine.dll (image base 0x19000000, namespace
 * engine::soundengine).
 *
 * The DLL's engine object (SoundEngineCore, global 0x19007264) is not an ISoundEngine: the exports are thunks that load that
 * global and call the internal functions at their original addresses (see ISoundEngine.cpp). The interface's own vtable is
 * 0x190051B0 (??_7ISoundEngine@@6B@), stored by the exported constructor, destructor and copy constructor.
 */
#ifndef S4R_SOUNDENGINE_ISOUNDENGINE_HPP
#define S4R_SOUNDENGINE_ISOUNDENGINE_HPP

#include <stdint.h>

namespace engine::soundengine {

class ISoundEngine {
public:
    /* ??_7ISoundEngine@@6B@ */
    static constexpr uintptr_t kVTable = 0x190051B0;
};

} // namespace engine::soundengine

#endif
