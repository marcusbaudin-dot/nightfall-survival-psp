// Harvest Spin, healing orbs, lives, evolutions and the newer weapons.
// Part of main.c, which includes these files in order.

static void special_tip(int who) {
    static char b[64];
    snprintf(b, sizeof(b), "%s - %d DMG", special_short[who], special_damage(who));
    tip_show(1, who == 0 ? 2 : who == 5 ? 8 : 1, buddy_special_names[who], b);
}

static void collect_gem(int k) {
    xp += gems[k].value;
    total_xp_collected += gems[k].value;
    gems[k].on = 0;
}

static void harvest_spin(void) {
    int i;
    static char b[64];
    if (harv_cd > 0) return;
    harv_cd = 20 * 30;
    harv_t = 24;
    stat_n[ST_SPINS]++;
    for (i = 0; i < EN; i++)
        if (enemies[i].on) {
            float dx = enemies[i].x - px, dy = enemies[i].y - py, r = ISBOSS(enemies[i].type) ? 140 : 110;
            if (dx * dx + dy * dy < r * r) hit(i, harvest_damage());
        }
    for (i = 0; i < GEMS; i++)
        if (gems[i].on) {
            float dx = gems[i].x - px, dy = gems[i].y - py;
            if (dx * dx + dy * dy < 260 * 260) collect_gem(i);
        }
    for (i = 0; i < ORBS; i++)
        if (orbs[i].on) {
            float dx = orbs[i].x - px, dy = orbs[i].y - py;
            if (dx * dx + dy * dy < 260 * 260 && hp < maxhp) {
                orbs[i].on = 0;
                stat_n[ST_ORBS]++;
                hp = CLAMP(hp + 8, 0, maxhp);
            }
        }
    if (!upgrade && xp >= need) {
        xp -= need;
        level++;
        hp = maxhp;
        need *= 1.2f;
        options();
    }
    snprintf(b, sizeof(b), "%d DMG AROUND MARC, PULLS IN LOOT", harvest_damage());
    (void)b;
    show_tut(6);
}

static void orbs_update(void) {
    int i;
    float dt = 1.0f / 30.0f, reach = magnet < 40 ? 40 : magnet;
    if (orb_map != map_id) {
        memset(orbs, 0, sizeof(orbs));
        orb_map = map_id;
    }
    if (harv_cd > 0) harv_cd--;
    if (harv_t > 0) harv_t--;
    if (tip_t > 0) tip_t--;
    for (i = 0; i < EN; i++)
        if (flash92[i]) flash92[i]--;
    for (i = 0; i < ORBS; i++)
        if (orbs[i].on) {
            float dx = px - orbs[i].x, dy = py - orbs[i].y, d = sqrtf(dx * dx + dy * dy);
            if (d > 900) {
                orbs[i].on = 0;
                continue;
            }
            if (hp >= maxhp || hp <= 0) continue; /* stays on the ground until needed */
            if (d < 14) {
                orbs[i].on = 0;
                stat_n[ST_ORBS]++;
                hp = CLAMP(hp + 8, 0, maxhp);
            } else if (d < reach) {
                orbs[i].x += dx / d * 260 * dt;
                orbs[i].y += dy / d * 260 * dt;
            }
        }
}

static void orbs_draw(void) {
    int i;
    if (orb_map != map_id) return;
    for (i = 0; i < ORBS; i++)
        if (orbs[i].on) {
            float x = orbs[i].x - camx, y = orbs[i].y - camy + sinf(frames * 0.15f + i) * 2;
            if (x < -10 || x > SW + 10 || y < 20 || y > SH + 10) continue;
            halo(x, y, 9, 0x6040ff60u);
            disk(x, y, 5, 0xff1e7a28);
            disk(x, y, 4, 0xff5ae66e);
            rect(x - 1, y - 3, 2, 6, 0xffffffff);
            rect(x - 3, y - 1, 6, 2, 0xffffffff);
        }
}

static void harvest_draw(void) {
    int i;
    if (harv_t <= 0) return;
    {
        float grow = (24 - harv_t) / 10.0f, r = 30 + 80 * (grow > 1 ? 1 : grow), x = px - camx, y = py - camy;
        ring(x, y, r, 3, 0xff46d6ffu, 32);
        for (i = 0; i < 8; i++) {
            float a = i * PI / 4 + (24 - harv_t) * 0.35f;
            icon(2, 64, x + cosf(a) * r - 12, y + sinf(a) * r - 12, 24);
        }
    }
}

