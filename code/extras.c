// Health pots, evolutions, the aura pad, swords and turret pack, Boyo cards, run stats and the save-state watch.
// Part of main.c, which includes these files in order.

/* ---- health pots: a talent, drunk with X ---- */
static int pot_count(void) {
    return !pot_lv ? 0 : pot_lv >= 5 ? 2 : 1;
}

static void pot_drink(void) {
    int k;
    if (hp <= 0 || hp >= maxhp) return;
    for (k = 0; k < pot_count(); k++)
        if (!pot_cd[k]) {
            float before = hp;
            hp = CLAMP(hp + maxhp * pot_heal(pot_lv) / 100, 0, maxhp);
            pot_amount = (int)(hp - before + 0.5f);
            pot_text = 30;
            pot_cd[k] = pot_secs(pot_lv) * 30;
            pot_flash = 12;
            stat_n[ST_POTIONS]++;
            chime(0);
            return;
        }
}

/* ---- the aura pad ---- */
static int pad_live(void) {
    return pad_t > 0 && pad_map == map_id && aura;
}

static float pad_radius(void) {
    return 36 + aura * 12;
}

static int on_pad(int i) {
    float dx, dy, r;
    if (!pad_live() || !enemies[i].on) return 0;
    dx = enemies[i].x - pad_x;
    dy = enemies[i].y - pad_y;
    r = pad_radius();
    return dx * dx + dy * dy < r * r;
}

/* speed multiplier: bosses only feel half of it */
static float pad_slow(int i) {
    float s;
    if (!on_pad(i)) return 1.0f;
    s = 0.20f + 0.05f * aura;
    return 1.0f - (ISBOSS(enemies[i].type) ? s / 2 : s);
}

static float pad_bonus(void) {
    return 1.0f + 0.10f + 0.05f * aura + 0.05f * relic_aura;
}

static void pad_tick(void) {
    int i;
    if (pad_t > 0 && --pad_t == 0 && evo93[3] && pad_map == map_id) {
        /* Crystal Nova: the pad bursts as it ends */
        float r = pad_radius() * 1.3f;
        for (i = 0; i < EN; i++)
            if (enemies[i].on) {
                float dx = enemies[i].x - pad_x, dy = enemies[i].y - pad_y;
                if (dx * dx + dy * dy < r * r) hit(i, lscale(20 + 6 * aura + 2 * damage + relic_damage));
            }
        wave_x = pad_x;
        wave_y = pad_y;
        for (i = 0; i < EN; i++) wave_hit[i] = 1; /* the ring is just for show */
        wave_time = 1;
        chime(1);
    }
    if (pad_cd > 0) pad_cd--;
    if (aura && !pad_cd) {
        pad_x = px;
        pad_y = py;
        pad_map = map_id;
        pad_t = (int)((3.5f + 0.5f * aura) * 30);
        pad_cd = (int)((12.75f - 0.75f * aura) * 30);
    }
}

static void pad_draw(void) {
    int i;
    float x = pad_x - camx, y = pad_y - camy, r;
    if (!pad_live()) return;
    r = pad_radius();
    {
        unsigned int f = pad_t < 30 ? (unsigned int)pad_t : 30; /* fades out over its last second */
        halo(x, y, r, (0x48 * f / 30) << 24 | 0xff50b0u);
        ring(x, y, r, 3, (0xe0 * f / 30) << 24 | 0xff70d0u, 32);
        ring(x, y, r * 0.55f, 2, (0x90 * f / 30) << 24 | 0xffa0e0u, 24);
    }
    for (i = 0; i < 8 && pad_t > 10; i++) {
        float a = i * PI / 4 + frames * 0.015f;
        crystal(x + cosf(a) * r * 0.8f, y + sinf(a) * r * 0.8f, 0xffff80d0u);
    }
}

