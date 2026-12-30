/*
 * WrapperTrace.hpp - trace and switch of the vtable-slot wrappers that call a member directly (not part of the original).
 *
 * A wrapper starts with S4R_COUNT_WRAPPER and takes the vtable route when S4R_WRAPPER_VIRTUAL is true. Both come before
 * the member call: nothing may run after it, because a slot's body can leave a result in eax that the wrapper's type does
 * not declare and a caller of the original reads (CEffects::PopRing through UpdateCells). For the same reason the members
 * called directly are noinline.
 *
 * S4R_COUNT_WRAPPERS=1 (default 0): each call is counted, the counts are logged when the DLL detaches. No line per call.
 * S4R_COMPARE_EXE=1 (default 1): S4REBUILD_SKIP switches a wrapper back to the vtable call, when it names the hook of the
 * slot's body or the wrapper itself ("wrapper:CEffects::CallPopRing"). Set it to 0 at the final switch and remove the
 * branches.
 * Both are set at build time: $env:S4R_DEFINES='-DS4R_COUNT_WRAPPERS=1' before build.cmd.
 */
#ifndef S4R_WRAPPERTRACE_HPP
#define S4R_WRAPPERTRACE_HPP

#include <stdint.h>
#include "WrapperId.hpp"

#ifndef S4R_COUNT_WRAPPERS
#define S4R_COUNT_WRAPPERS 0
#endif
#ifndef S4R_COMPARE_EXE
#define S4R_COMPARE_EXE 1
#endif

namespace hooks {

constexpr int kWrapperCount = static_cast<int>(WrapperId::Count);

#if S4R_COUNT_WRAPPERS
inline uint32_t g_wrapperCounts[kWrapperCount];
#define S4R_COUNT_WRAPPER(id) (++::hooks::g_wrapperCounts[static_cast<int>(::hooks::WrapperId::id)])
#else
#define S4R_COUNT_WRAPPER(id) ((void)0)
#endif

#if S4R_COMPARE_EXE
inline bool g_wrapperVirtual[kWrapperCount];
#define S4R_WRAPPER_VIRTUAL(id) (::hooks::g_wrapperVirtual[static_cast<int>(::hooks::WrapperId::id)])
#else
#define S4R_WRAPPER_VIRTUAL(id) false
#endif

/* the hook name of the body of the wrapper's slot, and the wrapper's name for S4REBUILD_SKIP */
inline const char *WrapperTarget(int i)
{
    static constexpr const char *targets[kWrapperCount] = {
#define S4R_WRAPPER_TARGET(id, target, name) target,
        S4R_WRAPPERS(S4R_WRAPPER_TARGET)
#undef S4R_WRAPPER_TARGET
    };
    return targets[i];
}

inline const char *WrapperName(int i)
{
    static constexpr const char *names[kWrapperCount] = {
#define S4R_WRAPPER_NAME(id, target, name) name,
        S4R_WRAPPERS(S4R_WRAPPER_NAME)
#undef S4R_WRAPPER_NAME
    };
    return names[i];
}

} // namespace hooks

#endif
