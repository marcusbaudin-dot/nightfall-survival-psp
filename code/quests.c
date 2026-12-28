// Boyo quests, pickup banners and the guide arrow.
// Part of main.c, which includes these files in order.

/* a monster left far behind comes back in from just off screen */
/* ---- v0.88: story quests, pickup banners, guide arrow ---- */
#define QUEST_SPOTS 8
static float spot_x[QUEST_SPOTS], spot_y[QUEST_SPOTS];
static int spot_done[QUEST_SPOTS], spot_charge[QUEST_SPOTS];
static const char *quest_story[BOYOS][3][3] = {
    {{"Boyo! Somebody finally pried you off the farm.", "The Keeper of the Seaweed sealed the palace. It takes",
      "all six of us to crack it. Naturally, I have a plan."},
     {"Phase one: my beacon. Phase two: a safe house with", "an iron fence, running cars, a full garden",
      "and a helicopter. We are on phase one."},
     {"The beacon needs just under two minutes to warm up.", "Stay close to the bunker and hold them off.",
      "Wander too far and it stalls."}},
    {{"Boyo! I'm not much of an idea guy, more of a", "build it guy. So I already built most of",
      "a battering ram for the palace doors."},
     {"Small problem: the monsters ran off with", "the parts for the ram rod and scattered",
      "them all over the place."},
     {"Bring me back 18 of them and I'm in.", "Follow the arrow. I labelled them. Mostly.", ""}},
    {{"Marc! Welcome to Crystal Palace Farms,", "where everyone is appreciated.",
      "Except whoever is draining our power."},
     {"It's the wards around the palace. Four pylons", "will cut them off, but they need charging by hand",
      "and mine are full. Farm boy, you're up."},
     {"Stand by each pylon until it's full.", "If you step away it keeps what you gave it.", ""}},
    {{"Boyo. You feel that fog? The simplest explanation", "is that Coconut Man is haunting us",
      "from beyond the grave."},
     {"He has manifested his consciousness as weather", "to seek vengeance. I've thought about this a lot.",
      "Possibly too much."},
     {"Light seven spirit lanterns to burn him off.", "Stand by each one till it catches.",
      "And Marc? Don't open any videos."}},
    {{"So. Cam says Coconut Man did the fog,", "and we're all just going to carry on",
      "like that's a normal thing to say?"},
     {"Fine. There's also an army camped between us", "and the palace. We are not sneaking past that.", ""},
     {"Take down 144 of them and I'll scout us a way in.", "Try not to wander off to look at birds.", ""}},
    {{"Sorry boyos, golf is life. But it's also", "the only thing that cracks the Keeper's",
      "crystal shield. One very well struck ball."},
     {"Mine are all over the course. Don't ask how.", "Cam says golfers never lie about their score.",
      "I shot a 72. Front nine only."},
     {"Find 22 balls and I'll take the shot.", "And no, there are no mulligans.", ""}}};
static const char *quest_thanks[BOYOS] = {
    "JORY: Beacon's lit! Now, about that helicopter.", "JESSE: That's one mean ram rod. Let's go!",
    "CHUCK: Wards are down. The Farms are saved!",     "CAM: Fog's gone. He'll be back. I'm coming.",
    "JEREMY: Path's clear. Obviously. Lead the way.",  "CODY: Shield's toast. Golf is life. Fore!"};

static void pickup_show(int art, int col, const char *title, const char *desc) {
    pick_art = art;
    pick_col = col;
    pick_title = title;
    pick_desc = desc;
    pick_t = 75;
}

static int quest_collects(void) {
    return challenge == 1 || challenge == 5;
}

static int quest_stations(void) {
    return challenge == 2 || challenge == 3;
}

/* frames beside a pylon or lantern until it's done */
static int quest_full(void) {
    return challenge == 2 ? 675 : 360;
}

