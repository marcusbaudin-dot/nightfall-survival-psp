// Drawing Marc, the Boyos and each region of the map.
// Part of main.c, which includes these files in order.

static int harv_t;

/* Part of a spin frame, with the frame's top left corner at x, y. */
static void spin_part(int f, int u, int v, int w, int h, float x, float y) {
    art_sprite(art_marc_spin, ART_MARC_SPIN_TW, ART_MARC_SPIN_TH, f * 50 + u, v, w, h, x + u, y + v, w, h);
}

static void hero(float x, float y) {
    if (harv_t > 0 && scene == 1) {
        /* where his body's middle and his feet are in each frame */
        static const int mid[4] = {27, 24, 24, 23}, feet[4] = {45, 46, 46, 46};
        int f = ((24 - harv_t) / 3) & 3;
        x -= mid[f];
        y += 18 - feet[f];
        if (f == 1) { /* leave out the spare axe on the left */
            spin_part(f, 9, 0, 41, 50, x, y);
            spin_part(f, 0, 0, 9, 18, x, y);
            spin_part(f, 0, 30, 9, 20, x, y);
        } else if (f == 2) { /* the same, with the empty fist from the last frame */
            spin_part(f, 10, 0, 40, 50, x, y);
            spin_part(f, 0, 0, 10, 17, x, y);
            spin_part(f, 0, 27, 10, 23, x, y);
            spin_part(f, 0, 24, 4, 3, x, y);
            spin_part(3, 8, 20, 5, 7, x - 3, y - 1);
        } else
            spin_part(f, 0, 0, 50, 50, x, y);
        return;
    }
    {
        static const int mid[4] = {15, 17, 14, 15};
        int row = facing == 1 ? 1 : facing == 2 ? 2 : facing == 3 ? 3 : 0, col = walking ? (frames / 5) & 3 : 0;
        x -= mid[row];
        y -= 30;
        art_sprite(art_marc_walk, ART_MARC_WALK_TW, ART_MARC_WALK_TH, col * 32, row * 48, 32, 48, x, y, 32, 48);
        if ((row == 1 || row == 2) && (col & 1)) {
            /* side on, the far leg is in shadow: the back one on one step, the front one on the next */
            int front = col == 3, u = row == 1 ? (front ? 6 : 18) : (front ? 15 : 1), v = front ? 40 : 38,
                w = front ? 11 : 13;
            spr_shade = 0xff808080;
            art_sprite(art_marc_walk, ART_MARC_WALK_TW, ART_MARC_WALK_TH, col * 32 + u, row * 48 + v, w, 48 - v, x + u,
                       y + v, w, 48 - v);
            spr_shade = 0;
        }
    }
}

/* a Boyo's sprite, w by h, with its top edge at y */
static void boyo_sized(float x, float y, int who, float w, float h) {
    if (who >= 2) {
        const unsigned int *a = who == 2 ? nf_chuck : who == 3 ? nf_cam : who == 4 ? nf_jeremy : nf_cody;
        static const int rows[4] = {0, 2, 3, 1}; /* down, right, up, left */
        int col = buddy_drawing && jory_move ? (frames / 5) % 3 : 0;
        art_sprite(a, 128, 256, col * 32, rows[jory_draw & 3] * 48, 32, 48, x - w / 2, y, w, h);
    } else {
        const unsigned int *a = who == 0 ? nf_jory : nf_jesse;
        int bob = (frames / 14) & 1, f = 0;
        f = jory_draw;
        if (jory_move && buddy_drawing) bob = (frames / 5) & 1;
        art_sprite(a, 64, 128, (f & 1) * 32, (f >> 1) * 48, 32, 48, x - w / 2, y - bob, w, h);
    }
}

static void boyo(float x, float y, int who) {
    if (who >= 0 && who < BOYOS) {
        boyo_sized(x, y - 23, who, 24, 36);
        return;
    }
    unsigned int shirt[6] = {0xffddd9bf, 0xff886044, 0xff597b64, 0xff753c93, 0xff668856, 0xffe1ba57};
    rect(x - 6, y + 5, 5, 6, 0xff40343a);
    rect(x + 1, y + 5, 5, 6, 0xff40343a);
    rect(x - 7, y - 6, 14, 12, shirt[who]);
    rect(x - 6, y - 14, 12, 9, 0xffc99b79);
    rect(x - 7, y - 16, 14, 4, who == 2 ? 0xffb6a47a : 0xff3b2927);
    if (who == 0) rect(x - 6, y - 11, 12, 3, 0xff161820);
    if (who == 1) {
        rect(x - 5, y - 11, 4, 2, 0xff181a25);
        rect(x + 1, y - 11, 4, 2, 0xff181a25);
    }
    if (who == 2) rect(x + 8, y - 11, 2, 16, 0xff91dbef);
    if (who == 5) disk(x + 10, y - 3, 3, 0xffffffff);
}

