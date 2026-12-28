// Pickups, hits, weapons, spawning, upgrades, chests and Boyo specials.
// Part of main.c, which includes these files in order.

static void gem(float x, float y, int value) {
    int i;
    for (i = 0; i < GEMS; i++)
        if (!gems[i].on) {
            gems[i] = (Gem){x, y, 1, value};
            return;
        }
}

static void effect(float x1, float y1, float x2, float y2, int kind) {
    int k, oldest = 0;
    for (k = 0; k < 24; k++) {
        if (effects[k].life <= 0) {
            effects[k] = (Effect){x1, y1, x2, y2, kind == 0 ? 6 : 9, kind};
            return;
        }
        if (effects[k].life < effects[oldest].life) oldest = k;
    }
    /* All slots busy: replace the oldest flash, never allocate more effects. */
    effects[oldest] = (Effect){x1, y1, x2, y2, kind == 0 ? 6 : 9, kind};
}

static void drop_chest(float x, float y, int boss) {
    int k;
    for (k = 0; k < CHESTS; k++)
        if (!chests[k].on) {
            chests[k] = (Chest){x, y, 1, boss};
            return;
        }
}

/* Drift a pickup to Marc like XP, but around walls, so it never ends up inside one. */
static void loot_pull(float *x, float *y) {
    float dx = px - *x, dy = py - *y, d = sqrtf(dx * dx + dy * dy), step = (240 + speed * 15) / 30.0f;
    if (d >= magnet || d < 1) return;
    if (step > d) step = d;
    if (blocked(*x, *y)) { /* dropped in a wall: let it out */
        *x += dx / d * step;
        *y += dy / d * step;
    } else {
        Enemy e = {0}; /* finds its way like an enemy does */
        e.x = *x;
        e.y = *y;
        nav_move(&e, step);
        *x = e.x;
        *y = e.y;
    }
}

/* ---- v0.92: hit flashes, healing orbs, Harvest Spin, tips ---- */
#define ORBS 40

typedef struct {
    float x, y;
    int on;
} Orb;

static Orb orbs[ORBS];
static unsigned char flash92[EN];
static int orb_map = -1;
static int harv_cd = 0, harv_t = 0, tip_t = 0, tip_icon = 0, tip_art = 0;
static const char *tip_title = "", *tip_text = "";

static void orb_drop(float x, float y) {
    int i;
    for (i = 0; i < ORBS; i++)
        if (!orbs[i].on) {
            orbs[i] = (Orb){x, y, 1};
            return;
        }
}

static void tip_show(int art, int icon_col, const char *title, const char *text) {
    tip_art = art;
    tip_icon = icon_col;
    tip_title = title;
    tip_text = text;
    tip_t = 105;
}

static void hit(int i, float dmg) {
    if (!enemies[i].on) return;
    if (active_boyo == 4) dmg *= 1.1f;
    if (on_pad(i)) dmg *= pad_bonus();
    enemies[i].hp -= dmg;
    if (!flash92[i]) flash92[i] = 6;
    effect(enemies[i].x, enemies[i].y - 5, enemies[i].x, enemies[i].y - 12, 2);
    if (enemies[i].hp <= 0) {
        if (enemies[i].type == 7) fortress_boss_defeated = 1;
        if (enemies[i].type >= 7 && enemies[i].type <= 12) regional_boss_defeated[enemies[i].type - 6] = 1;
        if (enemies[i].type == FINAL) final_dead = 1;
        if (enemies[i].type >= 4 && enemies[i].type <= 12) drop_chest(enemies[i].x, enemies[i].y, enemies[i].type);
        gem(enemies[i].x, enemies[i].y,
            enemies[i].type == FINAL ? 50
            : enemies[i].type == 6   ? 35
            : enemies[i].type >= 13  ? ((enemies[i].type - 13) % 3 == 0   ? 1
                                        : (enemies[i].type - 13) % 3 == 1 ? 3
                                                                          : 5)
            : enemies[i].type >= 4   ? 20
            : enemies[i].type == 3   ? 5
            : enemies[i].type == 2   ? 3
            : enemies[i].type == 1   ? 1
                                     : 2);
        if (enemies[i].type >= 4 && enemies[i].type <= 12) {
            int k;
            for (k = 0; k < 4; k++) orb_drop(enemies[i].x + (k & 1 ? 18 : -18), enemies[i].y + (k & 2 ? 14 : -14));
        } else if ((int)(rnd() % 100) < (diff93 == HARDCORE ? 4 : 6))
            orb_drop(enemies[i].x + 6, enemies[i].y);
        if (enemies[i].type >= 4 && enemies[i].type <= 12)
            leave_drop(enemies[i].x, enemies[i].y + 22);
        else if (rnd() % 90 == 0)
            leave_drop(enemies[i].x, enemies[i].y);
        if (ISBOSS(enemies[i].type) && enemies[i].type != FINAL) stat_n[ST_BOSSES]++;
        enemies[i].on = 0;
        flash92[i] = 0;
        kills++;
    }
}

