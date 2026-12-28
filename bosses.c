// Boss attacks, the Crystal Overlord and starting a new run.
// Part of main.c, which includes these files in order.

static Lane lanes[LANES];
static int boss_a[EN], boss_b[EN];
static const char *sig_names[9] = {"ROOT SNARE",     "TIMBER!",   "COCONUT BOWLING", "CANNON BARRAGE", "SAW BLADES",
                                   "LIGHTNING GRID", "SOUL PULL", "ROCKSLIDE",       "FORE!"};
static int boss_act[EN], boss_t[EN], boss_cd[EN], boss_turn[EN];
static float boss_tx[EN], boss_ty[EN], boss_sx[EN], boss_sy[EN];
static Haz haz[HAZ];
static Bolt bolts[BOLTS];

/* Where each boss is aiming: Marc, or the scarecrow for the first LURE frames near each one. */
#define LURE 90
#define DECOY_RANGE 170
static float aim_x[EN], aim_y[EN], sc_x, sc_y;
static int boss_lure[EN], boss_fooled[EN], sc_t;
static int decoy_pull(Enemy *e, float step);

static void boss_aim(int i) {
    float dx = sc_x - enemies[i].x, dy = sc_y - enemies[i].y, d2 = dx * dx + dy * dy;
    boss_fooled[i] = sc_t > 0 && boss_lure[i] > 0 && d2 <= DECOY_RANGE * DECOY_RANGE;
    aim_x[i] = px;
    aim_y[i] = py;
    if (boss_fooled[i]) {
        boss_lure[i]--;
        aim_x[i] = sc_x;
        aim_y[i] = sc_y + (d2 < 16 ? 20 : 0); /* standing right on it: still needs a direction */
    }
}

/* what an enemy faces when drawn */
static float look_x(int i) {
    return ISBOSS(enemies[i].type) && boss_fooled[i] ? aim_x[i] : px;
}

static float look_y(int i) {
    return ISBOSS(enemies[i].type) && boss_fooled[i] ? aim_y[i] : py;
}

static void boss_clear(void) {
    fb_reset();
    memset(boss_act, 0, sizeof(boss_act));
    memset(haz, 0, sizeof(haz));
    memset(lanes, 0, sizeof(lanes));
    memset(bolts, 0, sizeof(bolts));
}

static int absorb93(int dmg) {
    if (shield_t > 0) {
        shield_hit = 8;
        return 0;
    }
    if (active_boyo == 0) dmg = (dmg * 85 + 50) / 100;
    if (evo93[1] && shield_cd == 0) {
        shield_cd = 15 * 30;
        return 0;
    }
    return dmg;
}

static void player_down(void) {
    int i;
    if (evo93[7] && kills - phx_mark >= 300) { /* rise again */
        phx_mark = kills;
        phx_t = 75;
        hp = maxhp;
        hurt = 3.0f;
        for (i = 0; i < EN; i++)
            if (enemies[i].on) {
                float dx = enemies[i].x - px, dy = enemies[i].y - py;
                if (dx * dx + dy * dy < 300 * 300) hit(i, ISBOSS(enemies[i].type) ? 60 : 9999);
            }
        return;
    }
    hp = 0;
    dead = 1;
    shield_t = 0;
    scene = 3;
    stat_n[ST_DEATHS]++;
    quit_t = 0;
    hurt = 0.65f;
    if (diff93 == NORMAL && lives93 > 0) lives93--;
}

static void boss_damage(void) {
    if (hurt > 0 || dash_frames > 0 || dead) return;
    {
        int k;
        float lv = 1;
        for (k = 0; k < EN; k++)
            if (enemies[k].on && ISBOSS(enemies[k].type)) {
                lv = boss_lv[k] + (enemies[k].type == FINAL ? 6 : 0);
                break;
            }
        hp -= god_mode ? 0 : absorb93(16 + CLAMP((lv - 1) * 0.8f, 0, 20));
    }
    hurt = 0.65f;
    if (hp <= 0) player_down();
}

static void add_hazk(float x, float y, float r, int t, int kind) {
    int k;
    for (k = 0; k < HAZ; k++)
        if (haz[k].t == 0) {
            haz[k] = (Haz){x, y, r, t, t, kind};
            return;
        }
}

static void add_haz(float x, float y, float r, int t) {
    add_hazk(x, y, r, t, 0);
}

static void add_lane(float x, float y, float ex, float ey, float w, int t, int kind) {
    int k;
    for (k = 0; k < LANES; k++)
        if (lanes[k].t == 0) {
            lanes[k] = (Lane){x, y, ex, ey, w, t, t, kind};
            return;
        }
}

