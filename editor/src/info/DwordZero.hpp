/* DwordZero.hpp - zeroes a run of dwords inside a table of S4Editor.exe (the `rep stosd` of the reset functions). */
#ifndef EDITOR_INFO_DWORDZERO_HPP
#define EDITOR_INFO_DWORDZERO_HPP

#include <stdint.h>

namespace editor {
namespace info {

/* Zeroes `count` dwords that start `byteOffset` bytes behind `base`. */
inline void ZeroDwords(void *base, uint32_t byteOffset, uint32_t count) {
    __builtin_memset(static_cast<uint8_t *>(base) + byteOffset, 0, count * 4u);
}

} // namespace info
} // namespace editor

#endif
