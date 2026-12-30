/* engine/ISoundEngine.hpp - the sound engine the game holds: music streams in playlists, samples from memory and speech
 * files. The original was a class of SoundEngine.dll (Miles based); the work is done by engine::audio::MiniaudioSoundEngine. */
#ifndef S4R_ISOUNDENGINE_HPP
#define S4R_ISOUNDENGINE_HPP

#include "msvc6.h"
#include "engine/IEventEngine.hpp"

namespace engine {
class ISoundEngine final {
public:
    /* the object holds its vptr only; slot 0 is the deleting destructor. Destroying it closes the sound device */
    virtual ~ISoundEngine();
    /* g_pSoundEngine (0xA32A14): the pointer variable of the sound engine object (reference: the game assigns it) */
    static ISoundEngine * &Current() { static ISoundEngine *value{}; return value; } /* 0xA32A14 */

    /* false when no sound device can be opened */
    bool Init(int sampleSlots, int streamSlots);
    /* voice chat is not provided: fails, which the game only logs */
    bool VCStart(IEventEngine *events, int a);
    void VCSetMicVolume(int) {}
    void VCSetVolume(int) {}
    void SetTimerInterval(int milliseconds);
    void Perform();
    /* non-zero tells the video engine that there is sound; the caller is the video state, right before it starts the video */
    unsigned GetDigitalDriver();
    void StopPlayback();
    void PausePlayback(bool pause);
    /* loop is a bool in the original; the game passes its callers' dword on unchanged */
    unsigned PlaySoundFromMemory(const void *data, unsigned size, int volume, int pan, int ratePercent, int loop);
    unsigned PlaySoundFile(const char *file, int volume, int pan);
    void ChangeStreamVolume(int volume);
    void ChangeSoundVolume(int volume);
    void CreatePlaylists(int count);
    void InitPlaylist(int list);
    bool AddTitleToPlaylist(int list, const msvc6::MsvcString *file, int fadeTime);
    unsigned StartPlaylist(int list, int volume);
    unsigned ChangePlaylist(int list, int volume);
    void StopStreams();
    bool IsRunning(unsigned id);
    void StopSample(unsigned id);
    bool Fade(unsigned id, int volume, int milliseconds);
    bool ChangeVolume(unsigned id, int volume);
    bool ChangePan(unsigned id, int pan);
    int GetVolume(unsigned id);

    /* 0x4EC8E0 (vtable slot 0; thiscall, one stack argument; ret 4): destroys the object, then frees it when bit 0 of flags
     * is set. Returns this. */
    void *DeletingDestructor(uint8_t flags);
};
}

void *CC_THISCALL S4R_ISoundEngine_DeletingDestructor(engine::ISoundEngine *self, uint8_t flags); /* 0x4EC8E0 */

#endif