static void camp(float x, float y, int who) {
    rect(x - 29, y - 24, 58, 48, 0xff29263e);
    rect(x - 27, y - 22, 54, 44, 0xff45405a);
    rect(x - 23, y - 18, 46, 6, 0xff73654b);
    rect(x - 22, y + 14, 44, 5, 0xff71604b);
    crystal(x - 19, y + 8, accent_colors[who]);
    boyo(x + 6, y + 2, who);
    if (who == 0) {
        rect(x - 26, y - 22, 4, 44, 0xff8d8179);
        rect(x + 22, y - 22, 4, 44, 0xff8d8179);
    }
    if (who == 1) {
        rect(x - 24, y - 17, 11, 10, 0xff738898);
        rect(x - 20, y - 23, 3, 6, 0xffd0d6d8);
    }
    if (who == 2) {
        rect(x - 24, y - 20, 5, 28, 0xff6c849a);
        crystal(x - 21, y - 24, 0xff73f3ff);
    }
    if (who == 3) {
        disk(x - 22, y - 15, 8, 0xff7c5b9b);
    }
    if (who == 4) {
        rect(x - 24, y - 25, 5, 26, 0xff70503a);
        rect(x - 29, y - 29, 16, 9, 0xff4b8654);
    }
    if (who == 5) {
        rect(x - 24, y - 24, 2, 32, 0xffe7e7e7);
        rect(x - 22, y - 24, 13, 8, 0xff82b7dc);
    }
}

static void palace_gate(void) {
    float x = 2048 - camx, y = 2048 - camy;
    if (map_id != 0) return;
    if (x < -90 || x > SW + 90 || y < -90 || y > SH + 90) return;
    rect(x - 40, y - 36, 80, 68, 0xff342d47);
    rect(x - 34, y - 31, 68, 61, 0xff4f3d68);
    crystal(x - 29, y - 28, 0xffb36aff);
    crystal(x + 29, y - 28, 0xffb36aff);
    rect(x - 17, y - 24, 34, 53, palace_open ? 0xff62b5bb : 0xff2c243b);
    rect(x - 3, y - 25, 6, 55, palace_open ? 0xffb9faff : 0xffac5db7);
    if (!palace_open) rect(x - 18, y + 4, 36, 5, 0xffb74c7a);
}

static void drawpoi(float x, float y, int type) {
    float b = sinf(frames * 0.12f) * 2;
    halo(x, y + 8, 13, 0x60000000);
    halo(x, y - 6, 17, type == 0 ? 0x403c3cffu : type == 1 ? 0x4030b0ffu : 0x40ff50d0u);
    art_sprite(nf90_new, 512, 128, 64 + (type < 0 || type > 2 ? 0 : type) * 32, 0, 32, 32, x - 18, y - 28 + b, 36, 36);
}

static void terrain(void) {
    int tx, ty, x, y, cx, cy, z;
    unsigned int n;
    z = zone_at(px, py);
    rect(0, 26, SW, SH - 26, ground_colors[z]);
    for (ty = (int)camy / 16; ty < ((int)camy + SH) / 16 + 2; ty++)
        for (tx = (int)camx / 16; tx < ((int)camx + SW) / 16 + 2; tx++) {
            float wx = tx * 16 + 8, wy = ty * 16 + 8;
            x = tx * 16 - (int)camx;
            y = ty * 16 - (int)camy;
            cx = tx / 4;
            cy = ty / 4;
            z = zone_at(wx, wy);
            if (rockcell(cx, cy)) {
                rect(x, y, 16, 16, 0xff4b4856);
                rect(x + 1, y + 1, 14, 3, 0xff777080);
                if ((tx + ty) % 4 == 0) rect(x + 3, y + 6, 6, 3, 0xff383846);
            } else {
                n = hash(tx, ty);
                rect(x, y, 16, 16, ground_colors[z]);
                if ((n & 7u) == 0) rect(x + 2, y + 7, 5, 2, accent_colors[z]);
                if ((n & 15u) == 1) {
                    rect(x + 9, y + 4, 2, 6, accent_colors[z]);
                    rect(x + 7, y + 6, 6, 2, accent_colors[z]);
                }
                if ((n & 31u) == 2) rect(x + 4, y + 10, 5, 3, 0xff77717c);
                if ((n & 127u) == 12) crystal(x + 8, y + 10, z == 3 ? 0xffa75bea : z == 2 ? 0xff72e9ff : 0xffc55bea);
                if (z == 5 && (n & 31u) == 8) rect(x, y + 8, 16, 2, 0xffd4c68a);
                if (z == 1 && (n & 63u) == 5) {
                    rect(x + 2, y + 4, 12, 8, 0xff5c6772);
                    rect(x + 6, y + 1, 4, 3, 0xff9bb7c8);
                }
                if (z == 4 && (n & 63u) == 6) {
                    rect(x + 7, y + 3, 3, 11, 0xff614a34);
                    rect(x + 2, y, 13, 6, 0xff4c7654);
                }
            }
        }
}

static int near_camp(float wx, float wy) {
    return map_id >= 1 && map_id <= BOYOS && fabsf(wx - campx[map_id - 1]) < 144 && wy > campy[map_id - 1] - 30 &&
           wy < campy[map_id - 1] + 110;
}

static void nf76_prop(int id, float x, float bottom, float size) {
    int u, v, c;
    if (id < 8) {
        u = (id % 4) * 128;
        v = (id / 4) * 128;
        c = 128;
    } else {
        u = ((id - 8) % 8) * 64;
        v = 256 + ((id - 8) / 8) * 64;
        c = 64;
    }
    art_sprite(nf76_props, 512, 512, u, v, c, c, x - size / 2, bottom - size, size, size);
}

/* Big patches of a second ground texture with feathered edges. At most one per 14x14 tiles, 8 to 12
   tiles across, so there are never lone squares. 0 = plain ground, otherwise which variant (1 or 2). */
static int ground_over = -1, ground_a = 0; /* the tile waiting to be faded in, and how strongly */

static float nf76_noise(int tx, int ty, int salt);