/* NIGHTFALL_V071_BOSS_LOCK */
static int boss_alive(void) {
    int k;
    for (k = 0; k < EN; k++)
        if (enemies[k].on && ISBOSS(enemies[k].type)) return 1;
    return 0;
}

static int nearest(float x, float y, float maxdist) {
    int i, t = -1;
    float best = maxdist * maxdist;
    for (i = 0; i < EN; i++)
        if (enemies[i].on) {
            float dx = enemies[i].x - x, dy = enemies[i].y - y, d;
            if (fabsf(dx) >= maxdist || fabsf(dy) >= maxdist) continue;
            d = dx * dx + dy * dy;
            if (d < best) {
                best = d;
                t = i;
            }
        }
    return t;
}

static int near_boss(float x, float y, float maxdist) {
    int i, t = -1;
    float best = maxdist * maxdist;
    for (i = 0; i < EN; i++)
        if (enemies[i].on && ISBOSS(enemies[i].type)) {
            float dx = enemies[i].x - x, dy = enemies[i].y - y, d = dx * dx + dy * dy;
            if (d < best) {
                best = d;
                t = i;
            }
        }
    return t;
}

/* Where the Boyo should walk to get to boss b: a free spot beside it, or if a wall is in the way, the
   furthest point he can see on the path from Marc to the boss. Returns 0 if there's no way there. */
static int boyo_route(int b, float *tx, float *ty) {
    float x = enemies[b].x, y = enemies[b].y;
    int cx = CLAMP((int)x / 32, 0, NAV_W - 1), cy = CLAMP((int)y / 32, 0, NAV_W - 1), k, n, best, bd, left;
    *tx = x - 18;
    *ty = y + 12;
    if (blocked(*tx, *ty)) *tx = x + 18;
    if (blocked(*tx, *ty)) {
        *tx = x;
        *ty = y;
    }
    if (nav_clear(buddy_x, buddy_y, *tx, *ty)) return 1;
    bd = navdist[cy * NAV_W + cx];
    if (bd < 0) bd = 32767;
    for (left = 40; left > 0; left--) {
        if (navdist[cy * NAV_W + cx] >= 0) {
            float wx = cx * 32 + 16, wy = cy * 32 + 16, dx = wx - px, dy = wy - py;
            if (dx * dx + dy * dy > 400 * 400) return 0; /* would take him past his leash */
            if (nav_clear(buddy_x, buddy_y, wx, wy)) {
                *tx = wx;
                *ty = wy;
                return 1;
            }
        }
        best = -1;
        for (k = 0; k < 4; k++) {
            int nx = cx + nav_ox[k], ny = cy + nav_oy[k];
            if (nx < 0 || ny < 0 || nx >= NAV_W || ny >= NAV_W) continue;
            n = navdist[ny * NAV_W + nx];
            if (n >= 0 && n < bd) {
                bd = n;
                best = k;
            }
        }
        if (best < 0) return 0;
        cx += nav_ox[best];
        cy += nav_oy[best];
    }
    return 0;
}

/* bm_hit: 1 once an axe has hit on the way out, 2 once it has hit on the way back */
static int bm_t[SHOTS], bm_back[SHOTS], bm_cd[SHOTS], bm_hit[SHOTS];

static void fireat(int kind, float angle) {
    int i, t = nearest(px, py, 320);
    float dx, dy, l;
    if (t < 0) return;
    dx = enemies[t].x - px;
    dy = enemies[t].y - py;
    l = sqrtf(dx * dx + dy * dy);
    if (l < 0.1f) return;
    for (i = 0; i < SHOTS; i++)
        if (!shots[i].on) {
            float vx = dx / l, vy = dy / l;
            bm_t[i] = bm_back[i] = bm_cd[i] = bm_hit[i] = 0;
            shots[i] = (Shot){px, py, (vx - vy * angle) * 210, (vy + vx * angle) * 210, 1, kind};
            total_shots++;
            return;
        }
}

