/* Friday Night Funkin' - Dad Battle (demo) para Sega Mega Drive / SGDK 2.x
 * Música: 3 canales de tono PSG + ruido (batería). Notas en pantalla: texto en el plano A. */
#include <genesis.h>
#include "song_data.h"
#include "sprites.h"

#define PSGOUT (*(vu8*)0xC00011)

/* ---------- PSG ---------- */
static void psg_tone(u8 ch, u16 n) { PSGOUT = 0x80 | (ch << 5) | (n & 15); PSGOUT = n >> 4; }
static void psg_att(u8 ch, u8 a)   { PSGOUT = 0x90 | (ch << 5) | (a & 15); }
static void psg_noise(u8 mode)     { PSGOUT = 0xE0 | mode; }
static void psg_noise_att(u8 a)    { PSGOUT = 0xF0 | (a & 15); }
static void psg_silence(void) { u8 c; for (c = 0; c < 3; c++) psg_att(c, 15); psg_noise_att(15); }

typedef struct { const SongEv *ev; u16 len; u16 pos; u8 ch; u8 att; } Voice;
static Voice voices[3];
static u8 rival_t;
static u16 drum_pos, drum_age; static u8 drum_kind, drum_on;
static const u16 *divt;

static void audio_reset(void)
{
    psg_silence();
    voices[0] = (Voice){ ch_lead, ch_lead_len, 0, 0, 5 };
    voices[1] = (Voice){ ch_mid,  ch_mid_len,  0, 1, 8 };
    voices[2] = (Voice){ ch_bass, ch_bass_len, 0, 2, 5 };
    drum_pos = 0; drum_on = 0;
}

static void audio_update(u32 ms)
{
    u8 i;
    for (i = 0; i < 3; i++) {
        Voice *v = &voices[i];
        while (v->pos < v->len && v->ev[v->pos].ms <= ms) {
            u8 n = v->ev[v->pos].v;
            if (n) { psg_tone(v->ch, divt[n]); psg_att(v->ch, v->att); if (i == 0) rival_t = 10; }
            else psg_att(v->ch, 15);
            v->pos++;
        }
    }
    while (drum_pos < ch_drum_len && ch_drum[drum_pos].ms <= ms) {
        drum_kind = ch_drum[drum_pos].v; drum_age = 0; drum_on = 1;
        psg_noise(drum_kind == 0 ? 2 : (drum_kind == 1 ? 5 : 4));  /* kick: periódico grave; snare/hat: blanco */
        drum_pos++;
    }
    if (drum_on) {
        u8 a, base = drum_kind == 0 ? 3 : (drum_kind == 1 ? 4 : 8);
        u8 div = drum_kind == 0 ? 2 : (drum_kind == 1 ? 3 : 1);
        a = base + drum_age / div;
        if (a >= 15) { a = 15; drum_on = 0; }
        psg_noise_att(a); drum_age++;
    }
}

/* ---------- Juego ---------- */
enum { ST_TITLE, ST_PLAY, ST_END, ST_DEAD };
#define RECV_PY  176   /* y (px) de los receptores */
#define NNOTES   14
#define APPROACH 1300   /* ms que tarda una nota en bajar */
#define WIN_SICK 45
#define WIN_GOOD 90
#define WIN_BAD  130
#define MISS_MS  135
static const s16 lane_px[4]  = { 100, 132, 164, 196 };
static const u16 lane_btn[4] = { BUTTON_LEFT, BUTTON_DOWN, BUTTON_UP | BUTTON_Y, BUTTON_RIGHT | BUTTON_C };

static Sprite *recv_spr[4], *note_spr[NNOTES], *hero_spr, *rival_spr;
static u8 note_lane[NNOTES] , recv_f[4];
static u8 hero_t, hero_f;
static u8  nstate[512];     /* 0 pendiente, 1 acertada, 2 fallada */
static u16 first_pend, n_sick, n_good, n_bad, n_miss, combo, max_combo;
static u32 score, frame; static s16 health; static u16 fps;
static u8  fb_timer;

static void put(const char *s, u16 x, u16 y, u16 pal) { (void)pal; VDP_setTextPalette(PAL0); VDP_drawText(s, x, y); }
static void put_num(const char *label, u32 v, u16 x, u16 y)
{
    char b[12]; VDP_setTextPalette(PAL0); VDP_drawText(label, x, y);
    uintToStr(v, b, 6); VDP_drawText(b, x + 6, y);
}
static void feedback(const char *s) { VDP_clearText(16, 25, 12); put(s, 17, 25, PAL2); fb_timer = 30; }