/* everything that counts down, only while the game is actually running */
static void extras_tick(void) {
    int k;
    for (k = 0; k < 2; k++)
        if (pot_cd[k] > 0 && --pot_cd[k] == 0 && k < pot_count()) chime(2);
    if (pot_flash > 0) pot_flash--;
    if (pot_text > 0) pot_text--;
    if (evo_show == 90) chime(3);
    if (evo_show > 0) evo_show--;
    pad_tick();
}

/* ---- the Evolution Stone: you pick which weapon jumps to level 3 ---- */
static const char *stone_mode(int id) {
    return id == 2 ? "PRISMATIC STORM" : id == 8 ? "STORMCALLER" : "TWIN TARGET MODE";
}

static const char *stone_text(int id) {
    return id == 2 ? "NOW 4 AXES PER THROW" : id == 8 ? "BOLTS NOW HIT A SECOND ENEMY"
                                                      : "THE TURRET NOW SHOOTS 2 ENEMIES";
}

static void stone_apply(int id) {
    weapon[id == 2 ? 1 : id == 8 ? 2 : 3] = 3;
    evo_icon = id;
    evo_title = stone_mode(id);
    evo_text = stone_text(id);
    evo_show = 90;
}

static void evo_offer(void) {
    evo_n = 0;
    if (weapon[1] < 3) evo_ids[evo_n++] = 2; /* Marc always has his axes */
    if (weapon[2] > 0 && weapon[2] < 3) evo_ids[evo_n++] = 8;
    if (weapon[3] > 0 && weapon[3] < 3) evo_ids[evo_n++] = 9;
    if (!evo_n) {
        damage += 2;
        evo_icon = 0;
        evo_title = "STONE POWER";
        evo_text = "ALL YOUR WEAPONS HIT HARDER: DMG +2";
        evo_show = 90;
    } else if (evo_n == 1)
        stone_apply(evo_ids[0]);
    else {
        evo_menu = 1;
        evo_pick = 0;
        evo_wait = 12;
    }
}

static void evo_update(unsigned int pressed) {
    if (evo_wait > 0) {
        evo_wait--;
        return;
    }
    if (pressed & PSP_CTRL_UP) evo_pick = (evo_pick + evo_n - 1) % evo_n;
    if (pressed & PSP_CTRL_DOWN) evo_pick = (evo_pick + 1) % evo_n;
    if (pressed & PSP_CTRL_CROSS) {
        stone_apply(evo_ids[evo_pick]);
        evo_menu = 0;
    }
}

static void evo_screen(void) {
    int i;
    char b[48];
    if (!evo_menu) return;
    glass(0, 0, SW, SH, 0x90000000);
    panel(46, 22, 388, 248, C_GOLD);
    ctext(240, 30, "EVOLUTION STONE", 2, C_GOLD);
    for (i = 0; i < evo_n; i++) {
        int yy = 54 + i * 62, id = evo_ids[i], on = evo_pick == i;
        rect(60, yy, 360, 54, on ? C_GOLD : 0xff140c10);
        rect(62, yy + 2, 356, 50, on ? 0xff6a4258 : 0xff2a1a22);
        rect(68, yy + 9, 36, 36, 0xff140c10);
        up_icon(id, 70, yy + 11, 32);
        snprintf(b, sizeof(b), "%s  LV %d TO 3", id == 2 ? "THROWING AXES" : name93(id), weapon[id == 2 ? 1 : id == 8 ? 2 : 3]);
        stext(114, yy + 8, b, 1, C_DIM);
        stext(114, yy + 20, stone_mode(id), 2, on ? 0xffffffff : C_GOLD);
        stext(114, yy + 41, stone_text(id), 1, C_CYAN);
    }
    ctext(240, 256, "UP DOWN CHOOSE   X CONFIRM", 1, C_DIM);
}

static void evo_banner(void) {
    char b[48];
    if (!evo_show || evo_menu || upgrade) return;
    if (evo_show > 66) halo(px - camx, py - camy - 6, 16 + (90 - evo_show), 0x80ff80e0u);
    panel(80, 40, 320, 40, C_PURPLE); /* high up, so it never covers Marc or the shield bar */
    up_icon(evo_icon, 86, 44, 32);
    snprintf(b, sizeof(b), "UPGRADED: %s", evo_title);
    ctext(258, 48, b, 1, C_GOLD);
    ctext(258, 66, evo_text, 1, 0xffffffff);
}

