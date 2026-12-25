/*
 * HardwareHelpers.hpp - the three helpers of the hardware object draws, called at their original addresses so that
 * HardwareShadow can record the calls. The C++ ports (ObjectDrawHardwareCachedPicture, ObjectDrawHardwareBlit,
 * ObjectDrawCacheEntry) are not hooked yet.
 */
#ifndef S4R_ENGINE_GFXENGINE_OBJECTDRAW_HARDWAREHELPERS_HPP
#define S4R_ENGINE_GFXENGINE_OBJECTDRAW_HARDWAREHELPERS_HPP

#include <stdint.h>
#include "msvc6.h"

namespace engine::gfxengine::objectdraw::HardwareHelpers {

constexpr uint32_t kCachedPicture = 0x18C0BCB0, kBlit = 0x18C0B5C0, kCacheEntry = 0x18C0AC40;

/* the signatures are those of the ports' Run / Draw */
using CachedPictureProc = uint8_t(CC_CDECL *)(uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t,
                                              uint32_t, uint32_t, uint32_t, uint32_t, uint32_t);
using BlitProc = void(CC_CDECL *)(uint32_t, uint16_t *, const uint8_t *, int32_t, int32_t, float, float, uint32_t,
                                  uint32_t, int32_t, int32_t, int32_t, int32_t, uint8_t);
using CacheEntryProc = void(CC_CDECL *)(uint32_t, uint16_t *, const uint8_t *, int32_t, int32_t, float, float, uint32_t,
                                        uint8_t, uint8_t, uint8_t);

inline const CachedPictureProc CachedPicture = reinterpret_cast<CachedPictureProc>(kCachedPicture);
inline const BlitProc Blit = reinterpret_cast<BlitProc>(kBlit);
inline const CacheEntryProc CacheEntry = reinterpret_cast<CacheEntryProc>(kCacheEntry);

} /* namespace engine::gfxengine::objectdraw::HardwareHelpers */

#endif
