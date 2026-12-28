// Settings, lists of names and text, everything the game keeps track of, and basic drawing.
// Part of main.c, which includes these files in order.

#define SW 480
#define SH 272
#define BW 512
#define WORLD 4096
#define EN 48
#define SHOTS 128 /* evolved axes at the fastest fire rate need about 120 */
#define GEMS 96
#define POIS 16
#define BOYOS 6
#define PI 3.14159265f
#define OPTIONS 4
#define UPGRADES 12
#define CLAMP(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))

typedef struct __attribute__((aligned(4))) {
    unsigned int c;
    float x, y, z;
} V;

typedef struct {
    float x, y, hp;
    int on, type;
} Enemy;

typedef struct {
    float x, y, vx, vy;
    int on, kind;
} Shot;

typedef struct {
    float x, y;
    int on, value;
} Gem;

typedef struct {
    float x, y;
    int type, used;
} Poi;

static unsigned int __attribute__((aligned(16))) list[262144];

typedef struct {
    float x1, y1, x2, y2;
    int life, kind;
} Effect;

static Effect effects[24];
static Enemy enemies[EN];
static Shot shots[SHOTS];
static Gem gems[GEMS];
static Poi pois[POIS];
static unsigned int seed = 0x5a17c9e3, oldbuttons = 0;
static float px = 2048, py = 2048, camx, camy, hp = 100, maxhp = 100, xp = 0, need = 10, spawn = 0, fire = 0, hurt = 0,
             magnet = 35;
static int level = 1, kills = 0, seconds = 0, frames = 0, damage = 1, rate = 1, speed = 0, dead = 0, scene = 0,
           upgrade = 0, choice = 0, opts[OPTIONS];
static int facing = 0, walking = 0, weapon[4] = {1, 0, 0, 0}, aura = 0, regen = 0, companions = 0;
#define CHESTS 4
#define REWARDS 7

typedef struct {
    float x, y;
    int on, boss;
} Chest;

static Chest chests[CHESTS];
static int near_chest = -1, open_chest = -1, reward_id = 0;
static int relic_damage = 0, relic_lightning = 0, relic_turret = 0, relic_aura = 0;
static int dash_frames = 0, dash_cooldown = 0, dash_sweep = 0;
static float dash_ox = 0, dash_oy = 0;
static float dash_x = 0, dash_y = 0;
static const char *reward_names[REWARDS] = {"PRISMATIC HEART",  "LUMBERJACK BLESSING", "CRYSTAL VACUUM",
                                            "OVERCHARGED CORE", "LOCKRIDGE PROTOTYPE", "COCONUT RELIC",
                                            "EVOLUTION STONE"};
static const char *reward_desc[REWARDS] = {
    "MAX HP +30, HEAL 30", "+1 DAMAGE ON ALL WEAPONS",       "GRAB ALL XP WITHIN 600", "LIGHTNING DAMAGE +2",
    "TURRET DAMAGE +2",    "AURA LV +1, PAD DMG +5%, PICKUP +20", "PICK A WEAPON TO RAISE TO LV 3"};
static int wave_time = 0, wave_hit[EN], sky_time = 0, sky_count = 0;
static float sky_x[EN], sky_y[EN], wave_x, wave_y;
static int recruited[BOYOS], camp_done[BOYOS], encounter = 0, nearpoi = -1, nearcamp = -1;
static float campx[BOYOS], campy[BOYOS];
static int palace_open = 0, zone_now = -1, zone_notice = 0;
static int map_id = 0; /* 0 forest, 1 fortress */
/* NIGHTFALL_V066_ZONES */
#define MAPS 8
#define PALACE 7
#define FINAL 31
#define ISBOSS(t) (((t) >= 4 && (t) <= 12) || (t) == FINAL)
static unsigned char explored[MAPS][64 * 64];
static const char *map_names[MAPS] = {"THE FOREST",        "THE FORTRESS",   "THE WORKSHOP",     "THE POWER STATION",
                                      "THE HAUNTED WOODS", "THE WILDERNESS", "THE LOST FAIRWAY", "THE CRYSTAL PALACE"};
