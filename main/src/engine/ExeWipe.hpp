#ifndef ENGINE_EXE_WIPE_HPP
#define ENGINE_EXE_WIPE_HPP

#include <stddef.h>
#include <stdint.h>

namespace engine {

/**
 * @brief The wipe test (S4REBUILD_WIPE, docs/independence.md): every function of the exe that is not on the allow list
 * (engine/versions/Allow1516.inc) becomes int3, behind the jump where it is hooked. Only for 2.50.1516.
 *
 * S4REBUILD_WIPE=1 leaves a hit to the crash logger. S4REBUILD_WIPE=learn restores the function, logs it once and goes
 * on, to find what the allow list is missing.
 */
class ExeWipe {
public:
    /* hooked: the addresses whose first 5 bytes are a hook's jump, in any order; returns the bytes filled */
    static unsigned WipeAll(const uintptr_t *hooked, size_t count, bool learn);
};

} // namespace engine

#endif
