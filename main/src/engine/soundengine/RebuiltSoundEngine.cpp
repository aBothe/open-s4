/*
 * RebuiltSoundEngine.cpp - rebuilt exports of SoundEngine.dll (image base 0x19000000), the RebuiltSoundEngine interface.
 *
 * Each thunk reproduces the export's own code: the engine global (0x19007264, SoundEngineCore) or the voice chat global
 * (0x19007268) is loaded, the null checks are kept where the listing has them, and the arguments are passed on in the same
 * order. The work is done by the DLL's internal functions, called at their original addresses (not rebuilt here, except
 * where SoundEngineCore.cpp / SoundPlaylist.cpp hook them).
 *
 * Verified against the listing (every export): stack arguments and ret N, argument order, null checks, return values.
 *
 * Not ported:
 *   - VCStart (0x190013A0): its listing pushes 0x1900704C before the call to 0x19002356, and the stack is not cleaned there.
 *   - The constructor 0x19001006 and the copy operations keep their own code, but the EH frame (0x19004700) is not reproduced.
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "msvc6.h"
#include "RebuiltSoundEngine.hpp"
#include "SoundEngineCore.hpp"
#include "VoiceChat.hpp"

namespace engine::soundengine {
namespace {

/* the import slot of SoundEngine.dll: the loader writes the target function's address into it */
#define SE_IAT(addr) (*reinterpret_cast<void *const *>(addr))

/* operator new / operator delete of the DLL (cdecl, one argument each) */
void *OperatorNew(size_t size) { return reinterpret_cast<void *(CC_CDECL *)(size_t)>(0x190046EE)(size); }
void OperatorDelete(void *block) { reinterpret_cast<void(CC_CDECL *)(void *)>(0x1900468C)(block); }

SoundEngineCore *Main() { return SoundEngineCore::Current(); }
VoiceChat *Vc() { return VoiceChat::Current(); }

} // namespace

/* 0x19001000: mov eax, 0x97; ret. The interface version of SoundEngine.dll. */
unsigned CC_STDCALL S4R_GetSoundInterfaceVersion(void)
{
    return 0x97;
}

/* 0x19001006 ??0ISoundEngine@@QAE@XZ (thiscall, no argument): sets the vtable; when there is no engine object yet, allocates
 * 0x44 bytes, constructs the object there (0x1900165A, returns it) and stores the result (null when the allocation fails). */
RebuiltSoundEngine *CC_THISCALL S4R_RebuiltSoundEngine_ctor(RebuiltSoundEngine *self)
{
    *reinterpret_cast<uintptr_t *>(self) = RebuiltSoundEngine::kVTable;
    if (!Main()) {
        void *block = OperatorNew(0x44);
        SoundEngineCore::Current() =
            block ? reinterpret_cast<SoundEngineCore *>(reinterpret_cast<void *(CC_THISCALL *)(void *)>(0x1900165A)(block))
                  : nullptr;
    }
    return self;
}

/* 0x19001055 ??1ISoundEngine@@UAE@XZ (thiscall, no argument, virtual): sets the vtable, then destroys the voice chat object
 * (its body 0x19003CFE, then operator delete) and clears the global, then shuts the engine down (0x19001D69) and calls the
 * deleting destructor of the engine object through its vtable slot 0 with flag 1; the engine global is cleared last. */
void CC_THISCALL S4R_RebuiltSoundEngine_dtor(RebuiltSoundEngine *self)
{
    *reinterpret_cast<uintptr_t *>(self) = RebuiltSoundEngine::kVTable;
    VoiceChat *vc = Vc();
    if (vc) {
        reinterpret_cast<void(CC_THISCALL *)(VoiceChat *)>(0x19003CFE)(vc);
        OperatorDelete(vc);
        VoiceChat::Current() = nullptr;
    }
    if (Main()) {
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19001D69)(Main());
        SoundEngineCore *engine = Main();
        if (engine) {
            void **table = *reinterpret_cast<void ***>(engine);
            reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, int32_t)>(table[0])(engine, 1);
        }
        SoundEngineCore::Current() = nullptr;
    }
}

