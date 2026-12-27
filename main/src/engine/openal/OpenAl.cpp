#include <windows.h>

#include "s4.h"
#include "OpenAl.hpp"

namespace engine {
namespace openal {

bool OpenAl::Open(void *module)
{
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(static_cast<HMODULE>(module), path, MAX_PATH);
    while (n > 0 && path[n - 1] != '\\')
        n--;
    if (n == 0 || n + 16 > MAX_PATH)
        return false;
    lstrcpyA(path + n, "soft_oal.dll");
    HMODULE library = LoadLibraryA(path);
    if (!library) {
        S4R_Log("cannot load %s (error %lu)", path, GetLastError());
        return false;
    }
    m_library = library;

    bool complete = true;
    auto load = [&](auto &function, const char *name) {
        function = reinterpret_cast<__remove_reference_t(decltype(function))>(
            reinterpret_cast<void *>(GetProcAddress(library, name)));
        if (!function) {
            S4R_Log("soft_oal.dll has no %s", name);
            complete = false;
        }
    };
    load(GenSources, "alGenSources");
    load(DeleteSources, "alDeleteSources");
    load(GenBuffers, "alGenBuffers");
    load(DeleteBuffers, "alDeleteBuffers");
    load(BufferData, "alBufferData");
    load(Sourcei, "alSourcei");
    load(Sourcef, "alSourcef");
    load(Source3f, "alSource3f");
    load(SourcePlay, "alSourcePlay");
    load(SourceStop, "alSourceStop");
    load(SourcePause, "alSourcePause");
    load(GetSourcei, "alGetSourcei");
    load(SourceQueueBuffers, "alSourceQueueBuffers");
    load(SourceUnqueueBuffers, "alSourceUnqueueBuffers");
    load(m_openDevice, "alcOpenDevice");
    load(m_closeDevice, "alcCloseDevice");
    load(m_createContext, "alcCreateContext");
    load(m_makeContextCurrent, "alcMakeContextCurrent");
    load(m_destroyContext, "alcDestroyContext");
    if (!complete) {
        Close();
        return false;
    }

    m_device = m_openDevice(nullptr);
    if (m_device) {
        const int kHrtfSoft = 0x1992; /* head-related filtering off: pan is plain left/right balance */
        const int attributes[] = {kHrtfSoft, 0, 0};
        m_context = m_createContext(m_device, attributes);
    }
    if (!m_context || !m_makeContextCurrent(m_context)) {
        S4R_Log("no OpenAL device");
        Close();
        return false;
    }
    return true;
}

void OpenAl::Close()
{
    if (m_context) {
        m_makeContextCurrent(nullptr);
        m_destroyContext(m_context);
    }
    if (m_device)
        m_closeDevice(m_device);
    if (m_library)
        FreeLibrary(static_cast<HMODULE>(m_library));
    m_context = nullptr;
    m_device = nullptr;
    m_library = nullptr;
}

void OpenAl::Place(unsigned source, float x)
{
    Sourcei(source, kSourceRelative, 1);
    Sourcef(source, kRolloffFactor, 0.0f);
    Source3f(source, kPosition, x, 0.0f, -__builtin_sqrtf(1.0f - x * x));
}

} // namespace openal
} // namespace engine