/* open, reachable ground somewhere between lo and hi from (cx,cy), towards angle a */
static void quest_spot(float cx, float cy, float a, float spread, float lo, float hi, float *ox, float *oy) {
    int k;
    for (k = 0; k < 80; k++) {
        float b = a + (rf() - 0.5f) * (k < 40 ? spread : 2 * PI), r = lo + rf() * (hi - lo), x = cx + cosf(b) * r,
              y = cy + sinf(b) * r;
        if (x > 160 && y > 160 && x < WORLD - 160 && y < WORLD - 160 && boss_spot(x, y)) {
            *ox = x;
            *oy = y;
            return;
        }
    }
    *ox = cx;
    *oy = cy + 90;
}

static void quest_setup(void) {
    int k, n = quest_stations() ? challenge_targets[challenge] : quest_collects() ? 1 : 0;
    float turn = rf() * 2 * PI;
    memset(spot_done, 0, sizeof(spot_done));
    memset(spot_charge, 0, sizeof(spot_charge));
    quest_count = 0;
    quest_ticks = 0;
    for (k = 0; k < n; k++) {
        if (quest_collects())
            quest_spot(px, py, turn, 2 * PI, 350, 520, &spot_x[0], &spot_y[0]);
        else
            quest_spot(campx[challenge], campy[challenge], turn + k * 2 * PI / n, 0.7f, 300, 500, &spot_x[k],
                       &spot_y[k]);
    }
    quest_ready = 1;
}

static void quest_update(void) {
    int k;
    if (challenge < 0 || map_id != challenge + 1) return;
    if (!quest_ready) {
        if (nav_map != map_id) return;
        quest_setup();
    }
    if (challenge == 0) {
        float dx = px - campx[0], dy = py - campy[0];
        if (dx * dx + dy * dy < 320 * 320 && ++quest_ticks >= 30) {
            quest_ticks = 0;
            quest_count++;
        }
    } else if (challenge == 4) {
        quest_count += kills - quest_kills;
    } else if (quest_collects()) {
        float dx = px - spot_x[0], dy = py - spot_y[0];
        if (dx * dx + dy * dy < 24 * 24) {
            quest_count++;
            pickup_show(1, challenge == 1 ? 3 : 8, challenge == 1 ? "MACHINE PART" : "GOLF BALL",
                        challenge == 1 ? "ONE MORE PART FOR THE RAM ROD" : "BACK IN THE BAG");
            if (quest_count < challenge_targets[challenge])
                quest_spot(px, py, rf() * 2 * PI, 2 * PI, 380, 560, &spot_x[0], &spot_y[0]);
        } else
            loot_pull(&spot_x[0], &spot_y[0]);
    } else {
        int full = quest_full();
        for (k = 0; k < challenge_targets[challenge]; k++)
            if (!spot_done[k]) {
                float dx = px - spot_x[k], dy = py - spot_y[k];
                if (dx * dx + dy * dy < 48 * 48 && ++spot_charge[k] >= full) {
                    spot_done[k] = 1;
                    quest_count++;
                    pickup_show(1, challenge == 2 ? 5 : 7, challenge == 2 ? "PYLON CHARGED" : "LANTERN LIT",
                                challenge == 2 ? "THE WARDS ARE WEAKENING" : "THE FOG IS THINNING");
                }
            }
    }
    quest_kills = kills;
}

/* nearest thing the current quest wants you to walk to */
static int quest_target(float *x, float *y) {
    int k, best = -1;
    float bd = 1e30f;
    if (challenge < 0 || map_id != challenge + 1 || !quest_ready) return 0;
    if (challenge == 0) {
        *x = campx[0];
        *y = campy[0];
        {
            float dx = px - *x, dy = py - *y;
            return dx * dx + dy * dy > 260 * 260;
        }
    }
    if (challenge == 4) return 0;
    if (quest_collects()) {
        *x = spot_x[0];
        *y = spot_y[0];
        return 1;
    }
    for (k = 0; k < challenge_targets[challenge]; k++)
        if (!spot_done[k]) {
            float dx = px - spot_x[k], dy = py - spot_y[k], d = dx * dx + dy * dy;
            if (d < bd) {
                bd = d;
                best = k;
            }
        }
    if (best < 0) return 0;
    *x = spot_x[best];
    *y = spot_y[best];
    return 1;
}

static void quest_item(int col, float x, float y, float size) {
    art_sprite(nf90_new, 512, 128, 64 + col * 32, 0, 32, 32, x - size / 2, y - size * 0.8f, size, size);
}

