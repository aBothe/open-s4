#ifndef ENGINE_EXE_IMAGE_HPP
#define ENGINE_EXE_IMAGE_HPP

#include <stddef.h>
#include <stdint.h>

/**
 * @brief Addresses of S4_Main.exe that are resolved when the DLL loads (docs/independence.md).
 *
 * EXE_ADDRESS(a) takes an address of the 2.50.1516 exe and yields it for the running game. It compiles to a dword inside
 * a placeholder array of the DLL, which the DLL's base relocations list; ExeImage.cpp rewrites those dwords before any
 * other initialiser runs. A direct call to such a constant is a relative call into the array; the array is filled with
 * hlt instructions and the first one hit is replaced by a jump to the function.
 */
struct _EXCEPTION_RECORD;

namespace engine {

inline constexpr uintptr_t kExeImageBase = 0x400000;
inline constexpr size_t    kExeImageSize = 0x636000; /* SizeOfImage of 2.50.1516 */

enum class ExeBuild {
    Reference, /* 2.50.1516 */
    Mapped,    /* a build with an address table (engine/versions) */
    Unknown    /* no table: nothing may be installed */
};
ExeBuild RunningExeBuild();

/* the running game's address of an address of 2.50.1516 that the table lists; 0 if it does not */
uintptr_t ResolveExeAddress(uintptr_t address);

/* how many relocated address constants of the DLL have no address in the running game */
size_t UnresolvedExeAddresses();

/* an exception that only asks for a direct call into the array to be redirected: no fault */
bool IsPendingRedirect(const _EXCEPTION_RECORD *record);

} // namespace engine

extern "C" uint8_t S4R_ExeImage[engine::kExeImageSize];

/* an address constant, so static data that holds it needs no initialiser to run */
#define EXE_ADDRESS(address) (reinterpret_cast<uintptr_t>(S4R_ExeImage + ((address) - 0x400000)))

#endif