static void spawn_enemy(void) {
    int i;
    float a = rf() * 2 * PI, x = px + cosf(a) * 210, y = py + sinf(a) * 210;
    if (blocked(x, y)) return;
    for (i = 0; i < EN; i++)
        if (!enemies[i].on) {
            {
                int type = (rnd() % 12 == 0) ? 3 : (int)(rnd() % 3);
                /* Each region has its own enemy variant: 13-17 are local creatures. */
                if (map_id >= 2 && map_id <= PALACE) type = 13 + (map_id - 2) * 3 + (int)(rnd() % 3);
                /* Jeremy's mission sends tougher ones: 15% base, 45% middle, 40% top */
                if (challenge == 4 && map_id == 5) {
                    int r = rnd() % 100;
                    type = 13 + 3 * 3 + (r < 15 ? 0 : r < 60 ? 1 : 2);
                }
                enemies[i] = (Enemy){x, y,
                                     (2.0f + seconds / 120.0f) * (type >= 13  ? ((type - 13) % 3 == 0   ? 1.0f
                                                                                 : (type - 13) % 3 == 1 ? 2.4f
                                                                                                        : 5.0f)
                                                                  : type == 3 ? 5.0f
                                                                  : type == 2 ? 2.2f
                                                                              : 1.0f),
                                     1, type};
            }
            return;
        }
}

static int boss_spawned[3] = {0, 0, 0};
static int coconut_enabled = 0;
static void boss_clear(void);
static void final_step(int i, float dt);
static float fb_lift(void);
static void boss_reset_slot(int i);

static int spawn_boss(int type) {
    int i;
    float x = px + 190, y = py + 80;
    if (blocked(x, y)) {
        x = px - 190;
        y = py - 80;
    }
    {
        int k;
        for (k = 0; k < 24 && blocked(x, y); k++) {
            float a = k * PI / 6, r = k < 12 ? 170 : 100;
            x = px + cosf(a) * r;
            y = py + sinf(a) * r;
        }
    }
    if (blocked(x, y)) return 0;
    for (i = 0; i < EN; i++)
        if (!enemies[i].on) {
            float h = type == FINAL             ? 900
                      : type == 4               ? 200
                      : type == 5               ? 170
                      : type == 7               ? 340
                      : type >= 8 && type <= 12 ? 280 + 35 * (type - 8)
                                                : 230;
            h *= 1.0f + 0.18f * (level - 1) + 0.006f * (level - 1) * (level - 1);
            boss_max[i] = h;
            boss_lv[i] = level;
            boss_reset_slot(i);
            enemies[i] = (Enemy){x, y, h, 1, type};
            return 1;
        }
    return 0;
}

/* an upgrade that is maxed and ready to evolve (never Phoenix Rebirth on Hardcore) */
static int evo_ready(int id) {
    return id > 0 && id < 10 && !evo93[id] && lv93(id) >= max93(id) && !(diff93 == HARDCORE && id == 7);
}

static void options(void) {
    int i, pool[40], n = 0, ev[10], ne = 0, id, got = 0;
    for (id = 0; id <= POT_ID; id++) {
        if (id == 10 || id == 11 || (id > 15 && id != POT_ID)) continue;
        if (lv93(id) < max93(id))
            pool[n++] = id;
        else if (evo_ready(id))
            ev[ne++] = 16 + id;
    }
    /* every ready evolution is offered, up to all four cards */
    while (got < OPTIONS && ne) {
        int k = rnd() % ne;
        opts[got++] = ev[k];
        ev[k] = ev[--ne];
    }
    for (i = got; i < OPTIONS; i++) {
        if (n) {
            int k = rnd() % n;
            opts[i] = pool[k];
            pool[k] = pool[--n];
        } else {
            static const int spare[4] = {28, 29, 30, 31};
            opts[i] = spare[i - got];
        }
    }
    /* Once the turret is owned, guarantee a chance to level it at every third player level. */
    if (weapon[3] > 0 && weapon[3] < 5 && level % 3 == 0 && !IS_EVO(opts[OPTIONS - 1])) {
        int found = 0;
        for (i = 0; i < OPTIONS; i++)
            if (opts[i] == 9) found = 1;
        if (!found) opts[OPTIONS - 1] = 9;
    }
    choice = 0;
    upgrade = 1;
}

