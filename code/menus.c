// Menu drawing, special effects, upgrades, inventory, title screen and the display bar.
// Part of main.c, which includes these files in order.

static void crystal(float x, float y, unsigned int c) {
    rect(x - 2, y - 5, 4, 9, c);
    rect(x - 4, y - 2, 2, 4, c);
    rect(x + 2, y - 3, 2, 5, c);
    rect(x - 1, y - 4, 1, 6, 0xffe7f7ff);
}

/* Four 16x24 frames packed in a 64x32 RGBA8888 texture.
   Generated once at startup, not drawn as dozens of GU rectangles per frame. */
typedef struct __attribute__((aligned(4))) {
    float u, v, x, y, z;
} TV;

static unsigned int __attribute__((aligned(16))) marc_atlas[128 * 32];

static void pix(int frame, int x, int y, unsigned int c) {
    if (x >= 0 && x < 16 && y >= 0 && y < 24) marc_atlas[y * 128 + frame * 16 + x] = c;
}

static void box(int f, int x, int y, int w, int h, unsigned int c) {
    int i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) pix(f, x + i, y + j, c);
}

static void make_marc_atlas(void) {
    int f, step;
    memset(marc_atlas, 0, sizeof(marc_atlas));
    for (f = 0; f < 8; f++) {
        int direction = f % 4;
        step = (f >= 4) ? 2 : 0;
        /* Boots, brown trousers, red-and-black plaid jacket. */
        box(f, 3, 19 + step, 4, 5, 0xff463127);
        box(f, 9, 19 - step, 4, 5, 0xff463127);
        box(f, 3, 15, 10, 6, 0xff5c4938);
        box(f, 2, 10, 12, 8, 0xff272baf);
        box(f, 2, 11, 12, 2, 0xff252330);
        box(f, 5, 10, 2, 8, 0xff252330);
        box(f, 10, 10, 2, 8, 0xff252330);
        box(f, 2, 14, 12, 2, 0xff252330);
        box(f, 1, 11, 2, 7, 0xffbd8b68);
        box(f, 13, 11, 2, 7, 0xffbd8b68);
        /* Beard, glasses and bright ochre toque. */
        box(f, 3, 3, 10, 10, 0xffbb8c65);
        box(f, 3, 8, 10, 5, 0xff35251e);
        box(f, 2, 2, 12, 4, 0xff2cb4d9);
        box(f, 4, 6, 3, 2, 0xff151820);
        box(f, 9, 6, 3, 2, 0xff151820);
        box(f, 7, 6, 2, 1, 0xff151820);
        box(f, 6, 10, 4, 1, 0xffc9b7a0);
        /* Whole-body direction cues: rear pack, side profile and tool position. */
        if (direction == 3) {
            box(f, 3, 5, 10, 8, 0xff382820); /* back of head */
            box(f, 4, 11, 8, 7, 0xff654b35); /* backpack */
            box(f, 6, 13, 4, 3, 0xff967451);
        }
        if (direction == 1) {
            box(f, 2, 10, 5, 8, 0xff272baf);
            box(f, 9, 10, 5, 8, 0xff252330);
            box(f, 2, 6, 3, 3, 0xffbb8c65);
            box(f, 9, 6, 4, 4, 0xff35251e);
            box(f, 2, 17, 4, 4, 0xff5c4938);
        }
        if (direction == 2) {
            box(f, 2, 10, 5, 8, 0xff252330);
            box(f, 9, 10, 5, 8, 0xff272baf);
            box(f, 11, 6, 3, 3, 0xffbb8c65);
            box(f, 3, 6, 4, 4, 0xff35251e);
            box(f, 10, 17, 4, 4, 0xff5c4938);
        }
        /* Axe with amethyst head. */
        box(f, 15, 5, 1, 15, 0xff9b7040);
        box(f, 12, 4, 4, 4, 0xffbec4d5);
        pix(f, 13, 4, 0xffeb7ce5);
        pix(f, 14, 5, 0xffeb7ce5);
    }
    sceKernelDcacheWritebackAll();
}

static int spr_flash;
static unsigned int spr_shade; /* darkens a sprite when it isn't 0 */

