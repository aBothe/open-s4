/*
 * CSoundManager_Fade.cpp - the two fades of CSoundManager (SoundManager.cpp of the original):
 *
 *   0x4F4520  CrossFade (thiscall, four arguments; ret 0x10; returns the new handle in eax, or 0)
 *   0x4F45C0  FadeInSound (thiscall, four arguments; ret 0x10; returns the handle in eax, or 0)
 *
 * Nothing in the game calls them (see CSoundManager.cpp). The original's control flow is kept step by step.
 * Not known: what the first argument of CrossFade means. The original uses it both as the handle it fades
 * out (ISoundEngine::Fade) and as the index of a name table (0x5F443C, 8-byte entries) that it reads the
 * SOUND_VOLUMES key from; the name is kept as "first" until a caller shows which one it is.
 */
#include "resources/CSoundManager.hpp"
#include "engine/ISoundEngine.hpp"
#include "config/CConfigManager.hpp"
#include "s4.h"
#include "msvc6.h"

namespace {
/* 0x5F443C: a pointer to a name at [index * 8] (read as dwords [index * 2]), used as the key of SOUND_VOLUMES */
const char *const *CrossFadeKeys() { return reinterpret_cast<const char *const *>(EXE_ADDRESS(0x005F443C)); }
const int kCentrePan = 0x40;        /* the pan of the centre, as m_pan (0x40 = centre) */
const int kFullPlayVolume = 100;    /* the argument a of PlaySoundFX that PlaySoundFXAt also passes */
}

namespace resources {

/* 0x4F4520 (thiscall, four arguments: first, soundId, targetVolume, fadeTime; ret 0x10; returns eax = the new handle, or 0) */
unsigned CSoundManager::CrossFade(unsigned first, unsigned soundId, int targetVolume, int fadeTime)
{
    if (engine::ISoundEngine::Current() == nullptr) {
        return 0;
    }
    unsigned newHandle = PlaySoundFX(soundId, 0, kCentrePan, kFullPlayVolume, 1);
    if (newHandle == 0) {
        S4R_Trace("SoundManager::CrossFade : Failed to play new sound");
        return 0;
    }
    engine::ISoundEngine::Current()->Fade(first, 0, fadeTime);
    int sampleVolume = config::CConfigManager::Current()->GetInt("SOUND_VOLUMES", CrossFadeKeys()[first * 2], 0);
    int level = CalcVolume(m_soundVolume, sampleVolume, targetVolume);
    engine::ISoundEngine::Current()->Fade(newHandle, level, fadeTime);
    return newHandle;
}

/* 0x4F45C0 (thiscall, four arguments: soundId, startVolume, targetVolume, fadeTime; ret 0x10; returns eax = the handle, or 0) */
unsigned CSoundManager::FadeInSound(unsigned soundId, int startVolume, int targetVolume, int fadeTime)
{
    if (engine::ISoundEngine::Current() == nullptr) {
        return 0;
    }
    unsigned handle = PlaySoundFX(soundId, startVolume, m_pan, kFullPlayVolume, 1);
    if (handle == 0) {
        S4R_Trace("CSounManager::FadeInSound : Failed to play sound %s", S4R_CSoundManager_SoundName(soundId));
        return 0;
    }
    int level = CalcVolume(m_soundVolume, m_sampleVolumes[soundId], targetVolume);
    if (engine::ISoundEngine::Current()->Fade(handle, level, fadeTime)) {
        return handle;
    }
    S4R_Trace("CSounManager::FadeInSound : Failed to fade sound.");
    return 0;
}

} /* namespace resources */

/* ------------------------------------------------------------------------ */

unsigned CC_THISCALL S4R_CSoundManager_CrossFade(resources::CSoundManager *self, unsigned first, unsigned soundId, int targetVolume, int fadeTime)
{
    unsigned handle = self->CrossFade(first, soundId, targetVolume, fadeTime);
    S4R_NO_TAIL_JUMP();
    return handle;
}

unsigned CC_THISCALL S4R_CSoundManager_FadeInSound(resources::CSoundManager *self, unsigned soundId, int startVolume, int targetVolume, int fadeTime)
{
    unsigned handle = self->FadeInSound(soundId, startVolume, targetVolume, fadeTime);
    S4R_NO_TAIL_JUMP();
    return handle;
}
