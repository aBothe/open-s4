/* Decoders.c - dr_wav and dr_mp3 (dependencies/dr_libs) behind the interface of Decoders.h */
#include <stdlib.h>

#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#define DR_MP3_IMPLEMENTATION
#include "dr_mp3.h"

#include "Decoders.h"

int S4R_AudioDecode(const void *data, unsigned size, struct DecodedPcm *pcm)
{
    const char *bytes = (const char *)data;
    pcm->samples = NULL;
    if (size >= 12 && bytes[0] == 'R' && bytes[1] == 'I' && bytes[2] == 'F' && bytes[3] == 'F') {
        unsigned channels = 0, rate = 0;
        drwav_uint64 frames = 0;
        pcm->samples = drwav_open_memory_and_read_pcm_frames_s16(data, size, &channels, &rate, &frames, NULL);
        pcm->channels = channels;
        pcm->rate = rate;
        pcm->frames = (unsigned)frames;
    } else {
        drmp3_config config = {0, 0};
        drmp3_uint64 frames = 0;
        pcm->samples = drmp3_open_memory_and_read_pcm_frames_s16(data, size, &config, &frames, NULL);
        pcm->channels = config.channels;
        pcm->rate = config.sampleRate;
        pcm->frames = (unsigned)frames;
    }
    return pcm->samples != NULL;
}

void S4R_AudioFreePcm(struct DecodedPcm *pcm)
{
    /* both libraries allocate with malloc when no callbacks are given */
    free(pcm->samples);
    pcm->samples = NULL;
}

void *S4R_AudioMp3Open(const char *path, unsigned *channels, unsigned *rate)
{
    drmp3 *mp3 = (drmp3 *)malloc(sizeof *mp3);
    if (mp3 == NULL)
        return NULL;
    if (!drmp3_init_file(mp3, path, NULL)) {
        free(mp3);
        return NULL;
    }
    *channels = mp3->channels;
    *rate = mp3->sampleRate;
    return mp3;
}

unsigned S4R_AudioMp3Read(void *mp3, short *samples, unsigned frames)
{
    return (unsigned)drmp3_read_pcm_frames_s16((drmp3 *)mp3, frames, samples);
}

void S4R_AudioMp3Seek(void *mp3, unsigned frame)
{
    drmp3_seek_to_pcm_frame((drmp3 *)mp3, frame);
}

void S4R_AudioMp3Close(void *mp3)
{
    drmp3_uninit((drmp3 *)mp3);
    free(mp3);
}
