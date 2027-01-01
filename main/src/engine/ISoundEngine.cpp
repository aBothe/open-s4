/**
 * @file ISoundEngine.cpp
 * @brief ISoundEngine (namespace engine): the methods, on engine::audio::MiniaudioSoundEngine, and the deleting destructor.
 */
#include "msvc6.h"
#include "engine/ISoundEngine.hpp"
#include "engine/audio/MiniaudioSoundEngine.hpp"
#include "engine/videoengine/RebuiltVideoEngine.hpp"
#include "util/Log.hpp"

/* 0x5AFEF6 (cdecl, one argument: the block): operator delete */
#define OPERATOR_DELETE(block) msvc6::OperatorDelete((block))

namespace engine {
namespace {

audio::MiniaudioSoundEngine &Sound() { return audio::MiniaudioSoundEngine::Instance(); }

} // namespace

ISoundEngine::~ISoundEngine() { Sound().Shutdown(); }

bool ISoundEngine::Init(int sampleSlots, int streamSlots) { return Sound().Init(sampleSlots, streamSlots); }

bool ISoundEngine::VCStart(IEventEngine *, int)
{
    S4R_Log("voice chat is not provided");
    return false;
}

unsigned ISoundEngine::GetDigitalDriver()
{
    if (!Sound().IsOpen())
        return 0;
    videoengine::RebuiltVideoEngine::UseDirectSound();
    return 1;
}

void ISoundEngine::SetTimerInterval(int milliseconds) { Sound().SetTimerInterval(milliseconds); }
void ISoundEngine::Perform() { Sound().Perform(); }
void ISoundEngine::StopPlayback() { Sound().StopAll(); }
void ISoundEngine::PausePlayback(bool pause) { Sound().Pause(pause); }

unsigned ISoundEngine::PlaySoundFromMemory(const void *data, unsigned size, int volume, int pan, int ratePercent, int loop)
{
    return Sound().PlaySound(data, size, volume, pan, ratePercent, (loop & 0xFF) != 0);
}

unsigned ISoundEngine::PlaySoundFile(const char *file, int volume, int pan) { return Sound().PlayFile(file, volume, pan); }
void ISoundEngine::ChangeStreamVolume(int volume) { Sound().ChangeStreamVolume(volume); }
void ISoundEngine::ChangeSoundVolume(int volume) { Sound().ChangeSoundVolume(volume); }
void ISoundEngine::CreatePlaylists(int count) { Sound().CreatePlaylists(count); }
void ISoundEngine::InitPlaylist(int list) { Sound().InitPlaylist(list); }

bool ISoundEngine::AddTitleToPlaylist(int list, const msvc6::MsvcString *file, int fadeTime)
{
    return Sound().AddTitle(list, file->CStr(), fadeTime);
}

unsigned ISoundEngine::StartPlaylist(int list, int volume) { return Sound().StartPlaylist(list, volume); }
unsigned ISoundEngine::ChangePlaylist(int list, int volume) { return Sound().ChangePlaylist(list, volume); }
void ISoundEngine::StopStreams() { Sound().StopStreams(); }
bool ISoundEngine::IsRunning(unsigned id) { return Sound().IsRunning(id); }
void ISoundEngine::StopSample(unsigned id) { Sound().StopSample(id); }
bool ISoundEngine::Fade(unsigned id, int volume, int milliseconds) { return Sound().Fade(id, volume, milliseconds); }
bool ISoundEngine::ChangeVolume(unsigned id, int volume) { return Sound().ChangeVolume(id, volume); }
bool ISoundEngine::ChangePan(unsigned id, int pan) { return Sound().ChangePan(id, pan); }
int ISoundEngine::GetVolume(unsigned id) { return Sound().GetVolume(id); }

void *ISoundEngine::DeletingDestructor(uint8_t flags)
{
    this->ISoundEngine::~ISoundEngine();
    if (flags & 1)
        OPERATOR_DELETE(this);
    return this;
}

} // namespace engine

void *CC_THISCALL S4R_ISoundEngine_DeletingDestructor(engine::ISoundEngine *self, uint8_t flags)
{
    void *r = self->DeletingDestructor(flags);
    /* not a tail call: a jump at the end would hide this slot's ret 4 from tools/checkrets.py */
    S4R_NO_TAIL_JUMP();
    return r;
}
