/* OpenAlSoundEngine.hpp - the sound engine on OpenAL: effects, music streams, playlists and fades behind ISoundEngine
 * (SoundImports.cpp), used instead of SoundEngine.dll when the launcher has removed that import. It keeps the
 * behaviour of SoundEngine.dll (SoundEngineCore, engine/soundengine in main/src). Every public method takes the lock: the
 * streams are refilled by the engine's own thread, as Miles did, so that music goes on while the game loads. */
#ifndef S4R_OPENAL_OPENALSOUNDENGINE_HPP
#define S4R_OPENAL_OPENALSOUNDENGINE_HPP

#include "MusicStream.hpp"
#include "OpenAl.hpp"
#include "Playlist.hpp"
#include "SampleCache.hpp"
#include "SampleSlot.hpp"
#include "VolumeFade.hpp"

namespace engine {
namespace openal {

class OpenAlSoundEngine {
public:
    static OpenAlSoundEngine &Instance();
    static void Prepare(void *module); /* from DllMain: creates the lock, starts nothing */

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

    OpenAl m_al;
    SampleCache m_cache;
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

} // namespace openal
} // namespace engine

#endif