static int ground_patch(int tx, int ty) {
    int cx = tx / 14, cy = ty / 14;
    unsigned int h = hash(cx + 301 + map_id * 17, cy + 77);
    float dx, dy, k;
    if (h % 100 >= 60) return 0;
    dx = (tx + 0.5f - (cx * 14 + 6 + (int)((h >> 8) % 3))) / (float)(4 + (h >> 12) % 3);
    dy = (ty + 0.5f - (cy * 14 + 6 + (int)((h >> 20) % 3))) / (float)(4 + (h >> 16) % 3);
    k = 1.0f - (dx * dx + dy * dy);
    if (k < -0.5f) return 0;
    k = (k + (nf76_noise(tx, ty, 53) - 0.5f) * 0.8f) * 1.6f; /* ragged, irregular edges */
    if (k <= 0) return 0;
    ground_a = k >= 1.0f ? 255 : (int)(40 + 215 * k);
    return 1 + (int)((h >> 24) & 1);
}

static void ground_overlay(const unsigned int *atlas, int tx, int ty) {
    if (ground_over < 0) return;
    spr_shade = (unsigned int)ground_a << 24 | 0x00ffffffu;
    art_sprite(atlas, 512, 64, ground_over * 64 + (tx & 1) * 32, (ty & 1) * 32, 32, 32, tx * 32 - camx,
               ty * 32 - camy, 32, 32);
    spr_shade = 0;
    ground_over = -1;
}

static float nf76_noise(int tx, int ty, int salt) {
    int gx = tx / 5, gy = ty / 5;
    float fx = (tx % 5) / 5.0f, fy = (ty % 5) / 5.0f;
    float a = (hash(gx + salt, gy) & 255) / 255.0f, b = (hash(gx + 1 + salt, gy) & 255) / 255.0f;
    float c = (hash(gx + salt, gy + 1) & 255) / 255.0f, d = (hash(gx + 1 + salt, gy + 1) & 255) / 255.0f;
    return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy;
}

static float nf76_trail(float x, float y) {
    float dx = x - 2048, dy = y < 2100 ? y - 2100 : y > 2320 ? y - 2320 : 0;
    return dx * dx + dy * dy;
}

static void nf76_forest_scene(void) {
    int tx, ty, cx, cy;
    /* Ground, trails and small walk-over decoration. */
    for (ty = (int)camy / 32; ty < ((int)camy + SH) / 32 + 2; ty++)
        for (tx = (int)camx / 32; tx < ((int)camx + SW) / 32 + 2; tx++) {
            float wx = tx * 32 + 16, wy = ty * 32 + 16, d = nf76_trail(wx, wy), n = nf76_noise(tx, ty, 0);
            unsigned int h = hash(tx, ty);
            int tile;
            if (rockcell(tx / 2, ty / 2))
                tile = 1;
            else if (fabsf(wx - 2048) < 96 && wy > 2064 && wy < 2160)
                tile = 7;
            else if (d < 24 * 24)
                tile = 3;
            else if (d < 44 * 44)
                tile = 4;
            else {
                /* the forest's own noise, with each patch faded in at its edge */
                float n91 = nf76_noise(tx, ty, 91), k = 0;
                tile = 0;
                if (n91 > 0.76f) {
                    ground_over = 5;
                    k = (n91 - 0.76f) * 2500;
                } else if (n < 0.32f) {
                    tile = 1;
                    ground_over = 2;
                    k = (0.32f - n) * 2500;
                } else if (n < 0.48f) {
                    ground_over = 1;
                    k = (0.48f - n) * 2500;
                }
                ground_a = CLAMP((int)k + 30, 30, 255);
            }
            art_sprite(nf76_ground, 512, 64, tile * 64 + (tx & 1) * 32, (ty & 1) * 32, 32, 32, tx * 32 - camx,
                       ty * 32 - camy, 32, 32);
            ground_overlay(nf76_ground, tx, ty);
            if (!rockcell(tx / 2, ty / 2) && d > 52 * 52 && h % 13 == 0) {
                static const int flat[6] = {22, 23, 24, 25, 26, 27};
                int id = flat[(h >> 8) % 6];
                nf76_prop(id, wx - camx, wy - camy + 10, id == 26 ? 22 : 20);
            }
        }
    /* Tall scenery, back to front. Only blocked cells, so what looks solid is solid. */
    for (cy = (int)camy / 64 - 1; cy < ((int)camy + SH) / 64 + 3; cy++)
        for (cx = (int)camx / 64 - 2; cx < ((int)camx + SW) / 64 + 3; cx++) {
            unsigned int r;
            float x = cx * 64 + 32 - camx, b = cy * 64 + 64 - camy;
            int m;
            if (!rockcell(cx, cy)) continue;
            m = nf76_mark_at(cx, cy);
            if (m >= 0) {
                const NF76Mark *k = &nf76_marks[m];
                if (cx == k->cx) nf76_prop(k->id, x + (k->wc - 1) * 32, b, k->size);
                continue;
            }
            r = hash(cx + 7, cy + 3);
            if (r % 43 == 0) {
                nf76_prop((r >> 8) % 4, x, b, 92);
                continue;
            }
            switch ((r >> 4) % 16) {
            case 8:
            case 9:
                nf76_prop(14, x, b, 72);
                break;
            case 10:
                nf76_prop(4 + ((r >> 12) & 1), x, b, 72);
                break;
            case 11:
                nf76_prop(15, x - 8, b - 14, 52);
                nf76_prop(20, x + 14, b, 40);
                break;
            case 12:
                nf76_prop(12, x, b, 80);
                break;
            case 13:
                nf76_prop(16 + ((r >> 12) & 1), x, b, 60);
                break;
            case 14:
                nf76_prop(6, x, b, 68);
                break;
            case 15:
                nf76_prop(13, x, b, 72);
                break;
            default:
                nf76_prop(8 + ((r >> 12) & 3), x - 13, b - 18, 62);
                nf76_prop(8 + ((r >> 16) & 3), x + 13, b, 72);
            }
        }
}

