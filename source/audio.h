#ifndef AUDIO_H
#define AUDIO_H
#include "hw.h"
#include "AudioDatabase.h"
void audio_init(void);                       // mounts the NitroFS in the ROM and loads the sound effects
void music_play(int audioId, int loop);      // stream a WAV from the NitroFS (restarts from the beginning)
void music_stop(void);
void music_pause(void);
void music_resume(void);
void music_update(void);                     // call once per frame
void sfx_play(int audioId);
int  audio_ready(void);
void audio_set_volume(int pct);              // master volume 0..100 (music + sound effects)
int  audio_get_volume(void);
u32  nfs_load(const char *path, void *dst, u32 cap);   // read a NitroFS file into RAM (returns its size, 0 = not found)
void send(u32 cmd, u32 a, u32 b, u32 c, u32 d, u32 e);   // raw ARM7 command
#endif