/* 0x190010A8 ?Init@RebuiltSoundEngine@@QAG_NPADH_NHHH@Z (stdcall, this + 6 arguments, ret 0x1C): the internal Init (0x19001778,
 * thiscall, 6 stack arguments, ret 0x18) runs on the engine object. The result is the callee's eax (bool). */
bool CC_STDCALL S4R_RebuiltSoundEngine_Init(RebuiltSoundEngine *self, const char *path, int32_t rate, bool stereo, int32_t bits,
                                      int32_t channels, int32_t a)
{
    (void)self;
    return reinterpret_cast<bool(CC_THISCALL *)(SoundEngineCore *, const char *, int32_t, bool, int32_t, int32_t, int32_t)>(
        0x19001778)(Main(), path, rate, stereo, bits, channels, a);
}

/* 0x190010CC ?StopPlayback@RebuiltSoundEngine@@QAGXXZ (stdcall, this): calls the internal 0x19001C7D on the engine object. */
void CC_STDCALL S4R_RebuiltSoundEngine_StopPlayback(RebuiltSoundEngine *self)
{
    (void)self;
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19001C7D)(Main());
}

/* 0x190010DA ?Shutdown@RebuiltSoundEngine@@QAGXXZ (stdcall, this): calls the internal shutdown 0x19001D69. */
void CC_STDCALL S4R_RebuiltSoundEngine_Shutdown(RebuiltSoundEngine *self)
{
    (void)self;
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19001D69)(Main());
}

/* 0x190010E8 ?GetCpuUsage@RebuiltSoundEngine@@QAGHXZ (stdcall, this): returns the internal 0x19001D56 (eax). */
int32_t CC_STDCALL S4R_RebuiltSoundEngine_GetCpuUsage(RebuiltSoundEngine *self)
{
    (void)self;
    return reinterpret_cast<int32_t(CC_THISCALL *)(SoundEngineCore *)>(0x19001D56)(Main());
}

/* 0x190010F6 ?PlaySoundFile@RebuiltSoundEngine@@QAGIPBDHH@Z (stdcall, this + file, volume, a; ret 0x10): internal 0x19001ACF with
 * (file, volume, a). */
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_PlaySoundFile(RebuiltSoundEngine *self, const char *file, int32_t volume, int32_t a)
{
    (void)self;
    return reinterpret_cast<uint32_t(CC_THISCALL *)(SoundEngineCore *, const char *, int32_t, int32_t)>(0x19001ACF)(
        Main(), file, volume, a);
}

/* 0x19001110 ?PlayStream@RebuiltSoundEngine@@QAGIPBDHH@Z (stdcall, this + file, volume, a; ret 0x10): internal 0x190019C6 with
 * (file, volume, a, 0, -1): the export pushes -1 first, then 0. */
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_PlayStream(RebuiltSoundEngine *self, const char *file, int32_t volume, int32_t a)
{
    (void)self;
    return reinterpret_cast<uint32_t(CC_THISCALL *)(SoundEngineCore *, const char *, int32_t, int32_t, int32_t, int32_t)>(
        0x190019C6)(Main(), file, volume, a, 0, -1);
}

/* 0x1900112E ?ChangeVolume@RebuiltSoundEngine@@QAG_NIH@Z (stdcall, this + h, v; ret 0xC): internal 0x19001D80 with (h, v). */
bool CC_STDCALL S4R_RebuiltSoundEngine_ChangeVolume(RebuiltSoundEngine *self, uint32_t h, int32_t v)
{
    (void)self;
    return reinterpret_cast<bool(CC_THISCALL *)(SoundEngineCore *, uint32_t, int32_t)>(0x19001D80)(Main(), h, v);
}

