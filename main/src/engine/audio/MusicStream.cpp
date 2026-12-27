#include "MusicStream.hpp"
#include "Volume.hpp"

namespace engine {
namespace audio {

bool MusicStream::Start(const char *path, int playId, int startVolume, int list)
{
    Close();
    m_voice = S4R_VoiceFromFile(path);
    if (!m_voice)
        return false;
    id = playId;
    playlist = list;
    SetVolume(startVolume);
    S4R_VoiceStart(m_voice);
    return true;
}

void MusicStream::Close()
{
    S4R_VoiceFree(m_voice);
    m_voice = nullptr;
    m_paused = false;
    id = 0;
    playlist = -1;
}

void MusicStream::SetPaused(bool pause)
{
    if (!m_voice || pause == m_paused)
        return;
    m_paused = pause;
    if (pause)
        S4R_VoicePause(m_voice);
    else
        S4R_VoiceStart(m_voice);
}

void MusicStream::SetVolume(int newVolume)
{
    volume = newVolume;
    if (m_voice)
        S4R_VoiceSetGain(m_voice, Volume::Gain(newVolume));
}

} // namespace audio
} // namespace engine