static void shockwave(void) {
    int i;
    wave_time = 1;
    wave_x = px;
    wave_y = py;
    for (i = 0; i < EN; i++) wave_hit[i] = 0;
}

static void skyfire(void) {
    int i;
    sky_time = 14;
    sky_count = 0;
    for (i = 0; i < EN; i++)
        if (enemies[i].on) {
            float dx = enemies[i].x - px, dy = enemies[i].y - py;
            if (fabsf(dx) < 235 && fabsf(dy) < 122) {
                if (sky_count < EN) {
                    sky_x[sky_count] = enemies[i].x;
                    sky_y[sky_count] = enemies[i].y;
                    sky_count++;
                }
                hit(i, lscale(enemies[i].type >= 4 ? 12 : 18));
            }
        }
}

static void apply(int id) {
    if (id >= 16 && id < 26) {
        evo93[id - 16] = 1;
        stat_n[ST_EVOS]++;
        evo_icon = id - 16;
        evo_title = name93(id);
        evo_text = stat93(id);
        evo_show = 90;
        if (id == 23) phx_mark = kills - 300;
        if (id == 20) big_t = 1770;
        return;
    }
    if (id < 10 && id >= 0) taken93[id]++;
    if (id == POT_ID && pot_lv < 5) pot_lv++;
    switch (id) {
    case 0:
        damage++;
        break;
    case 1:
        maxhp += 20;
        hp += 20;
        break;
    case 2:
        if (weapon[1] < 3) weapon[1]++;
        break;
    case 3:
        if (aura < 5) aura++;
        break;
    case 4:
        magnet += 18;
        break;
    case 5:
        if (speed < 5) speed++;
        break;
    case 6:
        if (rate < 12) rate++;
        break;
    case 7:
        if (regen < 5) regen++;
        break;
    case 8:
        if (weapon[2] < 5) weapon[2]++;
        break;
    case 9:
        if (weapon[3] < 5) weapon[3]++;
        break;
    case 10:
        shockwave();
        break;
    case 11:
        skyfire();
        break;
    case 12:
    case 13:
    case 14:
    case 15:
        if (talent93[id - 12] < 5) talent93[id - 12]++;
        break;
    case 28:
        hp = maxhp;
        break;
    case 29:
        damage++;
        break;
    case 30:
        maxhp += 20;
        hp += 20;
        break;
    case 31:
        magnet += 18;
        break;
    }
    if (hp > maxhp) hp = maxhp;
}

/* NIGHTFALL_V070 */
static int chest_reward(const Chest *c) {
    unsigned int x = (unsigned int)(c->x * 3), y = (unsigned int)(c->y * 7);
    unsigned int h = hash((int)(x % 65521u), (int)(y % 65521u) + c->boss);
    int r = (int)(h % REWARDS);
    if ((r == 3 && weapon[2] >= 5) || (r == 4 && weapon[3] >= 5)) {
        static const int other[5] = {0, 1, 2, 5, 6};
        r = other[(h / REWARDS) % 5];
    }
    return r;
}

static const unsigned int reward_colors[REWARDS] = {0xff78e7a0, 0xffc8b6ff, 0xff62f4ff, 0xff62d4f8,
                                                    0xffd8b66a, 0xff8de78a, 0xffffd46e};

static void award_chest(int id) {
    int i;
    stat_n[ST_CHESTS]++;
    switch (id) {
    case 0:
        maxhp += 30;
        hp = CLAMP(hp + 30, 0, maxhp);
        break;
    case 1:
        relic_damage++;
        break;
    case 2:
        for (i = 0; i < GEMS; i++)
            if (gems[i].on) {
                float dx = gems[i].x - px, dy = gems[i].y - py;
                if (dx * dx + dy * dy < 600 * 600) {
                    xp += gems[i].value;
                    gems[i].on = 0;
                }
            }
        break;
    case 3:
        relic_lightning += 2;
        if (weapon[2] == 0) weapon[2] = 1;
        break;
    case 4:
        relic_turret += 2;
        if (weapon[3] == 0) weapon[3] = 1;
        break;
    case 5:
        relic_aura++;
        if (aura < 5) aura++;
        magnet += 20;
        break;
    case 6:
        evo_offer();
        break;
    }
}

