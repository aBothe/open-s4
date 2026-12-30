/* SoundExport.hpp - the 28 exports of SoundEngine.dll the game uses, in the order of the exe's import table (0x5C17FC ..
 * 0x5C1868) */
#ifndef S4R_AUDIO_SOUNDEXPORT_HPP
#define S4R_AUDIO_SOUNDEXPORT_HPP

namespace engine {
namespace audio {

enum class SoundExport : unsigned {
    VCSetMicVolume,
    SetTimerInterval,
    VCStart,
    VCSetVolume,
    GetDigitalDriver,
    GetSoundInterfaceVersion,
    Destruct,
    StopPlayback,
    PlaySoundFromMemory,
    Init,
    Construct,
    AddTitleToPlaylist,
    InitPlaylist,
    CreatePlaylists,
    StartPlaylist,
    StopStreams,
    IsRunning,
    StopSample,
    ChangePlaylist,
    Fade,
    PausePlayback,
    ChangeVolume,
    ChangePan,
    GetVolume,
    PlaySoundFile,
    ChangeStreamVolume,
    Perform,
    ChangeSoundVolume,
    Count,
};

} // namespace audio
} // namespace engine

#endif