static void tip_hud(void) {
    char b[32];
    if (harv_cd == 0)
        stext(352, 246, "R HARVEST SPIN", 1, C_GOLD);
    else {
        snprintf(b, sizeof(b), "SPIN %dS", (harv_cd + 29) / 30);
        stext(424, 246, b, 1, C_DIM);
    }
    if (tip_t > 0 && pick_t == 0) {
        panel(90, 166, 300, 38, C_CYAN);
        if (tip_art)
            quest_item(tip_icon, 114, 198, 32);
        else
            icon(tip_icon, 64, 98, 169, 32);
        stext(136, 174, tip_title, 1, C_GOLD);
        stext(136, 187, tip_text, 1, 0xffffffff);
    }
}

#define TRAIL 24
#define CHIX 4
#define COCOS 3

typedef struct {
    float x, y;
    int life;
} Trail93;

typedef struct {
    float x, y;
    int on, target, last, left, life;
} Chick93;

typedef struct {
    float x0, y0, x1, y1;
    int t;
} Coco93;

static Trail93 trail93[TRAIL];
static Chick93 chick[CHIX];
static Coco93 coco[COCOS];
static int sc_cd = 0, coco_cd = 0, chick_cd = 0, storm_n = 0;
static float storm_x[6], storm_y[6];
static int storm_t = 0;

static int can_rise(void) {
    return diff93 == CASUAL || (diff93 == NORMAL && lives93 > 0);
}

static void reset93(void) {
    memset(taken93, 0, sizeof(taken93));
    memset(talent93, 0, sizeof(talent93));
    memset(evo93, 0, sizeof(evo93));
    memset(trail93, 0, sizeof(trail93));
    memset(chick, 0, sizeof(chick));
    memset(coco, 0, sizeof(coco));
    memset(bm_t, 0, sizeof(bm_t));
    clear94();
    pile_mark = -150;
    pot_lv = pot_flash = pot_text = evo_menu = evo_show = pad_t = pad_cd = 0;
    inv_page = inv_card = stats_page = 0;
    memset(pot_cd, 0, sizeof(pot_cd));
    memset(stat_n, 0, sizeof(stat_n));
    run_begin();
    lives93 = 5;
    cp_map = 0;
    cp_x = 2048;
    cp_y = 2124;
    life_got = 0;
    life_note = 0;
    hd_map = 2 + rnd() % 5;
    hd_x = hd_y = -1;
    shield_cd = phx_mark = phx_t = big_t = sc_t = sc_cd = coco_cd = chick_cd = storm_t = storm_n = 0;
}

/* back to the last bunker or zone doorway, keeping everything you earned */
static void respawn93(void) {
    int m;
    m = map_id = cp_map;
    px = cp_x;
    py = cp_y;
    hp = maxhp;
    dead = 0;
    scene = 1;
    hurt = 2.5f;
    memset(enemies, 0, sizeof(enemies));
    memset(shots, 0, sizeof(shots));
    memset(effects, 0, sizeof(effects));
    memset(gems, 0, sizeof(gems));
    memset(chests, 0, sizeof(chests));
    near_chest = open_chest = -1;
    boss_clear();
    memset(trail93, 0, sizeof(trail93));
    memset(chick, 0, sizeof(chick));
    memset(coco, 0, sizeof(coco));
    sc_t = storm_t = harv_t = 0;
    pad_t = evo_menu = pot_flash = 0; /* pot timers carry on */
    if (!fortress_boss_defeated) fortress_boss_spawned = 0;
    for (m = 1; m <= BOYOS; m++)
        if (!regional_boss_defeated[m]) regional_boss_spawned[m] = 0;
    final_spawned = final_dead = 0;
    if (next_boss_time < seconds + 90) next_boss_time = seconds + 90;
    clear94();
    gate_cooldown = portal_cooldown = bunker_cooldown = 90;
    dash_frames = 0;
    zone_now = -1;
    zone_notice = 100;
    buddy_x = px - 26;
    buddy_y = py + 24;
}

