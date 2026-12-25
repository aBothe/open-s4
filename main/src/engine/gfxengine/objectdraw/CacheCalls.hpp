/*
 * CacheCalls.hpp - the texture cache and record functions that the helpers of the hardware object draws call, at their
 * original addresses (the hooks there lead to the rebuilt code), so that HelperShadow can replace them.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_CACHECALLS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_CACHECALLS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine {
struct GfxCacheManager;
struct GfxTable40ED8;
}

namespace engine::gfxengine::objectdraw::CacheCalls {

constexpr uint32_t kAddEntry = 0x18C03740, kBltStrips = 0x18C035B0, kLockSurface0 = 0x18C041D0,
                   kLockSurface4 = 0x18C04250, kUnlockSurface0 = 0x18C042D0, kUnlockSurface4 = 0x18C04330,
                   kSetPair = 0x18C04F20, kAppend = 0x18C0C510, kFlush = 0x18C0C320;

using AddEntryProc = uint32_t(CC_THISCALL *)(GfxCacheManager *, float, float, int32_t, int32_t, uint32_t, uint8_t,
                                             uint32_t *, uint32_t *);
using BltStripsProc = uint32_t(CC_THISCALL *)(GfxCacheManager *, int32_t, int32_t, int32_t, int32_t, int32_t, uint8_t);
using LockProc = uint32_t(CC_THISCALL *)(GfxCacheManager *, uint32_t *, uint32_t *);
using UnlockProc = uint32_t(CC_THISCALL *)(GfxCacheManager *);
using SetPairProc = void(CC_THISCALL *)(GfxTable40ED8 *, uint32_t, uint8_t, uint8_t);
using AppendProc = void(CC_CDECL *)(uint32_t, uint32_t, uint32_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t);
using FlushProc = void(CC_CDECL *)();

inline const AddEntryProc AddEntry = reinterpret_cast<AddEntryProc>(kAddEntry);
inline const BltStripsProc BltStrips = reinterpret_cast<BltStripsProc>(kBltStrips);
inline const LockProc LockSurface0 = reinterpret_cast<LockProc>(kLockSurface0);
inline const LockProc LockSurface4 = reinterpret_cast<LockProc>(kLockSurface4);
inline const UnlockProc UnlockSurface0 = reinterpret_cast<UnlockProc>(kUnlockSurface0);
inline const UnlockProc UnlockSurface4 = reinterpret_cast<UnlockProc>(kUnlockSurface4);
inline const SetPairProc SetPair = reinterpret_cast<SetPairProc>(kSetPair);
inline const AppendProc Append = reinterpret_cast<AppendProc>(kAppend);
inline const FlushProc Flush = reinterpret_cast<FlushProc>(kFlush);

} /* namespace engine::gfxengine::objectdraw::CacheCalls */

#endif