/* 0x19001144 ?GetVolume@RebuiltSoundEngine@@QAGHI@Z (stdcall, this + h; ret 8): internal 0x19001E54 with (h). */
int32_t CC_STDCALL S4R_RebuiltSoundEngine_GetVolume(RebuiltSoundEngine *self, uint32_t h)
{
    (void)self;
    return reinterpret_cast<int32_t(CC_THISCALL *)(SoundEngineCore *, uint32_t)>(0x19001E54)(Main(), h);
}

/* 0x19001156 ?ChangePan@RebuiltSoundEngine@@QAG_NIH@Z (stdcall, this + h, pan; ret 0xC): internal 0x19001E01 with (h, pan). */
bool CC_STDCALL S4R_RebuiltSoundEngine_ChangePan(RebuiltSoundEngine *self, uint32_t h, int32_t pan)
{
    (void)self;
    return reinterpret_cast<bool(CC_THISCALL *)(SoundEngineCore *, uint32_t, int32_t)>(0x19001E01)(Main(), h, pan);
}

/* 0x1900116C ?Fade@RebuiltSoundEngine@@QAG_NIHH@Z (stdcall, this + h, volume, ms; ret 0x10): internal 0x19001E8E with (h, volume, ms).
 * The internal Fade is not hooked (its float math is not reproduced exactly); this thunk calls the original. */
bool CC_STDCALL S4R_RebuiltSoundEngine_Fade(RebuiltSoundEngine *self, uint32_t h, int32_t volume, int32_t ms)
{
    (void)self;
    return reinterpret_cast<bool(CC_THISCALL *)(SoundEngineCore *, uint32_t, int32_t, int32_t)>(0x19001E8E)(Main(), h, volume,
                                                                                                        ms);
}

/* 0x19001186 ?SetTimerInterval@RebuiltSoundEngine@@QAGXH@Z (stdcall, this + ms; ret 8): internal 0x19001F56 with (ms). */
void CC_STDCALL S4R_RebuiltSoundEngine_SetTimerInterval(RebuiltSoundEngine *self, int32_t ms)
{
    (void)self;
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, int32_t)>(0x19001F56)(Main(), ms);
}

/* 0x19001198 ?Perform@RebuiltSoundEngine@@QAGXXZ (stdcall, this): the engine's Perform (0x19001F60); then, when voice chat runs,
 * its Perform (0x1900404E) on the voice chat object. */
void CC_STDCALL S4R_RebuiltSoundEngine_Perform(RebuiltSoundEngine *self)
{
    (void)self;
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19001F60)(Main());
    VoiceChat *vc = Vc();
    if (vc)
        reinterpret_cast<void(CC_THISCALL *)(VoiceChat *)>(0x1900404E)(vc);
}

/* 0x190011B5 ?InitPlaylist@RebuiltSoundEngine@@QAGXHH@Z (stdcall, this + list, a; ret 0xC): internal 0x190020D4 with (list, a). */
void CC_STDCALL S4R_RebuiltSoundEngine_InitPlaylist(RebuiltSoundEngine *self, int32_t list, int32_t a)
{
    (void)self;
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, int32_t, int32_t)>(0x190020D4)(Main(), list, a);
}

/* 0x190011CB ?AddTitleToPlaylist@RebuiltSoundEngine@@QAG_NHPAV?$basic_string@...@@H@Z (stdcall, this + list, file, fadeTime; ret 0x10):
 * internal 0x190020EF with (list, file, fadeTime). */
bool CC_STDCALL S4R_RebuiltSoundEngine_AddTitleToPlaylist(RebuiltSoundEngine *self, int32_t list, msvc6::MsvcString *file, int32_t fadeTime)
{
    (void)self;
    return reinterpret_cast<bool(CC_THISCALL *)(SoundEngineCore *, int32_t, msvc6::MsvcString *, int32_t)>(0x190020EF)(
        Main(), list, file, fadeTime);
}