static float gate_x[BOYOS] = {2190, 2320, 2450, 2160, 1900, 1770};
static float gate_y[BOYOS] = {2048, 1940, 2048, 2320, 2320, 1940};
static int gate_cooldown = 0;
/* NIGHTFALL_V067_REGIONS */
/* NIGHTFALL_V068 */
static int indoor_boyo = 0;
static int regional_boss_spawned[MAPS], regional_boss_defeated[MAPS];
static const char *regional_boss_names[MAPS] = {"",
                                                "FORTRESS SIEGE GOLEM",
                                                "SCRAP CONSTRUCT",
                                                "STORM ELEMENTAL",
                                                "PHANTOM STALKER",
                                                "CRYSTAL BEAR",
                                                "GROUNDSKEEPER",
                                                ""};
static const unsigned int region_floor[MAPS] = {0xff313a32, 0xff32343c, 0xff40382e, 0xff353b45,
                                                0xff30273c, 0xff31453d, 0xff46543a, 0xff3a2440};
static const unsigned int region_trim[MAPS] = {0xff6c8862, 0xff9aa7b6, 0xffc18c56, 0xff63d4e7,
                                               0xffa979d4, 0xff8bba88, 0xffc6c076, 0xffd070d0};
static int map_visible = 0, bunker_ready = 0;
static int next_boss_time = 180, boss_wave = 0;
static int active_boyo = -1, fortress_boss_spawned = 0, fortress_boss_defeated = 0;
static float buddy_x = 2048, buddy_y = 2048;
static int buddy_out = 0; /* frames the Boyo may still be far from Marc, after going for a boss */
static int portal_cooldown = 0, bunker_cooldown = 0;
/* NIGHTFALL_V063_COMPANION_UPDATE */
static int buddy_special_cooldown[BOYOS];
static int buddy_special_flash = 0;
static const char *buddy_special_names[BOYOS] = {"FORTRESS SHIELD", "OVERCHARGED TURRET", "OVERCHARGE",
                                                 "HAUNTED NOVA",    "HUNTERS VOLLEY",     "FORE!"};
static const char *buddy_abilities[BOYOS] = {"SHIELD BASH", "TURRET BURST", "ARC LIGHTNING",
                                             "SPIRIT AURA", "TRAIL SHOT",   "FORE DRIVE"};
static int challenge = -1, challenge_start_seconds = 0, challenge_start_kills = 0;
static int challenge_start_xp = 0, challenge_start_shots = 0, total_xp_collected = 0, total_shots = 0;
static int challenge_complete_notice = 0;
/* health pots, evolutions, the aura pad, stat cards and run stats (mostly in extras.c) */
#define PICKS 4
static int pot_lv = 0, pot_cd[2], pot_flash = 0;
static int evo_menu = 0, evo_pick = 0, evo_wait = 0, evo_n = 0, evo_ids[PICKS], evo_show = 0, evo_icon = 0;
static const char *evo_title = "", *evo_text = "";
static int pot_text = 0, pot_amount = 0;
static int pad_t = 0, pad_cd = 0, pad_map = 0;
static float pad_x, pad_y;
static int any_cd = 0; /* shared by all Boyo specials */
static int shield_hit = 0;
static int inv_page = 0, inv_card = 0, stats_page = 0;
#define IS_EVO(id) ((id) >= 16 && (id) < 26)
#define POT_ID 26

enum { ST_DEATHS, ST_BOSSES, ST_POTIONS, ST_HOTDOGS, ST_ORBS, ST_CRYSTALS, ST_HEARTS, ST_CHESTS, ST_SPECIALS,
       ST_SPINS, ST_PILES, ST_SHOCKS, ST_SKIES, ST_EVOS, ST_COUNT };

static int stat_n[ST_COUNT];
static int quit_t = 0; /* on the death screen: frames left to press Select again and quit */
static int quest_count = 0, quest_ticks = 0, quest_ready = 0, quest_kills = 0, quest_page = 0, quest_done_t = 0,
           challenge_done = -1;
static int pick_t = 0, pick_art = 0, pick_col = 0, zone_time[16];
static const char *pick_title = "", *pick_desc = "";
static void quest_panel(int who);
static void quest_world(void);
static void quest_hud(void);
static void pickup_hud(void);
static const char *challenge_titles[BOYOS] = {"POWER THE BEACON", "BUILD THE RAM", "BREAK THE WARDS",
                                              "BURN OFF THE FOG", "THIN THE ARMY", "THE LAST GOOD SHOT"};
