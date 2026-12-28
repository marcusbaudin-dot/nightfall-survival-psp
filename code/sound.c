// Sound effects, music and what triggers them.
// Part of main.c, which includes these files in order.

static int exit_cb(int a, int b, void *c) {
    (void)a;
    (void)b;
    (void)c;
    sceKernelExitGame();
    return 0;
}

static int cb_thread(SceSize a, void *b) {
    (void)a;
    (void)b;
    int cb = sceKernelCreateCallback("Exit Callback", exit_cb, 0);
    sceKernelRegisterExitCallback(cb);
    sceKernelSleepThreadCB();
    return 0;
}

/* ---- Sound: a small chiptune synth, everything is generated in code ---- */
#define AU_RATE 44100
#define AU_BLOCK 512

enum {
    T_TITLE,
    T_FOREST,
    T_FORT,
    T_SHOP,
    T_POWER,
    T_HAUNT,
    T_WILD,
    T_GOLF,
    T_PALACE,
    T_BOSS,
    T_FINAL,
    T_BUNKER,
    T_WIN,
    T_DEAD,
    T_COUNT
};

enum {
    S_AXE,
    S_KILL,
    S_BOSSHIT,
    S_GEM,
    S_LEVEL,
    S_HURT,
    S_HEAL,
    S_DASH,
    S_BLIP,
    S_OK,
    S_OPEN,
    S_RECRUIT,
    S_CHEST,
    S_SPECIAL,
    S_TURRET,
    S_ZAP,
    S_BOOM,
    S_WARN,
    S_ROAR,
    S_CHICKEN,
    S_TRAVEL,
    S_COUNT
};

/* One bar is 16 steps. Melody digits are scale steps above the bar's chord, '-' holds, '.' rests. */
typedef struct {
    int bpm, root; /* tempo, MIDI note of the key */
    const signed char *scale;
    signed char chord[4]; /* scale degree of each bar */
    const char *a, *b;    /* two bar melody phrases, played A A B A */
    const char *bass, *drum, *arp;
    int duty, loop; /* lead tone; loop 0 = play once */
} Song;

static const signed char AU_MINOR[7] = {0, 2, 3, 5, 7, 8, 10}, AU_MAJOR[7] = {0, 2, 4, 5, 7, 9, 11},
                         AU_DORIAN[7] = {0, 2, 3, 5, 7, 9, 10}, AU_PHRYG[7] = {0, 1, 3, 5, 7, 8, 10},
                         AU_HARM[7] = {0, 2, 3, 5, 7, 8, 11};