/* put the hidden life somewhere you can actually walk to, far from the doorway */
static void hide_life(void) {
    static unsigned char seen[96 * 96];
    static short q[96 * 96];
    int h = 0, t = 0, n = 0, k, pick;
    static const int dx[4] = {1, -1, 0, 0}, dy[4] = {0, 0, 1, -1};
    memset(seen, 0, sizeof(seen));
    q[t++] = 48 * 96 + 48;
    seen[48 * 96 + 48] = 1;
    while (h < t) {
        int c = q[h++], cx = c % 96, cy = c / 96;
        for (k = 0; k < 4; k++) {
            int x = cx + dx[k], y = cy + dy[k];
            if (x < 1 || y < 1 || x > 94 || y > 94 || seen[y * 96 + x]) continue;
            if (blocked(2048 + (x - 48) * 24, 2048 + (y - 48) * 24)) continue;
            seen[y * 96 + x] = 1;
            q[t++] = y * 96 + x;
        }
    }
    for (k = 0; k < t; k++) {
        int x = q[k] % 96 - 48, y = q[k] / 96 - 48;
        if (x * x + y * y > 26 * 26) n++;
    }
    pick = n ? rnd() % n : 0;
    for (k = 0; k < t; k++) {
        int x = q[k] % 96 - 48, y = q[k] / 96 - 48;
        if (x * x + y * y > 26 * 26 && pick-- == 0) {
            hd_x = 2048 + x * 24;
            hd_y = 2048 + y * 24;
            return;
        }
    }
    hd_x = 2048 + 200;
    hd_y = 2048;
}

static int decoy_pull(Enemy *e, float step) {
    float dx, dy, d;
    if (sc_t <= 0) return 0;
    dx = sc_x - e->x;
    dy = sc_y - e->y;
    d = sqrtf(dx * dx + dy * dy);
    if (d > DECOY_RANGE) return 0;
    if (d > 15) {
        if (!blocked(e->x + dx / d * step, e->y)) e->x += dx / d * step;
        if (!blocked(e->x, e->y + dy / d * step)) e->y += dy / d * step;
    }
    return 1;
}

static float hit_range2(int type) {
    return type == FINAL                          ? 1600
           : (type >= 4 && type <= 12)            ? 625
           : type >= 13 && ((type - 13) % 3) == 2 ? 225
           : type == 3                            ? 225
                                                  : 100;
}

#define BM_OUT 24 /* frames an evolved axe flies out, about 170 pixels */

static void shot_step(int i, float dt) {
    int j, leg = bm_back[i]; /* the way it flies this frame, even if it turns at the end of it */
    float dx, dy;
    if (bm_back[i]) {
        dx = px - shots[i].x;
        dy = py - shots[i].y;
        {
            float d = sqrtf(dx * dx + dy * dy);
            if (d < 16) {
                shots[i].on = 0;
                return;
            }
            /* keeps gaining on Marc however fast his boots are */
            shots[i].vx = dx / d * (250 + speed * 20);
            shots[i].vy = dy / d * (250 + speed * 20);
        }
    }
    shots[i].x += shots[i].vx * dt;
    shots[i].y += shots[i].vy * dt;
    dx = shots[i].x - px;
    dy = shots[i].y - py;
    if (evo93[2]) {
        if (bm_cd[i] > 0) bm_cd[i]--;
        if (++bm_t[i] > 150) {
            shots[i].on = 0;
            return;
        }
        if (bm_t[i] >= BM_OUT || blocked(shots[i].x, shots[i].y)) bm_back[i] = 1;
        if (bm_hit[i] & (1 << leg)) return; /* one hit each way */
    } else if (dx * dx + dy * dy > 330 * 330 || blocked(shots[i].x, shots[i].y)) {
        shots[i].on = 0;
        return;
    }
    for (j = 0; j < EN; j++)
        if (enemies[j].on) {
            float ax = shots[i].x - enemies[j].x, ay = shots[i].y - enemies[j].y;
            if (ax > 40 || ax < -40 || ay > 40 || ay < -40 || bm_cd[i] > 0) continue;
            if (ax * ax + ay * ay < hit_range2(enemies[j].type)) {
                hit(j, damage + relic_damage);
                if (evo93[2]) {
                    bm_hit[i] |= 1 << leg;
                    bm_cd[i] = 6;
                } else
                    shots[i].on = 0;
                break;
            }
        }
}

