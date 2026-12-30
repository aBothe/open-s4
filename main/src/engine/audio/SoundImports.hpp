/* SoundImports.hpp - the 28 functions of SoundEngine.dll the game uses: the DLL's own table of them, which holds the exports
 * of SoundEngine.dll, or, when that is not loaded, functions on MiniaudioSoundEngine. SoundEngine.dll cannot be an import of
 * the DLL: that would load it. */
#ifndef S4R_AUDIO_SOUNDIMPORTS_HPP
#define S4R_AUDIO_SOUNDIMPORTS_HPP

#include "engine/audio/SoundExport.hpp"

namespace engine {
namespace audio {

class SoundImports {
public:
    /* before the game runs: fills the table from SoundEngine.dll when S4Rebuild.exe has loaded it, else with the functions on
       MiniaudioSoundEngine; module is this DLL */
    static void InstallIfRequested(void *module);
    static void *Address(SoundExport function) { return s_addresses[static_cast<unsigned>(function)]; }

private:
    static void *s_addresses[static_cast<unsigned>(SoundExport::Count)];
};

} // namespace audio
} // namespace engine

#endif