static const Song songs[T_COUNT] = {/* title */ {96,
                                                 57,
                                                 AU_MINOR,
                                                 {0, 5, 2, 6},
                                                 "0---2---4---7---6-4-2---4-------",
                                                 "7---9---7---4---5-4-2---0-------",
                                                 "0-------0---4---",
                                                 "k.......h...h...",
                                                 "0247",
                                                 1,
                                                 1},
                                    /* forest */
                                    {112,
                                     60,
                                     AU_DORIAN,
                                     {0, 3, 0, 4},
                                     "4-2-0-2-4---7---5-4-2-4-2-------",
                                     "7-6-4---6-7-9---7---4-2-0-------",
                                     "0...4...0...4.7.",
                                     "k..hs..hk.khs..h",
                                     "0.4.2.4.",
                                     1,
                                     1},
                                    /* fort */
                                    {120,
                                     50,
                                     AU_MINOR,
                                     {0, 0, 5, 6},
                                     "0.0.4---3-2-0---0.0.5---4-------",
                                     "7---7-6-4---2---4-4-5-4-2---0---",
                                     "0.0.0.0.0.0.4.4.",
                                     "k.h.s.h.k.k.s.ss",
                                     "0...4...",
                                     2,
                                     1},
                                    /* shop */
                                    {128,
                                     55,
                                     AU_MAJOR,
                                     {0, 3, 4, 0},
                                     "0.2.4.2.7.4.2...4.5.4.2.0.......",
                                     "7.7.9.7.4...2.4.5.4.2.4.0.......",
                                     "0..0..4.0..0..4.",
                                     "k.hhs.hhk.hhs.hk",
                                     ".2.4.2.4",
                                     2,
                                     1},
                                    /* power */
                                    {136,
                                     52,
                                     AU_MINOR,
                                     {0, 5, 3, 4},
                                     "0..4..7...4..9..7..4..2...4.....",
                                     "7.9.7.4.7.9.a.9.7.4.2.4.7-------",
                                     "0.070.070.070.07",
                                     "k.h.s.h.k.h.s.hh",
                                     "02470247",
                                     1,
                                     1},
                                    /* haunt */
                                    {76,
                                     54,
                                     AU_HARM,
                                     {0, 5, 0, 4},
                                     "4-------3-------2---1---0-------",
                                     "7-------6---4---5-------4-------",
                                     "0-----------4---",
                                     "k.......h.......",
                                     "0..2..4.",
                                     0,
                                     1},
                                    /* wild */
                                    {104,
                                     48,
                                     AU_DORIAN,
                                     {0, 6, 3, 0},
                                     "0---4---5-4-2---3---4---2-------",
                                     "4-5-7---9---7-5-4---2---0-------",
                                     "0.....0.4.....4.",
                                     "k..k..s.k..k..s.",
                                     "0.2.4.2.",
                                     1,
                                     1},
                                    /* golf */
                                    {108,
                                     58,
                                     AU_MAJOR,
                                     {0, 5, 3, 4},
                                     "2..4..7.9-7-4---5..4..2.0-------",
                                     "4..4..5.7---9---a.9.7.4.2---0---",
                                     "0...2...4...5...",
                                     "k..hs..hk..hs..h",
                                     ".4.2.4.7",
                                     2,
                                     1},
                                    /* palace */
                                    {88,
                                     49,
                                     AU_PHRYG,
                                     {0, 1, 0, 6},
                                     "0-------4---3---1-------0-------",
                                     "7---8---7---4---5---3---4-------",
                                     "0-------0---0---",
                                     "k.......k...h...",
                                     "02420242",
                                     0,
                                     1},
                                    /* boss */
                                    {148,
                                     50,
                                     AU_PHRYG,
                                     {0, 0, 1, 0},
                                     "0.0.7.0.6.4.3.4.0.0.7.0.8-7-4---",
                                     "4.4.5.4.3.3.4.3.1.1.3.1.0-------",
                                     "0.0.0.0.0.0.0.0.",
                                     "k.h.s.hkk.h.s.hh",
                                     "04070407",
                                     1,
                                     1},
                                    /* final */
                                    {164,
                                     49,
                                     AU_HARM,
                                     {0, 5, 3, 4},
                                     "7.4.7.9.a.9.7.4.7.4.7.b.a---9---",
                                     "4-7-9---b-9-7---6.7.6.4.2.4.6.7.",
                                     "00700070007000a0",
                                     "k.hks.hkkkh.s.ss",
                                     "02470247",
                                     1,
                                     1},
                                    /* bunker */
                                    {84,
                                     53,
                                     AU_MAJOR,
                                     {0, 5, 3, 4},
                                     "4---2---0---2---4---7---4-------",
                                     "5---4---2---4---2---1---0-------",
                                     "0-------4-------",
                                     "................",
                                     "0.2.4.2.",
                                     0,
                                     1},
                                    /* win */
                                    {132,
                                     60,
                                     AU_MAJOR,
                                     {0, 3, 4, 0},
                                     "0.2.4.7.4.7.9---7.9.a.9.7-------",
                                     "b---a-9-7---4---7-9-7-4-7-------",
                                     "0...4...0...4...",
                                     "k.h.s.h.k.h.s.h.",
                                     "02470247",
                                     2,
                                     1},
                                    /* dead */
                                    {72,
                                     52,
                                     AU_MINOR,
                                     {0, 5, 3, 0},
                                     "4---3---2---1---0---------------",
                                     "................................",
                                     "0-------0-------",
                                     "................",
                                     "........",
                                     0,
                                     0}};

typedef struct {
    unsigned int ph, inc;
    int slide, vol, dec, wave, vib, time, wait;
} Voice;

/* wave: 0 triangle, 1 square, 2 thin pulse, 3 noise */
#define MVOICES 4
#define SVOICES 10
static Voice mv[MVOICES], sv[SVOICES];
static volatile int au_track = T_TITLE, au_mode = 0; /* mode: 0 all, 1 effects only, 2 silent */
static volatile unsigned char au_queue[32];
static volatile unsigned int au_head = 0, au_tail = 0;
static int au_playing = -1, au_step = 0, au_left = 0;
static unsigned int au_noise = 0x1234567u, au_lfo = 0;

