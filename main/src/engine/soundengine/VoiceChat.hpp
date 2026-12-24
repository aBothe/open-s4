/*
 * VoiceChat.hpp - the voice chat object of SoundEngine.dll (namespace engine::soundengine).
 *
 * The DLL keeps it in the global at 0x19007268 (VoiceChat::Current()). Allocated with operator new(0xA8) and constructed by
 * 0x19003C55 (VCStart, not ported). Its layout is not known yet: the methods that use it are internal functions of the DLL,
 * called by their addresses from RebuiltSoundEngine.cpp. Not ported: the voice chat internals.
 */
#ifndef S4R_SOUNDENGINE_VOICECHAT_HPP
#define S4R_SOUNDENGINE_VOICECHAT_HPP

namespace engine::soundengine {

class VoiceChat {
public:
    /* 0x19007268: the voice chat object, or null when voice chat is not started. */
    static VoiceChat *&Current() { return *reinterpret_cast<VoiceChat **>(0x19007268); }
};

} // namespace engine::soundengine

#endif
