/* Decoders.h - the C interface of dr_wav and dr_mp3 (Decoders.c, built by build.cmd for the GNU ABI) */
#ifndef S4R_OPENAL_DECODERS_H
#define S4R_OPENAL_DECODERS_H

#ifdef __cplusplus
extern "C" {
#endif

struct DecodedPcm {
    short *samples; /* interleaved; freed with S4R_AudioFreePcm */
    unsigned frames;
    unsigned channels;
    unsigned rate;
};

/* a whole WAV (PCM or ADPCM) or MP3 file held in memory to 16-bit PCM; 0 when it cannot be decoded */
int S4R_AudioDecode(const void *data, unsigned size, struct DecodedPcm *pcm);
void S4R_AudioFreePcm(struct DecodedPcm *pcm);

/* an MP3 file read while it plays; null when it cannot be opened */
void *S4R_AudioMp3Open(const char *path, unsigned *channels, unsigned *rate);
unsigned S4R_AudioMp3Read(void *mp3, short *samples, unsigned frames); /* 0 at the end */
void S4R_AudioMp3Seek(void *mp3, unsigned frame);
void S4R_AudioMp3Close(void *mp3);

#ifdef __cplusplus
}
#endif

#endif