static void au_sfx(int id) {
    if (au_head - au_tail < 32) {
        au_queue[au_head & 31] = (unsigned char)id;
        au_head++;
    }
}

static unsigned int au_inc(int note) { /* MIDI note to phase step */
    static const unsigned int top[12] = {407681904u, 431923931u, 457607465u, 484818220u, 513647012u,
                                         544190053u, 576549277u, 610832681u, 647154683u, 685636503u,
                                         726406571u, 769600953u}; /* steps for MIDI 108 to 119 */
    int o = note / 12, n = note % 12;
    return o >= 9 ? top[n] << (o - 9) : top[n] >> (9 - o);
}

static int au_degree(const signed char *s, int d) {
    int o = 0;
    while (d < 0) {
        d += 7;
        o -= 12;
    }
    while (d >= 7) {
        d -= 7;
        o += 12;
    }
    return s[d] + o;
}

static void au_note(Voice *v, int note, int wave, int vol, int ms) {
    v->inc = au_inc(note);
    v->slide = 0;
    v->wave = wave;
    v->vol = vol << 12;
    v->dec = (vol << 12) / (ms * 44 + 1) + 1;
    v->vib = 0;
    v->wait = 0;
    v->ph = 0;
    v->time = 0;
}

/* effects: start and end pitch (MIDI), length, volume, wobble, delay */
static void au_tone(int from, int to, int ms, int vol, int wave, int vib, int delay) {
    int i, best = 0;
    for (i = 0; i < SVOICES; i++) {
        if (sv[i].vol <= 0) {
            best = i;
            break;
        }
        if (sv[i].vol < sv[best].vol) best = i;
    }
    {
        Voice *v = &sv[best];
        au_note(v, from, wave, vol, ms);
        v->slide = (int)(((long long)au_inc(to) - (long long)au_inc(from)) / (ms * 44 / 64 + 1));
        v->vib = vib;
        v->wait = delay * 44;
    }
}

static void au_effect(int id) {
    int k;
    switch (id) {
    case S_AXE:
        au_tone(84, 60, 60, 2200, 3, 0, 0);
        break;
    case S_KILL:
        au_tone(64, 40, 90, 4200, 1, 0, 0);
        au_tone(90, 60, 60, 2500, 3, 0, 0);
        break;
    case S_BOSSHIT:
        au_tone(50, 38, 70, 3800, 1, 0, 0);
        break;
    case S_GEM:
        au_tone(88, 88, 45, 3200, 2, 0, 0);
        au_tone(95, 95, 70, 3200, 2, 0, 40);
        break;
    case S_LEVEL:
        for (k = 0; k < 4; k++) {
            static const signed char n[4] = {72, 76, 79, 84};
            au_tone(n[k], n[k], k == 3 ? 350 : 100, 6000, 1, 0, k * 90);
        }
        break;
    case S_HURT:
        au_tone(58, 34, 220, 7000, 1, 0, 0);
        au_tone(70, 40, 140, 4500, 3, 0, 0);
        break;
    case S_HEAL:
        au_tone(72, 84, 220, 4500, 0, 0, 0);
        au_tone(79, 91, 260, 3500, 0, 0, 90);
        break;
    case S_DASH:
        au_tone(55, 96, 140, 3800, 3, 0, 0);
        break;
    case S_BLIP:
        au_tone(81, 81, 40, 3500, 2, 0, 0);
        break;
    case S_OK:
        au_tone(76, 76, 70, 4500, 2, 0, 0);
        au_tone(83, 83, 120, 4500, 2, 0, 60);
        break;
    case S_OPEN:
        au_tone(62, 74, 90, 3800, 2, 0, 0);
        break;
    case S_RECRUIT:
        for (k = 0; k < 7; k++) {
            static const signed char n[7] = {67, 72, 76, 79, 76, 79, 84};
            au_tone(n[k], n[k], k == 6 ? 600 : 130, 6500, 1, 0, k * 120);
            au_tone(n[k] - 12, n[k] - 12, k == 6 ? 600 : 130, 5000, 0, 0, k * 120);
        }
        break;
    case S_CHEST:
        for (k = 0; k < 5; k++) au_tone(72 + k * 4, 72 + k * 4, 120, 4500, 2, 0, k * 55);
        break;
    case S_SPECIAL:
        au_tone(48, 96, 400, 5500, 1, 6, 0);
        au_tone(60, 108, 400, 3500, 2, 0, 60);
        break;
    case S_TURRET:
        au_tone(76, 64, 50, 2000, 1, 0, 0);
        break;
    case S_ZAP:
        au_tone(100, 48, 180, 4200, 3, 0, 0);
        au_tone(86, 50, 160, 3000, 1, 20, 0);
        break;
    case S_BOOM:
        au_tone(46, 24, 350, 9000, 0, 0, 0);
        au_tone(60, 30, 260, 6000, 3, 0, 0);
        break;
    case S_WARN:
        au_tone(69, 69, 90, 4500, 1, 0, 0);
        au_tone(69, 69, 110, 4500, 1, 0, 140);
        break;
    case S_ROAR:
        au_tone(38, 26, 900, 9000, 1, 14, 0);
        au_tone(50, 30, 800, 5000, 3, 0, 0);
        break;
    case S_CHICKEN: /* squeaky rubber chicken: a wheeze up, then a long honk down */
        au_tone(70, 88, 110, 5500, 2, 10, 0);
        au_tone(87, 72, 330, 6500, 2, 30, 110);
        au_tone(75, 60, 330, 3000, 1, 30, 110);
        break;
    case S_TRAVEL:
        au_tone(48, 84, 450, 4200, 0, 8, 0);
        au_tone(60, 96, 450, 2500, 3, 0, 0);
        break;
    }
}

