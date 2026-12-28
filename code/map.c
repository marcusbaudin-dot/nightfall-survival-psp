// Where things are in the world, what blocks you, and finding a path.
// Part of main.c, which includes these files in order.

static unsigned int hash(int x, int y) {
    unsigned int n = (unsigned int)x * 374761393u + (unsigned int)y * 668265263u + 0x12345u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return n ^ (n >> 16);
}

/* Mountains are 64x64 world cells. Safe central clearing, otherwise deterministic ridges. */
typedef struct {
    short cx, cy, wc, id, size;
} NF76Mark;

/* id 0-7: large sprites (cabin, shed, tower, shelter, cliff, cliff, pond, bridge); 8+: small */
static const NF76Mark nf76_marks[] = {
    {26, 32, 2, 0, 112}, {39, 35, 2, 1, 112}, {32, 26, 1, 2, 104}, {26, 35, 2, 3, 96},  {28, 29, 2, 6, 104},
    {26, 28, 1, 16, 76}, {35, 28, 1, 16, 68}, {36, 27, 1, 17, 56}, {31, 35, 1, 29, 56}, {25, 30, 1, 12, 88},
    {25, 37, 1, 12, 80}, {39, 30, 1, 8, 88},  {27, 32, 1, 9, 76},  {31, 37, 1, 10, 84}, {38, 28, 1, 11, 80},
    {27, 33, 1, 33, 60}, {37, 34, 1, 34, 56}, {30, 27, 1, 8, 76},  {34, 38, 2, 7, 104}, {41, 33, 1, 10, 80}};
#define NF76_MARKS ((int)(sizeof(nf76_marks) / sizeof(nf76_marks[0])))

static int nf76_mark_at(int cx, int cy) {
    int i;
    for (i = 0; i < NF76_MARKS; i++)
        if (cy == nf76_marks[i].cy && cx >= nf76_marks[i].cx && cx < nf76_marks[i].cx + nf76_marks[i].wc) return i;
    return -1;
}

typedef struct {
    short cx, cy, wc, id, size;
} NF77Mark;

static const NF77Mark nf77_marks[] = {/* rear wall and watchtowers */
                                      {26, 27, 2, 4, 128},
                                      {28, 27, 2, 4, 128},
                                      {34, 27, 2, 4, 128},
                                      {36, 27, 2, 4, 128},
                                      {28, 29, 1, 3, 104},
                                      {35, 29, 1, 3, 104},
                                      /* corner towers */
                                      {25, 26, 1, 3, 104},
                                      {40, 26, 1, 3, 104},
                                      {25, 37, 1, 3, 104},
                                      {40, 37, 1, 3, 104},
                                      /* broken outer wall, far south */
                                      {26, 37, 2, 4, 128},
                                      {37, 37, 2, 5, 128},
                                      /* supply yards, kept to the sides */
                                      {26, 31, 2, 8, 80},
                                      {26, 32, 1, 14, 48},
                                      {39, 32, 2, 9, 80},
                                      {39, 33, 1, 11, 64},
                                      {39, 29, 1, 12, 72},
                                      {26, 35, 2, 10, 76}};
#define NF77_MARKS ((int)(sizeof(nf77_marks) / sizeof(nf77_marks[0])))

static int nf77_mark_at(int cx, int cy) {
    int i;
    for (i = 0; i < NF77_MARKS; i++)
        if (cy == nf77_marks[i].cy && cx >= nf77_marks[i].cx && cx < nf77_marks[i].cx + nf77_marks[i].wc) return i;
    return -1;
}

static const NF77Mark nf78_marks[] = {/* transformer bank behind the bunker, pylons beside it */
                                      {26, 27, 2, 2, 120},
                                      {28, 27, 2, 2, 120},
                                      {34, 27, 2, 2, 120},
                                      {36, 27, 2, 2, 120},
                                      {28, 29, 1, 1, 112},
                                      {35, 29, 1, 1, 112},
                                      /* corner pylons and far southern cliffs */
                                      {25, 26, 1, 1, 112},
                                      {40, 26, 1, 1, 112},
                                      {25, 37, 1, 1, 112},
                                      {40, 37, 1, 1, 112},
                                      {27, 37, 2, 4, 128},
                                      {37, 37, 2, 5, 128},
                                      /* equipment yards, kept to the sides */
                                      {26, 31, 2, 0, 120},
                                      {26, 32, 1, 32, 52},
                                      {39, 32, 2, 3, 120},
                                      {39, 33, 1, 17, 60},
                                      {39, 29, 1, 16, 64},
                                      {26, 35, 2, 2, 120},
                                      {39, 35, 1, 27, 60}};