static void nf77_prop(int id, float x, float bottom, float size) {
    int u, v, c;
    if (id < 8) {
        u = (id % 4) * 128;
        v = (id / 4) * 128;
        c = 128;
    } else {
        u = ((id - 8) % 8) * 64;
        v = 256 + ((id - 8) / 8) * 64;
        c = 64;
    }
    art_sprite(nf77_props, 512, 512, u, v, c, c, x - size / 2, bottom - size, size, size);
}

/* ---- v0.90: a road from the zone entrance to the bunker ---- */
#define RD 256 /* 16px tiles */
static unsigned char road_mask[RD * RD];
static int road_map = -1;
static float road_bx, road_by;

static int road_blocked(int cx, int cy) {
    float x = cx * 64 + 32, y = cy * 64 + 32, bx = campx[map_id - 1], by = campy[map_id - 1];
    if (cx < 0 || cy < 0 || cx >= 64 || cy >= 64 || rockcell(cx, cy)) return 1;
    if (fabsf(x - bx) < 90 && y > by - 100 && y < by + 10) return 1; /* the bunker itself */
    return fabsf(x - 2160) < 64 && y > 2048 - 90 && y < 2048;        /* the way back */
}

static int road_clear(float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay, l = sqrtf(dx * dx + dy * dy), nx, ny;
    int i, n = (int)(l / 8) + 1, s;
    if (l < 1) return 1;
    nx = -dy / l * 20;
    ny = dx / l * 20;
    for (i = 0; i <= n; i++)
        for (s = -1; s <= 1; s++) {
            float x = ax + dx * i / n + nx * s, y = ay + dy * i / n + ny * s;
            if (road_blocked((int)x / 64, (int)y / 64)) return 0;
        }
    return 1;
}

static void road_dab(float x, float y, float r) {
    int tx, ty;
    for (ty = (int)(y - 24) / 16; ty <= (int)(y + 24) / 16; ty++)
        for (tx = (int)(x - 24) / 16; tx <= (int)(x + 24) / 16; tx++) {
            float ex = tx * 16 + 8 - x, ey = ty * 16 + 8 - y;
            if (tx >= 0 && ty >= 0 && tx < RD && ty < RD && ex * ex + ey * ey < r * r) road_mask[ty * RD + tx] = 1;
        }
}

static void road_stamp(float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay;
    int i, n = (int)(sqrtf(dx * dx + dy * dy) / 6) + 1;
    for (i = 0; i <= n; i++) road_dab(ax + dx * i / n, ay + dy * i / n, 23);
}

/* Only the half nearest the bunker, so you have to come across it. It starts as worn patches. */
#define ROAD_WORN 150
static short road_x[64 * 64 + 4], road_y[64 * 64 + 4]; /* the route: start, each bend, bunker door */

static void road_lay(int n) {
    float total = 0, at = 0, half, solid;
    int i, worn = 0;
    for (i = 1; i < n; i++) {
        float dx = road_x[i] - road_x[i - 1], dy = road_y[i] - road_y[i - 1];
        total += sqrtf(dx * dx + dy * dy);
    }
    half = total / 2;
    solid = half + ROAD_WORN;
    for (i = 1; i < n; i++) {
        float x = road_x[i - 1], y = road_y[i - 1], dx = road_x[i] - x, dy = road_y[i] - y,
              l = sqrtf(dx * dx + dy * dy);
        if (l < 1) continue;
        for (; worn < ROAD_WORN && half + worn <= at + l; worn += 30) {
            float f = (half + worn - at) / l, u = (float)worn / ROAD_WORN, side;
            unsigned int h = hash((int)road_bx + worn, (int)road_by + map_id);
            if (worn && h % 100 > 75 + 30 * u) continue;
            side = ((int)((h >> 8) % 33) - 16) * (1 - u);
            road_dab(x + dx * f - dy / l * side, y + dy * f + dx / l * side, 11 + 8 * u + (h >> 16) % 3);
        }
        if (at + l > solid) {
            float f = solid > at ? (solid - at) / l : 0;
            road_stamp(x + dx * f, y + dy * f, x + dx, y + dy);
        }
        at += l;
    }
}

static void road_build(void) {
    static short from[64 * 64], queue[64 * 64], path[64 * 64];
    static const int ox[4] = {1, -1, 0, 0}, oy[4] = {0, 0, 1, -1};
    float bx = campx[map_id - 1], by = campy[map_id - 1];
    int head = 0, tail = 0, i, k, n = 0, start = 32 * 64 + 32, goal = ((int)(by + 40) / 64) * 64 + (int)bx / 64;
    memset(road_mask, 0, sizeof(road_mask));
    road_map = map_id;
    road_bx = bx;
    road_by = by;
    for (i = 0; i < 64 * 64; i++) from[i] = -1;
    from[goal] = goal;
    queue[tail++] = goal;
    while (head < tail && from[start] < 0) {
        int at = queue[head++];
        for (k = 0; k < 4; k++) {
            int x = at % 64 + ox[k], y = at / 64 + oy[k], m = y * 64 + x;
            if (x < 0 || y < 0 || x >= 64 || y >= 64 || from[m] >= 0 || (m != start && road_blocked(x, y))) continue;
            from[m] = at;
            queue[tail++] = m;
        }
    }
    if (from[start] < 0) return;
    for (i = start; i != goal && n < 64 * 64 - 1; i = from[i]) path[n++] = i;
    path[n++] = goal;
    /* pull the cell path into long straight stretches */
    {
        float x = 2048, y = 2070;
        int at = 0, points = 0;
        road_x[points] = x;
        road_y[points++] = y;
        while (at < n - 1) {
            int j = n - 1;
            float tx, ty;
            for (; j > at + 1; j--)
                if (road_clear(x, y, (path[j] % 64) * 64 + 32, (path[j] / 64) * 64 + 32)) break;
            tx = (path[j] % 64) * 64 + 32;
            ty = (path[j] / 64) * 64 + 32;
            road_x[points] = tx;
            road_y[points++] = ty;
            x = tx;
            y = ty;
            at = j;
        }
        road_x[points] = bx;
        road_y[points++] = by + 30;
        road_x[points] = bx;
        road_y[points++] = by + 8;
        road_lay(points);
    }
}

