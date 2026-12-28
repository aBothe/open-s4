/*
 * SoundEngineHooks.cpp - the hook table for SoundEngine.dll (image base 0x19000000). Each entry: the original address, the
 * first five bytes read from the DLL (checked before anything is written), the rebuilt function, and the tag used by
 * S4REBUILD_SKIP. Hooked addresses are never jumped into (checked when the table was generated).
 *
 * The playlist AddTitle 0x19002A9F (SEH frame) is in the table: its unwind action is UnwindGuard (SoundPlaylist.cpp).
 * Not in the table (kept at their original code): the functions with an
 * SEH frame or std::string (see SoundEngineCore.cpp). Fade 0x19001E8E and UpdateFades 0x19001FA3 are in the table (x87 in asm).
 */
#include <stddef.h>
#include <stdint.h>
#include "s4.h"
#include "msvc6.h"
#include "../DllHook.hpp"
#include "../DllHooks.hpp"
#include "RebuiltSoundEngine.hpp"
#include "SoundEngineCore.hpp"
#include "SoundPlaylist.hpp"
#include "VoiceChat.hpp"
#include "VoiceClient.hpp"
#include "VoiceEventHandle.hpp"
#include "VoiceRecorder.hpp"

namespace engine::soundengine {

/* RebuiltSoundEngine exports (stdcall members, this as the first stack argument; see RebuiltSoundEngine.cpp) */
unsigned CC_STDCALL S4R_GetSoundInterfaceVersion(void);
RebuiltSoundEngine *CC_THISCALL S4R_RebuiltSoundEngine_ctor(RebuiltSoundEngine *self);
void CC_THISCALL S4R_RebuiltSoundEngine_dtor(RebuiltSoundEngine *self);
bool CC_STDCALL S4R_RebuiltSoundEngine_Init(RebuiltSoundEngine *self, const char *path, int32_t rate, bool stereo, int32_t bits,
                                      int32_t channels, int32_t a);
void CC_STDCALL S4R_RebuiltSoundEngine_StopPlayback(RebuiltSoundEngine *self);
void CC_STDCALL S4R_RebuiltSoundEngine_Shutdown(RebuiltSoundEngine *self);
int32_t CC_STDCALL S4R_RebuiltSoundEngine_GetCpuUsage(RebuiltSoundEngine *self);
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_PlaySoundFile(RebuiltSoundEngine *self, const char *file, int32_t volume, int32_t a);
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_PlayStream(RebuiltSoundEngine *self, const char *file, int32_t volume, int32_t a);
bool CC_STDCALL S4R_RebuiltSoundEngine_ChangeVolume(RebuiltSoundEngine *self, uint32_t h, int32_t v);
int32_t CC_STDCALL S4R_RebuiltSoundEngine_GetVolume(RebuiltSoundEngine *self, uint32_t h);
bool CC_STDCALL S4R_RebuiltSoundEngine_ChangePan(RebuiltSoundEngine *self, uint32_t h, int32_t pan);
bool CC_STDCALL S4R_RebuiltSoundEngine_Fade(RebuiltSoundEngine *self, uint32_t h, int32_t volume, int32_t ms);
void CC_STDCALL S4R_RebuiltSoundEngine_SetTimerInterval(RebuiltSoundEngine *self, int32_t ms);
void CC_STDCALL S4R_RebuiltSoundEngine_Perform(RebuiltSoundEngine *self);
void CC_STDCALL S4R_RebuiltSoundEngine_InitPlaylist(RebuiltSoundEngine *self, int32_t list, int32_t a);
bool CC_STDCALL S4R_RebuiltSoundEngine_AddTitleToPlaylist(RebuiltSoundEngine *self, int32_t list, msvc6::MsvcString *file,
                                                    int32_t fadeTime);
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_PlaySoundFromMemory(RebuiltSoundEngine *self, uint32_t *out, const char *ext, uint32_t size,
                                                         int32_t volume, int32_t pan, int32_t a, bool loop);
void CC_STDCALL S4R_RebuiltSoundEngine_StopSample(RebuiltSoundEngine *self, uint32_t h);
void CC_STDCALL S4R_RebuiltSoundEngine_StopStreams(RebuiltSoundEngine *self);
void CC_STDCALL S4R_RebuiltSoundEngine_StopSounds(RebuiltSoundEngine *self);
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_GetDigitalDriver(RebuiltSoundEngine *self);
bool CC_STDCALL S4R_RebuiltSoundEngine_IsRunning(RebuiltSoundEngine *self, uint32_t h);
void CC_STDCALL S4R_RebuiltSoundEngine_CreatePlaylists(RebuiltSoundEngine *self, int32_t n);
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_StartPlaylist(RebuiltSoundEngine *self, int32_t list, int32_t volume);
uint32_t CC_STDCALL S4R_RebuiltSoundEngine_ChangePlaylist(RebuiltSoundEngine *self, int32_t list, int32_t volume);
void CC_STDCALL S4R_RebuiltSoundEngine_ChangeStreamVolume(RebuiltSoundEngine *self, int32_t v);
void CC_STDCALL S4R_RebuiltSoundEngine_ChangeSoundVolume(RebuiltSoundEngine *self, int32_t v);
void CC_STDCALL S4R_RebuiltSoundEngine_PausePlayback(RebuiltSoundEngine *self, bool pause);
int32_t CC_STDCALL S4R_RebuiltSoundEngine_GetNumberOfSoundCards(RebuiltSoundEngine *self);
void CC_STDCALL S4R_RebuiltSoundEngine_SetSoundCard(RebuiltSoundEngine *self, int32_t card);
msvc6::MsvcString *CC_STDCALL S4R_RebuiltSoundEngine_GetSoundCardName(RebuiltSoundEngine *self, msvc6::MsvcString *result, int32_t index);
void CC_STDCALL S4R_RebuiltSoundEngine_SkipTitle(RebuiltSoundEngine *self);
void CC_STDCALL S4R_RebuiltSoundEngine_VCToggleRecording(RebuiltSoundEngine *self, bool flag);
void CC_STDCALL S4R_RebuiltSoundEngine_VCStop(RebuiltSoundEngine *self);
bool CC_STDCALL S4R_RebuiltSoundEngine_VCReceivePackage(RebuiltSoundEngine *self, char *package, int32_t size);
int32_t CC_STDCALL S4R_RebuiltSoundEngine_VCGetInputRate(RebuiltSoundEngine *self);
bool CC_STDCALL S4R_RebuiltSoundEngine_VCUsesFullDuplex(RebuiltSoundEngine *self);
bool CC_STDCALL S4R_RebuiltSoundEngine_VCIsRecording(RebuiltSoundEngine *self);
void CC_STDCALL S4R_RebuiltSoundEngine_VCCalcBaseNoise(RebuiltSoundEngine *self);
void CC_STDCALL S4R_RebuiltSoundEngine_VCSetTestMode(RebuiltSoundEngine *self, bool flag);
void CC_STDCALL S4R_RebuiltSoundEngine_VCSetVolume(RebuiltSoundEngine *self, int32_t v);
void CC_STDCALL S4R_RebuiltSoundEngine_VCSetMicVolume(RebuiltSoundEngine *self, int32_t v);
int32_t CC_STDCALL S4R_RebuiltSoundEngine_VCGetMicVolume(RebuiltSoundEngine *self);
RebuiltSoundEngine *CC_THISCALL S4R_RebuiltSoundEngine_CopyConstructor(RebuiltSoundEngine *self, const RebuiltSoundEngine *source);
RebuiltSoundEngine &CC_THISCALL S4R_RebuiltSoundEngine_Assign(RebuiltSoundEngine *self, const RebuiltSoundEngine *source);

/* SoundEngineCore internals (thiscall members, as in SoundEngineCore.cpp) */
CC_THISCALL SoundEngineCore *S4R_SoundEngineCore_Construct(SoundEngineCore *self);
CC_THISCALL int32_t S4R_SoundEngineCore_EnumerateSoundCards(SoundEngineCore *self);
CC_THISCALL void S4R_SoundEngineCore_SetSoundCard(SoundEngineCore *self, int32_t card);
CC_THISCALL bool S4R_SoundEngineCore_OpenDriver(SoundEngineCore *self);
CC_THISCALL void S4R_SoundEngineCore_AllocateTables(SoundEngineCore *self);
CC_THISCALL void S4R_SoundEngineCore_FreeTables(SoundEngineCore *self);
CC_THISCALL int32_t S4R_SoundEngineCore_FindFreeStream(SoundEngineCore *self);
CC_THISCALL int32_t S4R_SoundEngineCore_FindFinishedSample(SoundEngineCore *self);
CC_THISCALL bool S4R_SoundEngineCore_Init(SoundEngineCore *self, const char *redistDir, int32_t rate, bool stereo,
                                          int32_t bits, int32_t sampleSlots, int32_t streamSlots);
CC_THISCALL uint32_t S4R_SoundEngineCore_PlaySoundFile(SoundEngineCore *self, const char *file, int32_t volume, int32_t pan);
CC_THISCALL uint32_t S4R_SoundEngineCore_PlaySoundFromMemory(SoundEngineCore *self, void *buffer, const char *name,
                                                             uint32_t size, int32_t volume, int32_t pan, int32_t speed,
                                                             bool eos);
CC_THISCALL uint32_t S4R_SoundEngineCore_PlayStream(SoundEngineCore *self, const char *file, int32_t volume, int32_t pan,
                                                    bool withEndCallback, int32_t queueSlot);
CC_THISCALL void S4R_SoundEngineCore_StopAllSamples(SoundEngineCore *self);
CC_THISCALL void S4R_SoundEngineCore_StopAllStreams(SoundEngineCore *self);
CC_THISCALL void S4R_SoundEngineCore_StopSample(SoundEngineCore *self, int32_t id);
CC_THISCALL void S4R_SoundEngineCore_StopAll(SoundEngineCore *self);
CC_THISCALL void S4R_SoundEngineCore_Shutdown(SoundEngineCore *self);
CC_THISCALL int32_t S4R_SoundEngineCore_GetCpuUsage(SoundEngineCore *self);
CC_THISCALL bool S4R_SoundEngineCore_ChangeVolume(SoundEngineCore *self, int32_t id, int32_t volume);
CC_THISCALL bool S4R_SoundEngineCore_ChangePan(SoundEngineCore *self, int32_t id, int32_t pan);
CC_THISCALL int32_t S4R_SoundEngineCore_GetVolume(SoundEngineCore *self, int32_t id);
CC_THISCALL void S4R_SoundEngineCore_SetTimerInterval(SoundEngineCore *self, int32_t ms);
CC_THISCALL void S4R_SoundEngineCore_Perform(SoundEngineCore *self);
CC_THISCALL void S4R_SoundEngineCore_InitPlaylist(SoundEngineCore *self, int32_t list, int32_t a);
CC_THISCALL bool S4R_SoundEngineCore_AddTitleToPlaylist(SoundEngineCore *self, int32_t list, void *file, int32_t fadeTime);
CC_THISCALL int32_t S4R_SoundEngineCore_SampleIdByHandle(SoundEngineCore *self, void *handle);
CC_THISCALL bool S4R_SoundEngineCore_IsRunning(SoundEngineCore *self, int32_t id);
CC_THISCALL int32_t S4R_SoundEngineCore_FindSampleIndex(SoundEngineCore *self, int32_t id);
CC_THISCALL int32_t S4R_SoundEngineCore_FindStreamIndex(SoundEngineCore *self, int32_t id);
CC_THISCALL void S4R_SoundEngineCore_SetStreamVolumes(SoundEngineCore *self, int32_t volume);
CC_THISCALL void S4R_SoundEngineCore_SetSamplesVolume(SoundEngineCore *self, int32_t volume);
CC_THISCALL void S4R_SoundEngineCore_PauseAll(SoundEngineCore *self);
CC_THISCALL void S4R_SoundEngineCore_ResumeAll(SoundEngineCore *self);
CC_STDCALL void S4R_SoundEngineCore_StartStreamCallback(void *handle);
CC_STDCALL void S4R_SoundEngineCore_SampleEndCallback(void *handle);
CC_STDCALL void S4R_SoundEngineCore_StreamEndCallback(void *handle);
CC_THISCALL void S4R_SoundEngineCore_OnStreamFinished(SoundEngineCore *self, void *handle);
CC_THISCALL int32_t S4R_SoundEngineCore_StartQueued(SoundEngineCore *self, int32_t list, int32_t volume);
CC_THISCALL uint32_t S4R_SoundEngineCore_PlayQueueEntry(SoundEngineCore *self, int32_t list, int32_t volume);
CC_THISCALL bool S4R_SoundEngineCore_Fade(SoundEngineCore *self, int32_t id, int32_t volume, int32_t ms);
CC_THISCALL void S4R_SoundEngineCore_UpdateFades(SoundEngineCore *self);

/* SoundPlaylist internals (thiscall members, as in SoundPlaylist.cpp) */
CC_THISCALL const char *S4R_SoundPlaylist_GetCurrentTitle(SoundPlaylist *self);
CC_THISCALL int32_t S4R_SoundPlaylist_UpdateStreamPosition(SoundPlaylist *self);
CC_THISCALL int32_t S4R_SoundPlaylist_SeekStream(SoundPlaylist *self);
CC_THISCALL int32_t S4R_SoundPlaylist_SetIndex(SoundPlaylist *self, int32_t value);
CC_THISCALL int32_t S4R_SoundPlaylist_SetField28(SoundPlaylist *self, int32_t value);
CC_THISCALL int32_t S4R_SoundPlaylist_SetStream(SoundPlaylist *self, int32_t stream);
CC_THISCALL uint32_t S4R_SoundPlaylist_GetItemValue(SoundPlaylist *self, int32_t i);
CC_THISCALL void S4R_SoundPlaylist_AddTitle(SoundPlaylist *self, const msvc6::MsvcString *file, int32_t fadeTime);
CC_THISCALL void S4R_SoundPlaylist_Construct(SoundPlaylist *self);
CC_THISCALL void S4R_SoundPlaylist_Destruct(SoundPlaylist *self);
CC_THISCALL void S4R_SoundEngineCore_CreateQueue(SoundEngineCore *self, int32_t count);
CC_THISCALL msvc6::MsvcString *S4R_SoundEngineCore_CopyCardName(SoundEngineCore *self, msvc6::MsvcString *result, int32_t index);
CC_THISCALL void S4R_SoundPlaylist_Init(SoundPlaylist *self, int32_t field20);
CC_THISCALL void S4R_SoundPlaylist_Clear(SoundPlaylist *self);
CC_THISCALL void S4R_SoundPlaylist_NextTitle(SoundPlaylist *self);
CC_THISCALL void S4R_SoundPlaylist_SeekFromStreamInfo(SoundPlaylist *self);

/* VoiceChat internals (thiscall members, as in VoiceChat.cpp) */
CC_THISCALL void S4R_VoiceChat_SendPending(VoiceChat *self);

namespace {

const DllHook kSoundEngineHooks[] = {
    {0x19001000, {0xB8, 0x97, 0x00, 0x00, 0x00}, (void *)S4R_GetSoundInterfaceVersion, "SoundEngine::RebuiltSoundEngine::GetSoundInterfaceVersion"},
    {0x19001006, {0xB8, 0xAE, 0x4A, 0x00, 0x19}, (void *)S4R_RebuiltSoundEngine_ctor, "SoundEngine::RebuiltSoundEngine::ctor"},
    {0x19001055, {0xC7, 0x01, 0xB0, 0x51, 0x00}, (void *)S4R_RebuiltSoundEngine_dtor, "SoundEngine::RebuiltSoundEngine::dtor"},
    {0x190010A8, {0x55, 0x8B, 0xEC, 0xFF, 0x75}, (void *)S4R_RebuiltSoundEngine_Init, "SoundEngine::RebuiltSoundEngine::Init"},
    {0x190010CC, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_StopPlayback, "SoundEngine::RebuiltSoundEngine::StopPlayback"},
    {0x190010DA, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_Shutdown, "SoundEngine::RebuiltSoundEngine::Shutdown"},
    {0x190010E8, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_GetCpuUsage, "SoundEngine::RebuiltSoundEngine::GetCpuUsage"},
    {0x190010F6, {0xFF, 0x74, 0x24, 0x10, 0x8B}, (void *)S4R_RebuiltSoundEngine_PlaySoundFile, "SoundEngine::RebuiltSoundEngine::PlaySoundFile"},
    {0x19001110, {0x6A, 0xFF, 0x6A, 0x00, 0xFF}, (void *)S4R_RebuiltSoundEngine_PlayStream, "SoundEngine::RebuiltSoundEngine::PlayStream"},
    {0x1900112E, {0xFF, 0x74, 0x24, 0x0C, 0x8B}, (void *)S4R_RebuiltSoundEngine_ChangeVolume, "SoundEngine::RebuiltSoundEngine::ChangeVolume"},
    {0x19001144, {0xFF, 0x74, 0x24, 0x08, 0x8B}, (void *)S4R_RebuiltSoundEngine_GetVolume, "SoundEngine::RebuiltSoundEngine::GetVolume"},
    {0x19001156, {0xFF, 0x74, 0x24, 0x0C, 0x8B}, (void *)S4R_RebuiltSoundEngine_ChangePan, "SoundEngine::RebuiltSoundEngine::ChangePan"},
    {0x1900116C, {0xFF, 0x74, 0x24, 0x10, 0x8B}, (void *)S4R_RebuiltSoundEngine_Fade, "SoundEngine::RebuiltSoundEngine::Fade"},
    {0x19001186, {0xFF, 0x74, 0x24, 0x08, 0x8B}, (void *)S4R_RebuiltSoundEngine_SetTimerInterval, "SoundEngine::RebuiltSoundEngine::SetTimerInterval"},
    {0x19001198, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_Perform, "SoundEngine::RebuiltSoundEngine::Perform"},
    {0x190011B5, {0xFF, 0x74, 0x24, 0x0C, 0x8B}, (void *)S4R_RebuiltSoundEngine_InitPlaylist, "SoundEngine::RebuiltSoundEngine::InitPlaylist"},
    {0x190011CB, {0xFF, 0x74, 0x24, 0x10, 0x8B}, (void *)S4R_RebuiltSoundEngine_AddTitleToPlaylist, "SoundEngine::RebuiltSoundEngine::AddTitleToPlaylist"},
    {0x190011E5, {0x55, 0x8B, 0xEC, 0xFF, 0x75}, (void *)S4R_RebuiltSoundEngine_PlaySoundFromMemory, "SoundEngine::RebuiltSoundEngine::PlaySoundFromMemory"},
    {0x1900120C, {0xFF, 0x74, 0x24, 0x08, 0x8B}, (void *)S4R_RebuiltSoundEngine_StopSample, "SoundEngine::RebuiltSoundEngine::StopSample"},
    {0x1900121E, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_StopStreams, "SoundEngine::RebuiltSoundEngine::StopStreams"},
    {0x1900122C, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_StopSounds, "SoundEngine::RebuiltSoundEngine::StopSounds"},
    {0x1900123A, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_GetDigitalDriver, "SoundEngine::RebuiltSoundEngine::GetDigitalDriver"},
    {0x19001248, {0xFF, 0x74, 0x24, 0x08, 0x8B}, (void *)S4R_RebuiltSoundEngine_IsRunning, "SoundEngine::RebuiltSoundEngine::IsRunning"},
    {0x1900125A, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_CreatePlaylists, "SoundEngine::RebuiltSoundEngine::CreatePlaylists"},
    {0x19001270, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_StartPlaylist, "SoundEngine::RebuiltSoundEngine::StartPlaylist"},
    {0x1900128E, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_ChangePlaylist, "SoundEngine::RebuiltSoundEngine::ChangePlaylist"},
    {0x190012AC, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_ChangeStreamVolume, "SoundEngine::RebuiltSoundEngine::ChangeStreamVolume"},
    {0x190012C2, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_ChangeSoundVolume, "SoundEngine::RebuiltSoundEngine::ChangeSoundVolume"},
    {0x190012D8, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_PausePlayback, "SoundEngine::RebuiltSoundEngine::PausePlayback"},
    {0x190012F8, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_GetNumberOfSoundCards, "SoundEngine::RebuiltSoundEngine::GetNumberOfSoundCards"},
    {0x1900130E, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_SetSoundCard, "SoundEngine::RebuiltSoundEngine::SetSoundCard"},
    {0x19001324, {0x55, 0x8B, 0xEC, 0x51, 0x8B}, (void *)S4R_RebuiltSoundEngine_GetSoundCardName, "SoundEngine::RebuiltSoundEngine::GetSoundCardName"},
    {0x19001378, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_SkipTitle, "SoundEngine::RebuiltSoundEngine::SkipTitle"},
    {0x1900138A, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCToggleRecording, "SoundEngine::RebuiltSoundEngine::VCToggleRecording"},
    {0x1900144F, {0xA1, 0x68, 0x72, 0x00, 0x19}, (void *)S4R_RebuiltSoundEngine_VCStop, "SoundEngine::RebuiltSoundEngine::VCStop"},
    {0x19001478, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCReceivePackage, "SoundEngine::RebuiltSoundEngine::VCReceivePackage"},
    {0x19001496, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCGetInputRate, "SoundEngine::RebuiltSoundEngine::VCGetInputRate"},
    {0x190014AC, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCUsesFullDuplex, "SoundEngine::RebuiltSoundEngine::VCUsesFullDuplex"},
    {0x190014C2, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCIsRecording, "SoundEngine::RebuiltSoundEngine::VCIsRecording"},
    {0x190014D8, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCCalcBaseNoise, "SoundEngine::RebuiltSoundEngine::VCCalcBaseNoise"},
    {0x190014EA, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCSetTestMode, "SoundEngine::RebuiltSoundEngine::VCSetTestMode"},
    {0x19001500, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCSetVolume, "SoundEngine::RebuiltSoundEngine::VCSetVolume"},
    {0x19001516, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCSetMicVolume, "SoundEngine::RebuiltSoundEngine::VCSetMicVolume"},
    {0x1900152C, {0x8B, 0x0D, 0x68, 0x72, 0x00}, (void *)S4R_RebuiltSoundEngine_VCGetMicVolume, "SoundEngine::RebuiltSoundEngine::VCGetMicVolume"},
    {0x1900159A, {0x8B, 0xC1, 0xC7, 0x00, 0xB0}, (void *)S4R_RebuiltSoundEngine_CopyConstructor, "SoundEngine::RebuiltSoundEngine::CopyConstructor"},
    {0x190015A5, {0x8B, 0xC1, 0xC2, 0x04, 0x00}, (void *)S4R_RebuiltSoundEngine_Assign, "SoundEngine::RebuiltSoundEngine::Assign"},
    {0x1900165A, {0x56, 0x8B, 0xF1, 0x33, 0xC0}, (void *)S4R_SoundEngineCore_Construct, "SoundEngine::SoundEngineCore::Construct"},
    {0x1900175C, {0x56, 0x8B, 0xF1, 0x6A, 0x00}, (void *)S4R_SoundEngineCore_EnumerateSoundCards, "SoundEngine::SoundEngineCore::EnumerateSoundCards"},
    {0x19001778, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, (void *)S4R_SoundEngineCore_Init, "SoundEngine::SoundEngineCore::Init"},
    {0x190017FB, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_SoundEngineCore_AllocateTables, "SoundEngine::SoundEngineCore::AllocateTables"},
    {0x190018B6, {0x8B, 0x51, 0x04, 0x33, 0xC0}, (void *)S4R_SoundEngineCore_FindFreeStream, "SoundEngine::SoundEngineCore::FindFreeStream"},
    {0x190018D6, {0x53, 0x56, 0x57, 0x8B, 0xF9}, (void *)S4R_SoundEngineCore_FindFinishedSample, "SoundEngine::SoundEngineCore::FindFinishedSample"},
    {0x19001933, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)S4R_SoundEngineCore_OpenDriver, "SoundEngine::SoundEngineCore::OpenDriver"},
    {0x190019C6, {0x55, 0x8B, 0xEC, 0x56, 0x57}, (void *)S4R_SoundEngineCore_PlayStream, "SoundEngine::SoundEngineCore::PlayStream"},
    {0x19001ACF, {0x55, 0x8B, 0xEC, 0x53, 0x56}, (void *)S4R_SoundEngineCore_PlaySoundFile, "SoundEngine::SoundEngineCore::PlaySoundFile"},
    {0x19001B9E, {0x55, 0x8B, 0xEC, 0x56, 0x8B}, (void *)S4R_SoundEngineCore_PlaySoundFromMemory, "SoundEngine::SoundEngineCore::PlaySoundFromMemory"},
    {0x19001C7D, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_SoundEngineCore_StopAll, "SoundEngine::SoundEngineCore::StopAll"},
    {0x19001D56, {0x8B, 0x41, 0x24, 0x85, 0xC0}, (void *)S4R_SoundEngineCore_GetCpuUsage, "SoundEngine::SoundEngineCore::GetCpuUsage"},
    {0x19001D69, {0x56, 0x8B, 0xF1, 0xE8, 0x0C}, (void *)S4R_SoundEngineCore_Shutdown, "SoundEngine::SoundEngineCore::Shutdown"},
    {0x19001D80, {0x55, 0x8B, 0xEC, 0x53, 0x56}, (void *)S4R_SoundEngineCore_ChangeVolume, "SoundEngine::SoundEngineCore::ChangeVolume"},
    {0x19001E01, {0x56, 0x8B, 0xF1, 0xFF, 0x74}, (void *)S4R_SoundEngineCore_ChangePan, "SoundEngine::SoundEngineCore::ChangePan"},
    {0x19001E54, {0x56, 0x8B, 0xF1, 0xFF, 0x74}, (void *)S4R_SoundEngineCore_GetVolume, "SoundEngine::SoundEngineCore::GetVolume"},
    {0x19001F56, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_SoundEngineCore_SetTimerInterval, "SoundEngine::SoundEngineCore::SetTimerInterval"},
    {0x19001F60, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_SoundEngineCore_Perform, "SoundEngine::SoundEngineCore::Perform"},
    {0x190020D4, {0x8B, 0x44, 0x24, 0x04, 0xFF}, (void *)S4R_SoundEngineCore_InitPlaylist, "SoundEngine::SoundEngineCore::InitPlaylist"},
    {0x19002A1F, {0x51, 0x8B, 0xC1, 0x8A, 0x4C}, (void *)S4R_SoundPlaylist_Construct, "SoundEngine::SoundPlaylist::ctor"},
    {0x190029CB, {0x55, 0x8B, 0xEC, 0x51, 0x8B}, (void *)S4R_SoundEngineCore_CopyCardName, "SoundEngine::SoundEngineCore::CopyCardName"},
    {0x19002459, {0xB8, 0xD6, 0x4A, 0x00, 0x19}, (void *)S4R_SoundEngineCore_CreateQueue, "SoundEngine::SoundEngineCore::CreateQueue"},
    {0x19002A4B, {0xB8, 0xFF, 0x4A, 0x00, 0x19}, (void *)S4R_SoundPlaylist_Destruct, "SoundEngine::SoundPlaylist::dtor"},
    {0x19002A9F, {0xB8, 0x16, 0x4B, 0x00, 0x19}, (void *)S4R_SoundPlaylist_AddTitle, "SoundEngine::SoundPlaylist::AddTitle"},
    {0x190020EF, {0x8B, 0x51, 0x38, 0x85, 0xD2}, (void *)S4R_SoundEngineCore_AddTitleToPlaylist, "SoundEngine::SoundEngineCore::AddTitleToPlaylist"},
    {0x19002118, {0x56, 0x57, 0xFF, 0x74, 0x24}, (void *)S4R_SoundEngineCore_StopSample, "SoundEngine::SoundEngineCore::StopSample"},
    {0x190021B6, {0x56, 0x8B, 0x71, 0x08, 0x33}, (void *)S4R_SoundEngineCore_SampleIdByHandle, "SoundEngine::SoundEngineCore::SampleIdByHandle"},
    {0x190021E6, {0x53, 0x56, 0x8B, 0xF1, 0x83}, (void *)S4R_SoundEngineCore_StopAllSamples, "SoundEngine::SoundEngineCore::StopAllSamples"},
    {0x19002219, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_SoundEngineCore_StopAllStreams, "SoundEngine::SoundEngineCore::StopAllStreams"},
    {0x19002279, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_SoundEngineCore_FreeTables, "SoundEngine::SoundEngineCore::FreeTables"},
    {0x19002362, {0xFF, 0x74, 0x24, 0x04, 0xFF}, (void *)S4R_SoundEngineCore_StartStreamCallback, "SoundEngine::SoundEngineCore::StartStreamCallback"},
    {0x1900236F, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_SoundEngineCore_SampleEndCallback, "SoundEngine::SoundEngineCore::SampleEndCallback"},
    {0x19002393, {0x56, 0x8B, 0xF1, 0xFF, 0x74}, (void *)S4R_SoundEngineCore_IsRunning, "SoundEngine::SoundEngineCore::IsRunning"},
    {0x190023C0, {0x53, 0x56, 0x8B, 0xF1, 0x33}, (void *)S4R_SoundEngineCore_FindSampleIndex, "SoundEngine::SoundEngineCore::FindSampleIndex"},
    {0x190023FF, {0x55, 0x8B, 0xEC, 0x51, 0x53}, (void *)S4R_SoundEngineCore_FindStreamIndex, "SoundEngine::SoundEngineCore::FindStreamIndex"},
    {0x1900254F, {0x51, 0x56, 0x57, 0x8B, 0xF1}, (void *)S4R_SoundEngineCore_SetStreamVolumes, "SoundEngine::SoundEngineCore::SetStreamVolumes"},
    {0x190025B9, {0x53, 0x8B, 0x5C, 0x24, 0x08}, (void *)S4R_SoundEngineCore_SetSamplesVolume, "SoundEngine::SoundEngineCore::SetSamplesVolume"},
    {0x19002801, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_SoundEngineCore_PauseAll, "SoundEngine::SoundEngineCore::PauseAll"},
    {0x19002867, {0x53, 0x55, 0x56, 0x8B, 0xF1}, (void *)S4R_SoundEngineCore_ResumeAll, "SoundEngine::SoundEngineCore::ResumeAll"},
    {0x19002A0D, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_SoundEngineCore_SetSoundCard, "SoundEngine::SoundEngineCore::SetSoundCard"},
    {0x19002BBB, {0x83, 0x79, 0x14, 0x00, 0x74}, (void *)S4R_SoundPlaylist_GetCurrentTitle, "SoundEngine::SoundPlaylist::GetCurrentTitle"},
    {0x19002BE4, {0x56, 0x8B, 0xF1, 0xFF, 0x76}, (void *)S4R_SoundPlaylist_UpdateStreamPosition, "SoundEngine::SoundPlaylist::UpdateStreamPosition"},
    {0x19002C05, {0xFF, 0x71, 0x24, 0xFF, 0x71}, (void *)S4R_SoundPlaylist_SeekStream, "SoundEngine::SoundPlaylist::SeekStream"},
    {0x19002C16, {0x8B, 0x44, 0x24, 0x04, 0x3B}, (void *)S4R_SoundPlaylist_SetIndex, "SoundEngine::SoundPlaylist::SetIndex"},
    {0x19002C2B, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_SoundPlaylist_SetField28, "SoundEngine::SoundPlaylist::SetField28"},
    {0x19002C39, {0x8B, 0x44, 0x24, 0x04, 0x89}, (void *)S4R_SoundPlaylist_SetStream, "SoundEngine::SoundPlaylist::SetStream"},
    {0x19002C43, {0x8B, 0x44, 0x24, 0x04, 0x3B}, (void *)S4R_SoundPlaylist_GetItemValue, "SoundEngine::SoundPlaylist::GetItemValue"},
    {0x19001611, {0x8B, 0x0D, 0x64, 0x72, 0x00}, (void *)S4R_SoundEngineCore_StreamEndCallback, "SoundEngine::SoundEngineCore::StreamEndCallback"},
    {0x19002602, {0x55, 0x8B, 0xEC, 0x51, 0x51}, (void *)S4R_SoundEngineCore_StartQueued, "SoundEngine::SoundEngineCore::StartQueued"},
    {0x19002709, {0x55, 0x8B, 0xEC, 0x51, 0x53}, (void *)S4R_SoundEngineCore_OnStreamFinished, "SoundEngine::SoundEngineCore::OnStreamFinished"},
    {0x1900250E, {0x53, 0x8B, 0xD9, 0x8B, 0x43}, (void *)S4R_SoundEngineCore_PlayQueueEntry, "SoundEngine::SoundEngineCore::PlayQueueEntry"},
    {0x19001E8E, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)S4R_SoundEngineCore_Fade, "SoundEngine::SoundEngineCore::Fade"},
    {0x19001FA3, {0x51, 0x53, 0x55, 0x56, 0x8B}, (void *)S4R_SoundEngineCore_UpdateFades, "SoundEngine::SoundEngineCore::UpdateFades"},
    {0x19002A84, {0x56, 0x8B, 0xF1, 0xE8, 0x8E}, (void *)S4R_SoundPlaylist_Init, "SoundEngine::SoundPlaylist::Init"},
    {0x19002B1A, {0x56, 0x57, 0x8B, 0xF9, 0x8B}, (void *)S4R_SoundPlaylist_Clear, "SoundEngine::SoundPlaylist::Clear"},
    {0x19002B60, {0x56, 0x8B, 0xF1, 0x57, 0x8B}, (void *)S4R_SoundPlaylist_NextTitle, "SoundEngine::SoundPlaylist::NextTitle"},
    {0x19002C5C, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, (void *)S4R_SoundPlaylist_SeekFromStreamInfo, "SoundEngine::SoundPlaylist::SeekFromStreamInfo"},
    {0x19003EA9, {0xB8, 0x6D, 0x4B, 0x00, 0x19}, (void *)S4R_VoiceChat_SendPending, "SoundEngine::VoiceChat::SendPending"},
    {0x19003C55, {0xB8, 0x2B, 0x4B, 0x00, 0x19}, reinterpret_cast<void *>(S4R_VoiceChat_Construct), "VoiceChat::Construct (0x19003C55)"},
    {0x19003CFE, {0xB8, 0x43, 0x4B, 0x00, 0x19}, reinterpret_cast<void *>(S4R_VoiceChat_Destruct), "VoiceChat::Destruct (0x19003CFE)"},
    {0x190043DC, {0x8B, 0x44, 0x24, 0x04, 0x8B}, reinterpret_cast<void *>(S4R_VoiceChat_OnEvent), "VoiceChat::OnEvent (0x190043DC)"},
    {0x19003FF1, {0x80, 0x79, 0x14, 0x00, 0x74}, reinterpret_cast<void *>(S4R_VoiceChat_ReceiveBlock), "VoiceChat::ReceiveBlock (0x19003FF1)"},
    {0x19004028, {0x56, 0x8B, 0xF1, 0x57, 0x8D}, reinterpret_cast<void *>(S4R_VoiceChat_SetCaptureState), "VoiceChat::SetCaptureState (0x19004028)"},
    {0x190043C0, {0x8A, 0x44, 0x24, 0x04, 0x88}, reinterpret_cast<void *>(S4R_VoiceChat_SetRouteToReceive), "VoiceChat::SetRouteToReceive (0x190043C0)"},
    {0x19004415, {0x53, 0x56, 0x8B, 0xF1, 0x57}, reinterpret_cast<void *>(S4R_VoiceChat_SetVolumePercent), "VoiceChat::SetVolumePercent (0x19004415)"},
    {0x19004460, {0x8B, 0x81, 0xA4, 0x00, 0x00}, reinterpret_cast<void *>(S4R_VoiceChat_SetMixerPercent), "VoiceChat::SetMixerPercent (0x19004460)"},
    {0x1900447C, {0x55, 0x8B, 0xEC, 0x51, 0x8D}, reinterpret_cast<void *>(S4R_VoiceChat_GetMixerPercent), "VoiceChat::GetMixerPercent (0x1900447C)"},
    {0x1900404E, {0x56, 0x57, 0x8B, 0xF1, 0xE8}, reinterpret_cast<void *>(S4R_VoiceChat_Pump), "VoiceChat::Pump (0x1900404E)"},
    {0x19004086, {0x83, 0xC1, 0x18, 0xE9, 0x51}, reinterpret_cast<void *>(S4R_VoiceChat_WaitForRecorderLevel), "VoiceChat::WaitForRecorderLevel (0x19004086)"},
    {0x19002F22, {0x8B, 0xC1, 0x33, 0xC9, 0x83}, reinterpret_cast<void *>(S4R_VoiceClient_Construct), "VoiceClient::Construct (0x19002F22)"},
    {0x19002F86, {0x53, 0x56, 0x8B, 0xF1, 0x57}, reinterpret_cast<void *>(S4R_VoiceClient_Destruct), "VoiceClient::Destruct (0x19002F86)"},
    {0x19002F6A, {0x56, 0x8B, 0xF1, 0xE8, 0x14}, reinterpret_cast<void *>(S4R_VoiceClient_DeletingDestruct), "VoiceClient::DeletingDestruct (0x19002F6A)"},
    {0x19003229, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_VoiceClient_ReleaseContext), "VoiceClient::ReleaseContext (0x19003229)"},
    {0x1900323D, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_VoiceClient_Receive), "VoiceClient::Receive (0x1900323D)"},
    {0x19003290, {0x53, 0x56, 0x8B, 0xF1, 0x33}, reinterpret_cast<void *>(S4R_VoiceClient_PumpPending), "VoiceClient::PumpPending (0x19003290)"},
    {0x19003311, {0x53, 0x56, 0x8B, 0xF1, 0x33}, reinterpret_cast<void *>(S4R_VoiceClient_FeedSample), "VoiceClient::FeedSample (0x19003311)"},
    {0x19003300, {0x56, 0x8B, 0xF1, 0xE8, 0x88}, reinterpret_cast<void *>(S4R_VoiceClient_Pump), "VoiceClient::Pump (0x19003300)"},
    {0x19003445, {0x55, 0x8B, 0xEC, 0x56, 0x8B}, reinterpret_cast<void *>(S4R_VoiceClient_Write), "VoiceClient::Write (0x19003445)"},
    {0x1900342D, {0xFF, 0x74, 0x24, 0x10, 0x8B}, reinterpret_cast<void *>(S4R_VoiceClient_WriteWrapper), "VoiceClient::WriteWrapper (0x1900342D)"},
    {0x190034D1, {0xFF, 0x74, 0x24, 0x04, 0xFF}, reinterpret_cast<void *>(S4R_VoiceClient_SetVolume), "VoiceClient::SetVolume (0x190034D1)"},
    {0x1900338E, {0x55, 0x8B, 0xEC, 0x8B, 0x45}, reinterpret_cast<void *>(S4R_VoiceClient_Open), "VoiceClient::Open (0x1900338E)"},
    {0x19003C1D, {0x8B, 0x44, 0x24, 0x04, 0x51}, reinterpret_cast<void *>(S4R_VoiceEventHandle_Register), "VoiceEventHandle::Register (0x19003C1D)"},
    {0x19003C34, {0x51, 0xFF, 0x35, 0x88, 0x72}, reinterpret_cast<void *>(S4R_VoiceEventHandle_Unregister), "VoiceEventHandle::Unregister (0x19003C34)"},
    {0x19003C42, {0x8B, 0x44, 0x24, 0x04, 0xFF}, reinterpret_cast<void *>(S4R_VoiceEventHandle_Handle), "VoiceEventHandle::Handle (0x19003C42)"},
    {0x190034E1, {0x8B, 0xC1, 0x33, 0xC9, 0x83}, reinterpret_cast<void *>(S4R_VoiceRecorder_Construct), "VoiceRecorder::Construct (0x190034E1)"},
    {0x1900353D, {0x56, 0x8B, 0xF1, 0xC7, 0x06}, reinterpret_cast<void *>(S4R_VoiceRecorder_Destruct), "VoiceRecorder::Destruct (0x1900353D)"},
    {0x19003521, {0x56, 0x8B, 0xF1, 0xE8, 0x14}, reinterpret_cast<void *>(S4R_VoiceRecorder_DeletingDestruct), "VoiceRecorder::DeletingDestruct (0x19003521)"},
    {0x19003587, {0x56, 0x8B, 0xF1, 0x8B, 0x46}, reinterpret_cast<void *>(S4R_VoiceRecorder_CloseInput), "VoiceRecorder::CloseInput (0x19003587)"},
    {0x19003C03, {0x8A, 0x44, 0x24, 0x04, 0x88}, reinterpret_cast<void *>(S4R_VoiceRecorder_SetCaptureEnabled), "VoiceRecorder::SetCaptureEnabled (0x19003C03)"},
    {0x190035BC, {0x8B, 0x44, 0x24, 0x04, 0x56}, reinterpret_cast<void *>(S4R_VoiceRecorder_Init), "VoiceRecorder::Init (0x190035BC)"},
    {0x19003644, {0x55, 0x8B, 0xEC, 0x51, 0x51}, reinterpret_cast<void *>(S4R_VoiceRecorder_OnInputBuffer), "VoiceRecorder::OnInputBuffer (0x19003644)"},
    {0x190038BE, {0x8B, 0x41, 0x08, 0x3B, 0x41}, reinterpret_cast<void *>(S4R_VoiceRecorder_WriteToCodec), "VoiceRecorder::WriteToCodec (0x190038BE)"},
    {0x19003839, {0x55, 0x8B, 0xEC, 0x56, 0x8B}, reinterpret_cast<void *>(S4R_VoiceRecorder_ReadBlocks), "VoiceRecorder::ReadBlocks (0x19003839)"},
    {0x19003821, {0xFF, 0x74, 0x24, 0x10, 0x8B}, reinterpret_cast<void *>(S4R_VoiceRecorder_ReadBlocksWrapper), "VoiceRecorder::ReadBlocksWrapper (0x19003821)"},
    {0x19003630, {0xFF, 0x74, 0x24, 0x08, 0x8B}, reinterpret_cast<void *>(S4R_VoiceRecorder_InputTrampoline), "VoiceRecorder::InputTrampoline (0x19003630)"},
    {0x19003990, {0x53, 0x56, 0x8B, 0xF1, 0x8A}, reinterpret_cast<void *>(S4R_VoiceRecorder_SetInputState), "VoiceRecorder::SetInputState (0x19003990)"},
    {0x19003A47, {0x53, 0x8B, 0x1D, 0x04, 0x51}, reinterpret_cast<void *>(S4R_VoiceRecorder_OpenInput), "VoiceRecorder::OpenInput (0x19003A47)"},
    {0x19003B31, {0x55, 0x8B, 0xEC, 0x81, 0xEC}, reinterpret_cast<void *>(S4R_VoiceRecorder_SizeProcessed), "VoiceRecorder::SizeProcessed (0x19003B31)"},
    {0x190038E4, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, reinterpret_cast<void *>(S4R_VoiceRecorder_ProcessLargeChunk), "VoiceRecorder::ProcessLargeChunk (0x190038E4)"},
    {0x1900373D, {0x55, 0x8B, 0xEC, 0x83, 0xEC}, reinterpret_cast<void *>(S4R_VoiceRecorder_SetUpCodec), "VoiceRecorder::SetUpCodec (0x1900373D)"},
    {0x190027D7, {0x56, 0x33, 0xF6, 0x39, 0x71}, reinterpret_cast<void *>(S4R_SoundEngineCore_ClearSampleHandle), "SoundEngineCore::ClearSampleHandle (0x190027D7)"},
    {0x190016D2, {0x56, 0x8B, 0xF1, 0xC7, 0x06}, reinterpret_cast<void *>(S4R_SoundEngineCore_Destruct), "SoundEngineCore::Destruct (0x190016D2)"},
    {0x190016B6, {0x56, 0x8B, 0xF1, 0xE8, 0x14}, reinterpret_cast<void *>(S4R_SoundEngineCore_DeletingDestruct), "SoundEngineCore::DeletingDestruct (0x190016B6)"},
    {0x1900163D, {0x8B, 0x0D, 0x64, 0x72, 0x00}, reinterpret_cast<void *>(S4R_SoundEngineCore_EnumerateSoundCard), "SoundEngineCore::EnumerateSoundCard (0x1900163D)"},
    {0x19002A17, {0x8B, 0x49, 0x38, 0xE9, 0x3D}, reinterpret_cast<void *>(S4R_SoundEngineCore_RewindQueueStream), "SoundEngineCore::RewindQueueStream (0x19002A17)"},
};

} // namespace

} // namespace engine::soundengine

/* Installs every entry of the table on the DLL loaded at 0x19000000 (InstallDllHooks checks the expected bytes first). */
void S4R_InstallSoundEngineHooks()
{
    if (!GetModuleHandleA("SoundEngine.dll"))
        return; /* miniaudio is used instead (engine/audio/SoundImports.cpp) */
    engine::InstallDllHooks("SoundEngine.dll", 0x19000000, engine::soundengine::kSoundEngineHooks,
                            sizeof(engine::soundengine::kSoundEngineHooks) / sizeof(engine::soundengine::kSoundEngineHooks[0]));
}
