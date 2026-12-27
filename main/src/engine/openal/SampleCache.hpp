/* SampleCache.hpp - the effects decoded so far. Stereo samples are kept as two mono buffers, because OpenAL does not
 * pan a stereo buffer. Keyed by address: the game only passes samples inside its image of snd\0.snd, which stays in place
 * while the sound manager lives; a caller with temporary buffers would need the content in the key. */
#ifndef S4R_OPENAL_SAMPLECACHE_HPP
#define S4R_OPENAL_SAMPLECACHE_HPP

#include "CachedSample.hpp"
#include "OpenAl.hpp"

namespace engine {
namespace openal {

class SampleCache {
public:
    /* decodes on first use; null when the data cannot be decoded */
    const CachedSample *Get(OpenAl &al, const void *data, unsigned size);
    void Clear(OpenAl &al); /* no source may use a buffer any more */

    /* data (a WAV or MP3 file image) to new buffers, without caching */
    static bool Decode(OpenAl &al, const void *data, unsigned size, CachedSample &sample);
    static void Delete(OpenAl &al, CachedSample &sample);

private:
    static constexpr int kCapacity = 1024; /* snd\0.snd holds about 300 */
    CachedSample m_entries[kCapacity];
    int m_count;
};

} // namespace openal
} // namespace engine

#endif
