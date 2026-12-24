/*
 * VideoEngineImports.hpp - the imports of VideoEngine.dll (image base 0x19400000), called through the DLL's own import address
 * table, so the very same binkw32.dll and msvcrt.dll code runs as in the original. Slot addresses are from the import table.
 */
#ifndef S4R_VIDEOENGINE_VIDEOENGINEIMPORTS_HPP
#define S4R_VIDEOENGINE_VIDEOENGINEIMPORTS_HPP

#include "msvc6.h"
#include "engine/videoengine/BinkHandle.hpp"

namespace engine {
namespace videoengine {

class VideoEngineImports {
public:
    /* binkw32.dll */
    /* 0x19402050: BinkOpen(file, flags) */
    static BinkHandle *BinkOpen(const char *file, unsigned flags)
    {
        return ((BinkHandle * (CC_STDCALL *)(const char *, unsigned))IAT_PTR(0x19402050))(file, flags);
    }
    /* 0x19402040: BinkClose(bink) */
    static void BinkClose(BinkHandle *bink) { ((void (CC_STDCALL *)(BinkHandle *))IAT_PTR(0x19402040))(bink); }
    /* 0x19402034: BinkWait(bink), nonzero while the next frame is still being decoded */
    static int BinkWait(BinkHandle *bink) { return ((int (CC_STDCALL *)(BinkHandle *))IAT_PTR(0x19402034))(bink); }
    /* 0x1940203C: BinkDoFrame(bink) */
    static void BinkDoFrame(BinkHandle *bink) { ((void (CC_STDCALL *)(BinkHandle *))IAT_PTR(0x1940203C))(bink); }
    /* 0x19402030: BinkNextFrame(bink) */
    static void BinkNextFrame(BinkHandle *bink) { ((void (CC_STDCALL *)(BinkHandle *))IAT_PTR(0x19402030))(bink); }
    /* 0x19402038: BinkCopyToBuffer(bink, dest, destPitch, destHeight, destX, destY, flags) */
    static void BinkCopyToBuffer(BinkHandle *bink, void *dest, int destPitch, unsigned destHeight, unsigned destX, unsigned destY,
                                 unsigned flags)
    {
        ((void (CC_STDCALL *)(BinkHandle *, void *, int, unsigned, unsigned, unsigned, unsigned))IAT_PTR(0x19402038))(
            bink, dest, destPitch, destHeight, destX, destY, flags);
    }
    /* 0x19402044: BinkSetSoundSystem(open, param) */
    static void BinkSetSoundSystem(void *open, unsigned param)
    {
        ((void (CC_STDCALL *)(void *, unsigned))IAT_PTR(0x19402044))(open, param);
    }
    /* the value of the slot 0x19402048 (BinkOpenMiles): the function itself is passed to BinkSetSoundSystem, not called */
    static void *BinkOpenMilesAddress() { return IAT_PTR(0x19402048); }

    /* msvcrt.dll */
    /* 0x19402008: operator new (??2@YAPAXI@Z), cdecl */
    static void *New(unsigned size) { return ((void *(CC_CDECL *)(unsigned))IAT_PTR(0x19402008))(size); }
    /* 0x19402020: operator delete (??3@YAXPAX@Z), cdecl */
    static void Delete(void *block) { ((void (CC_CDECL *)(void *))IAT_PTR(0x19402020))(block); }
};

} /* namespace videoengine */
} /* namespace engine */

#endif
