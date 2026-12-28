/* engine/IVideoEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IVIDEOENGINE_HPP
#define S4R_IVIDEOENGINE_HPP

#include "msvc6.h"

/* VideoEngine.dll (Bink based): plays a .bik file into a surface of the graphics engine. The object is allocated by
 * the game (1 byte in the original) and built by the imported constructor. */
namespace engine {
class IVideoEngine {
public:
    static IVideoEngine *&Current() { return GAME_VAR(IVideoEngine *, EXE_ADDRESS(0x00A32A18)); } /* the pointer at 0xA32A18 (g_pVideoEngine) */
    IVideoEngine *Construct()                       /* ??0IVideoEngine@@QAE@XZ */
    {
        ((void (CC_THISCALL *)(IVideoEngine *))IAT_PTR(EXE_ADDRESS(0x005C1930)))(this);
        return this;
    }
    void Destruct() { ((void (CC_THISCALL *)(IVideoEngine *))IAT_PTR(EXE_ADDRESS(0x005C191C)))(this); } /* ??1IVideoEngine@@QAE@XZ */
    bool Init(unsigned digitalDriver) { return ((bool (CC_STDCALL *)(IVideoEngine *, unsigned))IAT_PTR(EXE_ADDRESS(0x005C192C)))(this, digitalDriver); }
    bool StartVideo(const char *file, unsigned width, unsigned height)
    {
        return ((bool (CC_STDCALL *)(IVideoEngine *, const char *, unsigned, unsigned))IAT_PTR(EXE_ADDRESS(0x005C1924)))(this, file, width, height);
    }
    void StopVideo() { ((void (CC_STDCALL *)(IVideoEngine *))IAT_PTR(EXE_ADDRESS(0x005C193C)))(this); }
    bool IsReadyForNextFrame() { return ((bool (CC_STDCALL *)(IVideoEngine *))IAT_PTR(EXE_ADDRESS(0x005C1938)))(this); }
    bool RenderToSurface(uint16_t *surface, unsigned pitch)
    {
        return ((bool (CC_STDCALL *)(IVideoEngine *, uint16_t *, unsigned))IAT_PTR(EXE_ADDRESS(0x005C1934)))(this, surface, pitch);
    }
    void Set_555_GfxMode() { ((void (CC_STDCALL *)(IVideoEngine *))IAT_PTR(EXE_ADDRESS(0x005C1920)))(this); }
    void Set_565_GfxMode() { ((void (CC_STDCALL *)(IVideoEngine *))IAT_PTR(EXE_ADDRESS(0x005C1928)))(this); }
};
}

#endif