static void update93(void) {
    int i, j, k;
    if (shield_cd > 0) shield_cd--;
    if (phx_t > 0) phx_t--;
    if (sc_t > 0) sc_t--;
    if (storm_t > 0) storm_t--;
    /* the golden hot dog: one hidden life per run */
    if (diff93 == NORMAL && !(life_got & 2) && map_id == hd_map) {
        if (hd_x < 0) hide_life();
        {
            float dx = px - hd_x, dy = py - hd_y;
            if (dx * dx + dy * dy < 20 * 20) {
                life_got |= 2;
                lives93++;
                pickup_show(2, 28, "GOLDEN HOT DOG", "EXTRA LIFE!");
            }
        }
    }
    if (evo93[4] && ++big_t >= 1800) {
        big_t = 0;
        for (i = 0; i < GEMS; i++)
            if (gems[i].on) collect_gem(i);
        for (i = 0; i < ORBS; i++)
            if (orbs[i].on) {
                orbs[i].on = 0;
                hp = CLAMP(hp + 8, 0, maxhp);
            }
        if (!upgrade && xp >= need) {
            xp -= need;
            level++;
            hp = maxhp;
            need *= 1.2f;
            options();
        }
        pickup_show(2, 20, "BIG HARVEST", "EVERYTHING COMES TO YOU");
    }
    if (evo93[5]) {
        if (dash_frames > 0 && frames % 2 == 0)
            for (i = 0; i < TRAIL; i++)
                if (!trail93[i].life) {
                    trail93[i] = (Trail93){px, py, 60};
                    break;
                }
        for (i = 0; i < TRAIL; i++)
            if (trail93[i].life) {
                trail93[i].life--;
                if (frames % 10 == 0) {
                    for (j = 0; j < EN; j++)
                        if (enemies[j].on) {
                            float dx = enemies[j].x - trail93[i].x, dy = enemies[j].y - trail93[i].y;
                            if (dx * dx + dy * dy < 20 * 20) hit(j, 3 + damage);
                        }
                }
            }
    }
    if (evo93[8] && frames % 90 == 0) {
        storm_n = 0;
        for (k = 0; k < 30 && storm_n < 6; k++) {
            int e = rnd() % EN;
            if (enemies[e].on && fabsf(enemies[e].x - px) < 235 && fabsf(enemies[e].y - py) < 130) {
                storm_x[storm_n] = enemies[e].x;
                storm_y[storm_n] = enemies[e].y;
                storm_n++;
                hit(e, 7 + relic_lightning + relic_damage);
            }
        }
        storm_t = 8;
    }
    if (evo93[9] && weapon[3] && (frames + (70 - weapon[3] * 10) / 2) % (70 - weapon[3] * 10) == 0) {
        int t = nearest(px, py, 220);
        if (t >= 0) {
            effect(px, py - 22, enemies[t].x, enemies[t].y, 3);
            turret_flash = 6;
            hit(t, 2 + weapon[3] + relic_turret + relic_damage);
        }
    }
    if (talent93[0]) {
        if (sc_cd > 0)
            sc_cd--;
        else if (nearest(px, py, 200) >= 0) {
            sc_x = px;
            sc_y = py;
            for (j = 0; j < EN; j++) boss_lure[j] = LURE;
            sc_t = (4 + talent93[0]) * 30;
            sc_cd = (15 - talent93[0]) * 30;
        }
        if (sc_t > 0 && sc_t % 15 == 0)
            for (j = 0; j < EN; j++)
                if (enemies[j].on) {
                    float dx = enemies[j].x - sc_x, dy = enemies[j].y - sc_y;
                    if (dx * dx + dy * dy < 24 * 24) hit(j, 1 + talent93[0]);
                }
    }
    if (talent93[1] && frames % 12 == 0) {
        int n = 1 + talent93[1] / 2;
        for (k = 0; k < n; k++) {
            float a = frames * 0.09f + k * 2 * PI / n, bx = px + cosf(a) * 46, by = py + sinf(a) * 46;
            int t = nearest(bx, by, 28);
            if (t >= 0) hit(t, 2 + talent93[1] + damage / 2);
        }
    }
    if (talent93[2]) {
        if (coco_cd > 0)
            coco_cd--;
        else {
            int t = nearest(px, py, 200);
            if (t >= 0)
                for (i = 0; i < COCOS; i++)
                    if (!coco[i].t) {
                        coco[i] = (Coco93){px, py, enemies[t].x, enemies[t].y, 42};
                        coco_cd = (int)((9.0f - talent93[2] * 0.8f) * 30);
                        break;
                    }
        }
        for (i = 0; i < COCOS; i++)
            if (coco[i].t) {
                if (--coco[i].t == 10) {
                    float r = 60 + 6 * talent93[2];
                    for (j = 0; j < EN; j++)
                        if (enemies[j].on) {
                            float dx = enemies[j].x - coco[i].x1, dy = enemies[j].y - coco[i].y1;
                            if (dx * dx + dy * dy < r * r) hit(j, 14 + 6 * talent93[2] + damage * 2);
                        }
                }
            }
    }
    if (talent93[3]) {
        if (chick_cd > 0)
            chick_cd--;
        else {
            int t = nearest(px, py, 220);
            if (t >= 0)
                for (i = 0; i < CHIX; i++)
                    if (!chick[i].on) {
                        chick[i] = (Chick93){px, py, 1, t, -1, 2 + talent93[3], 90};
                        chick_cd = (int)((6.0f - talent93[3] * 0.5f) * 30);
                        break;
                    }
        }
        for (i = 0; i < CHIX; i++)
            if (chick[i].on) {
                int t = chick[i].target;
                float dx, dy, d;
                if (--chick[i].life <= 0) {
                    chick[i].on = 0;
                    continue;
                }
                if (t < 0 || !enemies[t].on) {
                    t = nearest(chick[i].x, chick[i].y, 160);
                    chick[i].target = t;
                    if (t < 0) {
                        chick[i].on = 0;
                        continue;
                    }
                }
                dx = enemies[t].x - chick[i].x;
                dy = enemies[t].y - chick[i].y;
                d = sqrtf(dx * dx + dy * dy);
                if (d < 14) {
                    float best = 160 * 160;
                    int nx = -1;
                    hit(t, 5 + 2 * talent93[3] + damage);
                    chick[i].last = t;
                    chick[i].life = 60;
                    if (--chick[i].left < 0) {
                        chick[i].on = 0;
                        continue;
                    }
                    for (j = 0; j < EN; j++)
                        if (j != t && enemies[j].on) {
                            float ax = enemies[j].x - chick[i].x, ay = enemies[j].y - chick[i].y;
                            if (ax * ax + ay * ay < best) {
                                best = ax * ax + ay * ay;
                                nx = j;
                            }
                        }
                    if (nx < 0)
                        chick[i].on = 0;
                    else
                        chick[i].target = nx;
                } else {
                    chick[i].x += dx / d * 8;
                    chick[i].y += dy / d * 8;
                }
            }
    }
}