static const char *challenge_goals[BOYOS] = {"HOLD NEAR THE BUNKER", "FIND THE PARTS",      "CHARGE THE PYLONS",
                                             "LIGHT THE LANTERNS",   "DEFEAT THE MONSTERS", "FIND THE GOLF BALLS"};
static const int challenge_targets[BOYOS] = {108, 18, 4, 7, 144, 22};

static const char *zone_names[BOYOS] = {"THE FORTRESS",      "THE WORKSHOP",   "THE POWER STATION",
                                        "THE HAUNTED WOODS", "THE WILDERNESS", "THE LOST FAIRWAY"};
static const unsigned int ground_colors[BOYOS] = {0xff313a32, 0xff383332, 0xff3c3930,
                                                  0xff342a3a, 0xff293c30, 0xff354333};
static const unsigned int accent_colors[BOYOS] = {0xff8f7954, 0xff6f8796, 0xff5fc3e5,
                                                  0xff9a61bc, 0xff648a63, 0xffb6a75b};
static float boss_max[EN];
static int boss_lv[EN];
static int spfx_kind = 0, spfx_t = 0, spfx_n = 0, toast_t = 0, toast_id = 0, turret_flash = 0;
static float spfx_x, spfx_y, spfx_tx[8], spfx_ty[8];

static int recruited_count(void) {
    int i, n = 0;
    for (i = 0; i < BOYOS; i++) n += recruited[i] != 0;
    return n;
}

static int zone_at(float x, float y) {
    int i, z = 0;
    float best = 1e30f;
    if (map_id > 0) return map_id > BOYOS ? BOYOS - 1 : map_id - 1;
    for (i = 0; i < BOYOS; i++) {
        float dx = x - campx[i], dy = y - campy[i], d = dx * dx + dy * dy;
        if (d < best) {
            best = d;
            z = i;
        }
    }
    return z;
}

static const char *names[BOYOS] = {"JORY KEEN", "JESSE LOCKRIDGE", "CHUCK", "CAMDAWG", "JEREMY", "CODY"};
static const char *campnames[BOYOS] = {"JORY KEEN BUNKER", "JESSE WORKSHOP", "CHUCK SUPPLIES",
                                       "HAUNTED CAMP",     "FOREST LOOKOUT", "GOLF COURSE"};
static const char *upnames[UPGRADES] = {"SHARPENED AXES",  "IRON HEART",       "TWIN AXES",         "CRYSTAL AURA",
                                        "CRYSTAL MAGNET",  "SWIFT BOOTS",      "RAPID FIRE",        "REGENERATION",
                                        "LIGHTNING STAFF", "LOCKRIDGE TURRET", "CRYSTAL SHOCKWAVE", "SKYFIRE STRIKE"};
static const char *updesc[UPGRADES] = {"MORE DAMAGE",      "MAX HP PLUS 20",           "THROW AN EXTRA AXE",
                                       "A PAD THAT SLOWS FOES", "BIGGER PICKUP RANGE",      "RUN FASTER, DASH SOONER",
                                       "SHOOT MORE OFTEN", "RECOVER HEALTH",           "AUTOMATIC LIGHTNING",
                                       "AUTOMATIC TURRET", "ONE SHOT EXPANDING BLAST", "STRIKE ALL VISIBLE ENEMIES"};

static unsigned int rnd(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static unsigned int scramble(unsigned int n) {
    n = (n ^ (n >> 16)) * 0x85ebca6bu;
    n = (n ^ (n >> 13)) * 0xc2b2ae35u;
    return n ^ (n >> 16);
}

/* Mix the time into the seed: at launch, and when Start begins a run. Never during one. */
static void stir_seed(void) {
    u64 tick = 0;
    if (sceRtcGetCurrentTick(&tick) < 0) tick = 0;
    seed = scramble(seed ^ (unsigned int)tick);
    seed = scramble(seed + (unsigned int)(tick >> 32));
    seed = scramble(seed ^ sceKernelGetSystemTimeLow());
    if (!seed) seed = 0x5a17c9e3; /* rnd() would be stuck at 0 */
}

static float rf(void) {
    return (rnd() & 65535) / 65535.0f;
}

static void tri(float x, float y, float a, float b, float d, float e, unsigned int c) {
    V *v = (V *)sceGuGetMemory(3 * sizeof(V));
    v[0] = (V){c, x, y, 0};
    v[1] = (V){c, a, b, 0};
    v[2] = (V){c, d, e, 0};
    sceGuDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 3, 0, v);
}

