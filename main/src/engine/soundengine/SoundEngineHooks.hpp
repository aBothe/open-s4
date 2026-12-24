/*
 * SoundEngineHooks.hpp - installs the rebuilt SoundEngine.dll functions (RebuiltSoundEngine exports, SoundEngineCore and
 * SoundPlaylist internals) as hooks over the original DLL image at 0x19000000.
 */
#ifndef S4R_SOUNDENGINE_SOUNDENGINEHOOKS_HPP
#define S4R_SOUNDENGINE_SOUNDENGINEHOOKS_HPP

/* Installs all SoundEngine.dll hooks; a no-op when the DLL at 0x19000000 is not loaded. */
void S4R_InstallSoundEngineHooks();

#endif