static void draw93_ground(void) {
    int i;
    for (i = 0; i < TRAIL; i++)
        if (trail93[i].life) {
            float x = trail93[i].x - camx, y = trail93[i].y - camy;
            halo(x, y + 8, 9, 0x70ff60d0u);
            crystal(x, y + 6, 0xffff90e0u);
        }
    if (diff93 == NORMAL && !(life_got & 2) && map_id == hd_map && hd_x >= 0) {
        float x = hd_x - camx, y = hd_y - camy;
        if (x > -20 && x < SW + 20 && y > 0 && y < SH + 20) {
            halo(x, y, 14, 0x5040e0ffu);
            art_sprite(nf90_x, 512, 128, 128, 48, 32, 32, x - 12, y - 14 + sinf(frames * 0.12f) * 2, 24, 24);
        }
    }
    if (sc_t > 0) {
        float x = sc_x - camx, y = sc_y - camy;
        halo(x, y + 14, 12, 0x60000000);
        art_sprite(nf90_x, 512, 128, 224, 0, 32, 48, x - 16, y - 32, 32, 48);
    }
}

static void draw93_top(void) {
    int i, k;
    if (evo93[1] && shield_cd == 0) ring(px - camx, py - camy - 4, 22, 2, 0x90ffffc0u, 24);
    if (talent93[1]) {
        int n = 1 + talent93[1] / 2;
        for (k = 0; k < n; k++) {
            float a = frames * 0.09f + k * 2 * PI / n;
            /* each sword turns on its own axis while it circles */
            sword((frames / 2 + k * 8 / n) & 7, px - camx + cosf(a) * 46, py - camy + sinf(a) * 46 - 4, 32);
        }
    }
    for (i = 0; i < CHIX; i++)
        if (chick[i].on)
            art_sprite(nf90_x, 512, 128, 304 + ((frames / 3) & 3) * 24, 0, 24, 24, chick[i].x - camx - 12,
                       chick[i].y - camy - 12, 24, 24);
    for (i = 0; i < COCOS; i++)
        if (coco[i].t) {
            Coco93 *c = &coco[i];
            if (c->t > 10) {
                float f = (42 - c->t) / 32.0f, x = c->x0 + (c->x1 - c->x0) * f - camx,
                      y = c->y0 + (c->y1 - c->y0) * f - camy - sinf(f * PI) * 46;
                art_sprite(nf90_x, 512, 128, 400, 0, 24, 24, x - 12, y - 12, 24, 24);
            } else {
                float x = c->x1 - camx, y = c->y1 - camy, r = (60 + 6 * talent93[2]) * (11 - c->t) / 10.0f;
                halo(x, y, r, 0x6030a0ffu);
                ring(x, y, r, 4, 0xff40d0ffu, 28);
            }
        }
    if (storm_t > 0)
        for (i = 0; i < storm_n; i++) {
            float x = storm_x[i] - camx, y = storm_y[i] - camy, cx = x, cy = 0;
            for (k = 1; k <= 5; k++) {
                float nx = x + (k < 5 ? (float)((int)(hash(i * 7 + k, frames / 2) % 25) - 12) : 0), ny = y * k / 5;
                tri(cx - 3, cy, cx + 3, cy, nx, ny, 0xff80ffffu);
                tri(cx + 3, cy, nx + 2, ny, nx - 2, ny, 0xffffffffu);
                cx = nx;
                cy = ny;
            }
            halo(x, y, 14, 0x8080ffffu);
        }
    if (phx_t > 0) {
        float rise = (75 - phx_t) * 1.6f, x = px - camx, y = py - camy - rise,
              s = phx_t > 65 ? 1.0f + (75 - phx_t) * 0.1f : 2.0f;
        if (phx_t > 55) {
            float r = (75 - phx_t) * 15;
            ring(x, py - camy, r, 6, 0xff30a0ffu, 32);
            ring(x, py - camy, r * 0.7f, 4, 0xff80e0ffu, 32);
        }
        art_sprite(nf90_phx, 512, 128, ((frames / 3) & 3) * 128, 0, 128, 96, x - 64 * s, y - 48 * s, 128 * s, 96 * s);
        ctext(240, 54, "PHOENIX REBIRTH!", 3, C_GOLD);
    }
}