/* drawn on the ground, under monsters */
static void quest_world(void) {
    int k;
    float x, y;
    if (challenge < 0 || map_id != challenge + 1 || !quest_ready) return;
    if (challenge == 0) {
        ring(campx[0] - camx, campy[0] - camy, 320, 3, 0xff46d6ffu, 48);
        return;
    }
    if (challenge == 4) return;
    if (quest_collects()) {
        x = spot_x[0] - camx;
        y = spot_y[0] - camy;
        if (x > -40 && x < SW + 40 && y > -40 && y < SH + 40) {
            halo(x, y, 16 + (frames / 6 & 1) * 3, 0x7000e0ffu);
            quest_item(challenge == 1 ? 3 : 8, x, y + sinf(frames * 0.15f) * 3, 32);
        }
        return;
    }
    for (k = 0; k < challenge_targets[challenge]; k++) {
        x = spot_x[k] - camx;
        y = spot_y[k] - camy;
        if (x < -60 || x > SW + 60 || y < -60 || y > SH + 60) continue;
        if (!spot_done[k])
            ring(x, y, 48, 2, 0xffffe664u, 20);
        else
            halo(x, y - 8, 22, 0x6000e0ffu);
        quest_item((challenge == 2 ? 4 : 6) + (spot_done[k] ? 1 : 0), x, y, 48);
        if (!spot_done[k] && spot_charge[k]) {
            int full = quest_full();
            rect(x - 21, y + 14, 42, 6, 0xff140c10);
            rect(x - 20, y + 15, 40 * spot_charge[k] / full, 4, C_CYAN);
        }
    }
}

/* arrow on the edge of the view pointing at (wx,wy) */
static void guide_arrow(float wx, float wy, const char *label, unsigned int c) {
    float dx = wx - px, dy = wy - py, d = sqrtf(dx * dx + dy * dy), ux, uy, x, y, r;
    if (d < 130) return;
    ux = dx / d;
    uy = dy / d;
    r = 74 + sinf(frames * 0.2f) * 4;
    x = px - camx + ux * r;
    y = py - camy + uy * r;
#define AX(f, s) (x + ux * (f) - uy * (s)), (y + uy * (f) + ux * (s))
    tri(AX(27, 0), AX(-12, 17), AX(-1, 0), 0xff140c10);
    tri(AX(27, 0), AX(-1, 0), AX(-12, -17), 0xff140c10);
    tri(AX(22, 0), AX(-8, 12), AX(1, 0), c);
    tri(AX(22, 0), AX(1, 0), AX(-8, -12), c);
    tri(AX(23, 0), AX(8, 6), AX(8, -6), 0xff2828ffu);
#undef AX
    ctext((int)(x - ux * 22), (int)(y - uy * 22) - 3, label, 1, c);
}

static void quest_arrow(void) {
    float x, y;
    if (challenge > 0 && quest_target(&x, &y)) guide_arrow(x, y, "GO", C_GOLD);
}

static void quest_hud(void) {
    char b[64];
    float x, y;
    int z;
    if (challenge >= 0) {
        const char *tip = "";
        z = challenge;
        stext(8, 42, challenge_titles[z], 1, 0xffffdc9d);
        snprintf(b, sizeof(b),
                 z == 0   ? "%d/%d SECONDS"
                 : z == 1 ? "%d/%d PARTS"
                 : z == 2 ? "%d/%d PYLONS"
                 : z == 3 ? "%d/%d LANTERNS"
                 : z == 4 ? "%d/%d MONSTERS"
                          : "%d/%d BALLS",
                 challenge_progress(), challenge_targets[z]);
        stext(8, 53, b, 1, 0xffa8f3ff);
        if (map_id != z + 1) {
            snprintf(b, sizeof(b), "RETURN TO %s", zone_names[z] + 4);
            tip = b;
        } else if (z == 0) {
            float dx = px - campx[0], dy = py - campy[0];
            tip = dx * dx + dy * dy < 320 * 320 ? "HOLD THE LINE" : "GET BACK INSIDE THE CIRCLE";
        } else
            tip = challenge_goals[z];
        stext(8, 64, tip, 1, 0xffffffff);
        (void)x;
        (void)y;
    }
}