/* ---- Jory's shield ---- */
static void shield_draw(void) {
    float x = px - camx, y = py - camy, top;
    unsigned int c = shield_hit ? 0xffffffffu : 0xff20c8ffu;
    if (shield_t <= 0 || scene != 1 || upgrade || evo_menu || tut || pile_t) return;
    ring(x, y - 6, shield_hit ? 30 : 27, 4, c, 24);
    ring(x, y - 6, shield_hit ? 34 : 31, 2, 0xa060e0ffu, 24);
    top = y - (evo93[9] && weapon[3] ? 46 : 39);
    if (top < 32) top = 32; /* stays clear of the bars at the top */
    rect(x - 15, top - 1, 30, 6, 0xff140c10);
    if (shield_t > 30 || (shield_t / 3) & 1) rect(x - 14, top, 28.0f * shield_t / 180, 4, c);
}

/* ---- art: the circling swords and the turret backpack ---- */
static void sword(int frame, float x, float y, float size) {
    art_sprite(art_swords, ART_SWORDS_TW, ART_SWORDS_TH, (frame & 7) * 32, 0, 32, 32, x - size / 2, y - size / 2, size,
               size);
}

static void backpack(float x, float y) {
    if (!evo93[9] || !weapon[3] || scene == 7) return;
    art_sprite(art_pack, ART_PACK_TW, ART_PACK_TH, facing * 48, turret_flash ? 48 : 0, 48, 48, x - 24,
               y - 32, 48, 48);
}

/* ---- save-state watch ----
   A save state puts the whole game back in time, but not the memory stick. So the stick keeps
   the furthest each recent run has reached. A run that is suddenly behind that was rewound. */
#define SV_FILE "PALACE.SAV"
#define SV_RUNS 8

typedef struct {
    unsigned int id, far, rewinds, cheats;
} SvRun;

static volatile unsigned int sv_id = 0, sv_clock = 0, sv_cheats = 0, sv_rewinds = 0;

static void run_begin(void) {
    sv_id = scramble(seed ^ 0x50414c41u) | 1;
    sv_clock = 0;
    sv_cheats = 0;
    sv_rewinds = 0;
}

static void run_tick(void) {
    if (scene == 0 || scene == 6) return;
    sv_clock++;
    if (god_mode) sv_cheats = 1;
}

static void sv_sync(void) {
    SvRun r[SV_RUNS], me;
    unsigned int id = sv_id, now = sv_clock;
    int i, at = SV_RUNS - 1;
    FILE *f;
    if (!id || !now) return;
    memset(r, 0, sizeof(r));
    f = fopen(SV_FILE, "rb");
    if (f) {
        if (fread(r, sizeof(SvRun), SV_RUNS, f) != SV_RUNS) memset(r, 0, sizeof(r));
        fclose(f);
    }
    for (i = 0; i < SV_RUNS; i++)
        if (r[i].id == id) at = i;
    me = r[at];
    if (me.id != id) me = (SvRun){id, 0, 0, 0};
    if (me.far > now + 45) me.rewinds++; /* 45 frames is a second and a half of slack */
    me.far = now;
    me.cheats |= sv_cheats;
    sv_rewinds = me.rewinds;
    if (me.cheats) sv_cheats = 1;
    for (i = at; i > 0; i--) r[i] = r[i - 1]; /* newest first, the oldest drops off */
    r[0] = me;
    f = fopen(SV_FILE, "wb");
    if (f) {
        fwrite(r, sizeof(SvRun), SV_RUNS, f);
        fclose(f);
    }
}

/* writing to the stick is slow, so it happens on its own thread */
static int sv_thread(SceSize args, void *argp) {
    (void)args;
    (void)argp;
    for (;;) {
        sceKernelDelayThread(3 * 1000 * 1000);
        sv_sync();
    }
    return 0;
}