static void hud93(void) {
    char b[24];
    if (diff93 == CASUAL)
        snprintf(b, sizeof(b), "CASUAL");
    else if (diff93 == HARDCORE)
        snprintf(b, sizeof(b), "HARDCORE");
    else
        snprintf(b, sizeof(b), "LIVES %d", lives93);
    glass(474 - (int)strlen(b) * 6 - 6, 29, (int)strlen(b) * 6 + 8, 12, 0x90100810);
    stext(472 - (int)strlen(b) * 6, 31, b, 1, diff93 == HARDCORE ? C_RED : C_GOLD);
    if (evo93[7])
        stext(6, 46, kills - phx_mark >= 300 ? "PHOENIX READY" : "PHOENIX CHARGING", 1,
              kills - phx_mark >= 300 ? C_GOLD : C_DIM);
}

static void pile_blast(void) {
    int i;
    for (i = 0; i < EN; i++)
        if (enemies[i].on) {
            float dx = enemies[i].x - px, dy = enemies[i].y - py;
            if (dx * dx + dy * dy < 320 * 320)
                hit(i, ISBOSS(enemies[i].type) ? boss_max[i] * 0.12f + lscale(40) : 99999.0f);
        }
    for (i = 0; i < GEMS; i++)
        if (gems[i].on) collect_gem(i);
    hurt = 1.5f;
    if (!upgrade && xp >= need) {
        xp -= need;
        level++;
        hp = maxhp;
        need *= 1.2f;
        options();
    }
}