#define NF78_MARKS ((int)(sizeof(nf78_marks) / sizeof(nf78_marks[0])))

static int nf78_mark_at(int cx, int cy) {
    int i;
    for (i = 0; i < NF78_MARKS; i++)
        if (cy == nf78_marks[i].cy && cx >= nf78_marks[i].cx && cx < nf78_marks[i].cx + nf78_marks[i].wc) return i;
    return -1;
}

typedef struct {
    short cx, cy, wc, role, size;
} NF81Mark;

static const NF81Mark nf81_marks[] = {
    {26, 27, 2, 0, 120},  {28, 27, 2, 1, 120},  {34, 27, 2, 1, 120}, {36, 27, 2, 0, 120}, {28, 29, 1, 2, 112},
    {35, 29, 1, 2, 112},  {25, 26, 1, 2, 112},  {40, 26, 1, 2, 112}, {25, 37, 1, 2, 112}, {40, 37, 1, 2, 112},
    {27, 37, 2, 10, 128}, {37, 37, 2, 11, 128}, {26, 31, 2, 3, 120}, {26, 32, 1, 6, 52},  {39, 32, 2, 4, 120},
    {39, 33, 1, 7, 56},   {39, 29, 1, 8, 56},   {26, 35, 2, 5, 120}, {39, 35, 1, 9, 56}};
#define NF81_MARKS ((int)(sizeof(nf81_marks) / sizeof(nf81_marks[0])))
#define NF81_ZONE(m) ((m) == 2 || (m) == 4 || (m) == 5 || (m) == 6 || (m) == 7)

static int nf81_mark_at(int cx, int cy) {
    int i;
    for (i = 0; i < NF81_MARKS; i++)
        if (map_id != 7 && cy == nf81_marks[i].cy && cx >= nf81_marks[i].cx && cx < nf81_marks[i].cx + nf81_marks[i].wc)
            return i;
    return -1;
}

static int near_entrance(int cx, int cy);
static int final_spawned, final_dead;

static int rockcell(int cx, int cy) {
    unsigned int n;
    if (cx < 0 || cy < 0 || cx >= 64 || cy >= 64) return 1;
    if (near_entrance(cx, cy)) return 0;
    if (map_id == PALACE && cx >= 24 && cx <= 40 && cy >= 22 && cy <= 38) {
        if ((cx == 24 || cx == 40) && cy >= 29 && (cy < 31 || cy > 33)) return 1;
        return 0;
    }
    if (map_id == 0 && nf76_mark_at(cx, cy) >= 0) return 1;
    if (map_id == 1 && nf77_mark_at(cx, cy) >= 0) return 1;
    if (map_id == 3 && nf78_mark_at(cx, cy) >= 0) return 1;
    if (NF81_ZONE(map_id) && nf81_mark_at(cx, cy) >= 0) return 1;
    if (cx >= 28 && cx <= 40 && cy >= 28 && cy <= 40) return 0;
    /* Gate and camp corridors are always navigable. */
    if (cx >= 25 && cx <= 42 && cy >= 25 && cy <= 39) return 0;
    n = hash(cx / 2 + map_id * 113, cy / 2 + map_id * 59);
    if (map_id >= 1) {
        unsigned int a = hash(cx / 3 + map_id * 23, cy / 3 + map_id * 41);
        unsigned int b = hash(cx / 5 + map_id * 67, cy / 2 + map_id * 19);
        return (a % 17 == 0 || (b % 23 == 2 && (cx + cy) % 4 != 0) || n % 29 == 0);
    }
    return (n % 13 == 0 || (n % 19 == 1 && (cx + cy) % 3 != 0));
}

static float gate_x[BOYOS], gate_y[BOYOS];
static unsigned char nav_closed[128 * 128];
static int nav_map = -1;
static int solid_at(float x, float y);

