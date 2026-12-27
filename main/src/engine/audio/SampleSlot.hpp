/* SampleSlot.hpp - one of the effect voices (the game asks for 28) */
#ifndef S4R_AUDIO_SAMPLESLOT_HPP
#define S4R_AUDIO_SAMPLESLOT_HPP

#include "Mixer.h"

namespace engine {
namespace audio {

class SampleSlot {
public:
    /* takes the voice over */
    void Start(MixerVoice *voice, int playId, int startVolume, int startPan, int ratePercent, bool loop);
    void Stop(); /* also frees the voice and clears the id */
    bool IsPlaying() const { return m_voice && S4R_VoiceIsPlaying(m_voice); }
    void Pause();
    void Resume();
    void SetVolume(int newVolume);
    void SetPan(int newPan);

    int id;     /* the play id, 0 = none */
    int volume; /* 0..127 */
    int pan;    /* 0 (left) .. 127 (right), 64 = centre */

private:
    MixerVoice *m_voice;
    bool m_paused;
};

} // namespace audio
} // namespace engine

#endif