static void road_draw(void) {
    static const unsigned int fill[6] = {0xff5a7a96, 0xff3a5278, 0xff648ca0, 0xff80707c, 0xff41698c, 0xff78b4ce},
                              edge[6] = {0xff304456, 0xff1e2c44, 0xff38505c, 0xff483c46, 0xff22384c, 0xff4a7484},
                              light[6] = {0xff789cb8, 0xff547296, 0xff88aec0, 0xffa294a0, 0xff608cb0, 0xff9cd4e8};
    int tx, ty, c = map_id - 1;
    if (map_id < 1 || map_id > BOYOS) return;
    if (road_map != map_id || road_bx != campx[c] || road_by != campy[c]) road_build();
    for (ty = (int)camy / 16; ty <= ((int)camy + SH) / 16; ty++)
        for (tx = (int)camx / 16; tx <= ((int)camx + SW) / 16; tx++) {
            float x = tx * 16 - camx, y = ty * 16 - camy;
            unsigned int h;
            if (tx < 1 || ty < 1 || tx >= RD - 1 || ty >= RD - 1 || !road_mask[ty * RD + tx]) continue;
            h = hash(tx * 7, ty * 13);
            rect(x, y, 16, 16, fill[c]);
            rect(x + (h & 11), y + ((h >> 4) & 11), 4, 3, light[c]);
            if (h & 256) rect(x + ((h >> 10) & 11), y + ((h >> 14) & 11), 3, 2, edge[c]);
            if (!road_mask[ty * RD + tx - 1]) rect(x, y, 3, 16, edge[c]);
            if (!road_mask[ty * RD + tx + 1]) rect(x + 13, y, 3, 16, edge[c]);
            if (!road_mask[(ty - 1) * RD + tx]) rect(x, y, 16, 3, edge[c]);
            if (!road_mask[(ty + 1) * RD + tx]) rect(x, y + 13, 16, 3, edge[c]);
        }
}

static void nf77_fortress_scene(void) {
    int tx, ty, cx, cy;
    for (ty = (int)camy / 32; ty < ((int)camy + SH) / 32 + 2; ty++)
        for (tx = (int)camx / 32; tx < ((int)camx + SW) / 32 + 2; tx++) {
            float wx = tx * 32 + 16, wy = ty * 32 + 16;
            unsigned int h = hash(tx, ty);
            int tile;
            /* concrete roads: bunker, gate and southern breach; striped edges */
            if (fabsf(wx - 2048) < 80 && fabsf(wy - 2064) < 48)
                tile = 3;
            else if ((fabsf(wx - 2048) < 32 && wy > 1900 && wy < 2500) ||
                     (wy > 2080 && wy < 2144 && wx > 2048 && wx < 2200))
                tile = 3;
            else if ((fabsf(wx - 2048) < 64 && wy > 1900 && wy < 2500) ||
                     (wy > 2048 && wy < 2176 && wx > 2048 && wx < 2200))
                tile = 4;
            else if (near_camp(wx, wy))
                tile = 5;
            else {
                int g = ground_patch(tx, ty);
                tile = 0;
                if (g) ground_over = g;
            }
            art_sprite(nf77_ground, 512, 64, tile * 64 + (tx & 1) * 32, (ty & 1) * 32, 32, 32, tx * 32 - camx,
                       ty * 32 - camy, 32, 32);
            ground_overlay(nf77_ground, tx, ty);
            if (!rockcell(tx / 2, ty / 2) && (tile < 3 || tile > 5) && h % 29 == 0) {
                static const int flat[5] = {28, 29, 30, 35, 36};
                nf77_prop(flat[(h >> 8) % 5], wx - camx, wy - camy + 8, 18);
            }
        }
    road_draw();
    for (cy = (int)camy / 64 - 1; cy < ((int)camy + SH) / 64 + 3; cy++)
        for (cx = (int)camx / 64 - 2; cx < ((int)camx + SW) / 64 + 3; cx++) {
            unsigned int r;
            float x = cx * 64 + 32 - camx, b = cy * 64 + 64 - camy;
            int m;
            if (!rockcell(cx, cy)) continue;
            m = nf77_mark_at(cx, cy);
            if (m >= 0) {
                const NF77Mark *k = &nf77_marks[m];
                if (cx == k->cx) nf77_prop(k->id, x + (k->wc - 1) * 32, b, k->size);
                continue;
            }
            r = hash(cx + 31, cy + 13);
            if (r % 37 == 0) {
                nf77_prop(3, x, b, 96);
                continue;
            }
            if (r % 41 == 1) {
                nf77_prop(6 + ((r >> 9) & 1), x, b, 88);
                continue;
            }
            switch ((r >> 4) % 12) {
            case 0:
            case 1:
                nf77_prop((r >> 12) & 1, x, b, 76);
                break;
            case 2:
            case 3:
                nf77_prop(2, x, b, 76);
                break;
            case 4:
                nf77_prop(20 + ((r >> 12) & 1), x, b, 64);
                break;
            case 5:
                nf77_prop(22, x - 14, b - 16, 52);
                nf77_prop(29, x + 12, b, 54);
                break;
            case 6:
                nf77_prop(24 + ((r >> 12) & 1), x, b, 76);
                break;
            case 7:
                nf77_prop(26, x - 12, b - 14, 56);
                nf77_prop(27, x + 14, b, 46);
                break;
            case 8:
                nf77_prop(34 + ((r >> 12) % 3), x, b, 62);
                break;
            default:
                nf77_prop(28 + ((r >> 12) & 1), x - 12, b - 18, 56);
                nf77_prop(30 + ((r >> 16) & 1), x + 10, b, 62);
            }
        }
}