static void add_bolt(float x, float y, float a, float v, int life, int kind) {
    int k;
    for (k = 0; k < BOLTS; k++)
        if (bolts[k].life <= 0) {
            bolts[k] = (Bolt){x, y, cosf(a) * v, sinf(a) * v, life, kind};
            return;
        }
}

static void boss_volley(int i, int n) {
    int k, j = 0;
    float x = enemies[i].x, y = enemies[i].y, a = atan2f(aim_y[i] - y, aim_x[i] - x);
    for (k = 0; k < BOLTS && j < n; k++)
        if (bolts[k].life <= 0) {
            float b = a + (j - (n - 1) * 0.5f) * 0.27f;
            bolts[k] = (Bolt){x, y, cosf(b) * 150, sinf(b) * 150, 75, 0};
            j++;
        }
}

static int boss_spot(float x, float y) {
    return !blocked(x - 10, y - 10) && !blocked(x + 10, y + 10) && !blocked(x + 10, y - 10) &&
           !blocked(x - 10, y + 10) && !in_doorway(x, y);
}

/* Signature move: one per boss, themed to where it lives. */
static void sig_start(int i) {
    Enemy *b = &enemies[i];
    int k, type = b->type;
    float mx = aim_x[i], my = aim_y[i], a = atan2f(my - b->y, mx - b->x);
    if (type == 4) {
        int gap = (int)(rnd() % 12);
        for (k = 0; k < 12; k++)
            if ((k - gap + 12) % 12 > 2) add_hazk(mx + cosf(k * PI / 6) * 74, my + sinf(k * PI / 6) * 74, 21, 36, 1);
        add_hazk(mx, my, 46, 54, 1);
    }
    if (type == 5)
        for (k = -1; k <= 1; k++)
            add_lane(b->x, b->y, b->x + cosf(a + k * 0.5f) * 240, b->y + sinf(a + k * 0.5f) * 240, 15, 32, 0);
    if (type == 7)
        for (k = 1; k <= 8; k++) add_hazk(b->x + cosf(a) * k * 34, b->y + sinf(a) * k * 34, 25, 20 + k * 5, 2);
    if (type == 9) {
        for (k = -1; k <= 1; k++) add_lane(mx + k * 84, my - 170, mx + k * 84, my + 170, 16, 30, 1);
        for (k = -1; k <= 1; k += 2) add_lane(mx - 260, my + k * 48, mx + 260, my + k * 48, 16, 48, 1);
    }
    if (type == 10) add_hazk(b->x, b->y, 84, 42, 0);
    if (type == 11) {
        add_hazk(mx, my, 24, 26, 3);
        for (k = 0; k < 9; k++)
            add_hazk(mx + cosf(k * 0.7f + rf()) * (40 + rf() * 75), my + sinf(k * 0.7f + rf()) * (30 + rf() * 60), 24,
                     28 + k * 3, 3);
    }
}

static void sig_tick(int i, int t) {
    Enemy *b = &enemies[i];
    int k, type = b->type;
    float a = atan2f(aim_y[i] - b->y, aim_x[i] - b->x);
    if (type == 6 && t == 16)
        for (k = -1; k <= 1; k++) add_bolt(b->x, b->y, a + k * 0.55f, 135, 120, 1);
    if (type == 8 && (t == 14))
        for (k = -1; k <= 1; k++) add_bolt(b->x, b->y, a + k * 0.6f, 190, 70, 2);
    if (type == 10 && t <= 36 && dash_frames == 0 && !boss_fooled[i]) {
        float dx = b->x - px, dy = b->y - py, d = sqrtf(dx * dx + dy * dy);
        if (d > 30) {
            float nx = px + dx / d * 1.6f, ny = py + dy / d * 1.6f;
            if (!blocked(nx - 7, py - 7) && !blocked(nx + 7, py + 7) && !blocked(nx + 7, py - 7) &&
                !blocked(nx - 7, py + 7))
                px = nx;
            if (!blocked(px - 7, ny - 7) && !blocked(px + 7, ny + 7) && !blocked(px + 7, ny - 7) &&
                !blocked(px - 7, ny + 7))
                py = ny;
        }
    }
    if (type == 12) {
        if (t == 4 || t == 22 || t == 40) {
            float dx = aim_x[i] - b->x, dy = aim_y[i] - b->y, d = sqrtf(dx * dx + dy * dy);
            if (d < 1) d = 1;
            boss_tx[i] = dx / d;
            boss_ty[i] = dy / d;
        }
        if (t == 20 || t == 38 || t == 56) add_bolt(b->x, b->y, atan2f(boss_ty[i], boss_tx[i]), 320, 30, 3);
    }
}

static int sig_length(int type) {
    static const int n[9] = {56, 34, 24, 60, 24, 50, 42, 52, 58};
    return n[type - 4];
}

