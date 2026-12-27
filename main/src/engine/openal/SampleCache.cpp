#include <windows.h>

#include "Decoders.h"
#include "s4.h"
#include "SampleCache.hpp"

namespace engine {
namespace openal {

bool SampleCache::Decode(OpenAl &al, const void *data, unsigned size, CachedSample &sample)
{
    DecodedPcm pcm;
    if (!S4R_AudioDecode(data, size, &pcm))
        return false;
    sample.data = data;
    sample.size = size;
    sample.left = 0;
    sample.right = 0;
    const int rate = static_cast<int>(pcm.rate);
    if (pcm.channels == 2) {
        short *channel = static_cast<short *>(HeapAlloc(GetProcessHeap(), 0, pcm.frames * sizeof(short)));
        if (channel) {
            unsigned buffers[2];
            al.GenBuffers(2, buffers);
            for (unsigned side = 0; side < 2; side++) {
                for (unsigned i = 0; i < pcm.frames; i++)
                    channel[i] = pcm.samples[2 * i + side];
                al.BufferData(buffers[side], OpenAl::kFormatMono16, channel, static_cast<int>(pcm.frames * sizeof(short)), rate);
            }
            sample.left = buffers[0];
            sample.right = buffers[1];
            HeapFree(GetProcessHeap(), 0, channel);
        }
    } else if (pcm.channels == 1) {
        al.GenBuffers(1, &sample.left);
        al.BufferData(sample.left, OpenAl::kFormatMono16, pcm.samples, static_cast<int>(pcm.frames * sizeof(short)), rate);
    }
    S4R_AudioFreePcm(&pcm);
    return sample.left != 0;
}

void SampleCache::Delete(OpenAl &al, CachedSample &sample)
{
    if (sample.left)
        al.DeleteBuffers(1, &sample.left);
    if (sample.right)
        al.DeleteBuffers(1, &sample.right);
    sample.left = 0;
    sample.right = 0;
}

const CachedSample *SampleCache::Get(OpenAl &al, const void *data, unsigned size)
{
    for (int i = 0; i < m_count; i++) {
        if (m_entries[i].data == data && m_entries[i].size == size)
            return &m_entries[i];
    }
    if (m_count == kCapacity || !Decode(al, data, size, m_entries[m_count])) {
        S4R_Log("cannot decode a sample of %u bytes", size);
        return nullptr;
    }
    return &m_entries[m_count++];
}

void SampleCache::Clear(OpenAl &al)
{
    for (int i = 0; i < m_count; i++)
        Delete(al, m_entries[i]);
    m_count = 0;
}

} // namespace openal
} // namespace engine