static void pickup_hud(void) {
    if (pick_t > 0) {
        int y = boss_alive() ? 78 : 43;
        panel(172, y, 296, 38, C_GOLD);
        if (pick_art == 2)
            up_icon(pick_col, 180, y + 3, 32);
        else if (pick_art)
            quest_item(pick_col, 196, y + 32, 32);
        else
            icon(pick_col, 64, 180, y + 3, 32);
        stext(220, y + 8, pick_title, 1, C_GOLD);
        stext(220, y + 21, pick_desc, 1, 0xffffffff);
    }
    if (quest_done_t > 0 && challenge_done >= 0) {
        panel(60, 82, 360, 44, C_GREEN);
        ctext(240, 90, "BOYO RECRUITED!", 2, C_GOLD);
        ctext(240, 111, quest_thanks[challenge_done], 1, 0xffffffff);
    }
}

/* the talk inside a bunker */
static void quest_panel(int who) {
    int i;
    char b[48];
    panel(40, 192, 400, 80, C_GOLD);
    ctext(240, 199, campnames[who], 1, C_GOLD);
    if (recruited[who]) {
        ctext(240, 224, "BOYO RECRUITED - BASE IS SAFE", 1, 0xffffffff);
        ctext(240, 256, "SQUARE EXIT", 1, C_DIM);
        return;
    }
    if (challenge >= 0) {
        snprintf(b, sizeof(b), challenge == who ? "We're not done out there yet." : "Finish the job for %s first.",
                 names[challenge]);
        ctext(240, 224, b, 1, 0xffffffff);
        ctext(240, 256, "SQUARE EXIT", 1, C_DIM);
        return;
    }
    {
        int page = quest_page < 3 ? quest_page : 2;
        for (i = 0; i < 3; i++) ctext(240, 213 + i * 11, quest_story[who][page][i], 1, 0xffffffff);
    }
    if (quest_page < 2)
        ctext(240, 256, "X NEXT     SQUARE EXIT", 1, C_CYAN);
    else if (quest_page == 2)
        ctext(240, 256, "X ACCEPT QUEST     SQUARE EXIT", 1, C_CYAN);
    else
        ctext(240, 256, "QUEST ACCEPTED - PRESS SQUARE TO GO", 1, C_GREEN);
}

static void leash(Enemy *e) {
    int k;
    for (k = 0; k < 10; k++) {
        float a = rf() * 2 * PI, x = px + cosf(a) * 262, y = py + sinf(a) * 172;
        if (x > 24 && y > 24 && x < WORLD - 24 && y < WORLD - 24 && !blocked(x, y)) {
            e->x = x;
            e->y = y;
            return;
        }
    }
    e->on = 0;
}

static void au_sfx(int id);

/* ---- v0.92 update: bunkers you can walk around ---- */
typedef struct {
    short x0, y0, x1, y1;
} Box;

typedef struct {
    int top, nsolid, nspot, bx, by;
    Box solid[16];
    Box spot[6];
    const char *line[6];
} Room;