static void draw_hud(void)
{
    char b[8]; u8 i, filled = (health < 0 ? 0 : health) / 10;
    put_num("SCORE ", score, 1, 1);
    uintToStr(combo, b, 3); put("COMBO", 28, 1, PAL2); put(b, 34, 1, PAL2);
    put("HP [", 11, 3, PAL2);
    for (i = 0; i < 10; i++) put(i < filled ? "#" : "-", 15 + i, 3, i < filled ? PAL3 : PAL2);
    put("]", 25, 3, PAL2);
}

static void start_song(void)
{
    u16 i;
    for (i = 0; i < chart_len; i++) nstate[i] = 0;
    first_pend = 0; n_sick = n_good = n_bad = n_miss = combo = max_combo = 0;
    score = 0; health = 50; frame = 0; fb_timer = 0; hero_t = rival_t = 0;
    audio_reset();
    VDP_clearPlane(BG_A, TRUE);
}

static void hit(u16 i, u16 adiff)
{
    nstate[i] = 1; hero_t = 14; hero_f = 1; combo++; if (combo > max_combo) max_combo = combo;
    if (adiff <= WIN_SICK)      { n_sick++; score += 350; health += 4; feedback("SICK!!"); }
    else if (adiff <= WIN_GOOD) { n_good++; score += 200; health += 2; feedback("GOOD"); }
    else                        { n_bad++;  score += 100; health -= 1; feedback("BAD"); }
    if (health > 100) health = 100;
}

static void hide_notes(void)
{
    u8 k; for (k = 0; k < NNOTES; k++) SPR_setVisibility(note_spr[k], HIDDEN);
}

static void draw_notes(u32 ms, u16 joy)
{
    u16 i; u8 k, n = 0;
    for (i = first_pend; i < chart_len && n < NNOTES; i++) {
        s32 dt = (s32)chart[i].ms - (s32)ms;
        s16 y; u8 lane;
        if (dt > APPROACH) break;
        if (nstate[i] != 0 || dt < -MISS_MS) continue;
        lane = chart[i].v;
        y = RECV_PY - (s16)((dt * (RECV_PY - 24)) / APPROACH);
        if (note_lane[n] != lane) { SPR_setAnim(note_spr[n], lane); note_lane[n] = lane; }
        SPR_setPosition(note_spr[n], lane_px[lane], y);
        SPR_setVisibility(note_spr[n], VISIBLE);
        n++;
    }
    for (k = n; k < NNOTES; k++) SPR_setVisibility(note_spr[k], HIDDEN);
    for (k = 0; k < 4; k++) {
        u8 f = (joy & lane_btn[k]) ? 2 : 1;
        if (recv_f[k] != f) { SPR_setFrame(recv_spr[k], f); recv_f[k] = f; }
    }
    /* personajes */
    if (hero_t) { if (--hero_t == 0) hero_f = 0; }
    SPR_setFrame(hero_spr, hero_f);
    if (rival_t) { rival_t--; SPR_setFrame(rival_spr, 1); } else SPR_setFrame(rival_spr, 0);
}

