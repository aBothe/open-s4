#include <windows.h>

#include "OpenAlSoundEngine.hpp"
#include "s4.h"
#include "Volume.hpp"

namespace engine {
namespace openal {
namespace {

CRITICAL_SECTION g_lock;

struct Locked {
    Locked() { EnterCriticalSection(&g_lock); }
    ~Locked() { LeaveCriticalSection(&g_lock); }
};

OpenAlSoundEngine g_engine; /* zero-initialised: no constructor */

/* the whole file, or null; freed with HeapFree */
void *ReadWholeFile(const char *path, unsigned &size)
{
    HANDLE file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE)
        return nullptr;
    size = GetFileSize(file, nullptr);
    void *data = size && size != INVALID_FILE_SIZE ? HeapAlloc(GetProcessHeap(), 0, size) : nullptr;
    DWORD read = 0;
    if (data && (!ReadFile(file, data, size, &read, nullptr) || read != size)) {
        HeapFree(GetProcessHeap(), 0, data);
        data = nullptr;
    }
    CloseHandle(file);
    return data;
}

} // namespace

OpenAlSoundEngine &OpenAlSoundEngine::Instance() { return g_engine; }

void OpenAlSoundEngine::Prepare(void *module)
{
    InitializeCriticalSection(&g_lock);
    g_engine.m_module = module;
    char flag[4] = "";
    g_engine.m_tracing = GetEnvironmentVariableA("S4REBUILD_AUDIOTRACE", flag, sizeof flag) && flag[0] == '1';
}

bool OpenAlSoundEngine::Init(int sampleSlots, int streamSlots)
{
    Locked lock;
    if (m_open)
        return true;
    if (!m_al.Open(m_module))
        return false;
    m_sampleCount = sampleSlots < kMaxSamples ? sampleSlots : kMaxSamples;
    m_streamCount = streamSlots < kMaxStreams ? streamSlots : kMaxStreams;
    for (int i = 0; i < m_sampleCount; i++)
        m_samples[i].Create(m_al);
    for (int i = 0; i < m_streamCount; i++)
        m_streams[i].Create(m_al);
    m_nextId = 1;
    m_open = true;
    m_stopThread = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    m_thread = CreateThread(nullptr, 0, StreamThread, this, 0, nullptr);
    S4R_Log("OpenAL open: %d effect voices, %d streams", m_sampleCount, m_streamCount);
    return true;
}

void OpenAlSoundEngine::Shutdown()
{
    if (m_thread) {
        SetEvent(m_stopThread);
        WaitForSingleObject(m_thread, 2000);
        CloseHandle(m_thread);
        CloseHandle(m_stopThread);
        m_thread = nullptr;
    }
    Locked lock;
    if (!m_open)
        return;
    for (int i = 0; i < m_sampleCount; i++)
        m_samples[i].Destroy(m_al);
    for (int i = 0; i < m_streamCount; i++)
        m_streams[i].Destroy(m_al);
    m_cache.Clear(m_al);
    for (Playlist &playlist : m_playlists)
        playlist.Clear();
    m_playlistCount = 0;
    for (VolumeFade &fade : m_fades)
        fade.id = 0;
    m_al.Close();
    m_open = false;
    S4R_Log("OpenAL closed");
}

bool OpenAlSoundEngine::IsOpen()
{
    Locked lock;
    return m_open;
}

unsigned long __stdcall OpenAlSoundEngine::StreamThread(void *engine)
{
    OpenAlSoundEngine &self = *static_cast<OpenAlSoundEngine *>(engine);
    while (WaitForSingleObject(self.m_stopThread, 20) == WAIT_TIMEOUT) {
        Locked lock;
        self.UpdateStreams();
    }
    return 0;
}

/* a stream that ends goes on with the next title of its list, under the same play id */
void OpenAlSoundEngine::UpdateStreams()
{
    for (int i = 0; i < m_streamCount; i++) {
        MusicStream &stream = m_streams[i];
        if (!stream.IsOpen() || stream.Update(m_al))
            continue;
        const int list = stream.playlist;
        const int id = stream.id;
        const int volume = stream.volume;
        stream.Close(m_al);
        if (list < 0 || list >= m_playlistCount)
            continue;
        m_playlists[list].Next();
        const char *title = m_playlists[list].Title();
        if (title && stream.Start(m_al, title, id, volume, list)) {
            m_playlists[list].playId = id;
            S4R_Log("playlist %d goes on with %s", list, title);
        }
    }
}

/* the first effect voice that is not playing; a paused one counts as free, as in the original */
SampleSlot *OpenAlSoundEngine::FreeSample()
{
    for (int i = 0; i < m_sampleCount; i++) {
        if (!m_samples[i].IsPlaying(m_al)) {
            m_samples[i].Stop(m_al);
            return &m_samples[i];
        }
    }
    return nullptr;
}

unsigned OpenAlSoundEngine::PlaySound(const void *data, unsigned size, int volume, int pan, int ratePercent, bool loop)
{
    Locked lock;
    if (!m_open)
        return 0;
    SampleSlot *slot = FreeSample();
    if (!slot)
        return 0;
    const CachedSample *sample = m_cache.Get(m_al, data, size);
    if (!sample)
        return 0;
    const int id = m_nextId++;
    slot->Start(m_al, *sample, id, volume, pan, ratePercent, loop);
    if (m_tracing)
        S4R_Log("sound %d: %u bytes, volume %d, pan %d, rate %d%%, loop %d", id, size, volume, pan, ratePercent, loop);
    return static_cast<unsigned>(id);
}

unsigned OpenAlSoundEngine::PlayFile(const char *path, int volume, int pan)
{
    Locked lock;
    if (!m_open)
        return 0;
    SampleSlot *slot = FreeSample();
    if (!slot)
        return 0;
    unsigned size = 0;
    void *data = ReadWholeFile(path, size);
    CachedSample sample = {};
    const bool decoded = data && SampleCache::Decode(m_al, data, size, sample);
    if (data)
        HeapFree(GetProcessHeap(), 0, data);
    if (!decoded) {
        S4R_Log("cannot play %s", path);
        return 0;
    }
    const int id = m_nextId++;
    slot->Own(sample);
    slot->Start(m_al, sample, id, volume, pan, 100, false);
    S4R_Log("sound file %d: %s, volume %d", id, path, volume);
    return static_cast<unsigned>(id);
}

MusicStream *OpenAlSoundEngine::Stream(int id)
{
    for (int i = 0; id != 0 && i < m_streamCount; i++)
        if (m_streams[i].IsOpen() && m_streams[i].id == id)
            return &m_streams[i];
    return nullptr;
}

SampleSlot *OpenAlSoundEngine::Sample(int id)
{
    for (int i = 0; id != 0 && i < m_sampleCount; i++)
        if (m_samples[i].id == id && m_samples[i].IsPlaying(m_al))
            return &m_samples[i];
    return nullptr;
}

/* a stream leaves its position in its list, for the next switch to that list */
void OpenAlSoundEngine::Stop(int id)
{
    if (MusicStream *stream = Stream(id)) {
        if (stream->playlist >= 0 && stream->playlist < m_playlistCount)
            m_playlists[stream->playlist].position = stream->Position(m_al);
        stream->Close(m_al);
    } else if (SampleSlot *sample = Sample(id)) {
        sample->Stop(m_al);
    }
}

void OpenAlSoundEngine::StopSample(unsigned id)
{
    Locked lock;
    if (m_open)
        Stop(static_cast<int>(id));
}

void OpenAlSoundEngine::StopSounds()
{
    Locked lock;
    for (int i = 0; m_open && i < m_sampleCount; i++)
        m_samples[i].Stop(m_al);
}

void OpenAlSoundEngine::StopStreams()
{
    Locked lock;
    for (int i = 0; m_open && i < m_streamCount; i++)
        m_streams[i].Close(m_al);
}

/* the effects stop; the streams are only paused and lose their ids, as in the original */
void OpenAlSoundEngine::StopAll()
{
    Locked lock;
    if (!m_open)
        return;
    for (int i = 0; i < m_sampleCount; i++)
        m_samples[i].Stop(m_al);
    for (int i = 0; i < m_streamCount; i++) {
        m_streams[i].SetPaused(m_al, true);
        m_streams[i].id = 0;
    }
}

void OpenAlSoundEngine::Pause(bool pause)
{
    Locked lock;
    if (!m_open)
        return;
    for (int i = 0; i < m_sampleCount; i++) {
        if (pause)
            m_samples[i].Pause(m_al);
        else
            m_samples[i].Resume(m_al);
    }
    for (int i = 0; i < m_streamCount; i++)
        m_streams[i].SetPaused(m_al, pause);
}

bool OpenAlSoundEngine::IsRunning(unsigned id)
{
    Locked lock;
    return m_open && (Stream(static_cast<int>(id)) || Sample(static_cast<int>(id)));
}

/* an effect set to volume 0 stops */
bool OpenAlSoundEngine::ChangeVolume(unsigned id, int volume)
{
    Locked lock;
    if (!m_open)
        return false;
    if (MusicStream *stream = Stream(static_cast<int>(id))) {
        stream->SetVolume(m_al, volume);
        return true;
    }
    SampleSlot *sample = Sample(static_cast<int>(id));
    if (!sample)
        return false;
    sample->SetVolume(m_al, volume);
    if (volume == 0)
        sample->Stop(m_al);
    return true;
}

bool OpenAlSoundEngine::ChangePan(unsigned id, int pan)
{
    Locked lock;
    if (!m_open)
        return false;
    if (Stream(static_cast<int>(id)))
        return true; /* the game's streams are stereo music at the centre */
    SampleSlot *sample = Sample(static_cast<int>(id));
    if (!sample)
        return false;
    sample->SetPan(m_al, pan);
    return true;
}

int OpenAlSoundEngine::SlotVolume(int id)
{
    if (MusicStream *stream = Stream(id))
        return stream->volume;
    SampleSlot *sample = Sample(id);
    return sample ? sample->volume : 0;
}

int OpenAlSoundEngine::GetVolume(unsigned id)
{
    Locked lock;
    return m_open ? SlotVolume(static_cast<int>(id)) : 0;
}

bool OpenAlSoundEngine::StartFade(int id, int volume, int milliseconds)
{
    if (m_timerInterval == 0)
        return false;
    VolumeFade *fade = nullptr;
    VolumeFade *unused = nullptr;
    for (VolumeFade &entry : m_fades) {
        if (id != 0 && entry.id == id) {
            fade = &entry;
            break;
        }
        if (entry.id == 0 && !unused)
            unused = &entry;
    }
    if (!fade) {
        if (!unused || id == 0)
            return false;
        fade = unused;
        fade->value = SlotVolume(id);
        fade->id = id;
    }
    fade->target = volume;
    const double steps = static_cast<double>(milliseconds) / m_timerInterval;
    /* a fade time of 0 jumps to the target (the original divides by zero here) */
    fade->step = steps > 0 ? (volume - fade->value) / steps : volume - fade->value;
    return true;
}

bool OpenAlSoundEngine::Fade(unsigned id, int volume, int milliseconds)
{
    Locked lock;
    return m_open && StartFade(static_cast<int>(id), volume, milliseconds);
}

/* a fade that does not rise stops the sound when it reaches its target */
void OpenAlSoundEngine::UpdateFades()
{
    for (VolumeFade &fade : m_fades) {
        if (fade.id == 0)
            continue;
        fade.value += fade.step;
        const int volume = Volume::Clamp(static_cast<int>(fade.value));
        if (MusicStream *stream = Stream(fade.id)) {
            stream->SetVolume(m_al, volume);
        } else if (SampleSlot *sample = Sample(fade.id)) {
            sample->SetVolume(m_al, volume);
        } else {
            fade.id = 0;
            continue;
        }
        if (fade.step > 0) {
            if (fade.value < fade.target)
                continue;
        } else {
            if (fade.value > fade.target)
                continue;
            Stop(fade.id);
        }
        fade.id = 0;
    }
}

void OpenAlSoundEngine::SetTimerInterval(int milliseconds)
{
    Locked lock;
    m_timerInterval = milliseconds;
}

void OpenAlSoundEngine::Perform()
{
    Locked lock;
    if (m_open)
        UpdateFades();
}

void OpenAlSoundEngine::ChangeStreamVolume(int volume)
{
    Locked lock;
    for (int i = 0; m_open && i < m_streamCount; i++) {
        MusicStream &stream = m_streams[i];
        if (!stream.IsOpen())
            continue;
        if (volume == 0)
            stream.SetPaused(m_al, true);
        else if (stream.volume == 0)
            stream.SetPaused(m_al, false);
        stream.SetVolume(m_al, volume);
    }
}

void OpenAlSoundEngine::ChangeSoundVolume(int volume)
{
    Locked lock;
    if (!m_open)
        return;
    if (volume == 0) {
        for (int i = 0; i < m_sampleCount; i++)
            m_samples[i].Stop(m_al);
        return;
    }
    /* bug of the original kept: only as many effect voices as there are streams get the new volume */
    for (int i = 0; i < m_streamCount && i < m_sampleCount; i++)
        m_samples[i].SetVolume(m_al, volume);
}

void OpenAlSoundEngine::CreatePlaylists(int count)
{
    Locked lock;
    for (Playlist &playlist : m_playlists)
        playlist.Clear();
    m_playlistCount = count < 0 ? 0 : count < kMaxPlaylists ? count : kMaxPlaylists;
    m_currentPlaylist = 0;
    for (int i = 0; i < m_streamCount; i++)
        m_streams[i].playlist = -1;
}

void OpenAlSoundEngine::InitPlaylist(int list)
{
    Locked lock;
    if (list >= 0 && list < m_playlistCount)
        m_playlists[list].Clear();
}

bool OpenAlSoundEngine::AddTitle(int list, const char *path, int fadeTime)
{
    Locked lock;
    if (list < 0 || list >= m_playlistCount || !path)
        return false;
    m_playlists[list].Add(path, fadeTime);
    return true;
}

/* the current title of a list on a free stream */
unsigned OpenAlSoundEngine::PlayTitle(int list, int volume)
{
    const char *title = m_playlists[list].Title();
    if (!title)
        return 0;
    for (int i = 0; i < m_streamCount; i++) {
        if (m_streams[i].IsOpen())
            continue;
        if (!m_streams[i].Start(m_al, title, m_nextId, volume, list)) {
            S4R_Log("cannot play %s", title);
            return 0;
        }
        m_playlists[list].playId = m_nextId;
        S4R_Log("playlist %d: stream %d plays %s, volume %d", list, m_nextId, title, volume);
        return static_cast<unsigned>(m_nextId++);
    }
    S4R_Log("no free stream for %s", title);
    return 0;
}

unsigned OpenAlSoundEngine::StartPlaylist(int list, int volume)
{
    Locked lock;
    if (!m_open || list < 0 || list >= m_playlistCount)
        return 0;
    m_playlists[list].SetIndex(0);
    return PlayTitle(list, volume);
}

/* the other list takes over the title index, resumes at its own position, and the two streams cross-fade */
unsigned OpenAlSoundEngine::ChangePlaylist(int list, int volume)
{
    Locked lock;
    if (!m_open || list < 0 || list >= m_playlistCount)
        return 0;
    const int oldId = m_playlists[m_currentPlaylist].playId;
    Playlist &next = m_playlists[list];
    const int previousIndex = next.Index();
    next.SetIndex(m_playlists[m_currentPlaylist].Index());
    const unsigned id = PlayTitle(list, 0);
    if (id == 0) {
        next.SetIndex(previousIndex);
        return 0;
    }
    MusicStream *old = Stream(oldId);
    if (old && oldId != static_cast<int>(id))
        old->playlist = -1;
    if (MusicStream *stream = Stream(static_cast<int>(id)))
        stream->Seek(m_al, next.position);
    m_currentPlaylist = list;
    StartFade(oldId, 0, next.FadeTime());
    StartFade(static_cast<int>(id), volume, next.FadeTime());
    return id;
}

} // namespace openal
} // namespace engine