static const Room rooms92[7] = {
    {91,
     8,
     4,
     299,
     127,
     {{13, 72, 136, 195},
      {50, 191, 78, 214},
      {43, 29, 118, 91},
      {128, 58, 197, 95},
      {323, 35, 344, 94},
      {349, 29, 400, 95},
      {386, 38, 471, 188},
      {431, 159, 468, 217}},
     {{13, 72, 136, 195}, {386, 95, 471, 188}, {429, 159, 471, 217}, {195, 12, 286, 90}},
     {"You've planned everything except your cardio.", "Ah, the real emergency supplies.", "Is this decorative, Keen?",
      "Finally, some colour in this apocalypse."}},
    {101,
     9,
     4,
     241,
     127,
     {{10, 58, 205, 108},
      {13, 116, 165, 202},
      {90, 185, 116, 218},
      {10, 205, 55, 257},
      {271, 58, 389, 117},
      {392, 58, 425, 116},
      {429, 43, 471, 111},
      {409, 113, 471, 204},
      {392, 185, 471, 249}},
     {{13, 116, 165, 202}, {271, 49, 389, 117}, {161, 58, 192, 108}, {392, 182, 436, 231}},
     {"Do you actually know what all these tools do?", "I'm sure this won't explode.",
      "Finally, something to protect that face.", "Jesse, this is garbage. Actual garbage."}},
    {100,
     10,
     4,
     241,
     127,
     {{10, 29, 169, 111},
      {169, 72, 207, 111},
      {304, 81, 370, 106},
      {373, 29, 471, 113},
      {382, 110, 471, 202},
      {412, 191, 471, 249},
      {10, 121, 44, 205},
      {34, 139, 145, 208},
      {65, 173, 98, 223},
      {10, 205, 47, 240}},
     {{22, 29, 121, 111}, {382, 110, 471, 188}, {34, 127, 145, 208}, {126, 45, 169, 111}},
     {"Does this thing power the entire apocalypse?", "You know batteries aren't a food group, right?",
      "Still running Windows XP, Chuck?", "I definitely shouldn't be allowed near this."}},
    {100,
     13,
     3,
     253,
     127,
     {{33, 43, 172, 124},
      {79, 98, 113, 145},
      {10, 119, 53, 185},
      {10, 191, 39, 241},
      {37, 188, 59, 210},
      {47, 199, 106, 247},
      {175, 58, 205, 113},
      {330, 27, 388, 121},
      {388, 40, 432, 117},
      {425, 58, 471, 132},
      {385, 129, 471, 194},
      {367, 176, 429, 208},
      {438, 173, 471, 243}},
     {{57, 43, 121, 146}, {122, 69, 172, 124}, {330, 27, 388, 121}},
     {"Cam, we're supposed to be surviving, not browsing.", "How many notifications can one man get?",
      "I'm not asking. I don't want to know."}},
    {100,
     13,
     5,
     241,
     136,
     {{10, 58, 36, 171},
      {36, 64, 144, 163},
      {17, 140, 85, 199},
      {75, 182, 111, 214},
      {14, 214, 39, 250},
      {146, 72, 181, 124},
      {192, 81, 293, 123},
      {304, 87, 399, 127},
      {327, 98, 362, 143},
      {405, 29, 471, 130},
      {429, 133, 471, 202},
      {421, 159, 442, 192},
      {396, 191, 471, 243}},
     {{36, 64, 144, 163}, {131, 13, 172, 124}, {75, 176, 111, 214}, {405, 29, 471, 130}, {311, 17, 349, 127}},
     {"Subtle, Jeremy. Very subtle.", "Oh, so we're decorating now?", "I see we're being discreet today.",
      "You know we can see the little rainbow, right?", "Finally, something you're willing to admit publicly."}},
    {107,
     14,
     5,
     241,
     130,
     {{47, 29, 159, 111},
      {13, 72, 44, 140},
      {30, 136, 122, 175},
      {10, 147, 30, 185},
      {11, 186, 73, 244},
      {67, 179, 128, 207},
      {162, 58, 194, 108},
      {197, 82, 274, 110},
      {284, 72, 418, 119},
      {342, 98, 366, 129},
      {425, 66, 454, 121},
      {429, 87, 459, 145},
      {425, 136, 471, 163},
      {359, 176, 471, 257}},
     {{95, 51, 126, 111}, {47, 29, 86, 111}, {135, 10, 159, 111}, {334, 139, 459, 212}, {309, 13, 408, 119}},
     {"Cody, there's literally an apocalypse happening.", "Does that come with a handicap?",
      "You keep trophies in a bunker?", "You really couldn't go five minutes without golf?",
      "I think we're a little past worrying about the back nine."}},
    {100,
     11,
     2,
     -1,
     -1,
     {{10, 55, 171, 126},
      {11, 121, 152, 171},
      {57, 166, 141, 201},
      {16, 194, 76, 241},
      {10, 156, 34, 199},
      {181, 84, 320, 111},
      {324, 43, 413, 139},
      {340, 113, 402, 149},
      {406, 38, 471, 123},
      {433, 142, 471, 220},
      {385, 185, 471, 246}},
     {{10, 23, 171, 127}, {324, 43, 413, 149}},
     {"Subtle, Cam. Very subtle.", "At least you've got your priorities straight."}},
};