static void art_sprite(const unsigned int *atlas, int tw, int th, int u, int v, int uw, int vh, float x, float y,
                       float w, float h) {
    TV *q = (TV *)sceGuGetMemory(2 * sizeof(TV));
    sceGuEnable(GU_TEXTURE_2D);
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuClutMode(GU_PSM_8888, 0, 0xff, 0);
    sceGuClutLoad(32, atlas);
    sceGuTexMode(GU_PSM_T8, 0, 0, 1);
    sceGuTexImage(0, tw, th, tw, atlas + 256);
    sceGuTexFunc(spr_flash ? GU_TFX_ADD : spr_shade ? GU_TFX_MODULATE : GU_TFX_REPLACE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
    sceGuColor(spr_flash ? 0xffa0a0a0 : spr_shade ? spr_shade : 0xffffffff);
    q[0] = (TV){u, v, x, y, 0};
    q[1] = (TV){u + uw, v + vh, x + w, y + h, 0};
    sceGuDrawArray(GU_SPRITES, GU_TEXTURE_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_2D, 2, 0, q);
    sceGuDisable(GU_TEXTURE_2D);
    sceGuDisable(GU_BLEND);
}

#define C_GOLD 0xff46d6ffu
#define C_CYAN 0xffffe664u
#define C_PURPLE 0xffff82c8u
#define C_DIM 0xffc8b9b4u
#define C_RED 0xff5a5af0u
#define C_GREEN 0xff78e65au

static void blend_on(void) {
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
}

static void blend_off(void) {
    sceGuDisable(GU_BLEND);
}

static void glass(float x, float y, float w, float h, unsigned int c) {
    blend_on();
    rect(x, y, w, h, c);
    blend_off();
}

static void boyo(float x, float y, int who);
static int jory_face = 0, jory_draw = 0, jory_move = 0, buddy_drawing = 0;

static void icon(int col, int row, float x, float y, float size) {
    art_sprite(nf90_ui, 512, 256, col * 32, row, 32, 32, x, y, size, size);
}

static void stext(int x, int y, const char *t, int scale, unsigned int c) {
    text(x + scale, y + scale, t, scale, 0xff140c10);
    text(x, y, t, scale, c);
}

static void ctext(int cx, int y, const char *t, int scale, unsigned int c) {
    stext(cx - ((int)strlen(t) * 6 * scale - scale) / 2, y, t, scale, c);
}

/* Stone frame with crystal corners, shared by every menu. */
static void panel(int x, int y, int w, int h, unsigned int accent) {
    int i, bh = (h - 10) / 4;
    rect(x, y, w, h, 0xff140c10);
    rect(x + 2, y + 2, w - 4, h - 4, 0xff726470);
    rect(x + 2, y + 2, w - 4, 1, 0xffa89aa4);
    rect(x + 2, y + h - 3, w - 4, 1, 0xff48383f);
    rect(x + 5, y + 5, w - 10, h - 10, 0xff301c24);
    for (i = 1; i < 4; i++)
        rect(x + 5, y + 5 + i * bh, w - 10, (i == 3 ? h - 10 - 3 * bh : bh),
             i == 1   ? 0xff381f2a
             : i == 2 ? 0xff422430
                      : 0xff4b2936);
    rect(x + 6, y + 6, w - 12, 1, accent);
    rect(x + 6, y + h - 7, w - 12, 1, accent);
    art_sprite(nf90_ui, 512, 256, 64, 0, 16, 16, x - 5, y - 5, 16, 16);
    art_sprite(nf90_ui, 512, 256, 64, 0, 16, 16, x + w - 11, y - 5, 16, 16);
    art_sprite(nf90_ui, 512, 256, 64, 0, 16, 16, x - 5, y + h - 11, 16, 16);
    art_sprite(nf90_ui, 512, 256, 64, 0, 16, 16, x + w - 11, y + h - 11, 16, 16);
}

static void stroke(float x1, float y1, float x2, float y2, float w, unsigned int c) {
    float dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy), nx, ny;
    if (l < 0.5f) return;
    nx = -dy / l * w * 0.5f;
    ny = dx / l * w * 0.5f;
    tri(x1 + nx, y1 + ny, x2 + nx, y2 + ny, x2 - nx, y2 - ny, c);
    tri(x1 + nx, y1 + ny, x2 - nx, y2 - ny, x1 - nx, y1 - ny, c);
}