static void boss_start(int i, int act) {
    Enemy *b = &enemies[i];
    float mx = aim_x[i], my = aim_y[i], dx = mx - b->x, dy = my - b->y, d = sqrtf(dx * dx + dy * dy);
    if (d < 1) d = 1;
    boss_act[i] = act;
    boss_t[i] = 0;
    boss_sx[i] = b->x;
    boss_sy[i] = b->y;
    if (act == BA_SIG) sig_start(i);
    if (act == BA_CHARGE) {
        boss_tx[i] = dx / d;
        boss_ty[i] = dy / d;
    }
    if (act == BA_BOMB) {
        float ax = facing == 1 ? -1 : facing == 2 ? 1 : 0, ay = facing == 3 ? -1 : facing == 0 ? 1 : 0;
        int lead = walking && !boss_fooled[i];
        add_haz(mx, my, 34, 30);
        add_haz(mx + (lead ? ax * 80 : -60), my + (lead ? ay * 80 : 30), 34, 39);
        add_haz(mx + rf() * 160 - 80, my + rf() * 120 - 60, 34, 48);
    }
    if (act == BA_LEAP) { /* only from beyond the scarecrow's range, so always at Marc */
        float x = px, y = py;
        int k;
        for (k = 0; k < 16 && !boss_spot(x, y); k++) {
            float a = k * PI / 4, r = k < 8 ? 28 : 52;
            x = px + cosf(a) * r;
            y = py + sinf(a) * r;
        }
        if (!boss_spot(x, y)) {
            boss_act[i] = BA_NONE;
            boss_cd[i] = 20;
            return;
        }
        boss_tx[i] = x;
        boss_ty[i] = y;
        add_haz(x, y, 48, 34);
    }
}

static float boss_lift(int i) {
    if (enemies[i].type == FINAL) return fb_lift();
    if (enemies[i].type < 4 || enemies[i].type > 12 || boss_act[i] != BA_LEAP) return 0;
    return sinf(boss_t[i] * PI / 34.0f) * 55;
}

static void boss_step(int i, float dt) {
    Enemy *b = &enemies[i];
    float dx = px - b->x, dy = py - b->y, d = sqrtf(dx * dx + dy * dy);
    int t;
    boss_aim(i);
    if (boss_act[i] == BA_NONE) {
        /* slower at low levels, full speed from level 10 */
        float lv = CLAMP((boss_lv[i] - 1) / 9.0f, 0, 1), near = 65 + 20 * lv, far = 100 + 30 * lv;
        if (!boss_fooled[i])
            nav_move(b, (fabsf(dx) + fabsf(dy) > 320 ? far : near) * dt * pad_slow(i));
        else
            decoy_pull(b, near * dt * pad_slow(i));
        if (boss_cd[i] > 0) {
            boss_cd[i]--;
            return;
        }
        if (d > 230 && !boss_fooled[i])
            boss_start(i, BA_LEAP);
        else {
            int n = boss_turn[i]++ % 3;
            boss_start(i, n == 0 ? boss_a[i] : n == 1 ? BA_SIG : boss_b[i]);
        }
        return;
    }
    t = ++boss_t[i];
    if (boss_act[i] == BA_SIG) {
        sig_tick(i, t);
        if (t < sig_length(b->type)) return;
    } else if (boss_act[i] == BA_CHARGE) {
        if (t > 24) {
            float nx = b->x + boss_tx[i] * 11, ny = b->y + boss_ty[i] * 11;
            if (!blocked(nx, ny) && !in_doorway(nx, ny)) {
                b->x = nx;
                b->y = ny;
            } else
                t = 42;
            if ((px - b->x) * (px - b->x) + (py - b->y) * (py - b->y) < 30 * 30) boss_damage();
        }
        if (t < 42) return;
    } else if (boss_act[i] == BA_SLAM) {
        if (t > 22) {
            float r = (t - 22) * 8.0f;
            if (fabsf(d - r) < 10) boss_damage();
        }
        if (t < 41) return;
    } else if (boss_act[i] == BA_BOMB) {
        if (t < 30) return;
    } else if (boss_act[i] == BA_VOLLEY) {
        if (t == 18) boss_volley(i, 5);
        if (t == 30 && boss_lv[i] >= 6) boss_volley(i, 4);
        if (t < 36) return;
    } else if (boss_act[i] == BA_LEAP) {
        float k = CLAMP(t / 34.0f, 0, 1);
        b->x = boss_sx[i] + (boss_tx[i] - boss_sx[i]) * k;
        b->y = boss_sy[i] + (boss_ty[i] - boss_sy[i]) * k;
        if (t < 34) return;
    }
    boss_act[i] = BA_NONE;
    boss_cd[i] = (int)CLAMP(95 - boss_lv[i] * 2, 50, 95);
}