static void au_music_step(void) {
    const Song *s = &songs[au_playing];
    int bar = au_step / 16, at = au_step % 16, part = (bar / 2) & 3, chord = s->chord[bar & 3];
    const char *m = part == 2 ? s->b : s->a;
    int pos = (bar & 1) * 16 + at, ms = 15000 / s->bpm, len;
    char c;
    c = m[pos];
    if (c != '.' && c != '-') {
        int d = c >= 'a' ? c - 'a' + 10 : c - '0';
        for (len = 1; pos + len < 32 && m[pos + len] == '-'; len++);
        au_note(&mv[0], s->root + 12 + au_degree(s->scale, chord + d), s->duty == 0 ? 0 : s->duty,
                s->duty == 0 ? 5200 : 2700, ms * len + 90);
    }
    c = s->bass[at];
    if (c != '.' && c != '-') {
        int d = c >= 'a' ? c - 'a' + 10 : c - '0';
        for (len = 1; at + len < 16 && s->bass[at + len] == '-'; len++);
        au_note(&mv[1], s->root - 12 + au_degree(s->scale, chord + d), 0, 6500, ms * len + 40);
    }
    c = s->arp[at % (int)strlen(s->arp)];
    if (c != '.') au_note(&mv[2], s->root + au_degree(s->scale, chord + c - '0'), 2, 1000, ms + 30);
    c = s->drum[at];
    if (c == 'k') {
        au_note(&mv[3], 40, 0, 8000, 110);
        mv[3].slide = -(int)(au_inc(40) / 130);
    } else if (c == 's')
        au_note(&mv[3], 100, 3, 2600, 90);
    else if (c == 'h')
        au_note(&mv[3], 120, 3, 900, 30);
}

static int au_voice(Voice *v) { /* one sample */
    int out, level;
    if (v->wait > 0) {
        v->wait--;
        return 0;
    }
    if (v->vol <= 0) return 0;
    if ((++v->time & 63) == 0) {
        v->inc += v->slide;
        if (v->vib) {
            int w = (int)((au_lfo >> 8) & 15) - 8;
            v->inc += (int)(v->inc >> 11) * w * v->vib / 8;
        }
    }
    level = v->vol >> 12;
    v->vol -= v->dec;
    switch (v->wave) {
    case 0: {
        int t = (int)(v->ph >> 16);
        t = t < 32768 ? t : 65535 - t;
        out = (t - 16384) * level >> 14;
        break;
    }
    case 1:
        out = v->ph < 0x80000000u ? level * 5 / 8 : -level * 5 / 8;
        break;
    case 2:
        out = v->ph < 0x40000000u ? level * 3 / 4 : -level / 4;
        break;
    default:
        if ((v->ph + v->inc * 16) < v->ph) {
            au_noise ^= au_noise << 13;
            au_noise ^= au_noise >> 17;
            au_noise ^= au_noise << 5;
        }
        out = (au_noise & 1) ? level / 2 : -level / 2;
        break;
    }
    v->ph += v->inc;
    return out;
}