static void zap(float x1, float y1, float x2, float y2, float w, unsigned int glow, int salt) {
    float lx = x1, ly = y1, dx = x2 - x1, dy = y2 - y1, l = sqrtf(dx * dx + dy * dy);
    int k;
    if (l < 1) return;
    for (k = 1; k <= 5; k++) {
        float t = k / 5.0f, o = k < 5 ? (float)((int)(hash(frames / 2 + salt, k * 7) % 13) - 6) : 0;
        float nx = x1 + dx * t - dy / l * o, ny = y1 + dy * t + dx / l * o;
        blend_on();
        stroke(lx, ly, nx, ny, w * 3, glow);
        blend_off();
        stroke(lx, ly, nx, ny, w, 0xffffffff);
        lx = nx;
        ly = ny;
    }
}

static void ring(float x, float y, float r, float w, unsigned int c, int n) {
    int i;
    blend_on();
    for (i = 0; i < n; i++) {
        float a = i * 2 * PI / n, b = (i + 1) * 2 * PI / n;
        stroke(x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * r, y + sinf(b) * r, w, c);
    }
    blend_off();
}

static void halo(float x, float y, float r, unsigned int c) {
    int i;
    blend_on();
    for (i = 0; i < 20; i++) {
        float a = i * PI / 10, b = (i + 1) * PI / 10;
        tri(x, y, x + cosf(a) * r, y + sinf(a) * r, x + cosf(b) * r, y + sinf(b) * r, c);
    }
    blend_off();
}

/* The six Boyo specials, drawn large so they are hard to miss. */
static void special_fx(void) {
    int i, age = 36 - spfx_t;
    float x = spfx_x - camx, y = spfx_y - camy;
    if (spfx_t <= 0) return;

    switch (spfx_kind) {
    case 0: {
        float r = 24 + age * 7;
        if (r > 95) r = 95;
        halo(x, y, r, 0x3846d6ff);
        ring(x, y, r, 7, 0xd046d6ff, 6);
        ring(x, y, r * 0.72f, 3, 0xc0ffffff, 6);
        for (i = 0; i < 6; i++) {
            float a = i * PI / 3 + age * 0.06f;
            icon(0, 128, x + cosf(a) * r - 16, y + sinf(a) * r - 16, 32);
        }
        break;
    }
    case 1:
        for (i = 0; i < spfx_n; i++) {
            float tx = spfx_tx[i] - camx, ty = spfx_ty[i] - camy;
            blend_on();
            stroke(px - camx + 24, py - camy + 2, tx, ty, 14, 0x90208cff);
            blend_off();
            zap(px - camx + 24, py - camy + 2, tx, ty, 3, 0x8040d0ff, i * 11);
            icon(3, 128, tx - 20, ty - 20, 40);
        }
        ring(px - camx + 24, py - camy + 10, 12 + age * 3, 4, 0xc0208cff, 20);
        break;
    case 2: {
        float lx = x, ly = y;
        for (i = 0; i < spfx_n; i++) {
            float tx = spfx_tx[i] - camx, ty = spfx_ty[i] - camy;
            zap(lx, ly, tx, ty, 4, 0x90ffc040, i * 13);
            icon(3, 128, tx - 18, ty - 18, 36);
            lx = tx;
            ly = ty;
        }
        for (i = 0; i < 6; i++) {
            float a = i * PI / 3 + frames * 0.3f;
            zap(x, y, x + cosf(a) * 60, y + sinf(a) * 60, 2, 0x70ffc040, i * 5);
        }
        break;
    }
    case 3: {
        float r = age * 9.0f;
        if (r > 125) r = 125;
        halo(x, y, r, 0x48e050a0);
        for (i = 0; i < 3; i++) {
            float q = r - i * 26;
            if (q > 8) ring(x, y, q, 6 - i, 0xd0ff70c0, 24);
        }
        for (i = 0; i < 10; i++) {
            float a = i * PI / 5 + age * 0.12f;
            icon(2, 128, x + cosf(a) * r - 14, y + sinf(a) * r - 14, 28);
        }
        break;
    }
    case 4: {
        float f = age / 12.0f;
        if (f > 1) f = 1;
        for (i = 0; i < (spfx_n ? spfx_n : 5); i++) {
            float tx = spfx_n ? spfx_tx[i] - camx : x + cosf(i * 2 * PI / 5) * 180,
                  ty = spfx_n ? spfx_ty[i] - camy : y + sinf(i * 2 * PI / 5) * 180;
            float hx = x + (tx - x) * f, hy = y + (ty - y) * f, dx = tx - x, dy = ty - y, l = sqrtf(dx * dx + dy * dy);
            if (l < 1) continue;
            dx /= l;
            dy /= l;
            blend_on();
            stroke(x, y, hx, hy, 7, 0x6070ff90);
            blend_off();
            stroke(hx - dx * 26, hy - dy * 26, hx, hy, 3, 0xff3c6496);
            tri(hx + dx * 9, hy + dy * 9, hx - dy * 6, hy + dx * 6, hx + dy * 6, hy - dx * 6, 0xfff0f8ff);
            if (f >= 1 && spfx_n) icon(3, 128, tx - 16, ty - 16, 32);
        }
        break;
    }
    case 5: {
        float r = 20 + age * 8.0f;
        if (r > 165) r = 165;
        halo(x, y, r, 0x2878e65a);
        ring(x, y, r, 8, 0xd0ffffff, 32);
        ring(x, y, r * 0.7f, 4, 0xc078e65a, 32);
        for (i = 0; i < 12; i++) {
            float a = i * PI / 6;
            blend_on();
            stroke(x + cosf(a) * r * 0.5f, y + sinf(a) * r * 0.5f, x + cosf(a) * r, y + sinf(a) * r, 6, 0x70ffffff);
            blend_off();
            icon(1, 128, x + cosf(a) * r - 12, y + sinf(a) * r - 12, 24);
        }
        ctext((int)x, (int)y - 62, "FORE!", 4, 0xffffffff);
        break;
    }
    }
}