static void hazards_update(float dt) {
    int k;
    if (!boss_alive()) {
        boss_clear();
        return;
    }
    for (k = 0; k < LANES; k++) {
        Lane *l = &lanes[k];
        if (l->t > 0 && --l->t == 0) {
            float vx = l->ex - l->x, vy = l->ey - l->y, len = vx * vx + vy * vy, wx = px - l->x, wy = py - l->y;
            float u = len > 0 ? CLAMP((wx * vx + wy * vy) / len, 0, 1) : 0, dx = wx - vx * u, dy = wy - vy * u;
            if (dx * dx + dy * dy < (l->w + 4) * (l->w + 4)) boss_damage();
            l->t = -8;
        } else if (l->t < 0)
            l->t++;
    }
    for (k = 0; k < HAZ; k++)
        if (haz[k].t > 0 && --haz[k].t == 0) {
            float dx = px - haz[k].x, dy = py - haz[k].y;
            if (dx * dx + dy * dy < haz[k].r * haz[k].r) boss_damage();
            haz[k].t = -6;
        } else if (haz[k].t < 0)
            haz[k].t++;
    for (k = 0; k < BOLTS; k++)
        if (bolts[k].life > 0) {
            Bolt *q = &bolts[k];
            float r = q->kind == 4 ? 15 : q->kind == 1 ? 15 : q->kind == 2 ? 14 : 12;
            /* coconuts bounce off walls, saws and golf balls fly over them */
            if (q->kind == 1) {
                if (blocked(q->x + q->vx * dt, q->y)) q->vx = -q->vx;
                if (blocked(q->x, q->y + q->vy * dt)) q->vy = -q->vy;
            }
            q->x += q->vx * dt;
            q->y += q->vy * dt;
            q->life--;
            if (q->kind == 2 && q->life == 35) {
                q->vx = -q->vx;
                q->vy = -q->vy;
            }
            {
                float dx = px - q->x, dy = py - q->y;
                if (dx * dx + dy * dy < r * r && dash_frames == 0) {
                    boss_damage();
                    if (q->kind != 2) q->life = 0;
                }
            }
            if (q->kind == 0 && blocked(q->x, q->y)) q->life = 0;
        }
}

