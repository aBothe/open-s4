#ifndef ENGINE_EXE_IMAGE_HPP
#define ENGINE_EXE_IMAGE_HPP

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Addresses of S4_Main.exe that are resolved when the DLL loads (docs/independence.md).
 *
 * EXE_ADDRESS(a) takes an address of the 2.50.1516 exe and yields it for the running game. It compiles to a dword inside
 * a placeholder array of the DLL, which the DLL's base relocations list; ExeImage.cpp rewrites those dwords before any
 * other initialiser runs.
 */
namespace engine {

inline constexpr uintptr_t kExeImageBase = 0x400000;
inline constexpr size_t    kExeImageSize = 0x636000; /* SizeOfImage of 2.50.1516 */

} // namespace engine

extern "C" uint8_t S4R_ExeImage[engine::kExeImageSize];

namespace engine {

/* the empty asm hides the constant from the compiler: a call to it stays indirect (a relative call has no relocation) */
inline __attribute__((always_inline)) uintptr_t ExeAddress(uintptr_t address)
{
    uint8_t *placeholder = S4R_ExeImage + (address - kExeImageBase);
    __asm__("" : "+r"(placeholder));
    return reinterpret_cast<uintptr_t>(placeholder);
}

} // namespace engine

#define EXE_ADDRESS(address) (::engine::ExeAddress(address))

#endif
