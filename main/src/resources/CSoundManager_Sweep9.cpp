/**
 * @file CSoundManager_Sweep9.cpp
 * @brief three CSoundManager functions that no code calls: a looping GUI sound, a fade of one sound and the pause of the playback.
 * Each is rebuilt from its listing and checked by reading only (no build or game run in this sweep).
 */
#include "msvc6.h"
#include "resources/CSoundManager.hpp"
#include "engine/ISoundEngine.hpp"

namespace resources {

/* 0x4F3660 (thiscall, one stack argument: the sound id; ret 4; returns the engine's handle, 0 for id 0). It is PlaySoundFX with
   volume 100, the pan of the dword at +0 (m_pan, read before the call as the original does), a = 100 and loop = 1. */
unsigned CSoundManager::PlayLoopingGuiSound(unsigned id)
{
    if (id == 0)
        return 0;
    return PlaySoundFX(id, 100, m_pan, 100, 1);
}

/* 0x4F4660 (stdcall, three stack arguments: handle, volume, ms; ret 0xC; returns al): the sound engine's Fade, or false when there
   is no sound engine. */
bool CSoundManager::FadeSound(unsigned handle, int volume, int ms)
{
    if (!engine::ISoundEngine::Current())
        return false;
    return engine::ISoundEngine::Current()->Fade(handle, volume, ms);
}

/* 0x4F4AE0 (stdcall, one stack argument: the pause flag; ret 4): the sound engine's PausePlayback when there is a sound engine. */
void CSoundManager::PausePlayback(bool pause)
{
    if (engine::ISoundEngine::Current())
        engine::ISoundEngine::Current()->PausePlayback(pause);
}

} /* namespace resources */

/* 0x4F3660: thunk to CSoundManager::PlayLoopingGuiSound (thiscall, one stack argument; ret 4; returns the handle) */
unsigned CC_THISCALL S4R_CSoundManager_PlayLoopingGuiSound_4F3660(resources::CSoundManager *self, unsigned id)
{
    const unsigned handle = self->PlayLoopingGuiSound(id);
    S4R_NO_TAIL_JUMP();
    return handle;
}

/* 0x4F4660: thunk to CSoundManager::FadeSound (stdcall, three stack arguments; ret 0xC; returns al) */
bool CC_STDCALL S4R_CSoundManager_FadeSound_4F4660(unsigned handle, int volume, int ms)
{
    const bool faded = resources::CSoundManager::FadeSound(handle, volume, ms);
    S4R_NO_TAIL_JUMP();
    return faded;
}

/* 0x4F4AE0: thunk to CSoundManager::PausePlayback (stdcall, one stack argument; ret 4) */
void CC_STDCALL S4R_CSoundManager_PausePlayback_4F4AE0(bool pause)
{
    resources::CSoundManager::PausePlayback(pause);
    S4R_NO_TAIL_JUMP();
}
