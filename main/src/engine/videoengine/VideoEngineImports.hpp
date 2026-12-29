/*
 * VideoEngineImports.hpp - the functions of binkw32.dll that the video engine uses, fetched by name. binkw32.dll is loaded on
 * the first use.
 */
#ifndef S4R_VIDEOENGINE_VIDEOENGINEIMPORTS_HPP
#define S4R_VIDEOENGINE_VIDEOENGINEIMPORTS_HPP

#include "msvc6.h"
#include "engine/videoengine/BinkHandle.hpp"

namespace engine {
namespace videoengine {

class VideoEngineImports {
public:
    static BinkHandle *BinkOpen(const char *file, unsigned flags)
    {
        return reinterpret_cast<BinkHandle *(CC_STDCALL *)(const char *, unsigned)>(Address("_BinkOpen@8"))(file, flags);
    }
    static void BinkClose(BinkHandle *bink) { OfHandle("_BinkClose@4")(bink); }
    /* nonzero while the next frame is still being decoded */
    static int BinkWait(BinkHandle *bink)
    {
        return reinterpret_cast<int (CC_STDCALL *)(BinkHandle *)>(Address("_BinkWait@4"))(bink);
    }
    static void BinkDoFrame(BinkHandle *bink) { OfHandle("_BinkDoFrame@4")(bink); }
    static void BinkNextFrame(BinkHandle *bink) { OfHandle("_BinkNextFrame@4")(bink); }
    static void BinkCopyToBuffer(BinkHandle *bink, void *dest, int destPitch, unsigned destHeight, unsigned destX, unsigned destY,
                                 unsigned flags)
    {
        reinterpret_cast<void (CC_STDCALL *)(BinkHandle *, void *, int, unsigned, unsigned, unsigned, unsigned)>(
            Address("_BinkCopyToBuffer@28"))(bink, dest, destPitch, destHeight, destX, destY, flags);
    }
    static void BinkSetSoundSystem(void *open, unsigned param)
    {
        reinterpret_cast<void (CC_STDCALL *)(void *, unsigned)>(Address("_BinkSetSoundSystem@8"))(open, param);
    }
    /* passed to BinkSetSoundSystem, not called */
    static void *BinkOpenMilesAddress() { return Address("_BinkOpenMiles@4"); }
    static void *BinkOpenDirectSoundAddress() { return Address("_BinkOpenDirectSound@4"); }

private:
    static void *Address(const char *name); /* VideoEngineImports.cpp */
    static void (CC_STDCALL *OfHandle(const char *name))(BinkHandle *)
    {
        return reinterpret_cast<void (CC_STDCALL *)(BinkHandle *)>(Address(name));
    }
};

} /* namespace videoengine */
} /* namespace engine */

#endif
