/*
 * engine/EventEngineSoundImports.hpp - the original SoundEngine.dll imports EventEngine.dll. It is kept with S4MILES=1 or
 * without a sound device, and then Windows loads EventEngine.dll for it. Its six import slots are pointed at the rebuilt
 * event engine, so that no code of EventEngine.dll runs.
 */
#ifndef S4R_EVENTENGINESOUNDIMPORTS_HPP
#define S4R_EVENTENGINESOUNDIMPORTS_HPP

namespace engine {

/* does nothing when SoundEngine.dll is not loaded */
void RedirectSoundEngineEventImports();

} // namespace engine

#endif