static void big_boyo(float cx, float base, int who) {
    const unsigned int *a = who == 0   ? nf_jory
                            : who == 1 ? nf_jesse
                            : who == 2 ? nf_chuck
                            : who == 3 ? nf_cam
                            : who == 4 ? nf_jeremy
                                       : nf_cody;
    int tw = who < 2 ? 64 : 128, th = who < 2 ? 128 : 256, col = who < 2 ? (frames / 14) & 1 : (frames / 14) % 3;
    if (who >= 2) {
        art_sprite(nf90_hd, 512, 128, (who - 2) * 64, 0, 64, 96, cx - 32, base - 96 - ((frames / 14) & 1), 64, 96);
        return;
    }
    if (who == 1) {
        art_sprite(nf90_new, 512, 128, 0, 0, 64, 96, cx - 32, base - 96 - ((frames / 14) & 1), 64, 96);
        return;
    }
    if (who == 0) {
        art_sprite(nf90_fx, 512, 256, 384, 64, 64, 96, cx - 32, base - 96 - ((frames / 14) & 1), 64, 96);
        return;
    }
    art_sprite(a, tw, th, col * 32, 0, 32, 48, cx - 32, base - 96, 64, 96);
}

static void pips(int x, int y, int n, int max, unsigned int c) {
    int i;
    for (i = 0; i < max; i++) rect(x + i * 6, y, 4, 5, i < n ? c : 0xff241820);
}

/* ---- v0.94: level scaling, Boyo passives, ground drops, Pile-On, tutorials ---- */
#define DROPS 4

typedef struct {
    float x, y;
    int on, kind;
} Drop94;

static Drop94 drop94[DROPS];
static int shield_t = 0, od_t = 0, swap_cd = 0, pile_t = 0, pile_mark = -150, tut = 0, tut_seen = 0;
/* an L or R press held back in case the other one follows, and the frames left to wait */
static unsigned int lr_held = 0;
static int lr_wait = 0;

static float lscale(float d) {
    return d * (1.0f + 0.08f * (level - 1));
}

static int turret_period(void) {
    int p = 70 - weapon[3] * 10;
    return active_boyo == 1 ? p * 3 / 4 : p;
}

static void show_tut(int n) {
    if (!((tut_seen >> n) & 1)) {
        tut_seen |= 1 << n;
        tut = n + 1;
    }
}

static void leave_drop(float x, float y) {
    int i;
    for (i = 0; i < DROPS; i++)
        if (!drop94[i].on) {
            drop94[i] = (Drop94){x, y, 1, 10 + (int)(rnd() % 2)};
            return;
        }
}

static void clear94(void) {
    memset(drop94, 0, sizeof(drop94));
    shield_t = od_t = swap_cd = pile_t = tut = 0;
    any_cd = shield_hit = 0;
    lr_held = lr_wait = 0;
}

static int special_damage(int who) {
    return (int)lscale(who == 1   ? 16 + weapon[3] * 4 + relic_turret
                       : who == 2 ? 0
                       : who == 3 ? 20 + relic_aura
                       : who == 4 ? 14 + damage
                       : who == 5 ? 26 + damage
                                  : 0);
}