static void nf77_walk(const unsigned int *a, int tw, int th, int u, int v, int split, float x, float y, float w,
                      float h, int phase) {
    float cut = h * split / 128.0f, lift = h * 0.07f, stride = w * 0.03f, l = 0, r = 0, s = 0, bob = 0;
    if (lift < 2) lift = 2;
    if (stride < 1) stride = 1;
    if (phase == 0) {
        l = lift;
        s = stride;
        bob = -1;
    } else if (phase == 2) {
        r = lift;
        s = -stride;
        bob = -1;
    }
    art_sprite(a, tw, th, u, v + split, 64, 128 - split, x + s, y + cut - l, w / 2, h - cut);
    art_sprite(a, tw, th, u + 64, v + split, 64, 128 - split, x + w / 2 - s, y + cut - r, w / 2, h - cut);
    art_sprite(a, tw, th, u, v, 128, split + 4, x, y + bob, w, h * (split + 4) / 128.0f);
}

static void nf78_prop(int id, float x, float bottom, float size) {
    int u, v, c;
    if (id < 8) {
        u = (id % 4) * 128;
        v = (id / 4) * 128;
        c = 128;
    } else {
        u = ((id - 8) % 8) * 64;
        v = 256 + ((id - 8) / 8) * 64;
        c = 64;
    }
    art_sprite(nf78_props, 512, 512, u, v, c, c, x - size / 2, bottom - size, size, size);
}

static void nf78_power_scene(void) {
    int tx, ty, cx, cy;
    for (ty = (int)camy / 32; ty < ((int)camy + SH) / 32 + 2; ty++)
        for (tx = (int)camx / 32; tx < ((int)camx + SW) / 32 + 2; tx++) {
            float wx = tx * 32 + 16, wy = ty * 32 + 16;
            unsigned int h = hash(tx, ty);
            int tile;
            if (fabsf(wx - 2048) < 80 && fabsf(wy - 2064) < 48)
                tile = 2;
            else if ((fabsf(wx - 2048) < 32 && wy > 1900 && wy < 2500) ||
                     (wy > 2080 && wy < 2144 && wx > 2048 && wx < 2200))
                tile = 3;
            else if ((fabsf(wx - 2048) < 64 && wy > 1900 && wy < 2500) ||
                     (wy > 2048 && wy < 2176 && wx > 2048 && wx < 2200))
                tile = 7;
            else if (near_camp(wx, wy))
                tile = 4;
            else {
                tile = 0;
                if (ground_patch(tx, ty)) ground_over = 1;
            }
            art_sprite(nf78_ground, 512, 64, tile * 64 + (tx & 1) * 32, (ty & 1) * 32, 32, 32, tx * 32 - camx,
                       ty * 32 - camy, 32, 32);
            ground_overlay(nf78_ground, tx, ty);
            if (!rockcell(tx / 2, ty / 2) && tile < 2 && h % 29 == 0)
                nf78_prop((h & 256) ? 37 : 38, wx - camx, wy - camy + 8, 16);
            /* stray sparks jumping across the yard */
            if (tile < 2 && h % 61 == 7 && ((frames / 4 + (h >> 8)) % 23) < 3)
                crystal(wx - camx, wy - camy, 0xffffe27a);
        }
    road_draw();
    for (cy = (int)camy / 64 - 1; cy < ((int)camy + SH) / 64 + 3; cy++)
        for (cx = (int)camx / 64 - 2; cx < ((int)camx + SW) / 64 + 3; cx++) {
            unsigned int r;
            float x = cx * 64 + 32 - camx, b = cy * 64 + 64 - camy;
            int m;
            if (!rockcell(cx, cy)) continue;
            m = nf78_mark_at(cx, cy);
            if (m >= 0) {
                const NF77Mark *k = &nf78_marks[m];
                if (cx == k->cx) nf78_prop(k->id, x + (k->wc - 1) * 32, b, k->size);
                continue;
            }
            r = hash(cx + 53, cy + 19);
            if (r % 37 == 0) {
                nf78_prop((r >> 9) % 4, x, b, 96);
                continue;
            }
            switch ((r >> 4) % 12) {
            case 0:
            case 1:
                nf78_prop(4 + ((r >> 12) & 1), x, b, 76);
                break;
            case 2:
                nf78_prop(7, x, b, 76);
                break;
            case 3:
                nf78_prop(8, x, b, 66);
                break;
            case 4:
                nf78_prop(9 + ((r >> 12) % 2), x, b, 66);
                break;
            case 5:
                nf78_prop(11 + ((r >> 12) & 1), x, b, 66);
                break;
            case 6:
            case 7:
                nf78_prop(13 + ((r >> 12) % 3), x, b, 66);
                break;
            case 8:
                nf78_prop(18, x - 13, b - 14, 52);
                nf78_prop(19, x + 13, b, 54);
                break;
            case 9:
                nf78_prop(20, x - 12, b - 16, 50);
                nf78_prop(21, x + 12, b, 48);
                break;
            case 10:
                nf78_prop(24 + ((r >> 12) % 3), x - 13, b - 16, 52);
                nf78_prop(32 + ((r >> 16) & 1), x + 13, b, 48);
                break;
            default:
                nf78_prop(28 + ((r >> 12) % 4), x - 10, b - 18, 54);
                nf78_prop(34 + ((r >> 16) & 1), x + 14, b, 40);
            }
        }
}