static void sv_start(void) {
    int t = sceKernelCreateThread("palace save", sv_thread, 0x30, 0x4000, PSP_THREAD_ATTR_USER, 0);
    if (t >= 0) sceKernelStartThread(t, 0, 0);
}

/* ---- the HUD ---- */
static void extras_hud(void) {
    int k;
    if (pot_flash) glass(0, 0, SW, SH, (unsigned int)(pot_flash * 7) << 24 | 0x50ff50);
    if (pot_text) {
        char b[16];
        snprintf(b, sizeof(b), "+%d HP", pot_amount);
        ctext((int)(px - camx) + 40, (int)(py - camy) - 28 + pot_text / 3, b, 1, C_GREEN);
    }
    for (k = 0; k < pot_count(); k++) {
        float x = 6 + k * 24, y = 56;
        int full = pot_secs(pot_lv) * 30, left = pot_cd[k] > full ? full : pot_cd[k];
        rect(x - 2, y - 2, 22, 22, left ? 0xff140c10 : C_GREEN);
        rect(x - 1, y - 1, 20, 20, 0xff2a1a22);
        spr_shade = left ? 0xff505050 : 0;
        art_sprite(art_pot, ART_POT_TW, ART_POT_TH, 0, 0, 32, 32, x, y, 18, 18);
        spr_shade = 0;
        if (left) rect(x, y + 18 - 18.0f * (full - left) / full, 3, 18.0f * (full - left) / full, C_GREEN);
    }
    if (pot_count()) stext(6, 80, "X DRINK", 1, C_DIM);
}

/* ---- Boyo stat cards ---- */
static void cards_menu(void) {
    static const char *passive[BOYOS] = {"YOU TAKE 15% LESS DAMAGE",    "TURRET FIRES FASTER",
                                         "YOU THROW AXES 25% FASTER",   "YOU HEAL 1 HP EVERY 2S",
                                         "ALL YOUR DAMAGE +10%",        "YOU RUN 12% FASTER"};
    int w = inv_card, got = recruited[w], i;
    char b[48];
    glass(0, 0, SW, SH, 0x90000000);
    panel(30, 20, 420, 246, got ? C_GOLD : C_PURPLE);
    ctext(240, 29, got ? names[w] : "????", 2, C_GOLD);
    snprintf(b, sizeof(b), "%d/%d", w + 1, BOYOS);
    stext(412, 33, b, 1, C_DIM);
    rect(48, 54, 104, 128, got ? accent_colors[w] : 0xff6a4258);
    rect(50, 56, 100, 124, got ? 0xff140c10 : 0xff907880);
    if (got)
        face94(w, 52, 58, 96, 120);
    else {
        jory_draw = 0;
        spr_shade = 0xff000000; /* silhouette */
        boyo_sized(100, 68, w, 72, 108);
        spr_shade = 0;
    }
    stext(166, 58, "REGION", 1, C_CYAN);
    stext(166, 69, got ? zone_names[w] : "????", 1, 0xffffffff);
    stext(166, 88, "SPECIAL", 1, C_CYAN);
    stext(166, 99, got ? buddy_special_names[w] : "????", 1, 0xffffffff);
    stext(166, 110, got ? special_short[w] : "????", 1, C_DIM);
    stext(166, 129, "DAMAGE", 1, C_CYAN);
    if (!got)
        snprintf(b, sizeof(b), "????");
    else if (special_damage(w) > 0)
        snprintf(b, sizeof(b), "%d", special_damage(w));
    else
        snprintf(b, sizeof(b), "NONE. IT'S A BOOST");
    stext(166, 140, b, 1, 0xffffffff);
    stext(166, 159, "COOLDOWN", 1, C_CYAN);
    if (got)
        snprintf(b, sizeof(b), "%dS", special_secs(w));
    else
        snprintf(b, sizeof(b), "????");
    stext(166, 170, b, 1, 0xffffffff);
    stext(48, 194, "PASSIVE", 1, C_CYAN);
    stext(48, 205, got ? passive[w] : "????", 1, 0xffffffff);
    if (got && active_boyo == w) ctext(240, 222, "ACTIVE NOW", 2, C_GREEN);
    for (i = 0; i < BOYOS; i++) rect(210 + i * 11, 241, 7, 5, i == w ? C_GOLD : 0xff6a4258);
    ctext(240, 252, "LEFT RIGHT FLIP   L R GEAR   TRIANGLE CLOSE", 1, C_DIM);
}