/* Ground warnings, drawn under the monsters. */
static void draw_warnings(void) {
    int k, i;
    for (k = 0; k < LANES; k++)
        if (lanes[k].t) {
            Lane *l = &lanes[k];
            float x = l->x - camx, y = l->y - camy, ex = l->ex - camx, ey = l->ey - camy;
            if (l->t > 0) {
                blend_on();
                stroke(x, y, ex, ey, l->w * 2, (frames / 3 & 1) ? 0x683040ffu : 0x403040ffu);
                blend_off();
                if (l->kind == 0) {
                    float g = 1.0f - (float)l->t / l->max;
                    stroke(x, y, x + (ex - x) * g, y + (ey - y) * g, 5, 0xff203c5cu);
                }
            } else if (l->kind == 0) {
                stroke(x, y, ex, ey, 22, 0xff1c3048u);
                stroke(x, y, ex, ey, 14, 0xff356090u);
                for (i = 1; i < 8; i++)
                    disk(x + (ex - x) * i / 8, y + (ey - y) * i / 8 + ((i & 1) ? 11 : -11), 8, 0xff2c7a3cu);
            } else {
                zap(x, y, ex, ey, 9, 0x90ffd060u, k * 7 + frames);
            }
        }
    for (k = 0; k < HAZ; k++)
        if (haz[k].t) {
            float x = haz[k].x - camx, y = haz[k].y - camy, r = haz[k].r;
            int kind = haz[k].kind;
            if (x < -90 || x > SW + 90 || y < -60 || y > SH + 90) continue;
            if (haz[k].t > 0) {
                float g = 1.0f - (float)haz[k].t / haz[k].max;
                halo(x, y, r, 0x402030ffu);
                halo(x, y, r * g, kind == 1 ? 0x80206030u : kind == 2 ? 0x701080ffu : 0x703040ffu);
                ring(x, y, r, 2, 0xff3040ffu, 16);
                if (kind == 4 && haz[k].t < 16) {
                    float h = haz[k].t * 12.0f;
                    art_sprite(nf90_fx, 512, 256, ((frames / 2 + k) & 7) * 64, 0, 64, 64, x - 24, y - h - 24, 48, 48);
                }
                if (kind == 3 && haz[k].t < 14) {
                    float h = haz[k].t * 11.0f;
                    disk(x, y - h, 11, 0xff4a4650u);
                    disk(x - 3, y - h - 3, 6, 0xff8a8690u);
                }
            } else if (kind == 1)
                for (i = 0; i < 5; i++) {
                    float a = i * 2 * PI / 5, bx = x + cosf(a) * r * 0.5f, by = y + sinf(a) * r * 0.4f;
                    stroke(bx, by + 4, bx + cosf(a) * 5, by - 18, 5, 0xff1c3c5au);
                    stroke(bx, by - 4, bx - 6, by - 13, 3, 0xff2c8a50u);
                }
            else if (kind == 4) {
                halo(x, y, r, 0xc0ff60d0u);
                art_sprite(nf90_fx, 512, 256, 128, 0, 64, 64, x - 24, y - 24, 48, 48);
            } else if (kind == 2) {
                halo(x, y, r, 0xe02090ffu);
                disk(x, y, r * 0.55f, 0xff60e0ffu);
            } else if (kind == 3) {
                disk(x, y, 13, 0xff4a4650u);
                disk(x - 4, y - 4, 7, 0xff8a8690u);
            } else
                halo(x, y, r, 0xd040b0ffu);
        }
    for (i = 0; i < EN; i++)
        if (enemies[i].on && enemies[i].type >= 4 && enemies[i].type <= 12 && boss_act[i]) {
            float x = enemies[i].x - camx, y = enemies[i].y - camy;
            int t = boss_t[i];
            if (boss_act[i] == BA_CHARGE && t <= 24) {
                blend_on();
                stroke(x, y, x + boss_tx[i] * 198, y + boss_ty[i] * 198, 36,
                       (frames / 3 & 1) ? 0x702030ffu : 0x402030ffu);
                blend_off();
            }
            if (boss_act[i] == BA_SLAM) {
                if (t <= 22) {
                    halo(x, y, 20 + t, 0x503090ffu);
                    ring(x, y, 44 - t, 3, 0xff30c0ffu, 20);
                } else {
                    ring(x, y, (t - 22) * 8.0f, 9, 0xa02080ffu, 24);
                    ring(x, y, (t - 22) * 8.0f, 3, 0xff80f0ffu, 24);
                }
            }
            if (boss_act[i] == BA_VOLLEY && t < 18) ring(x, y - 16, 30 - t, 3, 0xffff60e0u, 16);
            if (boss_act[i] == BA_SIG) {
                int ty = enemies[i].type;
                if ((ty == 6 || ty == 8) && t < 16) ring(x, y - 10, 34 - t, 3, ty == 6 ? 0xff3c8cc8u : 0xffd0d8e0u, 16);
                if (ty == 10 && t <= 36) {
                    float mx = look_x(i) - camx, my = look_y(i) - camy;
                    blend_on();
                    stroke(x, y - 10, mx, my, 7 + (frames & 3), 0x90e060a0u);
                    blend_off();
                    ring(x, y, 110 - (frames * 4 % 70), 2, 0xffe080c0u, 16);
                }
                if (ty == 12 && ((t >= 4 && t < 20) || (t >= 22 && t < 38) || (t >= 40 && t < 56))) {
                    blend_on();
                    stroke(x, y, x + boss_tx[i] * 300, y + boss_ty[i] * 300, 14,
                           (frames / 3 & 1) ? 0x80ffffffu : 0x503040ffu);
                    blend_off();
                }
            }
        }
}

static void draw_bolts(void) {
    int k, i;
    for (k = 0; k < BOLTS; k++)
        if (bolts[k].life > 0) {
            float x = bolts[k].x - camx, y = bolts[k].y - camy, spin = frames * 0.4f;
            int kind = bolts[k].kind;
            if (x < -12 || x > SW + 12 || y < 28 || y > SH + 12) continue;
            if (kind == 4) {
                art_sprite(nf90_fx, 512, 256, ((frames / 2 + k) & 7) * 64, 0, 64, 64, x - 20, y - 20, 40, 40);
            } else if (kind == 1) {
                disk(x, y, 11, 0xff14283cu);
                disk(x, y, 9, 0xff2c5a8cu);
                for (i = 0; i < 3; i++)
                    disk(x + cosf(spin + i * 0.9f) * 4, y + sinf(spin + i * 0.9f) * 4, 2, 0xff101820u);
            } else if (kind == 2) {
                for (i = 0; i < 6; i++) {
                    float a = spin + i * PI / 3;
                    stroke(x, y, x + cosf(a) * 13, y + sinf(a) * 13, 5, 0xffd8e0e8u);
                }
                disk(x, y, 7, 0xff808890u);
                disk(x, y, 2, 0xff202428u);
            } else if (kind == 3) {
                halo(x, y, 10, 0x80ffffffu);
                disk(x, y, 5, 0xffffffffu);
                disk(x + 1, y + 1, 2, 0xffc8c8c8u);
            } else {
                halo(x, y, 9, 0x80ff40e0u);
                disk(x, y, 4, 0xffffe0ffu);
            }
        }
}

