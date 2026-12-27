/* SoundImports.hpp - the 28 functions S4_Main.exe imports from SoundEngine.dll, on MiniaudioSoundEngine */
#ifndef S4R_AUDIO_SOUNDIMPORTS_HPP
#define S4R_AUDIO_SOUNDIMPORTS_HPP

namespace engine {
namespace audio {

class SoundImports {
public:
    /* from DllMain, before the game runs: when the launcher has removed the import of SoundEngine.dll, the game's import
       slots are filled here; otherwise nothing happens */
    static void InstallIfRequested(void *module);
};

} // namespace audio
} // namespace engine

#endif
