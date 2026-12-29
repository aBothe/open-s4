/* engine/IVideoEngine.hpp - part of the address map of S4_Main.exe, see s4.h */
#ifndef S4R_IVIDEOENGINE_HPP
#define S4R_IVIDEOENGINE_HPP

#include "msvc6.h"
#include "engine/videoengine/RebuiltVideoEngine.hpp"

/* VideoEngine.dll (Bink based): plays a .bik file into a surface of the graphics engine. The object is allocated by the game
 * (1 byte in the original); the engine behind it is videoengine::RebuiltVideoEngine. */
namespace engine {
class IVideoEngine {
public:
    static IVideoEngine * &Current() { static IVideoEngine *value{}; return value; } /* 0xA32A18 (g_pVideoEngine) */
    IVideoEngine *Construct()
    {
        Engine().Construct();
        return this;
    }
    void Destruct() { Engine().Destruct(); }
    bool Init(unsigned digitalDriver) { return Engine().Init(digitalDriver); }
    bool StartVideo(const char *file, unsigned width, unsigned height) { return Engine().StartVideo(file, width, height); }
    void StopVideo() { Engine().StopVideo(); }
    bool IsReadyForNextFrame() { return Engine().IsReadyForNextFrame(); }
    bool RenderToSurface(uint16_t *surface, unsigned pitch) { return Engine().RenderToSurface(surface, pitch); }
    void Set_555_GfxMode() { Engine().Set_555_GfxMode(); }
    void Set_565_GfxMode() { Engine().Set_565_GfxMode(); }

private:
    videoengine::RebuiltVideoEngine &Engine() { return *reinterpret_cast<videoengine::RebuiltVideoEngine *>(this); }
};
}

#endif