static void dash_collect(void) {
    int k;
    float vx = px - dash_ox, vy = py - dash_oy, len = vx * vx + vy * vy;
    for (k = 0; k < GEMS; k++)
        if (gems[k].on) {
            float wx = gems[k].x - dash_ox, wy = gems[k].y - dash_oy;
            float u = len > 0 ? CLAMP((wx * vx + wy * vy) / len, 0, 1) : 0, dx = wx - vx * u, dy = wy - vy * u;
            if (dx * dx + dy * dy < 26 * 26) {
                gems[k].on = 0;
                xp += gems[k].value;
                total_xp_collected += gems[k].value;
            }
        }
    if (!upgrade && xp >= need) {
        xp -= need;
        level++;
        hp = maxhp;
        need *= 1.2f;
        options();
    }
}

/* ---- The Crystal Overlord ---- */
enum { F_NONE, F_SALUTE, F_SLAM, F_THRUST, F_RAIN, F_PRISM, F_SUMMON };

#define FB_FIRE 28
static const char *fb_names[7] = {
    "", "CHICKEN SALUTE", "DRUMSTICK DROP", "HIP THRUST", "CHICKEN RAIN", "PRISM BURST", "ROYAL GUARD"};
static int fb_act = 0, fb_t = 0, fb_cd = 60, fb_turn = 0, fb_intro = 0, fb_crater = 0;
static float fb_x, fb_y, fb_sx, fb_sy, fb_a, fb_cx, fb_cy;

static void fb_reset(void) {
    fb_act = F_NONE;
    fb_t = 0;
    fb_cd = 75;
    fb_turn = 0;
    fb_intro = 0;
    fb_crater = 0;
}

static float fb_lift(void) {
    return fb_act == F_SLAM ? sinf(fb_t * PI / 42.0f) * 80 : 0;
}

/* The slam mark is a giant chicken: the same circles are drawn and checked. 128 units = 200 pixels. */
static int in_chicken(float x, float y) {
    static const unsigned char c[12][3] = {{46, 84, 23}, {60, 74, 18}, {31, 93, 14}, {70, 63, 10},
                                           {76, 53, 9},  {80, 44, 9},  {83, 35, 9},  {88, 27, 14},
                                           {42, 105, 7}, {38, 116, 7}, {60, 100, 7}, {62, 113, 7}};
    float u = (x - fb_x) * 0.64f + 64, v = (y - fb_y) * 0.64f + 64;
    int k;
    for (k = 0; k < 12; k++) {
        float dx = u - c[k][0], dy = v - c[k][1], r = c[k][2] + 4;
        if (dx * dx + dy * dy < r * r) return 1;
    }
    return 0;
}

static void fb_start(int i, int act) {
    Enemy *b = &enemies[i];
    int k;
    float mx = aim_x[i], my = aim_y[i];
    fb_act = act;
    fb_t = 0;
    fb_sx = b->x;
    fb_sy = b->y;
    fb_a = atan2f(my - b->y, mx - b->x);
    if (act == F_SLAM) {
        int n;
        fb_x = mx;
        fb_y = my;
        for (n = 0; n < 16 && !boss_spot(fb_x, fb_y); n++) {
            fb_x = mx + cosf(n * PI / 4) * (n < 8 ? 30 : 56);
            fb_y = my + sinf(n * PI / 4) * (n < 8 ? 30 : 56);
        }
        if (!boss_spot(fb_x, fb_y)) {
            fb_x = b->x;
            fb_y = b->y;
        }
    }
    if (act == F_RAIN) {
        add_hazk(mx, my, 28, 28, 4);
        for (k = 0; k < 13; k++) add_hazk(mx + rf() * 330 - 165, my + rf() * 220 - 110, 28, 30 + k * 3, 4);
    }
    if (act == F_PRISM)
        for (k = 0; k < 8; k++)
            add_lane(b->x, b->y, b->x + cosf(fb_a + PI / 8 + k * PI / 4) * 340,
                     b->y + sinf(fb_a + PI / 8 + k * PI / 4) * 340, 14, 38, 1);
}

static void fb_summon(int i) {
    int n, k = 0;
    for (n = 0; n < EN && k < 3; n++)
        if (!enemies[n].on) {
            float x = enemies[i].x + (k - 1) * 70, y = enemies[i].y + 40;
            if (blocked(x, y)) {
                x = enemies[i].x;
                y = enemies[i].y;
            }
            enemies[n] = (Enemy){x, y, (2.0f + seconds / 120.0f) * (k == 1 ? 2.4f : 1.0f), 1, 28 + (k == 1 ? 1 : 0)};
            k++;
        }
}