int main(bool hardReset)
{
    u8 state = ST_TITLE; u16 joy, prevjoy = 0, pressed, i; u8 k;
    (void)hardReset;
    JOY_init();
    divt = IS_PAL_SYSTEM ? psg_div_pal : psg_div_ntsc;
    fps = IS_PAL_SYSTEM ? 50 : 60;
    psg_silence();

    SPR_init();
    PAL_setPalette(PAL1, spr_arrows.palette->data, CPU);
    PAL_setPalette(PAL2, spr_hero.palette->data, CPU);
    PAL_setPalette(PAL3, spr_rival.palette->data, CPU);
    PAL_setColor(0, RGB24_TO_VDPCOLOR(0x1A1A3A));            /* fondo */
    PAL_setColor(15, RGB24_TO_VDPCOLOR(0xFFFFFF));           /* texto blanco */
    for (k = 0; k < 4; k++) {
        recv_spr[k] = SPR_addSprite(&spr_arrows, lane_px[k], RECV_PY, TILE_ATTR(PAL1, FALSE, FALSE, FALSE));
        SPR_setAnim(recv_spr[k], k); SPR_setFrame(recv_spr[k], 1); recv_f[k] = 1;
    }
    for (i = 0; i < NNOTES; i++) {
        note_spr[i] = SPR_addSprite(&spr_arrows, 0, 0, TILE_ATTR(PAL1, TRUE, FALSE, FALSE));
        SPR_setAnim(note_spr[i], 0); note_lane[i] = 0; SPR_setVisibility(note_spr[i], HIDDEN);
    }
    rival_spr = SPR_addSprite(&spr_rival, 24, 140, TILE_ATTR(PAL3, FALSE, FALSE, FALSE));
    hero_spr  = SPR_addSprite(&spr_hero, 264, 140, TILE_ATTR(PAL2, FALSE, FALSE, FALSE));

    while (TRUE) {
        joy = JOY_readJoypad(JOY_1);
        pressed = joy & ~prevjoy;
        prevjoy = joy;

        if (state == ST_TITLE) {
            put("FRIDAY NIGHT FUNKIN'", 10, 7, PAL1);
            put("DAD BATTLE", 15, 10, PAL3);
            put("D-PAD + Y (UP) + C (RIGHT)", 6, 15, PAL2);
            put("PRESS START", 14, 19, PAL2);
            if (pressed & BUTTON_START) { start_song(); state = ST_PLAY; }
        }
        else if (state == ST_PLAY) {
            u32 ms = (frame * 1000UL) / fps;
            audio_update(ms);

            for (k = 0; k < 4; k++) {
                if (!(pressed & lane_btn[k])) continue;
                for (i = first_pend; i < chart_len && chart[i].ms <= ms + WIN_BAD; i++) {
                    s32 d;
                    if (nstate[i] != 0 || chart[i].v != k) continue;
                    d = (s32)chart[i].ms - (s32)ms; if (d < 0) d = -d;
                    if (d <= WIN_BAD) { hit(i, (u16)d); break; }
                }
            }
            while (first_pend < chart_len && (nstate[first_pend] != 0 || chart[first_pend].ms + MISS_MS < ms)) {
                if (nstate[first_pend] == 0) {
                    nstate[first_pend] = 2; n_miss++; combo = 0; health -= 8; feedback("MISS"); hero_t = 20; hero_f = 2;
                }
                first_pend++;
            }
            /* misses de notas no consecutivas al frente */
            for (i = first_pend; i < chart_len && chart[i].ms + MISS_MS < ms; i++)
                if (nstate[i] == 0) { nstate[i] = 2; n_miss++; combo = 0; health -= 8; feedback("MISS"); hero_t = 20; hero_f = 2; }

            if (fb_timer && --fb_timer == 0) VDP_clearText(16, 25, 12);
            draw_notes(ms, joy);
            draw_hud();
            if (health <= 0) { psg_silence(); hide_notes(); VDP_clearPlane(BG_A, TRUE); state = ST_DEAD; }
            else if (ms > song_end_ms) { psg_silence(); hide_notes(); VDP_clearPlane(BG_A, TRUE); state = ST_END; }
            frame++;
        }
        else if (state == ST_DEAD) {
            put("BLUEBALLED...", 13, 10, PAL0);
            put("PRESS START TO RETRY", 10, 14, PAL2);
            if (pressed & BUTTON_START) { start_song(); state = ST_PLAY; }
        }
        else { /* ST_END */
            u32 tot = n_sick + n_good + n_bad + n_miss;
            u32 acc = tot ? ((n_sick * 100UL + n_good * 70UL + n_bad * 40UL) / tot) : 0;
            put("SONG COMPLETE!", 13, 5, PAL3);
            put_num("SCORE  ", score, 10, 8);
            put_num("SICK   ", n_sick, 10, 10);
            put_num("GOOD   ", n_good, 10, 11);
            put_num("BAD    ", n_bad, 10, 12);
            put_num("MISS   ", n_miss, 10, 13);
            put_num("COMBO  ", max_combo, 10, 14);
            put_num("ACC %  ", acc, 10, 15);
            put("PRESS START", 14, 19, PAL2);
            if (pressed & BUTTON_START) { VDP_clearPlane(BG_A, TRUE); state = ST_TITLE; }
        }
        SPR_update();
        SYS_doVBlankProcess();
    }
    return 0;
}