static int pile_ready(void) {
    return recruited_count() == BOYOS && kills - pile_mark >= 150;
}

static void pile_start(void) {
    if (pile_ready() && !pile_t) {
        pile_mark = kills;
        pile_t = 90;
        stat_n[ST_PILES]++;
    }
}

/* L and R within 6 frames of each other start the Pile-On. While it's ready, a single press
   waits that long for the other. Returns the L and R presses to act on normally this frame. */
static unsigned int pile_buttons(unsigned int pressed) {
    const unsigned int both = PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER;
    unsigned int lr = pressed & both, late = 0;
    if (!pile_ready()) return lr;
    if (lr_held && lr_wait < 0) {
        /* it ran out on another screen: act on it now, too late to pair up */
        late = lr_held;
        lr_held = 0;
    }
    lr |= lr_held;
    if (lr == both) {
        lr_held = 0;
        pile_start();
        return 0;
    }
    if (lr && !lr_held) {
        lr_held = lr;
        lr_wait = 6;
        return late;
    }
    if (lr_held && lr_wait > 0) return 0;
    lr_held = 0;
    return lr | late;
}

/* returns 1 while the game is paused for a tutorial or the Pile-On */
static int hold94(unsigned int pressed) {
    if (tut) {
        if (pressed & PSP_CTRL_CROSS) tut = 0;
        return 1;
    }
    if (pile_t) {
        pile_t--;
        if (pile_t == 30) pile_blast();
        return 1;
    }
    return 0;
}

static void drops_update(void) {
    int i;
    if (shield_t > 0) shield_t--;
    if (od_t > 0) od_t--;
    if (any_cd > 0) any_cd--;
    if (shield_hit > 0) shield_hit--;
    if (active_boyo == 3 && frames % 60 == 0 && hp > 0) hp = CLAMP(hp + 1, 0, maxhp);
    if (recruited_count() == BOYOS && !quest_done_t) show_tut(7);
    for (i = 0; i < DROPS; i++)
        if (drop94[i].on) {
            float dx = px - drop94[i].x, dy = py - drop94[i].y;
            if (dx * dx + dy * dy < 20 * 20) {
                int k = drop94[i].kind;
                drop94[i].on = 0;
                if (k == 10) {
                    shockwave();
                    stat_n[ST_SHOCKS]++;
                    pickup_show(2, 10, "CRYSTAL SHOCKWAVE", "BLASTS EVERYTHING NEARBY");
                } else {
                    skyfire();
                    stat_n[ST_SKIES]++;
                    pickup_show(2, 11, "SKYFIRE STRIKE", "HITS EVERYTHING ON SCREEN");
                }
            } else
                loot_pull(&drop94[i].x, &drop94[i].y);
        }
}

static void drops_draw(void) {
    int i;
    for (i = 0; i < DROPS; i++)
        if (drop94[i].on) {
            float x = drop94[i].x - camx, y = drop94[i].y - camy;
            if (x > -20 && x < SW + 20 && y > 0 && y < SH + 20) {
                halo(x, y, 16, 0x7040e0ffu);
                up_icon(drop94[i].kind, x - 12, y - 16 + sinf(frames * 0.12f + i) * 3, 24);
            }
        }
}

static void face94(int who, float x, float y, float w, float h) {
    rect(x - 3, y - 3, w + 6, h + 6, 0xff140c10);
    rect(x - 2, y - 2, w + 4, h + 4, accent_colors[who]);
    art_sprite(nf90_face, 512, 256, (who % 5) * 96, (who / 5) * 120, 96, 120, x, y, w, h);
}