static void final_step(int i, float dt) {
    static const int first[4] = {F_SALUTE, F_SLAM, F_THRUST, F_RAIN};
    static const int second[6] = {F_SALUTE, F_THRUST, F_PRISM, F_SLAM, F_SUMMON, F_RAIN};
    Enemy *b = &enemies[i];
    int rage = b->hp < boss_max[i] * 0.5f, k, t;
    float dx = px - b->x, dy = py - b->y, d = sqrtf(dx * dx + dy * dy);
    if (fb_intro > 0) {
        fb_intro--;
        return;
    }
    if (fb_crater > 0) fb_crater--;
    boss_aim(i);
    if (fb_act == F_NONE) {
        if (!boss_fooled[i])
            nav_move(b, (rage ? 110.0f : 80.0f) * dt * pad_slow(i));
        else
            decoy_pull(b, (rage ? 110.0f : 80.0f) * dt * pad_slow(i));
        if (fb_cd > 0) {
            fb_cd--;
            return;
        }
        if (d > 260 && !boss_fooled[i])
            fb_start(i, F_SLAM);
        else {
            fb_start(i, rage ? second[fb_turn % 6] : first[fb_turn % 4]);
            fb_turn++;
        }
        return;
    }
    t = ++fb_t;
    if (fb_act == F_SALUTE) {
        if (t < 14) fb_a = atan2f(aim_y[i] - b->y, aim_x[i] - b->x);
        if (t == 24 || (rage && t == 44)) {
            float off = t == 44 ? PI / 10 : 0;
            for (k = 0; k < 6; k++) add_bolt(b->x, b->y, fb_a - PI / 2 + k * PI / 5 + off, 165, 100, 4);
        }
        if (t < (rage ? 52 : 34)) return;
    } else if (fb_act == F_SLAM) {
        float u = CLAMP(t / 42.0f, 0, 1);
        b->x = fb_sx + (fb_x - fb_sx) * u;
        b->y = fb_sy + (fb_y - fb_sy) * u;
        if (t < 42) return;
        fb_cx = fb_x;
        fb_cy = fb_y;
        fb_crater = 75;
        if (in_chicken(px, py)) boss_damage();
    } else if (fb_act == F_THRUST) {
        if (t < 14) fb_a = atan2f(aim_y[i] - b->y, aim_x[i] - b->x);
        if (t >= FB_FIRE && t < FB_FIRE + 6) {
            float a = atan2f(dy, dx) - fb_a;
            while (a > PI) a -= 2 * PI;
            while (a < -PI) a += 2 * PI;
            if (d < 260 && fabsf(a) < 0.45f) boss_damage();
        }
        if (t < FB_FIRE + 14) return;
    } else if (fb_act == F_RAIN) {
        if (t < 34) return;
    } else if (fb_act == F_PRISM) {
        if (t < 46) return;
    } else if (fb_act == F_SUMMON) {
        if (t == 20) fb_summon(i);
        if (t < 28) return;
    }
    fb_act = F_NONE;
    fb_cd = rage ? 28 : 50;
}

static void chicken_big(float x, float y, float size, int u) {
    if (x < -size || x > SW + size || y < -size || y > SH + size) return;
    art_sprite(nf90_fx, 512, 256, u, 64, 128, 128, x - size / 2, y - size / 2, size, size);
}

static void draw_final_ground(void) {
    int k;
    if (map_id != PALACE) return;
    if (fb_crater > 0) chicken_big(fb_cx - camx, fb_cy - camy, 200, 128);
    for (k = 0; k < EN; k++)
        if (enemies[k].on && enemies[k].type == FINAL) {
            float x = enemies[k].x - camx, y = enemies[k].y - camy;
            int t = fb_t, n;
            if (fb_act == F_SLAM) {
                chicken_big(fb_x - camx, fb_y - camy, 200, 0);
                ring(fb_x - camx, fb_y - camy, 110 - t * 2, 2, 0xff3040ffu, 20);
            }
            if (fb_act == F_SALUTE && t < 24)
                for (n = 0; n < 6; n++) {
                    float a = fb_a - PI / 2 + n * PI / 5;
                    blend_on();
                    stroke(x, y, x + cosf(a) * 180, y + sinf(a) * 180, 6, (frames / 3 & 1) ? 0x903040ffu : 0x503040ffu);
                    blend_off();
                }
            if (fb_act == F_THRUST && t < FB_FIRE) {
                blend_on();
                for (n = 0; n < 6; n++) {
                    float a = fb_a - 0.45f + n * 0.15f, c = a + 0.15f;
                    tri(x, y, x + cosf(a) * 260, y + sinf(a) * 260, x + cosf(c) * 260, y + sinf(c) * 260,
                        (frames / 3 & 1) ? 0x703040ffu : 0x403040ffu);
                }
                blend_off();
            }
            if (fb_act == F_PRISM && t < 38) ring(x, y, 60 - t, 3, 0xffffff80u, 20);
        }
}