/* Square activates a recruited Boyo special when no nearby interactable is selected. */
static void boyo_special(void) {
    int i, k, t, n = 0; /* k goes round twice: bosses first, then everything else */
    float radius;
    if (active_boyo < 0 || !recruited[active_boyo] || buddy_special_cooldown[active_boyo] > 0 || any_cd > 0) return;
    any_cd = 90;
    buddy_special_cooldown[active_boyo] = 30 * (active_boyo == 1 ? 18 : active_boyo == 5 ? 16 : 20);
    buddy_special_flash = 22;
    stat_n[ST_SPECIALS]++;
    spfx_kind = active_boyo;
    spfx_t = 36;
    spfx_n = 0;
    spfx_x = (active_boyo == 2 || active_boyo == 3 || active_boyo == 4) ? buddy_x : px;
    spfx_y = (active_boyo == 2 || active_boyo == 3 || active_boyo == 4) ? buddy_y : py;
    {
        float r = active_boyo == 1 ? 230 : active_boyo == 2 ? 220 : active_boyo == 4 ? 245 : 0;
        for (k = 0; k < EN * 2 && spfx_n < (active_boyo == 1 ? 4 : 5); k++)
            if (enemies[i = k % EN].on && ISBOSS(enemies[i].type) == (k < EN)) {
                float dx = enemies[i].x - (active_boyo == 2 ? buddy_x : px),
                      dy = enemies[i].y - (active_boyo == 2 ? buddy_y : py);
                if (dx * dx + dy * dy < r * r) {
                    spfx_tx[spfx_n] = enemies[i].x;
                    spfx_ty[spfx_n] = enemies[i].y;
                    spfx_n++;
                }
            }
    }
    if (active_boyo == 1) turret_flash = 20;
    switch (active_boyo) {
    case 0:
        shield_t = 180;
        break;
    case 1: /* Overcharged turret: burst against up to four nearby targets. */
        for (k = 0; k < EN * 2 && n < 4; k++)
            if (enemies[i = k % EN].on && ISBOSS(enemies[i].type) == (k < EN)) {
                float dx = enemies[i].x - px, dy = enemies[i].y - py;
                if (dx * dx + dy * dy < 230 * 230) {
                    effect(px + 18, py + 14, enemies[i].x, enemies[i].y, 1);
                    hit(i, lscale(16 + weapon[3] * 4 + relic_turret));
                    n++;
                }
            }
        break;
    case 2:
        od_t = 240;
        spfx_t = 0;
        break;
    case 3: /* Haunted nova. */
        radius = 125;
        for (i = 0; i < EN; i++)
            if (enemies[i].on) {
                float dx = enemies[i].x - buddy_x, dy = enemies[i].y - buddy_y;
                if (dx * dx + dy * dy < radius * radius) hit(i, lscale(20 + relic_aura));
            }
        break;
    case 4: /* Hunter's volley: damage nearest five within range. */
        for (k = 0; k < EN * 2 && n < 5; k++)
            if (enemies[i = k % EN].on && ISBOSS(enemies[i].type) == (k < EN)) {
                float dx = enemies[i].x - px, dy = enemies[i].y - py;
                if (dx * dx + dy * dy < 245 * 245) {
                    effect(buddy_x, buddy_y, enemies[i].x, enemies[i].y, 1);
                    hit(i, lscale(14 + damage));
                    n++;
                }
            }
        break;
    case 5: /* FORE!: golf-club shockwave around Marc. */
        for (i = 0; i < EN; i++)
            if (enemies[i].on) {
                float dx = enemies[i].x - px, dy = enemies[i].y - py;
                if (dx * dx + dy * dy < 165 * 165) hit(i, lscale(26 + damage));
            }
        break;
    }
}

static int can_walk_to(float x, float y) {
    return navdist[((int)y / 32) * NAV_W + (int)x / 32] >= 0;
}

