/* Mixer.h - the C interface of the sound output (Mixer.c: miniaudio, built by build.cmd for the GNU ABI; no miniaudio type
 * crosses to the game's ABI). A voice is one playing or paused sound. */
#ifndef S4R_AUDIO_MIXER_H
#define S4R_AUDIO_MIXER_H

#ifdef __cplusplus
extern "C" {
#endif

struct MixerVoice;

int S4R_MixerOpen(void); /* 0 when no sound device can be opened */
void S4R_MixerClose(void); /* every voice must be freed before */

/* a whole WAV or MP3 file held in memory; the memory must stay until the voice is freed. Null when it cannot be decoded */
struct MixerVoice *S4R_VoiceFromMemory(const void *data, unsigned size);
/* a file decoded while it plays; null when it cannot be opened */
struct MixerVoice *S4R_VoiceFromFile(const char *path);
void S4R_VoiceFree(struct MixerVoice *voice);

void S4R_VoiceStart(struct MixerVoice *voice); /* also resumes */
void S4R_VoicePause(struct MixerVoice *voice);
int S4R_VoiceIsPlaying(const struct MixerVoice *voice); /* neither paused nor at its end */
int S4R_VoiceAtEnd(const struct MixerVoice *voice);

void S4R_VoiceSetGain(struct MixerVoice *voice, float gain);    /* linear, 1 = as recorded */
void S4R_VoiceSetPan(struct MixerVoice *voice, float pan);      /* balance, -1 (left) .. 1 (right) */
void S4R_VoiceSetPitch(struct MixerVoice *voice, float factor); /* playback speed */
void S4R_VoiceSetLooping(struct MixerVoice *voice, int loop);

unsigned S4R_VoicePosition(const struct MixerVoice *voice); /* in frames of the file */
void S4R_VoiceSeek(struct MixerVoice *voice, unsigned frame);

#ifdef __cplusplus
}
#endif

#endif