/* 0x190011E5 ?PlaySoundFromMemory@RebuiltSoundEngine@@QAGIPAIPADIHHH_N@Z (stdcall, this + 7 arguments; ret 0x20): internal 0x19001B9E
 * with the same seven arguments in order. */
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_PlaySoundFromMemory(RebuiltSoundEngine *self, uint32_t *out, const char *ext, uint32_t size,
                                                         int32_t volume, int32_t pan, int32_t a, bool loop)
{
    (void)self;
    return reinterpret_cast<uint32_t(CC_THISCALL *)(SoundEngineCore *, uint32_t *, const char *, uint32_t, int32_t, int32_t,
                                                    int32_t, bool)>(0x19001B9E)(Main(), out, ext, size, volume, pan, a, loop);
}

/* 0x1900120C ?StopSample@RebuiltSoundEngine@@QAGXI@Z (stdcall, this + h; ret 8): internal 0x19002118 with (h). No null check. */
void CC_STDCALL S4R_RebuiltSoundEngine_StopSample(RebuiltSoundEngine *self, uint32_t h)
{
    (void)self;
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, uint32_t)>(0x19002118)(Main(), h);
}

/* 0x1900121E ?StopStreams@RebuiltSoundEngine@@QAGXXZ (stdcall, this): internal 0x19002219. No null check. */
void CC_STDCALL S4R_RebuiltSoundEngine_StopStreams(RebuiltSoundEngine *self)
{
    (void)self;
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19002219)(Main());
}

/* 0x1900122C ?StopSounds@RebuiltSoundEngine@@QAGXXZ (stdcall, this): internal 0x190021E6. No null check. */
void CC_STDCALL S4R_RebuiltSoundEngine_StopSounds(RebuiltSoundEngine *self)
{
    (void)self;
    reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x190021E6)(Main());
}

/* 0x1900123A ?GetDigitalDriver@RebuiltSoundEngine@@QAGIXZ (stdcall, this): internal 0x19002356 (mov eax, [ecx+0x24]; ret). */
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_GetDigitalDriver(RebuiltSoundEngine *self)
{
    (void)self;
    return reinterpret_cast<uint32_t(CC_THISCALL *)(SoundEngineCore *)>(0x19002356)(Main());
}

/* 0x19001248 ?IsRunning@RebuiltSoundEngine@@QAG_NI@Z (stdcall, this + h; ret 8): internal 0x19002393 with (h). No null check. */
bool CC_STDCALL S4R_RebuiltSoundEngine_IsRunning(RebuiltSoundEngine *self, uint32_t h)
{
    (void)self;
    return reinterpret_cast<bool(CC_THISCALL *)(SoundEngineCore *, uint32_t)>(0x19002393)(Main(), h);
}

/* 0x1900125A ?CreatePlaylists@RebuiltSoundEngine@@QAGXH@Z (stdcall, this + n; ret 8): when the engine object exists, internal
 * 0x19002459 with (n). */
void CC_STDCALL S4R_RebuiltSoundEngine_CreatePlaylists(RebuiltSoundEngine *self, int32_t n)
{
    (void)self;
    if (Main())
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, int32_t)>(0x19002459)(Main(), n);
}

/* 0x19001270 ?StartPlaylist@RebuiltSoundEngine@@QAGIHH@Z (stdcall, this + list, volume; ret 0xC): when the engine object exists,
 * internal 0x1900250E with (list, volume) and its eax; otherwise 0. */
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_StartPlaylist(RebuiltSoundEngine *self, int32_t list, int32_t volume)
{
    (void)self;
    if (!Main())
        return 0;
    return reinterpret_cast<uint32_t(CC_THISCALL *)(SoundEngineCore *, int32_t, int32_t)>(0x1900250E)(Main(), list, volume);
}

/* 0x1900128E ?ChangePlaylist@RebuiltSoundEngine@@QAGIHH@Z (stdcall, this + list, volume; ret 0xC): when the engine object exists,
 * internal 0x19002602 with (list, volume) and its eax; otherwise 0. */
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_ChangePlaylist(RebuiltSoundEngine *self, int32_t list, int32_t volume)
{
    (void)self;
    if (!Main())
        return 0;
    return reinterpret_cast<uint32_t(CC_THISCALL *)(SoundEngineCore *, int32_t, int32_t)>(0x19002602)(Main(), list, volume);
}

