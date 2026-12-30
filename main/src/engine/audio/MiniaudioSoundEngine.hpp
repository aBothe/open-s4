/* MiniaudioSoundEngine.hpp - the sound engine on miniaudio (Mixer.h): effects, music streams, playlists and fades behind ISoundEngine
 * (SoundImports.cpp), used instead of SoundEngine.dll when the launcher has removed that import. It keeps the
 * behaviour of SoundEngine.dll (SoundEngineCore, engine/soundengine in main/src). Every public method takes the lock: a
 * thread of the engine starts the next title when one ends, also while the game loads and does not call Perform. */
#ifndef S4R_AUDIO_MINIAUDIOSOUNDENGINE_HPP
#define S4R_AUDIO_MINIAUDIOSOUNDENGINE_HPP

#include "MusicStream.hpp"
#include "Playlist.hpp"
#include "SampleSlot.hpp"
#include "VolumeFade.hpp"

namespace engine {
namespace audio {

class MiniaudioSoundEngine {
public:
    static MiniaudioSoundEngine &Instance();
    static void Prepare(void *module); /* at the start: creates the lock, starts nothing */

    bool Init(int sampleSlots, int streamSlots);
    void Shutdown();
    bool IsOpen();

    unsigned PlaySound(const void *data, unsigned size, int volume, int pan, int ratePercent, bool loop);
    unsigned PlayFile(const char *path, int volume, int pan);
    void StopSample(unsigned id); /* a stream or an effect */
    void StopSounds();
    void StopStreams();
    void StopAll();
    void Pause(bool pause);
    bool IsRunning(unsigned id);
    bool ChangeVolume(unsigned id, int volume);
    bool ChangePan(unsigned id, int pan);
    int GetVolume(unsigned id);
    bool Fade(unsigned id, int volume, int milliseconds);
    void SetTimerInterval(int milliseconds);
    void Perform();
    void ChangeStreamVolume(int volume);
    void ChangeSoundVolume(int volume);

    void CreatePlaylists(int count);
    void InitPlaylist(int list);
    bool AddTitle(int list, const char *path, int fadeTime);
    unsigned StartPlaylist(int list, int volume);
    unsigned ChangePlaylist(int list, int volume);

private:
    static constexpr int kMaxSamples = 64;
    static constexpr int kMaxStreams = 8;
    static constexpr int kMaxPlaylists = 16;

    static unsigned long __stdcall StreamThread(void *engine);
    void UpdateStreams();
    void UpdateFades();
    SampleSlot *FreeSample();
    MusicStream *Stream(int id);
    SampleSlot *Sample(int id); /* a playing one */
    int SlotVolume(int id);
    void Stop(int id);
    bool StartFade(int id, int volume, int milliseconds);
    unsigned PlayTitle(int list, int volume);

    SampleSlot m_samples[kMaxSamples];
    MusicStream m_streams[kMaxStreams];
    VolumeFade m_fades[kMaxSamples + kMaxStreams];
    Playlist m_playlists[kMaxPlaylists];
    int m_sampleCount;
    int m_streamCount;
    int m_playlistCount;
    int m_currentPlaylist;
    int m_nextId;
    int m_timerInterval;
    bool m_open;
    bool m_tracing; /* S4REBUILD_AUDIOTRACE=1: a log line for every effect */
    void *m_module;
    void *m_thread;
    void *m_stopThread;
};

} // namespace audio
} // namespace engine

#endif