static int special_secs(int who) {
    return who == 1 ? 18 : who == 5 ? 16 : 20;
}

static const char *special_short[BOYOS] = {
    "NO DAMAGE FOR 6 SECONDS", "TURRET BLASTS 4 FOES", "DOUBLE FIRE FOR 8 SECONDS",
    "GHOST NOVA AROUND CAM",   "SHOOTS 5 FOES",        "GOLF SHOCKWAVE"};

static int harvest_damage(void) {
    return (int)lscale(14 + damage * 2 + relic_damage);
}

/* what the next level of an upgrade actually does */
/* ---- v0.93: difficulty, lives, checkpoints, evolutions and new talents ---- */
enum { CASUAL, NORMAL, HARDCORE };

static int diff93 = NORMAL, lives93 = 5, cp_map = 0;
static float cp_x = 2048, cp_y = 2124;
static int life_got = 0, hd_map = 2, life_note = 0;
static float hd_x = -1, hd_y = -1;
static int taken93[10], talent93[4], evo93[10];
static int shield_cd = 0, phx_mark = 0, phx_t = 0, big_t = 0;

static void set_checkpoint(void) {
    cp_map = map_id;
    cp_x = px;
    cp_y = py;
}

static int lv93(int id) {
    if (id >= 12 && id < 16) return talent93[id - 12];
    if (id == POT_ID) return pot_lv;
    switch (id) {
    case 2:
        return weapon[1];
    case 3:
        return aura;
    case 5:
        return speed;
    case 6:
        return rate - 1;
    case 7:
        return regen;
    case 8:
        return weapon[2];
    case 9:
        return weapon[3];
    }
    return id < 10 ? taken93[id] : 0;
}

static int max93(int id) {
    static const int m[16] = {8, 6, 3, 5, 5, 5, 8, 5, 5, 5, 0, 0, 5, 5, 5, 5};
    if (id == POT_ID) return 5;
    return id < 16 ? m[id] : 0;
}

static const char *name93(int id) {
    static const char *t[4] = {"SCARECROW", "CRYSTAL SWORDS", "COCONUT BOMB", "RUBBER CHICKEN"};
    static const char *e[10] = {
        "",          "UNBREAKABLE",     "BOOMERANG HARVEST", "CRYSTAL NOVA", "BIG HARVEST", "CRYSTAL TRAIL",
        "OVERDRIVE", "PHOENIX REBIRTH", "PRAIRIE STORM",     "SUPER TURRET"};
    if (id == 28) return "HOT DOG BREAK";
    if (id == 29) return "SHARPER STILL";
    if (id == 30) return "THICKER PLAID";
    if (id == 31) return "LOOT SENSE";
    if (id == POT_ID) return "HEALTH POT";
    if (IS_EVO(id)) return e[id - 16];
    if (id >= 12) return t[id - 12];
    return upnames[id];
}

static void up_icon(int id, float x, float y, float size) {
    if (id == POT_ID)
        art_sprite(art_pot, ART_POT_TW, ART_POT_TH, 0, 0, 32, 32, x, y, size, size);
    else if (id == 28)
        art_sprite(nf90_x, 512, 128, 192, 48, 32, 32, x, y, size, size);
    else if (id >= 29)
        icon(id == 29 ? 0 : id == 30 ? 1 : 4, 64, x, y, size);
    else if (id == 23)
        art_sprite(nf90_x, 512, 128, 160, 48, 32, 32, x, y, size, size);
    else if (IS_EVO(id))
        icon(id - 16, 64, x, y, size);
    else if (id == 13)
        sword(1, x + size / 2, y + size / 2, size);
    else if (id >= 12)
        art_sprite(nf90_x, 512, 128, (id - 12) * 32, 48, 32, 32, x, y, size, size);
    else
        icon(id, 64, x, y, size);
}

static void reset93(void);

static int pot_heal(int lv) {
    static const int h[5] = {40, 55, 70, 85, 100};
    return h[CLAMP(lv, 1, 5) - 1];
}

static int pot_secs(int lv) {
    return 135 - 15 * CLAMP(lv, 1, 5);
}