typedef struct {
    const unsigned int *ground, *props, *dirs, *bunker;
    short mark[10]; /* sprite used for each scenery role */
    short flat[3];  /* walk-over decoration */
    short flyers;   /* bit set: that enemy column hovers instead of walking */
} NF81Zone;

static const NF81Zone nf81_zones[5] = {
    {nf82_ground, nf82_props, nf82_dirs, nf82_bunker, {2, 0, 3, 1, 6, 7, 25, 31, 32, 33}, {21, 23, 24}, 0},
    {nf84_ground, nf84_props, nf84_dirs, nf84_bunker, {2, 1, 3, 0, 6, 7, 22, 23, 25, 13}, {33, 38, 39}, 1 | 4},
    {nf85_ground, nf85_props, nf85_dirs, nf85_bunker, {4, 0, 7, 1, 2, 3, 32, 33, 35, 31}, {24, 25, 39}, 0},
    {nf86_ground, nf86_props, nf86_dirs, nf86_bunker, {4, 1, 7, 0, 3, 2, 24, 26, 28, 30}, {11, 22, 23}, 0},
    {nf87_ground, nf87_props, nf87_dirs, nf87_bunker, {6, 7, 3, 2, 32, 33, 8, 9, 10, 11}, {37, 38, 39}, 0}};

static const NF81Zone *nf81_zone(void) {
    return &nf81_zones[map_id == 2 ? 0 : map_id - 3];
}

static void nf81_prop(int id, float x, float bottom, float size) {
    int u, v, c;
    if (id < 8) {
        u = (id % 4) * 128;
        v = (id / 4) * 128;
        c = 128;
    } else {
        u = ((id - 8) % 8) * 64;
        v = 256 + ((id - 8) / 8) * 64;
        c = 64;
    }
    art_sprite(nf81_zone()->props, 512, 512, u, v, c, c, x - size / 2, bottom - size, size, size);
}

static int nf81_solid(unsigned int r) {
    const NF81Zone *z = nf81_zone();
    int id = 8 + (int)(r % 32), k;
    for (k = 0; k < 3; k++)
        if (id == z->flat[k]) {
            id = 8;
            k = -1;
            break;
        }
    return id;
}

static void nf81_scene(void) {
    int tx, ty, cx, cy;
    const NF81Zone *z = nf81_zone();
    for (ty = (int)camy / 32; ty < ((int)camy + SH) / 32 + 2; ty++)
        for (tx = (int)camx / 32; tx < ((int)camx + SW) / 32 + 2; tx++) {
            float wx = tx * 32 + 16, wy = ty * 32 + 16;
            unsigned int h = hash(tx, ty);
            int tile;
            if (map_id == PALACE && fabsf(wx - 2048) < 480 && wy > 1500 && wy < 2400)
                tile = fabsf(wx - 2048) < 48 ? 4 : 3;
            else if (fabsf(wx - 2048) < 80 && fabsf(wy - 2064) < 48)
                tile = 5;
            else if ((fabsf(wx - 2048) < 32 && wy > 1900 && wy < 2500) ||
                     (wy > 2080 && wy < 2144 && wx > 2048 && wx < 2200))
                tile = 3;
            else if ((fabsf(wx - 2048) < 64 && wy > 1900 && wy < 2500) ||
                     (wy > 2048 && wy < 2176 && wx > 2048 && wx < 2200))
                tile = 4;
            else if (near_camp(wx, wy))
                tile = 5;
            else {
                int g = ground_patch(tx, ty);
                tile = 0;
                if (g) ground_over = map_id == PALACE && g == 2 ? 4 : 1;
            }
            art_sprite(z->ground, 512, 64, tile * 64 + (tx & 1) * 32, (ty & 1) * 32, 32, 32, tx * 32 - camx,
                       ty * 32 - camy, 32, 32);
            ground_overlay(z->ground, tx, ty);
            if (!rockcell(tx / 2, ty / 2) && tile < 3 && h % 23 == 0)
                nf81_prop(z->flat[(h >> 8) % 3], wx - camx, wy - camy + 8, 18);
        }
    road_draw();
    if (map_id == 6)
        for (cy = (int)camy / 48 - 1; cy < ((int)camy + SH) / 48 + 2; cy++)
            for (cx = (int)camx / 48 - 1; cx < ((int)camx + SW) / 48 + 2; cx++) {
                unsigned int r = hash(cx + 211, cy + 97);
                float wx = cx * 48 + 8 + (int)((r >> 8) % 28), wy = cy * 48 + 12 + (int)((r >> 16) % 24);
                if (r % 5 || rockcell((int)wx / 64, (int)wy / 64) || near_camp(wx, wy) ||
                    (fabsf(wx - 2048) < 70 && fabsf(wy - 2064) < 80))
                    continue;
                {
                    float sz = (r & 64) ? 30 : 38;
                    art_sprite(nf90_x, 512, 128, ((r >> 4) % 3) * 48, 0, 48, 48, wx - camx - sz / 2,
                               wy - camy - sz * 0.7f, sz, sz);
                }
            }
    for (cy = (int)camy / 64 - 1; cy < ((int)camy + SH) / 64 + 3; cy++)
        for (cx = (int)camx / 64 - 2; cx < ((int)camx + SW) / 64 + 3; cx++) {
            unsigned int r;
            float x = cx * 64 + 32 - camx, b = cy * 64 + 64 - camy;
            int m;
            if (!rockcell(cx, cy)) continue;
            m = nf81_mark_at(cx, cy);
            if (m >= 0) {
                const NF81Mark *k = &nf81_marks[m];
                if (cx == k->cx)
                    nf81_prop(k->role >= 10 ? k->role - 6 : z->mark[k->role], x + (k->wc - 1) * 32, b, k->size);
                continue;
            }
            r = hash(cx + 53, cy + 19);
            if (r % 37 == 0) {
                nf81_prop((r >> 9) % 4, x, b, 96);
                continue;
            }
            switch ((r >> 4) % 12) {
            case 0:
            case 1:
            case 2:
            case 3:
                nf81_prop(4 + ((r >> 12) & 1), x, b, 76);
                break;
            case 4:
            case 5:
            case 6:
            case 7:
                nf81_prop(nf81_solid(r >> 12), x, b, 68);
                break;
            default:
                nf81_prop(nf81_solid(r >> 12), x - 13, b - 16, 54);
                nf81_prop(nf81_solid(r >> 20), x + 13, b, 52);
            }
        }
}

