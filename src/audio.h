#ifndef GOLF_AUDIO_H
#define GOLF_AUDIO_H
#include <stdint.h>
#include <stdio.h>
#define AUDIO_RATE 44100u
#define AUDIO_BLOCK 256u
#define AUDIO_CUES 4u
/* Six streams, four bounded one-shot voices; only the worker owns files. */
typedef struct {
    FILE *music,*voice[AUDIO_CUES];
    char root[768];
    int track,cue[3][AUDIO_CUES];
    unsigned fx;
} AudioMix;
int audio_mix_init(AudioMix *m,const char *root);
void audio_mix_control(AudioMix *m,unsigned track,int music,int fx,unsigned events);
void audio_mix_block(AudioMix *m,int16_t out[2*AUDIO_BLOCK]);
void audio_mix_close(AudioMix *m);
/* Device grant from Q2 Pod; missing, '-' or invalid grant means silent. */
int audio_start(const char *root,const char *device,const char *volume);
void audio_control(unsigned track,int music,int fx);
void audio_play(unsigned events);
void audio_volume(const char *message);
void audio_set_volume_percent(int percent);
int audio_volume_percent(void);
void audio_stop(void);
int audio_gain(const char *arg);
#endif