static void draw_final_top(void) {
    int k, n;
    if (map_id != PALACE || fb_act != F_THRUST || fb_t < FB_FIRE) return;
    for (k = 0; k < EN; k++)
        if (enemies[k].on && enemies[k].type == FINAL) {
            float x = enemies[k].x - camx, y = enemies[k].y - camy, g = CLAMP((fb_t - FB_FIRE + 1) / 6.0f, 0, 1);
            blend_on();
            for (n = 0; n < 6; n++) {
                float a = fb_a - 0.45f + n * 0.15f, c = a + 0.15f;
                tri(x, y, x + cosf(a) * 260 * g, y + sinf(a) * 260 * g, x + cosf(c) * 260 * g, y + sinf(c) * 260 * g,
                    (n & 1) ? 0xb0ff70e0u : 0xb0ffb0f0u);
            }
            blend_off();
            for (n = 0; n < 9; n++) {
                float a = fb_a + ((n % 3) - 1) * 0.28f, r = (60 + (n / 3) * 70) * g;
                crystal(x + cosf(a) * r, y + sinf(a) * r, 0xffffffffu);
            }
            chicken_big(x + cosf(fb_a) * 190 * g, y + sinf(fb_a) * 190 * g, 60 + 80 * g, 256);
        }
}

static void boss_reset_slot(int i) {
    fb_reset();
    boss_a[i] = 1 + (int)(rnd() % 4);
    boss_b[i] = 1 + (boss_a[i] + (int)(rnd() % 3)) % 4;
    boss_act[i] = 0;
    boss_turn[i] = 0;
    boss_cd[i] = 45;
    boss_lure[i] = LURE;
    boss_fooled[i] = 0;
}

static void reset(void) {
    boss_clear();
    reset93();
    memset(orbs, 0, sizeof(orbs));
    memset(flash92, 0, sizeof(flash92));
    harv_cd = harv_t = tip_t = 0;
    challenge = -1;
    quest_ready = quest_count = quest_page = quest_done_t = pick_t = 0;
    challenge_done = -1;
    memset(zone_time, 0, sizeof(zone_time));
    final_spawned = final_dead = 0;
    spfx_t = toast_t = turret_flash = 0;
    memset(buddy_special_cooldown, 0, sizeof(buddy_special_cooldown));
    buddy_special_flash = 0;
    active_boyo = -1;
    buddy_x = buddy_y = 2048;
    buddy_out = 0;
    portal_cooldown = bunker_cooldown = 0;
    gate_cooldown = 0;
    fortress_boss_spawned = fortress_boss_defeated = 0;
    memset(regional_boss_spawned, 0, sizeof(regional_boss_spawned));
    memset(regional_boss_defeated, 0, sizeof(regional_boss_defeated));
    memset(explored, 0, sizeof(explored));
    map_visible = 0;
    bunker_ready = 0;
    next_boss_time = 180;
    boss_wave = 0;
    map_id = 0;
    indoor_boyo = 0;
    challenge = -1;
    challenge_complete_notice = 0;
    total_xp_collected = total_shots = 0;
    palace_open = 0;
    zone_now = -1;
    zone_notice = 0;
    memset(chests, 0, sizeof(chests));
    near_chest = open_chest = -1;
    relic_damage = relic_lightning = relic_turret = relic_aura = 0;
    dash_frames = dash_cooldown = 0;
    dash_x = dash_y = 0;
    boss_spawned[0] = boss_spawned[1] = boss_spawned[2] = 0;
    coconut_enabled = (rnd() % 100) < 40;
    wave_time = sky_time = sky_count = 0;
    memset(enemies, 0, sizeof(enemies));
    memset(effects, 0, sizeof(effects));
    memset(shots, 0, sizeof(shots));
    memset(gems, 0, sizeof(gems));
    memset(recruited, 0, sizeof(recruited));
    memset(camp_done, 0, sizeof(camp_done));
    px = 2048;
    py = 2124;
    camx = px - 240;
    camy = py - 145;
    hp = 100;
    maxhp = 100;
    xp = 0;
    need = 10;
    spawn = fire = hurt = 0;
    level = 1;
    kills = seconds = frames = 0;
    damage = rate = 1;
    speed = dead = upgrade = choice = 0;
    magnet = 35;
    aura = regen = companions = 0;
    weapon[0] = 1;
    weapon[1] = weapon[2] = weapon[3] = 0;
    nearpoi = nearcamp = -1;
    scene = 1;
    initworld();
}