static const char *upgrade_stat(int id) {
    static char buf[4][48];
    static int n = 0;
    char *b = buf[n = (n + 1) % 4];
    int d = damage + relic_damage;
    switch (id) {
    case 0:
        snprintf(b, 48, "AXE DAMAGE %d TO %d", d, d + 1);
        break;
    case 1:
        snprintf(b, 48, "MAX HP %d TO %d", (int)maxhp, (int)maxhp + 20);
        break;
    case 2:
        snprintf(b, 48, "AXES PER THROW %d TO %d", 1 + weapon[1], 2 + weapon[1]);
        break;
    case 3: {
        int l = CLAMP(aura + 1, 1, 5);
        if (aura)
            snprintf(b, 48, "PAD: %d%% SLOW, +%d%% DMG", 20 + 5 * l, 10 + 5 * l + 5 * relic_aura);
        else
            snprintf(b, 48, "NEW PAD: 25%% SLOW, +%d%% DMG", 15 + 5 * relic_aura);
    } break;
    case 4:
        snprintf(b, 48, "PICKUP RANGE %d TO %d", (int)magnet, (int)magnet + 18);
        break;
    case 5:
        snprintf(b, 48, "RUN SPEED X%.2f", (92.0f + 14 * (speed + 1)) / (92.0f + 14 * speed));
        break;
    case 6:
        snprintf(b, 48, "FIRE SPEED X%.2f", (1 + (rate + 1) * 0.18f) / (1 + rate * 0.18f));
        break;
    case 7:
        snprintf(b, 48, "HEAL %d TO %d HP EVERY 3S", regen, regen + 1);
        break;
    case 8: {
        int l = weapon[2] + 1;
        snprintf(b, 48, "%d DMG ZAP EVERY %.1fS", 2 + l + relic_lightning + relic_damage, (80 - l * 12) / 30.0f);
    } break;
    case 9: {
        int l = weapon[3] + 1;
        snprintf(b, 48, "%d DMG SHOT EVERY %.1fS", 2 + l + relic_turret + relic_damage, (70 - l * 10) / 30.0f);
    } break;
    case 10:
        snprintf(b, 48, "18 DMG BLAST, 12 ON BOSSES");
        break;
    case 11:
        snprintf(b, 48, "18 DMG ON SCREEN, 12 ON BOSSES");
        break;
    default:
        return updesc[id];
    }
    return b;
}

static const char *stat93(int id) {
    static char b[48];
    static const char *e[10] = {"",
                                "BLOCKS ONE HIT EVERY 15 SECONDS",
                                "AXES FLY BACK AND HIT AGAIN",
                                "THE AURA PAD BURSTS WHEN IT ENDS",
                                "PULLS ALL LOOT ONCE A MINUTE",
                                "YOUR DASH LEAVES A BURNING TRAIL",
                                "DOUBLE FIRE FOR 2 SECONDS OF EVERY 6",
                                "CHEAT DEATH. RECHARGES ON 300 KILLS",
                                "STRIKES ENEMIES ALL OVER THE SCREEN",
                                "ONE SUPER TURRET ON YOUR BACK"};
    int l = id >= 12 && id < 16 ? talent93[id - 12] + 1 : 0;
    if (id == 28) return "FULL HEALTH";
    if (id == 29) return "ALL DAMAGE +1";
    if (id == 30) return "MAX HEALTH +20";
    if (id == 31) return "WIDER PICKUP RANGE";
    if (id == POT_ID) {
        if (pot_lv == 4) return "2ND POT. X HEALS 100%, REFILL 60S";
        snprintf(b, 48, "X HEALS %d%% HP, REFILLS IN %dS", pot_heal(pot_lv + 1), pot_secs(pot_lv + 1));
        return b;
    }
    if (IS_EVO(id)) return e[id - 16];
    switch (id) {
    case 12:
        snprintf(b, 48, "%dS DECOY EVERY %dS", 4 + l, 15 - l);
        return b;
    case 13:
        snprintf(b, 48, "%d SWORD%s CIRCLING FOR %d DMG", 1 + l / 2, l > 1 ? "S" : "", 2 + l + damage / 2);
        return b;
    case 14:
        snprintf(b, 48, "%d DMG BLAST EVERY %.1fS", 14 + 6 * l + damage * 2, 9.0f - l * 0.8f);
        return b;
    case 15:
        snprintf(b, 48, "%d DMG, BOUNCES %d TIMES", 5 + 2 * l + damage, 2 + l);
        return b;
    }
    return upgrade_stat(id);
}

