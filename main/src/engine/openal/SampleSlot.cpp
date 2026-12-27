#include "SampleCache.hpp"
#include "SampleSlot.hpp"
#include "Volume.hpp"

namespace engine {
namespace openal {

void SampleSlot::Create(OpenAl &al)
{
    al.GenSources(2, m_sources);
    id = 0;
    m_stereo = false;
    m_owned = {};
}

void SampleSlot::Destroy(OpenAl &al)
{
    Stop(al);
    al.DeleteSources(2, m_sources);
}

void SampleSlot::Start(OpenAl &al, const CachedSample &sample, int playId, int startVolume, int startPan, int ratePercent,
                       bool loop)
{
    id = playId;
    volume = startVolume;
    pan = startPan;
    m_stereo = sample.right != 0;
    const unsigned buffers[2] = {sample.left, sample.right};
    for (int side = 0; side < (m_stereo ? 2 : 1); side++) {
        al.Sourcei(m_sources[side], OpenAl::kBuffer, static_cast<int>(buffers[side]));
        al.Sourcei(m_sources[side], OpenAl::kLooping, loop);
        al.Sourcef(m_sources[side], OpenAl::kPitch, ratePercent > 0 ? ratePercent * 0.01f : 1.0f);
    }
    Apply(al);
    al.SourcePlay(m_sources[0]);
    if (m_stereo)
        al.SourcePlay(m_sources[1]);
}

void SampleSlot::Stop(OpenAl &al)
{
    for (unsigned source : m_sources) {
        al.SourceStop(source);
        al.Sourcei(source, OpenAl::kBuffer, 0);
    }
    if (m_owned.left)
        SampleCache::Delete(al, m_owned);
    id = 0;
}

void SampleSlot::Pause(OpenAl &al)
{
    for (unsigned source : m_sources)
        if (al.State(source) == OpenAl::kPlaying)
            al.SourcePause(source);
}

void SampleSlot::Resume(OpenAl &al)
{
    for (unsigned source : m_sources)
        if (al.State(source) == OpenAl::kPaused)
            al.SourcePlay(source);
}

void SampleSlot::SetVolume(OpenAl &al, int newVolume)
{
    volume = newVolume;
    Apply(al);
}

void SampleSlot::SetPan(OpenAl &al, int newPan)
{
    pan = newPan;
    Apply(al);
}

void SampleSlot::Apply(OpenAl &al)
{
    const float gain = Volume::Gain(volume);
    if (!m_stereo) {
        al.Sourcef(m_sources[0], OpenAl::kGain, gain);
        al.Place(m_sources[0], Volume::Position(pan));
        return;
    }
    /* balance: the far side gets quieter, the near side stays */
    const float toRight = Volume::Position(pan);
    al.Sourcef(m_sources[0], OpenAl::kGain, gain * (toRight > 0 ? 1.0f - toRight : 1.0f));
    al.Sourcef(m_sources[1], OpenAl::kGain, gain * (toRight < 0 ? 1.0f + toRight : 1.0f));
    al.Place(m_sources[0], -1.0f);
    al.Place(m_sources[1], 1.0f);
}

} // namespace openal
} // namespace engine
