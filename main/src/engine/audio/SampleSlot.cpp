#include "SampleSlot.hpp"
#include "Volume.hpp"

namespace engine {
namespace audio {

void SampleSlot::Start(MixerVoice *voice, int playId, int startVolume, int startPan, int ratePercent, bool loop)
{
    Stop();
    m_voice = voice;
    id = playId;
    S4R_VoiceSetLooping(voice, loop);
    S4R_VoiceSetPitch(voice, ratePercent > 0 ? ratePercent * 0.01f : 1.0f);
    SetVolume(startVolume);
    SetPan(startPan);
    S4R_VoiceStart(voice);
}

void SampleSlot::Stop()
{
    S4R_VoiceFree(m_voice);
    m_voice = nullptr;
    m_paused = false;
    id = 0;
}

void SampleSlot::Pause()
{
    if (IsPlaying()) {
        S4R_VoicePause(m_voice);
        m_paused = true;
    }
}

void SampleSlot::Resume()
{
    if (m_paused) {
        S4R_VoiceStart(m_voice);
        m_paused = false;
    }
}

void SampleSlot::SetVolume(int newVolume)
{
    volume = newVolume;
    if (m_voice)
        S4R_VoiceSetGain(m_voice, Volume::Gain(newVolume));
}

void SampleSlot::SetPan(int newPan)
{
    pan = newPan;
    if (m_voice)
        S4R_VoiceSetPan(m_voice, Volume::Position(newPan));
}

} // namespace audio
} // namespace engine
