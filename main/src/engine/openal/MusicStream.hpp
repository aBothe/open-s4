/* MusicStream.hpp - one of the music voices (the game asks for 4): an MP3 file decoded while it plays, through a queue of
 * buffers that the engine's thread keeps filled. */
#ifndef S4R_OPENAL_MUSICSTREAM_HPP
#define S4R_OPENAL_MUSICSTREAM_HPP

#include "OpenAl.hpp"

namespace engine {
namespace openal {

class MusicStream {
public:
    void Create(OpenAl &al);
    void Destroy(OpenAl &al);
    bool Start(OpenAl &al, const char *path, int playId, int startVolume, int list);
    void Close(OpenAl &al);
    bool IsOpen() const { return m_decoder != nullptr; }
    /* refills the queue; false when the file has been played to its end */
    bool Update(OpenAl &al);
    void SetPaused(OpenAl &al, bool pause);
    void SetVolume(OpenAl &al, int newVolume);
    void Seek(OpenAl &al, unsigned frame);
    unsigned Position(OpenAl &al) const; /* the frame being heard */

    int id;       /* the play id, 0 = none */
    int volume;   /* 0..127 */
    int playlist; /* the playlist whose next title follows, -1 = none */

private:
    static constexpr int kBuffers = 4;
    static constexpr unsigned kFramesPerBuffer = 8192;

    bool Fill(OpenAl &al, unsigned buffer);
    void Prime(OpenAl &al);
    void Flush(OpenAl &al);

    void *m_decoder;
    unsigned m_channels;
    unsigned m_rate;
    unsigned m_source;
    unsigned m_buffers[kBuffers];
    unsigned m_starts[kBuffers]; /* the first frame of each queued buffer, oldest at m_oldest */
    int m_oldest;
    int m_queued;
    unsigned m_nextFrame;
    bool m_atEnd;
    bool m_paused;
};

} // namespace openal
} // namespace engine

#endif
