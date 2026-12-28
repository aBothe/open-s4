#ifndef ENGINE_EXE_WIPE_HPP
#define ENGINE_EXE_WIPE_HPP

#include <stdint.h>

namespace engine {

/**
 * @brief The wipe test (S4REBUILD_WIPE=1, docs/independence.md): the body of a rebuilt function of the exe becomes int3,
 * so that original code still reached shows up. Only for 2.50.1516.
 */
class ExeWipe {
public:
    /* fills the function at hook (behind its 5-byte jump, up to the next function start); returns the bytes filled */
    static unsigned WipeBody(uintptr_t hook);
};

} // namespace engine

#endif