/* ---- end-of-run stats, two pages ---- */
static void stats_line(int x, int y, const char *label, int value) {
    char b[16];
    stext(x, y, label, 1, 0xffffffff);
    snprintf(b, sizeof(b), "%d", value);
    stext(x + 150 - (int)strlen(b) * 6, y, b, 1, C_GOLD);
}

static void stats_draw(void) {
    static const char *mode[3] = {"CASUAL", "NORMAL", "HARDCORE"};
    static const char *label[ST_COUNT] = {"DEATHS",         "BOSSES BEATEN", "HEALTH POTS DRUNK", "HOT DOGS EATEN",
                                          "HEALING ORBS",   "POWER CRYSTALS", "HEART STONES", "BOSS CHESTS",
                                          "BOYO SPECIALS",  "HARVEST SPINS", "PILE-ONS",       "SHOCKWAVES",
                                          "SKYFIRE STRIKES", "EVOLUTIONS"};
    char b[64];
    int i, n = 0, id;
    glass(0, 0, SW, SH, 0xf0100810);
    panel(40, 8, 400, 256, C_GOLD);
    ctext(240, 16, stats_page == 1 ? "RUN STATS 1/2" : "RUN STATS 2/2", 2, C_GOLD);
    if (stats_page == 1) {
        snprintf(b, sizeof(b), "%s   TIME %02d:%02d   LV %d   KILLS %d", mode[diff93], seconds / 60, seconds % 60,
                 level, kills);
        ctext(240, 38, b, 1, C_CYAN);
        for (i = 0; i < ST_COUNT; i++) stats_line(i < 7 ? 62 : 268, 60 + (i % 7) * 16, label[i], stat_n[i]);
        ctext(240, 180, "CHEATS", 1, C_PURPLE);
        ctext(240, 196, sv_cheats ? "INVINCIBILITY CODE: USED" : "INVINCIBILITY CODE: NOT USED", 1,
              sv_cheats ? C_RED : C_GREEN);
        if (sv_rewinds)
            snprintf(b, sizeof(b), "SAVE STATE RELOADS: %d", (int)sv_rewinds);
        else
            snprintf(b, sizeof(b), "SAVE STATE RELOADS: NONE");
        ctext(240, 212, b, 1, sv_rewinds ? C_RED : C_GREEN);
        ctext(240, 228,
              sv_rewinds || sv_cheats ? "THE BOYOS KNOW WHAT YOU DID." : "A CLEAN RUN. THE BOYOS SALUTE YOU.", 1,
              C_GOLD);
        ctext(240, 249, "X UPGRADES    START FOR TITLE", 1, C_DIM);
        return;
    }
    stext(62, 40, "UPGRADES", 1, C_CYAN);
    for (id = 0; id <= POT_ID; id++) {
        if (id == 10 || id == 11 || (id > 15 && id != POT_ID) || !lv93(id)) continue;
        snprintf(b, sizeof(b), "%s %d", name93(id), lv93(id));
        stext(62, 54 + n++ * 11, b, 1, 0xffffffff);
    }
    if (!n) stext(62, 54, "NONE", 1, C_DIM);
    stext(268, 40, "EVOLUTIONS", 1, C_PURPLE);
    for (n = 0, id = 1; id < 10; id++)
        if (evo93[id]) stext(268, 54 + n++ * 11, name93(16 + id), 1, C_GOLD);
    if (!n) stext(268, 54, "NONE", 1, C_DIM);
    ctext(240, 249, "X BACK    START FOR TITLE", 1, C_DIM);
}