static void au_render(short *out) {
    int i, k;
    if (au_track != au_playing) {
        au_playing = au_track;
        au_step = 0;
        au_left = 0;
        memset(mv, 0, sizeof(mv));
    }
    while (au_tail != au_head) {
        au_effect(au_queue[au_tail & 31]);
        au_tail++;
    }
    for (i = 0; i < AU_BLOCK; i++) {
        int m = 0, fx = 0, s;
        if (au_left-- <= 0) {
            const Song *so = &songs[au_playing];
            au_left = AU_RATE * 15 / so->bpm;
            if (au_step < 128) {
                au_music_step();
                au_step++;
                if (au_step >= 128 && so->loop) au_step = 0;
            }
        }
        if ((i & 255) == 0) au_lfo += 97;
        for (k = 0; k < MVOICES; k++) m += au_voice(&mv[k]);
        for (k = 0; k < SVOICES; k++) fx += au_voice(&sv[k]);
        s = (au_mode == 0 ? m : 0) + (au_mode < 2 ? fx : 0);
        s = s > 32000 ? 32000 : s < -32000 ? -32000 : s;
        out[i * 2] = out[i * 2 + 1] = (short)s;
    }
}

/* ---- audio thread: keeps music running even if a frame is slow ---- */
static short au_buf[2][AU_BLOCK * 2] __attribute__((aligned(64)));

static int au_thread(SceSize a, void *p) {
    int ch, n = 0;
    (void)a;
    (void)p;
    ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AU_BLOCK, PSP_AUDIO_FORMAT_STEREO);
    if (ch < 0) return 0;
    for (;;) {
        au_render(au_buf[n]);
        sceAudioOutputPannedBlocking(ch, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, au_buf[n]);
        n ^= 1;
    }
    return 0;
}

static void au_start(void) {
    int t = sceKernelCreateThread("audio", au_thread, 0x12, 0x4000, PSP_THREAD_ATTR_USER, 0);
    if (t >= 0) sceKernelStartThread(t, 0, 0);
}

/* ---- watches the game once a frame and plays the matching sounds ---- */
typedef struct {
    int scene, map, upgrade, choice, hp, kills, xp, shots, dash, turret, spfx, toast, wave, sky, recruits, boss, bosshp,
        act, fact, ft, crater, haz, lane, quit;
} AuSeen;

static AuSeen au_old;
static int au_ready = 0, au_msg = 0;
static unsigned int au_buttons = 0;
static int au_gap[S_COUNT];

static void au_play(int id, int gap) {
    if (au_gap[id] == 0) {
        au_sfx(id);
        au_gap[id] = gap;
    }
}

