/* OpenAl.hpp - the part of the OpenAL API the engine uses, loaded from soft_oal.dll at run time */
#ifndef S4R_OPENAL_OPENAL_HPP
#define S4R_OPENAL_OPENAL_HPP

namespace engine {
namespace openal {

class OpenAl {
public:
    static constexpr int kSourceRelative = 0x202;
    static constexpr int kPitch = 0x1003;
    static constexpr int kPosition = 0x1004;
    static constexpr int kLooping = 0x1007;
    static constexpr int kBuffer = 0x1009;
    static constexpr int kGain = 0x100A;
    static constexpr int kSourceState = 0x1010;
    static constexpr int kPlaying = 0x1012;
    static constexpr int kPaused = 0x1013;
    static constexpr int kBuffersQueued = 0x1015;
    static constexpr int kBuffersProcessed = 0x1016;
    static constexpr int kRolloffFactor = 0x1021;
    static constexpr int kSampleOffset = 0x1025;
    static constexpr int kFormatMono16 = 0x1101;
    static constexpr int kFormatStereo16 = 0x1103;

    /* loads the library and opens the default device; false when either fails */
    bool Open(void *module);
    void Close();

    void (*GenSources)(int, unsigned *);
    void (*DeleteSources)(int, const unsigned *);
    void (*GenBuffers)(int, unsigned *);
    void (*DeleteBuffers)(int, const unsigned *);
    void (*BufferData)(unsigned, int, const void *, int, int);
    void (*Sourcei)(unsigned, int, int);
    void (*Sourcef)(unsigned, int, float);
    void (*Source3f)(unsigned, int, float, float, float);
    void (*SourcePlay)(unsigned);
    void (*SourceStop)(unsigned);
    void (*SourcePause)(unsigned);
    void (*GetSourcei)(unsigned, int, int *);
    void (*SourceQueueBuffers)(unsigned, int, const unsigned *);
    void (*SourceUnqueueBuffers)(unsigned, int, unsigned *);

    int State(unsigned source)
    {
        int state = 0;
        GetSourcei(source, kSourceState, &state);
        return state;
    }

    /* a source that is heard at the given place between the speakers, -1 (left) to 1 (right), without distance effects */
    void Place(unsigned source, float x);

private:
    void *m_library;
    void *m_device;
    void *m_context;
    void *(*m_openDevice)(const char *);
    char (*m_closeDevice)(void *);
    void *(*m_createContext)(void *, const int *);
    char (*m_makeContextCurrent)(void *);
    void (*m_destroyContext)(void *);
};

} // namespace openal
} // namespace engine

#endif