static void rect(float x, float y, float w, float h, unsigned int c) {
    tri(x, y, x + w, y, x + w, y + h, c);
    tri(x, y, x + w, y + h, x, y + h, c);
}

static void disk(float x, float y, float r, unsigned int c) {
    int i;
    for (i = 0; i < 8; i++) {
        float a = i * PI / 4, b = (i + 1) * PI / 4;
        tri(x, y, x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * r, y + sinf(b) * r, c);
    }
}

/* Small self-contained 5x7 bitmap font, rows are five bits wide. */
static const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 :./+-%!?',";
static const unsigned char font[][7] = {
    {14, 17, 17, 31, 17, 17, 17}, {30, 17, 17, 30, 17, 17, 30}, {15, 16, 16, 16, 16, 16, 15},
    {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31}, {31, 16, 16, 30, 16, 16, 16},
    {15, 16, 16, 23, 17, 17, 15}, {17, 17, 17, 31, 17, 17, 17}, {31, 4, 4, 4, 4, 4, 31},
    {7, 2, 2, 2, 18, 18, 12},     {17, 18, 20, 24, 20, 18, 17}, {16, 16, 16, 16, 16, 16, 31},
    {17, 27, 21, 21, 17, 17, 17}, {17, 25, 21, 19, 17, 17, 17}, {14, 17, 17, 17, 17, 17, 14},
    {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13}, {30, 17, 17, 30, 20, 18, 17},
    {15, 16, 16, 14, 1, 1, 30},   {31, 4, 4, 4, 4, 4, 4},       {17, 17, 17, 17, 17, 17, 14},
    {17, 17, 17, 17, 17, 10, 4},  {17, 17, 17, 21, 21, 21, 10}, {17, 17, 10, 4, 10, 17, 17},
    {17, 17, 10, 4, 4, 4, 4},     {31, 1, 2, 4, 8, 16, 31},     {14, 17, 19, 21, 25, 17, 14},
    {4, 12, 4, 4, 4, 4, 14},      {14, 17, 1, 2, 4, 8, 31},     {30, 1, 1, 14, 1, 1, 30},
    {2, 6, 10, 18, 31, 2, 2},     {31, 16, 16, 30, 1, 1, 30},   {14, 16, 16, 30, 17, 17, 14},
    {31, 1, 2, 4, 8, 8, 8},       {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 1, 14},
    {0, 0, 0, 0, 0, 0, 0},        {0, 4, 4, 0, 4, 4, 0},        {0, 0, 0, 0, 0, 4, 4},
    {1, 1, 2, 4, 8, 16, 16},      {0, 4, 4, 31, 4, 4, 0},       {0, 0, 0, 31, 0, 0, 0},
    {25, 26, 2, 4, 8, 11, 19},    {4, 4, 4, 4, 4, 0, 4},        {14, 17, 1, 2, 4, 0, 4},
    {4, 4, 8, 0, 0, 0, 0},        {0, 0, 0, 0, 4, 4, 8}};

static void text(int x, int y, const char *s, int scale, unsigned int c) {
    V *v = 0;
    int pass, n = 0;
    for (pass = 0; pass < 2; pass++) {
        const char *p;
        int cx = x, cy = y, m = 0;
        for (p = s; *p; p++) {
            char ch = *p;
            int k, row, col, end;
            if (ch == '\n') {
                cx = x;
                cy += 8 * scale;
                continue;
            }
            if (ch >= 'a' && ch <= 'z') ch -= 32;
            for (k = 0; letters[k] && letters[k] != ch; k++);
            if (letters[k])
                for (row = 0; row < 7; row++)
                    for (col = 0; col < 5; col = end + 1) {
                        for (end = col; end < 5 && (font[k][row] & (1 << (4 - end))); end++);
                        if (end > col) {
                            if (v) {
                                v[m] = (V){c, (float)(cx + col * scale), (float)(cy + row * scale), 0};
                                v[m + 1] = (V){c, (float)(cx + end * scale), (float)(cy + (row + 1) * scale), 0};
                            }
                            m += 2;
                        }
                    }
            cx += 6 * scale;
        }
        if (!pass) {
            n = m;
            if (!n) return;
            v = (V *)sceGuGetMemory(n * sizeof(V));
        }
    }
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D, n, 0, v);
}