/* 0x190012AC ?ChangeStreamVolume@RebuiltSoundEngine@@QAGXH@Z (stdcall, this + v; ret 8): when the engine object exists, internal
 * 0x1900254F with (v). */
void CC_STDCALL S4R_RebuiltSoundEngine_ChangeStreamVolume(RebuiltSoundEngine *self, int32_t v)
{
    (void)self;
    if (Main())
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, int32_t)>(0x1900254F)(Main(), v);
}

/* 0x190012C2 ?ChangeSoundVolume@RebuiltSoundEngine@@QAGXH@Z (stdcall, this + v; ret 8): when the engine object exists, internal
 * 0x190025B9 with (v). */
void CC_STDCALL S4R_RebuiltSoundEngine_ChangeSoundVolume(RebuiltSoundEngine *self, int32_t v)
{
    (void)self;
    if (Main())
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, int32_t)>(0x190025B9)(Main(), v);
}

/* 0x190012D8 ?PausePlayback@RebuiltSoundEngine@@QAGX_N@Z (stdcall, this + flag; ret 8): when the engine object exists, internal
 * 0x19002801 (PauseAll) for a nonzero flag byte, 0x19002867 (ResumeAll) otherwise. */
void CC_STDCALL S4R_RebuiltSoundEngine_PausePlayback(RebuiltSoundEngine *self, bool pause)
{
    (void)self;
    if (!Main())
        return;
    if (pause)
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19002801)(Main());
    else
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19002867)(Main());
}

/* 0x190012F8 ?GetNumberOfSoundCards@RebuiltSoundEngine@@QAGHXZ (stdcall, this): when the engine object exists, internal 0x1900175C
 * (eax); otherwise 0. */
int32_t CC_STDCALL S4R_RebuiltSoundEngine_GetNumberOfSoundCards(RebuiltSoundEngine *self)
{
    (void)self;
    if (!Main())
        return 0;
    return reinterpret_cast<int32_t(CC_THISCALL *)(SoundEngineCore *)>(0x1900175C)(Main());
}

/* 0x1900130E ?SetSoundCard@RebuiltSoundEngine@@QAGXH@Z (stdcall, this + card; ret 8): when the engine object exists, internal
 * 0x19002A0D (SoundEngineCore::SetSoundCard: mov [ecx+0x1C], arg; ret 4) with (card). The only caller of 0x19002A0D. */
void CC_STDCALL S4R_RebuiltSoundEngine_SetSoundCard(RebuiltSoundEngine *self, int32_t card)
{
    (void)self;
    if (Main())
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, int32_t)>(0x19002A0D)(Main(), card);
}

/* 0x19001324 ?GetSoundCardName@RebuiltSoundEngine@@QAG?AV?$basic_string@...@@H@Z (stdcall, this + hidden result + index; ret 0xC).
 * With the engine object: internal 0x190029CB fills the result with (result, index); the result pointer is returned.
 * Without it: the result is set to the empty string. The listing writes the allocator byte taken from the top byte of the
 * result pointer ([ebp+0xF]) and then runs _Tidy(false) and assign(strlen(...)) through the IAT. The listing calls strlen
 * through 0x19004720, which is a jmp to the IAT slot 0x19005070; the IAT slot is called here directly. The string constant at
 * 0x1900726C is the empty string. */