static void upgrade_menu(void) {
    int i;
    char b[32];
    glass(0, 0, SW, SH, 0x90000000);
    panel(46, 22, 388, 248, C_CYAN);
    ctext(240, 30, "LEVEL UP!", 2, C_GOLD);
    snprintf(b, sizeof(b), "LV %d", level);
    stext(378, 34, b, 1, C_CYAN);
    for (i = 0; i < OPTIONS; i++) {
        int yy = 50 + i * 51, id = opts[i], on = choice == i;
        rect(60, yy, 360, 48, on ? C_GOLD : (IS_EVO(id)) ? 0xff30a0e0 : 0xff140c10);
        rect(62, yy + 2, 356, 44, on ? 0xff6a4258 : 0xff2a1a22);
        rect(68, yy + 6, 36, 36, 0xff140c10);
        up_icon(id, 70, yy + 8, 32);
        stext(114, yy + 8, name93(id), 2, on ? 0xffffffff : (IS_EVO(id)) ? C_GOLD : C_DIM);
        stext(114, yy + 29, stat93(id), 1, C_CYAN);
        if (!IS_EVO(id) && max93(id))
            pips(414 - max93(id) * 6, yy + 38, lv93(id), max93(id), C_GOLD);
        else if (IS_EVO(id))
            stext(362, yy + 37, "EVOLVE", 1, C_GOLD);
    }
    ctext(240, 256, "UP DOWN CHOOSE   X CONFIRM", 1, C_DIM);
}

static void inventory_menu(void) {
    if (inv_page) {
        cards_menu();
        return;
    }
    static const char *n[6] = {"THROWING AXES", "LIGHTNING STAFF", "LOCKRIDGE TURRET",
                               "CRYSTAL AURA",  "SWIFT BOOTS",     "REGENERATION"};
    static const int ic[6] = {2, 8, 9, 3, 5, 7}, cap[6] = {3, 5, 5, 5, 5, 5};
    int lv[6], i;
    char b[32];
    lv[0] = weapon[1];
    lv[1] = weapon[2];
    lv[2] = weapon[3];
    lv[3] = aura;
    lv[4] = speed;
    lv[5] = regen;
    glass(0, 0, SW, SH, 0x90000000);
    panel(30, 30, 420, 236, C_PURPLE);
    ctext(240, 39, "MARCS GEAR", 2, C_GOLD);
    for (i = 0; i < 6; i++) {
        int x = 42 + (i % 2) * 200, y = 56 + (i / 2) * 37;
        rect(x, y, 194, 36, 0xff140c10);
        rect(x + 2, y + 2, 190, 32, 0xff2a1a22);
        icon(ic[i], 64, x + 4, y + 4, 32);
        stext(x + 40, y + 6, n[i], 1, lv[i] ? 0xffffffff : C_DIM);
        pips(x + 40, y + 18, lv[i], cap[i], C_CYAN);
        snprintf(b, sizeof(b), "LV %d", lv[i]);
        stext(x + 154, y + 18, b, 1, C_GOLD);
        if (evo93[ic[i]]) {
            stext(x + 40, y + 26, name93(16 + ic[i]), 1, C_GOLD);
            continue;
        }
        if (i == 0 && lv[i] >= 3) stext(x + 40, y + 26, "PRISMATIC STORM", 1, C_PURPLE);
        if (i == 1 && lv[i] >= 3) stext(x + 40, y + 26, "STORMCALLER", 1, C_PURPLE);
        if (i == 2 && lv[i] >= 3) stext(x + 40, y + 26, "TWIN TARGET MODE", 1, C_PURPLE);
    }
    {
        char l[80];
        snprintf(l, sizeof(l), "R  HARVEST SPIN: %d DMG AROUND MARC, 20S", harvest_damage());
        stext(44, 169, l, 1, C_GOLD);
        if (active_boyo >= 0 && recruited[active_boyo]) {
            snprintf(l, sizeof(l), "SQUARE  %s: %s", buddy_special_names[active_boyo], special_short[active_boyo]);
            stext(44, 180, l, 1, C_CYAN);
            snprintf(l, sizeof(l), "%d DMG, EVERY %dS.  L SWITCHES BOYO", special_damage(active_boyo),
                     special_secs(active_boyo));
            stext(92, 190, l, 1, C_DIM);
        } else
            stext(44, 180, "SQUARE  RECRUIT A BOYO TO GET THEIR SPECIAL", 1, C_DIM);
    }
    {
        int left = BOYOS - recruited_count(), n = 0;
        char line[48];
        if (!left) {
            ctext(240, 208, "ALL BOYOS RECRUITED", 2, C_GOLD);
            ctext(240, 230, "ENTER THE CRYSTAL PALACE", 1, C_CYAN);
        } else {
            snprintf(b, sizeof(b), "STILL TO RECRUIT: %d", left);
            ctext(240, 202, b, 1, C_GOLD);
            for (i = 0; i < BOYOS; i++)
                if (!recruited[i]) {
                    int x = 44 + (n % 2) * 204, y = 214 + (n / 2) * 12;
                    snprintf(line, sizeof(line), "???? - ????");
                    stext(x, y, line, 1, 0xffffffff);
                    n++;
                }
        }
    }
    ctext(240, 251, "L OR R: BOYO CARDS    TRIANGLE CLOSE", 1, C_DIM);
}