static void au_watch(unsigned int buttons) {
    AuSeen s;
    int i, track;
    memset(&s, 0, sizeof(s));
    s.scene = scene;
    s.map = map_id;
    s.upgrade = upgrade;
    s.choice = choice;
    s.hp = (int)hp;
    s.kills = kills;
    s.xp = total_xp_collected;
    s.shots = total_shots;
    s.dash = dash_frames;
    s.turret = turret_flash;
    s.spfx = spfx_t;
    s.toast = toast_t;
    s.wave = wave_time;
    s.sky = sky_time;
    s.recruits = recruited_count();
    s.fact = fb_act;
    s.ft = fb_t;
    s.crater = fb_crater;
    s.quit = quit_t;
    for (i = 0; i < EN; i++)
        if (enemies[i].on && ISBOSS(enemies[i].type)) {
            s.boss++;
            s.bosshp += (int)enemies[i].hp;
            if (enemies[i].type != FINAL && boss_act[i]) s.act = 1;
        }
    for (i = 0; i < HAZ; i++)
        if (haz[i].t < 0) s.haz++;
    for (i = 0; i < LANES; i++)
        if (lanes[i].t < 0) s.lane++;

    /* Start during play: all sound, then effects only, then silence */
    if (scene == 1 && au_old.scene == 1 && (buttons & PSP_CTRL_START) && !(au_buttons & PSP_CTRL_START)) {
        au_mode = (au_mode + 1) % 3;
        au_msg = 60;
        au_sfx(S_OK);
    }
    au_buttons = buttons;

    track = T_FOREST + map_id;
    if (s.boss) track = T_BOSS;
    for (i = 0; i < EN; i++)
        if (enemies[i].on && enemies[i].type == FINAL) track = T_FINAL;
    if (scene == 0)
        track = T_TITLE;
    else if (scene == 3)
        track = T_DEAD;
    else if (scene == 6)
        track = T_WIN;
    else if (scene == 7)
        track = T_BUNKER;
    au_track = track;

    for (i = 0; i < S_COUNT; i++)
        if (au_gap[i] > 0) au_gap[i]--;
    if (!au_ready) {
        au_ready = 1;
        au_old = s;
        return;
    }
    if ((au_old.scene == 0 || au_old.scene == 3 || au_old.scene == 6) && s.scene == 1) {
        au_sfx(S_OK);
        au_old = s;
        return;
    }
    if (s.scene != au_old.scene) {
        if (s.scene == 4 || s.scene == 8 || s.scene == 2 ||
            (s.scene == 1 && (au_old.scene == 4 || au_old.scene == 8 || au_old.scene == 2)))
            au_play(S_OPEN, 4);
        else if (s.scene == 5)
            au_play(S_CHEST, 10);
        else if (s.scene == 7 || au_old.scene == 7)
            au_play(S_TRAVEL, 10);
        else if (s.scene == 3)
            au_play(S_HURT, 10);
    }
    if (s.upgrade && !au_old.upgrade)
        au_play(S_LEVEL, 10);
    else if (!s.upgrade && au_old.upgrade)
        au_play(S_OK, 4);
    else if (s.upgrade && s.choice != au_old.choice)
        au_play(S_BLIP, 2);
    if (s.quit > au_old.quit) au_play(S_BLIP, 2);
    if (s.recruits > au_old.recruits) au_play(S_RECRUIT, 30);
    if (s.map != au_old.map)
        au_play(S_TRAVEL, 10);
    else if (s.scene == 1) {
        if (s.hp < au_old.hp)
            au_play(S_HURT, 8);
        else if (s.hp > au_old.hp)
            au_play(S_HEAL, 20);
        if (s.boss > au_old.boss) au_play(S_ROAR, 30);
        if (s.boss < au_old.boss) {
            au_play(S_BOOM, 10);
            au_play(S_CHEST, 10);
        }
        if (s.boss && s.boss == au_old.boss && s.bosshp < au_old.bosshp) au_play(S_BOSSHIT, 7);
        if (s.kills > au_old.kills) au_play(S_KILL, 4);
        if (s.xp > au_old.xp) au_play(S_GEM, 3);
        if (s.shots > au_old.shots) au_play(S_AXE, 9);
        if (s.dash > 0 && au_old.dash <= 0) au_play(S_DASH, 6);
        if (s.turret > au_old.turret) au_play(S_TURRET, 8);
        if (s.spfx > au_old.spfx) au_play(S_SPECIAL, 15);
        if (s.toast > au_old.toast) au_play(S_CHEST, 15);
        if ((s.wave > 0 && au_old.wave == 0)) au_play(S_BOOM, 10);
        if (s.sky > au_old.sky) au_play(S_ZAP, 10);
        /* boss attacks */
        if (s.act && !au_old.act) au_play(S_WARN, 15);
        if (s.haz > au_old.haz) au_play(S_BOOM, 6);
        if (s.lane > au_old.lane) au_play(S_ZAP, 6);
        if (s.fact != au_old.fact && s.fact != F_NONE) {
            if (s.fact == F_PRISM || s.fact == F_SUMMON)
                au_play(S_WARN, 15);
            else
                au_play(S_CHICKEN, 12);
        }
        if (s.fact == F_SALUTE && au_old.ft < 24 && s.ft >= 24) au_play(S_CHICKEN, 12);
        if (s.fact == F_THRUST && au_old.ft < FB_FIRE && s.ft >= FB_FIRE) {
            au_sfx(S_CHICKEN);
            au_play(S_ZAP, 8);
        }
        if (s.crater > au_old.crater) {
            au_sfx(S_CHICKEN);
            au_play(S_BOOM, 6);
        }
    }
    au_old = s;
}

static void au_overlay(void) {
    static const char *n[3] = {"SOUND: MUSIC + EFFECTS", "SOUND: EFFECTS ONLY", "SOUND: OFF"};
    if (au_msg > 0) {
        au_msg--;
        glass(150, 222, 180, 18, 0xc0140c10);
        ctext(240, 228, n[au_mode], 1, 0xffffffff);
    }
}