static void pile_draw(void) {
    static const short from[6][2] = {{-100, 10}, {-100, 170}, {200, -120}, {210, 290}, {500, 10}, {500, 170}},
                       to[6][2] = {{128, 118}, {168, 156}, {164, 62}, {236, 148}, {232, 70}, {268, 114}};
    int i, t = 90 - pile_t, order[6] = {0, 4, 2, 5, 1, 3};
    if (!pile_t) return;
    glass(0, 0, SW, SH, 0xa0100818);
    for (i = 0; i < 6; i++) {
        int w = order[i];
        float f = t >= 30 ? 1.0f : t / 30.0f, x, y;
        f = f * f;
        x = from[w][0] + (to[w][0] - from[w][0]) * f;
        y = from[w][1] + (to[w][1] - from[w][1]) * f;
        if (t >= 30 && t < 60) {
            x += (int)(hash(w, frames) % 9) - 4;
            y += (int)(hash(w + 9, frames) % 9) - 4;
        }
        if (t >= 60) {
            float o = (t - 60) * 7.0f;
            x += (to[w][0] + 40 - 240) * o / 60.0f;
            y += (to[w][1] + 50 - 146) * o / 60.0f;
        }
        face94(w, x, y, 80, 100);
    }
    if (t >= 60) {
        float r = (t - 60) * 16.0f;
        if (t < 64) glass(0, 0, SW, SH, 0xc0ffffff);
        ring(240, 146, r, 10, 0xff40d0ffu, 40);
        ring(240, 146, r * 0.7f, 6, 0xffff70e0u, 40);
        ring(240, 146, r * 0.4f, 4, 0xffffffffu, 40);
    }
    ctext(240, 32, "THE BOYO PILE-ON!", 3, C_GOLD);
}

static void tut_draw(void) {
    static const char *title[8] = {"FORTRESS SHIELD", "OVERCHARGED TURRET", "OVERCHARGE",
                                   "HAUNTED NOVA",    "HUNTERS VOLLEY",     "FORE!",
                                   "HARVEST SPIN",    "THE BOYO PILE-ON"},
                      *what[8] = {"Jory blocks all damage for 6 seconds.",
                                  "Jesse's turret blasts up to four nearby enemies.",
                                  "Chuck doubles your axe throws for 8 seconds.",
                                  "Cam hits everything around him.",
                                  "Jeremy shoots up to five nearby enemies.",
                                  "A big golf shockwave around Marc.",
                                  "Marc spins, hitting close enemies and pulling in loot.",
                                  "All six Boyos pile on for massive damage."},
                      *how[8] = {"SQUARE to use. Then all specials wait 3 seconds.",
                                 "SQUARE to use. Then all specials wait 3 seconds.",
                                 "SQUARE to use. Then all specials wait 3 seconds.",
                                 "SQUARE to use. Then all specials wait 3 seconds.",
                                 "SQUARE to use. Then all specials wait 3 seconds.",
                                 "SQUARE to use. Then all specials wait 3 seconds.",
                                 "R to use. It recharges every 20 seconds.",
                                 "L+R together to use. It recharges after 150 kills."},
                      *extra[8] = {"While partnered: you take 15% less damage.",
                                   "While partnered: turrets fire faster.",
                                   "While partnered: you throw axes faster.",
                                   "While partnered: you slowly heal.",
                                   "While partnered: all damage +10%.",
                                   "While partnered: you run faster.",
                                   "",
                                   "L switches Boyos whenever you like."};
    int n = tut - 1;
    if (!tut) return;
    glass(0, 0, SW, SH, 0x80000000);
    panel(60, 70, 360, 132, C_GOLD);
    ctext(240, 84, title[n], 2, C_GOLD);
    ctext(240, 112, what[n], 1, 0xffffffff);
    ctext(240, 130, how[n], 1, C_CYAN);
    ctext(240, 148, extra[n], 1, C_GREEN);
    ctext(240, 178, "X GOT IT", 1, C_DIM);
}

static void hud94(void) {
    char b[32];
    if (recruited_count() == BOYOS) {
        if (pile_ready())
            stext(352, 233, "L+R PILE-ON!", 1, C_GOLD);
        else {
            snprintf(b, sizeof(b), "PILE-ON %d/150", kills - pile_mark);
            stext(352, 233, b, 1, C_DIM);
        }
    }
    shield_draw();
    if (od_t > 0) {
        snprintf(b, sizeof(b), "OVERCHARGE %dS", (od_t + 29) / 30);
        ctext(240, 188, b, 1, C_CYAN);
    }
}