/* Sealed pockets count as solid, so nothing spawns where you cannot get to it. */
static int near_entrance(int cx, int cy) {
    float wx = cx * 64 + 32, wy = cy * 64 + 32, ex, ey;
    int k, n = map_id == 0 ? BOYOS : map_id <= BOYOS ? 1 : 0;
    for (k = 0; k < n; k++) {
        ex = map_id == 0 ? gate_x[k] : campx[map_id - 1];
        ey = map_id == 0 ? gate_y[k] : campy[map_id - 1];
        if (fabsf(wx - ex) < 170 && wy > ey - 170 && wy < ey + 210) return 1;
    }
    return 0;
}

static int corner_cut(int cx, int cy, float x, float y) {
    float lx = x - cx * 64, ly = y - cy * 64;
    int sx = lx < 32 ? -1 : 1, sy = ly < 32 ? -1 : 1;
    float d = (lx < 32 ? lx : 64 - lx) + (ly < 32 ? ly : 64 - ly); /* distance in from the corner */
    if (d >= 40 || rockcell(cx + sx, cy) || rockcell(cx, cy + sy)) return 0;
    return rockcell(cx + sx, cy + sy) ? 1 : d < 14;
}

static int blocked(float x, float y) {
    if (solid_at(x, y)) return 1;
    return nav_map == map_id && nav_closed[((int)y / 32) * 128 + (int)x / 32];
}

static int solid_at(float x, float y) {
    int cx = (int)x / 64, cy = (int)y / 64;
    if (x < 16 || y < 16 || x > WORLD - 16 || y > WORLD - 16) return 1;
    if (map_id == 0 && x > 2048 - 84 && x < 2048 + 84 && y > 2048 - 100 && y < 2048 + 6 &&
        (fabsf(x - 2048) >= 18 || y < 2048 - 24))
        return 1; /* Crystal Palace */
    if (map_id == 0) {
        int k;
        for (k = 0; k < BOYOS; k++) {
            float dx = x - gate_x[k], dy = y - gate_y[k];
            if (fabsf(dx) < 54 && dy > -82 && dy < -8 && (fabsf(dx) >= 20 || dy < -30)) return 1;
        }
    } else {
        float dx = x - 2160, dy = y - 2048;
        if (fabsf(dx) < 54 && dy > -82 && dy < -8 && (fabsf(dx) >= 20 || dy < -30)) return 1;
        if (map_id == PALACE) {
            if (fabsf(x - 2048) < 180 && y > 1770 && y < 1920) return 1;
        } else {
            dx = x - campx[map_id - 1];
            dy = y - campy[map_id - 1];
            if (map_id >= 1) {
                if (fabsf(dx) < 70 && dy > -70 && dy < 8 && (fabsf(dx) >= 17 || dy < -16)) return 1;
            } else if (dx > -42 && dx < 42 && dy > -45 && dy < 32)
                return 1;
        }
    }
    return rockcell(cx, cy) && !corner_cut(cx, cy, x, y);
}

/* Low-cost 64x64 navigation field. Rebuilt every 15 frames for bosses.
   No teleporting: bosses follow open terrain cells around mountains. */
#define NAV_W 128
static short navdist[NAV_W * NAV_W];
static unsigned short navqueue[NAV_W * NAV_W];
static unsigned char nav_open[NAV_W * NAV_W];
static const int nav_ox[4] = {1, -1, 0, 0}, nav_oy[4] = {0, 0, 1, -1};

static void nav_flood(int sx, int sy) {
    int i, head = 0, tail = 0, k;
    for (i = 0; i < NAV_W * NAV_W; i++) navdist[i] = -1;
    i = sy * NAV_W + sx;
    navdist[i] = 0;
    navqueue[tail++] = (unsigned short)i;
    while (head < tail) {
        int at = navqueue[head++], x = at % NAV_W, y = at / NAV_W;
        for (k = 0; k < 4; k++) {
            int nx = x + nav_ox[k], ny = y + nav_oy[k], n = ny * NAV_W + nx;
            if (nx < 0 || ny < 0 || nx >= NAV_W || ny >= NAV_W || navdist[n] >= 0 || !nav_open[n]) continue;
            navdist[n] = navdist[at] + 1;
            navqueue[tail++] = (unsigned short)n;
        }
    }
}

static void update_navigation(void) {
    int cx = CLAMP((int)px / 32, 0, NAV_W - 1), cy = CLAMP((int)py / 32, 0, NAV_W - 1), k, i = cy * NAV_W + cx;
    if (!nav_open[i])
        for (k = 0; k < 4; k++) {
            int n = i + nav_ox[k] + nav_oy[k] * NAV_W;
            if (n >= 0 && n < NAV_W * NAV_W && nav_open[n]) {
                cx = n % NAV_W;
                cy = n / NAV_W;
                break;
            }
        }
    nav_flood(cx, cy);
}