/* The group painting, with Marc's new look standing over his old figure. */
static void title_painting(void) {
    art_sprite(nf90_title2, 512, 512, 0, 0, 480, 272, 0, 0, 480, 272);
    /* castle wall from either side hides the old shoulders */
    art_sprite(nf90_title2, 512, 512, 206, 166, 8, 16, 214, 166, 8, 16);
    art_sprite(nf90_title2, 512, 512, 270, 166, 8, 16, 262, 166, 8, 16);
    art_sprite(art_marc_title, ART_MARC_TITLE_TW, ART_MARC_TITLE_TH, 0, 0, 80, 96, 205, 146, 80, 96);
    /* his neighbour's hand stays in front of the axe */
    art_sprite(nf90_title2, 512, 512, 271, 180, 14, 37, 271, 180, 14, 37);
}

static void title_screen(void) {
    int i;
    static const char *n[3] = {"CASUAL", "NORMAL", "HARDCORE"},
                      *d[3] = {"UNLIMITED LIVES", "5 LIVES. EXTRAS ARE HIDDEN.", "ONE LIFE. NO CONTINUES."};
    title_painting();
    ctext(240, 8, "RETURN TO THE", 3, 0xffffe6f0);
    ctext(240, 33, "CRYSTAL PALACE", 4, 0xffffe6f0);
    ctext(240, 66, "UNITE THE BOYOS", 2, C_CYAN);
    glass(70, 238, 340, 34, 0xc0100810);
    for (i = 0; i < 3; i++) {
        int x = 140 + i * 100;
        if (i == diff93) rect(x - 38, 240, 76, 13, 0xff6a4258);
        ctext(x, 243, n[i], 1, i == diff93 ? C_GOLD : C_DIM);
    }
    stext(78, 243, "<", 1, C_GOLD);
    stext(398, 243, ">", 1, C_GOLD);
    ctext(240, 256, d[diff93], 1, 0xffffffff);
    if (!((frames / 20) & 1)) ctext(240, 264, "PRESS START", 1, C_GOLD);
}

static void hud(void) {
    char b[48];
    rect(0, 0, SW, 26, 0xff2a1a22);
    rect(0, 26, SW, 1, 0xff726470);
    rect(0, 27, SW, 1, 0xff140c10);
    stext(6, 4, "HP", 1, C_GREEN);
    rect(22, 2, 112, 11, 0xff140c10);
    rect(24, 4, 108 * CLAMP(hp / maxhp, 0, 1), 7, hp < maxhp * 0.3f ? C_RED : C_GREEN);
    rect(24, 4, 108 * CLAMP(hp / maxhp, 0, 1), 2, hp < maxhp * 0.3f ? 0xff9696ffu : 0xffb4ffc8u);
    snprintf(b, sizeof(b), "%d/%d", (int)hp, (int)maxhp);
    stext(24, 16, b, 1, 0xffffffff);
    stext(144, 4, "XP", 1, C_CYAN);
    rect(160, 2, 100, 11, 0xff140c10);
    rect(162, 4, 96 * CLAMP(xp / need, 0, 1), 7, C_CYAN);
    rect(268, 2, 48, 21, 0xff140c10);
    rect(270, 4, 44, 17, 0xff6a4258);
    snprintf(b, sizeof(b), "LV %d", level);
    ctext(292, 9, b, 1, C_GOLD);
    snprintf(b, sizeof(b), "KILLS %d", kills);
    stext(326, 4, b, 1, 0xffffffff);
    snprintf(b, sizeof(b), "%02d:%02d", seconds / 60, seconds % 60);
    stext(444, 4, b, 1, C_GOLD);
}
