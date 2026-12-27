#include "Decoders.h"
#include "MusicStream.hpp"
#include "Volume.hpp"

namespace engine {
namespace openal {

void MusicStream::Create(OpenAl &al)
{
    al.GenSources(1, &m_source);
    al.GenBuffers(kBuffers, m_buffers);
    al.Place(m_source, 0.0f);
    m_decoder = nullptr;
    id = 0;
    playlist = -1;
}

void MusicStream::Destroy(OpenAl &al)
{
    Close(al);
    al.DeleteSources(1, &m_source);
    al.DeleteBuffers(kBuffers, m_buffers);
}

bool MusicStream::Start(OpenAl &al, const char *path, int playId, int startVolume, int list)
{
    Close(al);
    m_decoder = S4R_AudioMp3Open(path, &m_channels, &m_rate);
    if (!m_decoder)
        return false;
    id = playId;
    playlist = list;
    m_nextFrame = 0;
    m_atEnd = false;
    m_paused = false;
    SetVolume(al, startVolume);
    Prime(al);
    al.SourcePlay(m_source);
    return true;
}

void MusicStream::Close(OpenAl &al)
{
    if (m_decoder) {
        Flush(al);
        S4R_AudioMp3Close(m_decoder);
        m_decoder = nullptr;
    }
    id = 0;
    playlist = -1;
}

bool MusicStream::Fill(OpenAl &al, unsigned buffer)
{
    static short samples[kFramesPerBuffer * 2]; /* one thread at a time: the engine's lock */
    if (m_atEnd)
        return false;
    const unsigned frames = S4R_AudioMp3Read(m_decoder, samples, kFramesPerBuffer);
    if (frames == 0) {
        m_atEnd = true;
        return false;
    }
    al.BufferData(buffer, m_channels == 2 ? OpenAl::kFormatStereo16 : OpenAl::kFormatMono16, samples,
                  static_cast<int>(frames * m_channels * sizeof(short)), static_cast<int>(m_rate));
    al.SourceQueueBuffers(m_source, 1, &buffer);
    m_starts[(m_oldest + m_queued) % kBuffers] = m_nextFrame;
    m_queued++;
    m_nextFrame += frames;
    return true;
}

void MusicStream::Prime(OpenAl &al)
{
    m_oldest = 0;
    m_queued = 0;
    for (unsigned buffer : m_buffers)
        if (!Fill(al, buffer))
            break;
}

void MusicStream::Flush(OpenAl &al)
{
    al.SourceStop(m_source);
    al.Sourcei(m_source, OpenAl::kBuffer, 0); /* empties the queue */
    m_queued = 0;
}

bool MusicStream::Update(OpenAl &al)
{
    if (!m_decoder || m_paused)
        return true;
    int processed = 0;
    al.GetSourcei(m_source, OpenAl::kBuffersProcessed, &processed);
    while (processed-- > 0) {
        unsigned buffer = 0;
        al.SourceUnqueueBuffers(m_source, 1, &buffer);
        m_oldest = (m_oldest + 1) % kBuffers;
        m_queued--;
        Fill(al, buffer);
    }
    if (m_queued == 0)
        return false;
    if (al.State(m_source) != OpenAl::kPlaying)
        al.SourcePlay(m_source); /* the queue ran dry */
    return true;
}

void MusicStream::SetPaused(OpenAl &al, bool pause)
{
    if (!m_decoder || pause == m_paused)
        return;
    m_paused = pause;
    if (pause)
        al.SourcePause(m_source);
    else
        al.SourcePlay(m_source);
}

void MusicStream::SetVolume(OpenAl &al, int newVolume)
{
    volume = newVolume;
    al.Sourcef(m_source, OpenAl::kGain, Volume::Gain(newVolume));
}

void MusicStream::Seek(OpenAl &al, unsigned frame)
{
    if (!m_decoder || frame == 0)
        return;
    Flush(al);
    S4R_AudioMp3Seek(m_decoder, frame);
    m_nextFrame = frame;
    m_atEnd = false;
    Prime(al);
    if (!m_paused)
        al.SourcePlay(m_source);
}

unsigned MusicStream::Position(OpenAl &al) const
{
    if (!m_decoder || m_queued == 0)
        return 0;
    int offset = 0;
    al.GetSourcei(m_source, OpenAl::kSampleOffset, &offset);
    return m_starts[m_oldest] + static_cast<unsigned>(offset);
}

} // namespace openal
} // namespace engine
