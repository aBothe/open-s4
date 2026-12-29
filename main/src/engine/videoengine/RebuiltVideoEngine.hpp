/*
 * RebuiltVideoEngine.hpp - engine::videoengine::RebuiltVideoEngine, the interface of VideoEngine.dll (image base 0x19400000,
 * engine/IVideoEngine.hpp is the game's view of it). The game allocates one byte for the object and the engine keeps the real
 * state in one VideoPlayer. The exports ignore `this` and work on that one.
 * The constructor (0x19401104) is ported (Construct): its SEH frame is the UnwindGuard below, whose only action is a delete
 * of the new block when the body is left by a throw.
 */
#ifndef S4R_VIDEOENGINE_REBUILTVIDEOENGINE_HPP
#define S4R_VIDEOENGINE_REBUILTVIDEOENGINE_HPP

#include "msvc6.h"
#include "engine/videoengine/VideoPlayer.hpp"

namespace engine {
namespace videoengine {

class RebuiltVideoEngine {
public:
    uint8_t marker; /* +0x00: the one byte of the game's object, copied by operator= only */

    /* the open movie object (0x19403010 in the DLL), set by the constructor, cleared by the destructor */
    static VideoPlayer *&Current() { return s_player; }
    /* the game has no Miles driver when its sound engine is replaced: Bink then plays through DirectSound */
    static void UseDirectSound() { s_directSound = true; }

    /* 0x194010FE (stdcall, no arguments): the interface version, 0x97 */
    static unsigned GetVideoInterfaceVersion();
    /* 0x19401141 (thiscall, plain ret): destructor: closes and deletes the player, clears the global */
    void Destruct();
    /* 0x19401172 (stdcall, ret 8): Init(digitalDriver): false for 0, otherwise sets the sound system and returns true */
    bool Init(unsigned digitalDriver);
    /* 0x19401075 (stdcall, ret 4, no `this`): BinkSetSoundSystem(BinkOpenMiles, driver) */
    static void SetSoundDriver(unsigned driver);
    /* 0x19401191 (stdcall, ret 0x10): StartVideo(file, width, height) */
    bool StartVideo(const char *file, unsigned width, unsigned height);
    /* 0x194011AB (stdcall, ret 4): StopVideo, closes the movie and returns true */
    bool StopVideo();
    /* 0x194011BB (stdcall, ret 4): the height of the open movie */
    int GetVideoHeight();
    /* 0x194011C9 (stdcall, ret 4): the width of the open movie */
    int GetVideoWidth();
    /* 0x194011D7 (stdcall, ret 0xC): RenderToSurface(surface, pitch) */
    bool RenderToSurface(uint16_t *surface, unsigned pitch);
    /* 0x194011ED (stdcall, ret 4) */
    void Set_555_GfxMode();
    /* 0x194011FB (stdcall, ret 4) */
    void Set_565_GfxMode();
    /* 0x19401209 (stdcall, ret 4) */
    bool IsReadyForNextFrame();
    /* 0x19401104 (thiscall, ret 0, returns this): the constructor. Allocates the VideoPlayer (operator new(8)), constructs it
       (VideoPlayer::Construct, 0x19401000) and stores it in the global. The listing's unwind action (FuncInfo 0x19402080, state
       0 -> -1) deletes the block when a throw leaves the body after the allocation. */
    RebuiltVideoEngine *Construct();

    /* 0x19401217 (thiscall, ret 4): operator=, copies the one byte of src and returns this */
    RebuiltVideoEngine *Assign(const RebuiltVideoEngine *src);

private:
    static inline VideoPlayer *s_player = nullptr;
    static inline bool s_directSound = false;
};

static_assert(sizeof(RebuiltVideoEngine) == 1, "RebuiltVideoEngine is the game's one-byte object");
static_assert(offsetof(RebuiltVideoEngine, marker) == 0x00, "RebuiltVideoEngine::marker");

} /* namespace videoengine */
} /* namespace engine */

#endif