/* Once per region: find open ground, close sealed pockets, rescue any pickups. */
static int in_doorway(float x, float y) {
    int k;
    float dx, dy;
    if (map_id == 0) {
        for (k = 0; k < BOYOS; k++) {
            dx = x - gate_x[k];
            dy = y - gate_y[k];
            if (fabsf(dx) < 20 && dy >= -30 && dy < -8) return 1;
        }
        return fabsf(x - 2048) < 18 && y >= 2024 && y < 2054;
    }
    if (fabsf(x - 2160) < 16 && y >= 2020 && y < 2037) return 1;
    if (map_id > BOYOS) return 0;
    dx = x - campx[map_id - 1];
    dy = y - campy[map_id - 1];
    return fabsf(dx) < 17 && dy >= -16 && dy < 8;
}

static void nav_build(void) {
    int i, x, y;
    nav_map = -1;
    for (y = 0; y < NAV_W; y++)
        for (x = 0; x < NAV_W; x++)
            nav_open[y * NAV_W + x] = !solid_at(x * 32 + 16, y * 32 + 16) && !in_doorway(x * 32 + 16, y * 32 + 16);
    nav_flood(2048 / 32, (map_id == 0 ? 2124 : 2048) / 32);
    for (i = 0; i < NAV_W * NAV_W; i++) {
        nav_closed[i] = nav_open[i] && navdist[i] < 0;
        if (nav_closed[i]) nav_open[i] = 0;
    }
    nav_map = map_id;
    for (i = 0; i < POIS; i++)
        if (!pois[i].used && blocked(pois[i].x, pois[i].y)) {
            int best = -1;
            float bd = 1e30f;
            for (y = 1; y < NAV_W - 1; y++)
                for (x = 1; x < NAV_W - 1; x++)
                    if (navdist[y * NAV_W + x] >= 0) {
                        float dx = x * 32 + 16 - pois[i].x, dy = y * 32 + 16 - pois[i].y, d = dx * dx + dy * dy;
                        if (d < bd) {
                            bd = d;
                            best = y * NAV_W + x;
                        }
                    }
            if (best >= 0) {
                pois[i].x = (best % NAV_W) * 32 + 16;
                pois[i].y = (best / NAV_W) * 32 + 16;
            }
        }
    update_navigation();
}

static int nav_clear(float x, float y, float tx, float ty) {
    float dx = tx - x, dy = ty - y;
    int n = (int)(sqrtf(dx * dx + dy * dy) / 12.0f) + 1, i;
    for (i = 1; i < n; i++)
        if (blocked(x + dx * i / n, y + dy * i / n)) return 0;
    return 1;
}

/* Head straight for Marc when nothing is in the way, otherwise follow the path around. */
static void nav_move(Enemy *e, float step) {
    float tx = px, ty = py, dx = px - e->x, dy = py - e->y, d;
    if (dx * dx + dy * dy > 260 * 260 || !nav_clear(e->x, e->y, px, py)) {
        int cx = CLAMP((int)e->x / 32, 0, NAV_W - 1), cy = CLAMP((int)e->y / 32, 0, NAV_W - 1), k, best = -1,
            bd = 32767;
        if (navdist[cy * NAV_W + cx] > 0) bd = navdist[cy * NAV_W + cx];
        for (k = 0; k < 4; k++) {
            int nx = cx + nav_ox[k], ny = cy + nav_oy[k], n = ny * NAV_W + nx;
            if (nx < 0 || ny < 0 || nx >= NAV_W || ny >= NAV_W) continue;
            if (navdist[n] >= 0 && navdist[n] < bd) {
                bd = navdist[n];
                best = k;
            }
        }
        if (best >= 0) {
            tx = (cx + nav_ox[best]) * 32 + 16;
            ty = (cy + nav_oy[best]) * 32 + 16;
        }
    }
    dx = tx - e->x;
    dy = ty - e->y;
    d = sqrtf(dx * dx + dy * dy);
    if (d < 0.01f) return;
    if (step > d) step = d;
    if (!blocked(e->x + dx / d * step, e->y)) e->x += dx / d * step;
    if (!blocked(e->x, e->y + dy / d * step)) e->y += dy / d * step;
}