static void place_entrances(void) {
    int i, k, tries, order[BOYOS];
    float turn = rf() * 2 * PI;
    /* Forest gates: one in each sixth of the map, a long walk from the palace. */
    for (i = 0; i < BOYOS; i++) order[i] = i;
    for (i = BOYOS - 1; i > 0; i--) {
        int j = (int)(rnd() % (i + 1)), t = order[i];
        order[i] = order[j];
        order[j] = t;
    }
    map_id = 0;
    for (tries = 0; tries <= 40; tries++) {
        int ok = 1;
        for (i = 0; i < BOYOS; i++) {
            float a = turn + order[i] * PI / 3 + rf() * 0.6f - 0.3f, r = 800 + rf() * 650;
            if (tries == 40) { /* no luck: a closer ring that can always be reached */
                a = order[i] * PI / 3;
                r = 520;
            }
            gate_x[i] = (float)((int)(2048 + cosf(a) * r));
            gate_y[i] = (float)((int)(2048 + sinf(a) * r));
        }
        nav_build();
        for (i = 0; i < BOYOS; i++)
            if (!can_walk_to(gate_x[i], gate_y[i] + 20)) ok = 0;
        if (ok) break;
    }
    /* Bunkers: anywhere away from where you arrive. */
    for (k = 0; k < BOYOS; k++) {
        map_id = k + 1;
        for (tries = 0; tries <= 40; tries++) {
            float a = rf() * 2 * PI, r = 600 + rf() * 800;
            if (tries == 40) { /* no luck: the clearing south of the arrival point */
                a = PI / 2;
                r = 384;
            }
            campx[k] = (float)((int)(2048 + cosf(a) * r));
            campy[k] = (float)((int)(2048 + sinf(a) * r));
            nav_build();
            if (can_walk_to(campx[k], campy[k] + 24)) break;
        }
    }
    map_id = 0;
    nav_map = -1;
}

static void initworld(void) {
    int i, j, k;
    for (i = 0; i < BOYOS; i++) {
        int ok = 0;
        for (j = 0; j < 500 && !ok; j++) {
            float x = 250 + (rnd() % 3590), y = 250 + (rnd() % 3590);
            float dx = x - 2048, dy = y - 2048;
            if (dx * dx + dy * dy < 550 * 550) continue;
            if (blocked(x, y) || blocked(x - 24, y - 20) || blocked(x + 24, y + 20)) continue;
            ok = 1;
            for (k = 0; k < i; k++) {
                dx = x - campx[k];
                dy = y - campy[k];
                if (dx * dx + dy * dy < 400 * 400) {
                    ok = 0;
                    break;
                }
            }
            if (ok) {
                campx[i] = x;
                campy[i] = y;
            }
        }
        if (!ok) {
            campx[i] = 400 + i * 550;
            campy[i] = 400 + i * 450;
        }
    }
    /* Each Boyo has a fixed base in their own separately loaded region. */
    place_entrances();
    for (i = 0; i < POIS; i++) {
        pois[i].used = 1;
        for (j = 0; j < 200; j++) {
            float x = 180 + (rnd() % 3730), y = 180 + (rnd() % 3730);
            if (i == 0) {
                x = 2160;
                y = 2130;
            }
            if (!blocked(x, y)) {
                pois[i] = (Poi){x, y, i % 3, 0};
                break;
            }
        }
    }
}

static int challenge_progress(void) {
    return challenge < 0 ? 0 : CLAMP(quest_count, 0, challenge_targets[challenge]);
}

static void recruit_boyo(int who) {
    if (!recruited[who]) {
        recruited[who] = 1;
        companions++;
        if (active_boyo < 0) {
            active_boyo = who;
            buddy_x = px - 28;
            buddy_y = py + 22;
        }
    }
    if (who == 0) hp += 15;
    if (who == 1) {
        damage++;
        if (weapon[3] < 1) weapon[3] = 1;
    }
    if (who == 2) hp += 35;
    if (who == 3 && aura < 5) aura++;
    if (who == 4) rate++;
    if (who == 5 && weapon[1] < 3) weapon[1]++;
    hp = CLAMP(hp, 0, maxhp);
    camp_done[who] = 1;
    palace_open = recruited_count() == BOYOS;
    zone_notice = 90;
    challenge_complete_notice = 120;
    challenge = -1;
}

/* v0.84 boss attacks. Every attack is shown before it can hurt, and a dash passes through it. */
static void fb_reset(void);

enum { BA_NONE, BA_CHARGE, BA_SLAM, BA_BOMB, BA_VOLLEY, BA_LEAP, BA_SIG };

#define HAZ 24
#define BOLTS 24
#define LANES 8

typedef struct {
    float x, y, r;
    int t, max, kind;
} Haz;

typedef struct {
    float x, y, vx, vy;
    int life, kind;
} Bolt;

typedef struct {
    float x, y, ex, ey, w;
    int t, max, kind;
} Lane;
