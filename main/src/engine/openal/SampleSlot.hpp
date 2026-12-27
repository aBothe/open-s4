/* SampleSlot.hpp - one of the effect voices (the game asks for 28). It has two sources: the second one plays the right
 * channel of a stereo sample. */
#ifndef S4R_OPENAL_SAMPLESLOT_HPP
#define S4R_OPENAL_SAMPLESLOT_HPP

#include "CachedSample.hpp"
#include "OpenAl.hpp"

namespace engine {
namespace openal {

class SampleSlot {
public:
    void Create(OpenAl &al);
    void Destroy(OpenAl &al);
    void Start(OpenAl &al, const CachedSample &sample, int playId, int startVolume, int startPan, int ratePercent, bool loop);
    /* a sound file read for this slot alone (speech); the slot frees its buffers */
    void Own(const CachedSample &sample) { m_owned = sample; }
    void Stop(OpenAl &al); /* also releases the buffers and clears the id */
    bool IsPlaying(OpenAl &al) { return al.State(m_sources[0]) == OpenAl::kPlaying; }
    void Pause(OpenAl &al);
    void Resume(OpenAl &al);
    void SetVolume(OpenAl &al, int newVolume);
    void SetPan(OpenAl &al, int newPan);

    int id;     /* the play id, 0 = none */
    int volume; /* 0..127 */
    int pan;    /* 0 (left) .. 127 (right), 64 = centre */

private:
    void Apply(OpenAl &al);

    unsigned m_sources[2];
    bool m_stereo;
    CachedSample m_owned;
};

} // namespace openal
} // namespace engine

#endif
