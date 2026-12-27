/* MusicStream.hpp - one of the music voices (the game asks for 4): a file decoded while it plays */
#ifndef S4R_AUDIO_MUSICSTREAM_HPP
#define S4R_AUDIO_MUSICSTREAM_HPP

#include "Mixer.h"

namespace engine {
namespace audio {

class MusicStream {
public:
    bool Start(const char *path, int playId, int startVolume, int list);
    void Close();
    bool IsOpen() const { return m_voice != nullptr; }
    bool HasEnded() const { return m_voice && !m_paused && S4R_VoiceAtEnd(m_voice); }
    void SetPaused(bool pause);
    void SetVolume(int newVolume);
    void Seek(unsigned frame) { if (m_voice && frame) S4R_VoiceSeek(m_voice, frame); }
    unsigned Position() const { return m_voice ? S4R_VoicePosition(m_voice) : 0; }

    int id;       /* the play id, 0 = none */
    int volume;   /* 0..127 */
    int playlist; /* the playlist whose next title follows, -1 = none */

private:
    MixerVoice *m_voice;
    bool m_paused;
};

} // namespace audio
} // namespace engine

#endif
