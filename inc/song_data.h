#ifndef SONG_DATA_H
#define SONG_DATA_H
#include <genesis.h>
typedef struct { u32 ms; u8 v; } SongEv;   /* v: nota MIDI (0=off) / tipo de batería / carril */
extern const u16 psg_div_ntsc[128], psg_div_pal[128];
extern const SongEv ch_lead[], ch_mid[], ch_bass[], ch_drum[], chart[];
extern const u16 ch_lead_len, ch_mid_len, ch_bass_len, ch_drum_len, chart_len;
extern const u32 song_end_ms;
#endif