msvc6::MsvcString *CC_STDCALL S4R_RebuiltSoundEngine_GetSoundCardName(RebuiltSoundEngine *self, msvc6::MsvcString *result, int32_t index)
{
    (void)self;
    if (Main()) {
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *, msvc6::MsvcString *, int32_t)>(0x190029CB)(Main(), result,
                                                                                                          index);
        return result;
    }
    uint8_t allocator = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(result) >> 24);
    *reinterpret_cast<uint8_t *>(result) = allocator;
    reinterpret_cast<void(CC_THISCALL *)(msvc6::MsvcString *, bool)>(SE_IAT(0x19005030))(result, false);
    const char *text = reinterpret_cast<const char *>(0x1900726C);
    size_t length = reinterpret_cast<size_t(CC_CDECL *)(const char *)>(SE_IAT(0x19005070))(text);
    reinterpret_cast<msvc6::MsvcString *(CC_THISCALL *)(msvc6::MsvcString *, const char *, size_t)>(SE_IAT(0x19005034))(
        result, text, length);
    return result;
}

/* 0x19001378 ?SkipTitle@RebuiltSoundEngine@@QAGXXZ (stdcall, this): when the engine object exists, internal 0x19002A17. */
void CC_STDCALL S4R_RebuiltSoundEngine_SkipTitle(RebuiltSoundEngine *self)
{
    (void)self;
    if (Main())
        reinterpret_cast<void(CC_THISCALL *)(SoundEngineCore *)>(0x19002A17)(Main());
}

/* 0x1900138A ?VCToggleRecording@RebuiltSoundEngine@@QAGX_N@Z (stdcall, this + flag; ret 8): when voice chat runs, internal 0x19004028
 * with the flag. */
void CC_STDCALL S4R_RebuiltSoundEngine_VCToggleRecording(RebuiltSoundEngine *self, bool flag)
{
    (void)self;
    if (Vc())
        reinterpret_cast<void(CC_THISCALL *)(VoiceChat *, bool)>(0x19004028)(Vc(), flag);
}

/* 0x1900144F ?VCStop@RebuiltSoundEngine@@QAGXXZ (stdcall, this): when voice chat runs, its body 0x19003CFE, then operator delete,
 * then the voice chat global is cleared. */
void CC_STDCALL S4R_RebuiltSoundEngine_VCStop(RebuiltSoundEngine *self)
{
    (void)self;
    VoiceChat *vc = Vc();
    if (vc) {
        reinterpret_cast<void(CC_THISCALL *)(VoiceChat *)>(0x19003CFE)(vc);
        OperatorDelete(vc);
        VoiceChat::Current() = nullptr;
    }
}

/* 0x19001478 ?VCReceivePackage@RebuiltSoundEngine@@QAG_NPACH@Z (stdcall, this + package, size; ret 0xC): when voice chat runs,
 * internal 0x19003FF1 with (package, size); otherwise false. */
bool CC_STDCALL S4R_RebuiltSoundEngine_VCReceivePackage(RebuiltSoundEngine *self, char *package, int32_t size)
{
    (void)self;
    if (!Vc())
        return false;
    return reinterpret_cast<bool(CC_THISCALL *)(VoiceChat *, char *, int32_t)>(0x19003FF1)(Vc(), package, size);
}

/* 0x19001496 ?VCGetInputRate@RebuiltSoundEngine@@QAGHXZ (stdcall, this): when voice chat runs, internal 0x19004020 (eax); else 0. */
int32_t CC_STDCALL S4R_RebuiltSoundEngine_VCGetInputRate(RebuiltSoundEngine *self)
{
    (void)self;
    if (!Vc())
        return 0;
    return reinterpret_cast<int32_t(CC_THISCALL *)(VoiceChat *)>(0x19004020)(Vc());
}

/* 0x190014AC ?VCUsesFullDuplex@RebuiltSoundEngine@@QAG_NXZ (stdcall, this): when voice chat runs, internal 0x19004076; else false. */
bool CC_STDCALL S4R_RebuiltSoundEngine_VCUsesFullDuplex(RebuiltSoundEngine *self)
{
    (void)self;
    if (!Vc())
        return false;
    return reinterpret_cast<bool(CC_THISCALL *)(VoiceChat *)>(0x19004076)(Vc());
}