static void terrain_art(void) {
    int tx, ty;
    if (map_id == 0) {
        nf76_forest_scene();
        return;
    }
    if (map_id == 1) {
        nf77_fortress_scene();
        return;
    }
    if (map_id == 3) {
        nf78_power_scene();
        return;
    }
    if (NF81_ZONE(map_id)) {
        nf81_scene();
        return;
    }
    for (ty = (int)camy / 32; ty < ((int)camy + SH) / 32 + 2; ty++)
        for (tx = (int)camx / 32; tx < ((int)camx + SW) / 32 + 2; tx++) {
            int cx = tx / 2, cy = ty / 2, z = zone_at(tx * 32 + 16, ty * 32 + 16);
            unsigned int n = hash(tx, ty);
            float x = tx * 32 - camx, y = ty * 32 - camy;
            if (rockcell(cx, cy)) {
                if ((tx & 1) == 0 && (ty & 1) == 0) {
                    /* Cover the underlying legacy 16px rock blocks with a ground tile. */
                    int ox = cx * 64 - (int)camx, oy = cy * 64 - (int)camy;
                    int xx, yy;
                    for (yy = 0; yy < 2; yy++)
                        for (xx = 0; xx < 2; xx++)
                            art_sprite(nightfall_ground, 128, 128, 0, 0, 32, 32, ox + xx * 32, oy + yy * 32, 32, 32);
                    art_sprite(nf_v074_decor, 256, 128, map_id == 1 ? 128 : 0, 0, 128, 128, ox - 4, oy - 14, 72, 78);
                }
            } else {
                int tile = z == 1 ? 1 : (n % 7 == 0 ? 1 : 0);
                if (map_id == 0)
                    art_sprite(nf_forest_ground, 128, 32, (n % 4) * 32, 0, 32, 32, x, y, 32, 32);
                else if (map_id == 1)
                    art_sprite(nf_fortress_ground, 128, 32, (n % 4) * 32, 0, 32, 32, x, y, 32, 32);
                else {
                    rect(x, y, 32, 32, region_floor[map_id]);
                    if ((n & 3) == 0) rect(x + 4, y + 7, 12, 3, region_trim[map_id]);
                    if ((n & 15) == 3) crystal(x + 21, y + 15, region_trim[map_id]);
                    if (map_id == 6 && (n & 7) == 2) rect(x, y + 15, 32, 3, 0xffd4c68a);
                }
            }
        }
}

static void nf_v074_structure(int index, float x, float y, float w, float h) {
    const unsigned int *a = index < 4 ? nf_v074_structures_0 : nf_v074_structures_1;
    int slot = index % 4;
    art_sprite(a, 512, 512, (slot % 2) * 256, (slot / 2) * 256, 256, 256, x - w / 2, y - h + 30, w, h);
}

static void nf_v074_environment(void) {
    int gx, gy;
    if (map_id != 0 && map_id != 1) return;
    /* Sparse decorations on already impassable rock cells, so collision is unchanged. */
    for (gy = (int)camy / 64 - 1; gy < ((int)camy + SH) / 64 + 2; gy++)
        for (gx = (int)camx / 64 - 1; gx < ((int)camx + SW) / 64 + 2; gx++) {
            float wx = gx * 64 + 32, wy = gy * 64 + 32;
            if (!rockcell(gx, gy) || hash(gx + 19, gy + 23) % 11 != 0) continue;
            if (wx < camx - 60 || wx > camx + SW + 60 || wy < camy - 60 || wy > camy + SH + 60) continue;
            art_sprite(nf_v074_decor, 256, 128, map_id ? 128 : 0, 0, 128, 128, wx - camx - 26, wy - camy - 38, 52, 52);
        }
    if (map_id == 0) {
        float x = 2048 - camx, y = 2048 - camy;
        if (x > -130 && x < SW + 130 && y > -130 && y < SH + 130) nf_v074_structure(0, x, y, 148, 128);
    }
}
