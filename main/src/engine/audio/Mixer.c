/* Mixer.c - miniaudio (dependencies/miniaudio) behind the interface of Mixer.h */
#include <stdlib.h>

#define MA_NO_ENCODING
#define MA_NO_FLAC
#define MA_NO_GENERATION
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

#include "Mixer.h"

struct MixerVoice {
    ma_sound sound;
    ma_decoder decoder; /* of a voice from memory */
    int hasDecoder;
};

static ma_context g_context;
static ma_engine g_engine;
static int g_open;

int S4R_MixerOpen(void)
{
    /* without miniaudio's silent "null" backend: a machine without a sound device must be reported as such */
    static const ma_backend backends[] = {ma_backend_wasapi, ma_backend_dsound, ma_backend_winmm};
    ma_engine_config config;
    if (g_open)
        return 1;
    if (ma_context_init(backends, sizeof backends / sizeof backends[0], NULL, &g_context) != MA_SUCCESS)
        return 0;
    config = ma_engine_config_init();
    config.pContext = &g_context;
    if (ma_engine_init(&config, &g_engine) != MA_SUCCESS) {
        ma_context_uninit(&g_context);
        return 0;
    }
    g_open = 1;
    return 1;
}

void S4R_MixerClose(void)
{
    if (!g_open)
        return;
    ma_engine_uninit(&g_engine);
    ma_context_uninit(&g_context);
    g_open = 0;
}

struct MixerVoice *S4R_VoiceFromMemory(const void *data, unsigned size)
{
    struct MixerVoice *voice = (struct MixerVoice *)calloc(1, sizeof *voice);
    if (voice == NULL)
        return NULL;
    if (ma_decoder_init_memory(data, size, NULL, &voice->decoder) != MA_SUCCESS) {
        free(voice);
        return NULL;
    }
    voice->hasDecoder = 1;
    if (ma_sound_init_from_data_source(&g_engine, &voice->decoder, MA_SOUND_FLAG_NO_SPATIALIZATION, NULL, &voice->sound)
        != MA_SUCCESS) {
        ma_decoder_uninit(&voice->decoder);
        free(voice);
        return NULL;
    }
    return voice;
}

struct MixerVoice *S4R_VoiceFromFile(const char *path)
{
    struct MixerVoice *voice = (struct MixerVoice *)calloc(1, sizeof *voice);
    if (voice == NULL)
        return NULL;
    if (ma_sound_init_from_file(&g_engine, path, MA_SOUND_FLAG_STREAM | MA_SOUND_FLAG_NO_SPATIALIZATION, NULL, NULL,
                                &voice->sound) != MA_SUCCESS) {
        free(voice);
        return NULL;
    }
    return voice;
}

void S4R_VoiceFree(struct MixerVoice *voice)
{
    if (voice == NULL)
        return;
    ma_sound_uninit(&voice->sound); /* the mixing thread has left the sound when this returns */
    if (voice->hasDecoder)
        ma_decoder_uninit(&voice->decoder);
    free(voice);
}

void S4R_VoiceStart(struct MixerVoice *voice) { ma_sound_start(&voice->sound); }
void S4R_VoicePause(struct MixerVoice *voice) { ma_sound_stop(&voice->sound); }
int S4R_VoiceIsPlaying(const struct MixerVoice *voice)
{
    return ma_sound_is_playing(&voice->sound) && !ma_sound_at_end(&voice->sound);
}
int S4R_VoiceAtEnd(const struct MixerVoice *voice) { return ma_sound_at_end(&voice->sound); }
void S4R_VoiceSetGain(struct MixerVoice *voice, float gain) { ma_sound_set_volume(&voice->sound, gain); }
void S4R_VoiceSetPan(struct MixerVoice *voice, float pan) { ma_sound_set_pan(&voice->sound, pan); }
void S4R_VoiceSetPitch(struct MixerVoice *voice, float factor) { ma_sound_set_pitch(&voice->sound, factor); }
void S4R_VoiceSetLooping(struct MixerVoice *voice, int loop) { ma_sound_set_looping(&voice->sound, loop != 0); }

unsigned S4R_VoicePosition(const struct MixerVoice *voice)
{
    ma_uint64 frame = 0;
    ma_sound_get_cursor_in_pcm_frames(&voice->sound, &frame);
    return (unsigned)frame;
}

void S4R_VoiceSeek(struct MixerVoice *voice, unsigned frame) { ma_sound_seek_to_pcm_frame(&voice->sound, frame); }