/* 0x190014C2 ?VCIsRecording@RebuiltSoundEngine@@QAG_NXZ (stdcall, this): when voice chat runs, internal 0x1900407E; else false. */
bool CC_STDCALL S4R_RebuiltSoundEngine_VCIsRecording(RebuiltSoundEngine *self)
{
    (void)self;
    if (!Vc())
        return false;
    return reinterpret_cast<bool(CC_THISCALL *)(VoiceChat *)>(0x1900407E)(Vc());
}

/* 0x190014D8 ?VCCalcBaseNoise@RebuiltSoundEngine@@QAGXXZ (stdcall, this): when voice chat runs, internal 0x19004086. */
void CC_STDCALL S4R_RebuiltSoundEngine_VCCalcBaseNoise(RebuiltSoundEngine *self)
{
    (void)self;
    if (Vc())
        reinterpret_cast<void(CC_THISCALL *)(VoiceChat *)>(0x19004086)(Vc());
}

/* 0x190014EA ?VCSetTestMode@RebuiltSoundEngine@@QAGX_N@Z (stdcall, this + flag; ret 8): when voice chat runs, internal 0x190043C0
 * with the flag. */
void CC_STDCALL S4R_RebuiltSoundEngine_VCSetTestMode(RebuiltSoundEngine *self, bool flag)
{
    (void)self;
    if (Vc())
        reinterpret_cast<void(CC_THISCALL *)(VoiceChat *, bool)>(0x190043C0)(Vc(), flag);
}

/* 0x19001500 ?VCSetVolume@RebuiltSoundEngine@@QAGXH@Z (stdcall, this + v; ret 8): when voice chat runs, internal 0x19004415 with (v). */
void CC_STDCALL S4R_RebuiltSoundEngine_VCSetVolume(RebuiltSoundEngine *self, int32_t v)
{
    (void)self;
    if (Vc())
        reinterpret_cast<void(CC_THISCALL *)(VoiceChat *, int32_t)>(0x19004415)(Vc(), v);
}

/* 0x19001516 ?VCSetMicVolume@RebuiltSoundEngine@@QAGXH@Z (stdcall, this + v; ret 8): when voice chat runs, internal 0x19004460 with (v). */
void CC_STDCALL S4R_RebuiltSoundEngine_VCSetMicVolume(RebuiltSoundEngine *self, int32_t v)
{
    (void)self;
    if (Vc())
        reinterpret_cast<void(CC_THISCALL *)(VoiceChat *, int32_t)>(0x19004460)(Vc(), v);
}

/* 0x1900152C ?VCGetMicVolume@RebuiltSoundEngine@@QAGHXZ (stdcall, this): when voice chat runs, internal 0x1900447C (eax); else 0. */
int32_t CC_STDCALL S4R_RebuiltSoundEngine_VCGetMicVolume(RebuiltSoundEngine *self)
{
    (void)self;
    if (!Vc())
        return 0;
    return reinterpret_cast<int32_t(CC_THISCALL *)(VoiceChat *)>(0x1900447C)(Vc());
}

/* 0x1900159A ??0ISoundEngine@@QAE@ABV0@@Z (thiscall, one argument; ret 4): stores the vtable (mov eax, ecx; mov [eax], vtable)
 * and returns this. The argument is not read. */
RebuiltSoundEngine *CC_THISCALL S4R_RebuiltSoundEngine_CopyConstructor(RebuiltSoundEngine *self, const RebuiltSoundEngine *source)
{
    (void)source;
    *reinterpret_cast<uintptr_t *>(self) = RebuiltSoundEngine::kVTable;
    return self;
}

/* 0x190015A5 ??4ISoundEngine@@QAEAAV0@ABV0@@Z (thiscall, one argument; ret 4): returns this, the argument is not read. */
RebuiltSoundEngine &CC_THISCALL S4R_RebuiltSoundEngine_Assign(RebuiltSoundEngine *self, const RebuiltSoundEngine *source)
{
    (void)source;
    return *self;
}

} // namespace engine::soundengine
