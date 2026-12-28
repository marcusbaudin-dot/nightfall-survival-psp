// The main game step: controls, movement, enemies and time.
// Part of main.c, which includes these files in order.

static void update(SceCtrlData *p) {
    int i, j;
    const float dt = 1.0f / 30.0f;
    unsigned int pressed = p->Buttons & ~oldbuttons;
    float ax = 0, ay = 0, l;
    oldbuttons = p->Buttons;
    run_tick();
    if (lr_held) lr_wait--; /* runs out on other screens too */
    if (scene == 0) {
        if (pressed & PSP_CTRL_LEFT) diff93 = (diff93 + 2) % 3;
        if (pressed & PSP_CTRL_RIGHT) diff93 = (diff93 + 1) % 3;
        if (pressed & PSP_CTRL_START) {
            stir_seed();
            reset();
        }
        return;
    }
    if (scene == 3) {
        if (quit_t > 0) quit_t--;
        if (pressed & PSP_CTRL_START) {
            quit_t = 0;
            if (can_rise())
                respawn93();
            else
                scene = 0;
        } else if ((pressed & PSP_CTRL_SELECT) && can_rise()) {
            if (quit_t > 0) {
                quit_t = 0;
                scene = 0;
            } else
                quit_t = 90;
        }
        return;
    }
    if (scene == 5) {
        if (pressed & PSP_CTRL_CROSS) {
            award_chest(reward_id);
            chests[open_chest].on = 0;
            scene = 1;
            if (!evo_menu && xp >= need) {
                xp -= need;
                level++;
                hp = maxhp;
                need *= 1.2f;
                options();
            }
        }
        return;
    }
    if (scene == 4) {
        if (pressed & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) inv_page = !inv_page;
        if (inv_page && (pressed & PSP_CTRL_LEFT)) inv_card = (inv_card + BOYOS - 1) % BOYOS;
        if (inv_page && (pressed & PSP_CTRL_RIGHT)) inv_card = (inv_card + 1) % BOYOS;
        lr_held = lr_wait = 0; /* shoulder presses stay in the menu */
        if (pressed & (PSP_CTRL_TRIANGLE | PSP_CTRL_CIRCLE)) scene = 1;
        return;
    }
    if (scene == 7) {
        room_update(p, pressed);
        return;
    }
    if (scene == 8) {
        if (pressed & (PSP_CTRL_SELECT | PSP_CTRL_CIRCLE)) scene = 1;
        return;
    }
    if (scene == 1 && !upgrade && (pressed & PSP_CTRL_SELECT)) {
        scene = 8;
        return;
    }
    if (scene == 6) {
        if (pressed & PSP_CTRL_CROSS) stats_page = (stats_page + 1) % 3;
        if (pressed & PSP_CTRL_START) scene = 0;
        return;
    }
    if (scene == 1 && !upgrade && (pressed & PSP_CTRL_TRIANGLE)) {
        scene = 4;
        inv_page = 0;
        inv_card = active_boyo >= 0 ? active_boyo : 0;
        return;
    }
    if (scene == 2) {
        if (pressed & PSP_CTRL_CIRCLE) {
            scene = 1;
            return;
        }
        if (pressed & PSP_CTRL_CROSS) {
            challenge = encounter;
            challenge_start_seconds = seconds;
            challenge_start_kills = kills;
            challenge_start_xp = total_xp_collected;
            challenge_start_shots = total_shots;
            scene = 1;
            return;
        }
        return;
    }
    if (scene == 1 && evo_menu) {
        evo_update(pressed);
        return;
    }
    if (scene == 1 && !upgrade && hold94(pressed)) return;
    if (upgrade) {
        if (pressed & PSP_CTRL_UP) choice = (choice + OPTIONS - 1) % OPTIONS;
        if (pressed & PSP_CTRL_DOWN) choice = (choice + 1) % OPTIONS;
        if (pressed & PSP_CTRL_CROSS) {
            {
                int id = opts[choice];
                const char *what = stat93(id);
                apply(id);
                if (!IS_EVO(id)) pickup_show(2, id, name93(id), what); /* evolutions have their own banner */
            }
            upgrade = 0;
            if (dash_frames > 0) {
                dash_frames = 8;
                dash_cooldown = 55 - speed * 5;
            }
            if (xp >= need) {
                xp -= need;
                level++;
                hp = maxhp;
                need *= 1.2f;
                options();
            }
        }
        return;
    }
    if (pressed & PSP_CTRL_CROSS) pot_drink();
    unsigned int lr = pile_buttons(pressed);
    if (lr & PSP_CTRL_RTRIGGER) harvest_spin();
    if (lr & PSP_CTRL_LTRIGGER) {
        int step = 1, k;
        for (k = 1; k <= BOYOS; k++) {
            int n = (active_boyo + BOYOS + step * k) % BOYOS;
            if (recruited[n]) {
                active_boyo = n;
                buddy_x = px - 26;
                buddy_y = py + 24;
                break;
            }
        }
    }
    if (nav_map != map_id) nav_build();
    for (i = 0; i < BOYOS; i++)
        if (buddy_special_cooldown[i] > 0) buddy_special_cooldown[i]--;
    extras_tick();
    if (buddy_special_flash > 0) buddy_special_flash--;
    if (spfx_t > 0) spfx_t--;
    if (toast_t > 0) toast_t--;
    if (turret_flash > 0) turret_flash--;
    if (portal_cooldown > 0) portal_cooldown--;
    if (pick_t > 0) pick_t--;
    if (quest_done_t > 0) quest_done_t--;
    zone_time[map_id]++;
    if (gate_cooldown > 0) gate_cooldown--;
    if (bunker_cooldown > 0) bunker_cooldown--;
    hazards_update(dt);
    /* The D-pad walks too, whenever the stick is centred. */
    int padx = 0, pady = 0;
    if (p->Lx >= 105 && p->Lx <= 150 && p->Ly >= 105 && p->Ly <= 150) {
        padx = !!(p->Buttons & PSP_CTRL_RIGHT) - !!(p->Buttons & PSP_CTRL_LEFT);
        pady = !!(p->Buttons & PSP_CTRL_DOWN) - !!(p->Buttons & PSP_CTRL_UP);
    }
    if (dash_cooldown > 0) dash_cooldown--;
    if (pressed & PSP_CTRL_CIRCLE && dash_cooldown == 0) {
        dash_x = facing == 1 ? -1 : facing == 2 ? 1 : 0;
        dash_y = facing == 3 ? -1 : facing == 0 ? 1 : 0;
        if (p->Lx < 105)
            dash_x = -1;
        else if (p->Lx > 150)
            dash_x = 1;
        if (p->Ly < 105)
            dash_y = -1;
        else if (p->Ly > 150)
            dash_y = 1;
        if (padx || pady) {
            dash_x = padx;
            dash_y = pady;
        }
        {
            float dl = sqrtf(dash_x * dash_x + dash_y * dash_y);
            if (dl > 0) {
                dash_x /= dl;
                dash_y /= dl;
            }
        }
        dash_frames = 8;
        dash_cooldown = 55 - speed * 5;
    }
    if (p->Lx < 105)
        ax = -1;
    else if (p->Lx > 150)
        ax = 1;
    if (p->Ly < 105)
        ay = -1;
    else if (p->Ly > 150)
        ay = 1;
    if (padx || pady) {
        ax = padx;
        ay = pady;
    }
    l = sqrtf(ax * ax + ay * ay);
    walking = l > 0;
    if (l > 0) {
        ax /= l;
        ay /= l;
        if (fabsf(ax) > fabsf(ay))
            facing = ax > 0 ? 2 : 1;
        else
            facing = ay > 0 ? 0 : 3;
    }
    dash_ox = px;
    dash_oy = py;
    dash_sweep = dash_frames > 0;
    /* Resolve X and Y independently: walls stop movement, but allow sliding. */
    {
        float vx = dash_frames > 0 ? dash_x * 360 : ax * (92 + speed * 14) * (active_boyo == 5 ? 1.12f : 1.0f);
        float vy = dash_frames > 0 ? dash_y * 360 : ay * (92 + speed * 14) * (active_boyo == 5 ? 1.12f : 1.0f);
        float nx = px + vx * dt, ny = py + vy * dt;
        if (!blocked(nx - 7, py - 7) && !blocked(nx + 7, py + 7) && !blocked(nx + 7, py - 7) &&
            !blocked(nx - 7, py + 7))
            px = nx;
        if (!blocked(px - 7, ny - 7) && !blocked(px + 7, ny + 7) && !blocked(px + 7, ny - 7) &&
            !blocked(px - 7, ny + 7))
            py = ny;
        if (dash_frames > 0) dash_frames--;
    }
    /* Walk onto any Forest gateway to load its Boyo region. Each region has
       a return gate at the same central location. Only one map is active. */
    if (gate_cooldown == 0 && !boss_alive() && (ay < 0 || (dash_frames > 0 && dash_y < 0))) {
        int destination = -1;
        if (map_id == 0) {
            for (i = 0; i < BOYOS; i++)
                if (fabsf(px - gate_x[i]) < 16 && py > gate_y[i] - 24 && py < gate_y[i] - 14) {
                    destination = i + 1;
                    break;
                }
        } else if (fabsf(px - 2160) < 16 && py > 2048 - 24 && py < 2048 - 14)
            destination = 0;
        if (destination >= 0) {
            {
                int from = map_id - 1;
                map_id = destination;
                px = destination ? 2048 : from < BOYOS ? gate_x[from] : 2048;
                py = destination ? 2048 : from < BOYOS ? gate_y[from] + 46 : 2080;
            }
            gate_cooldown = 90;
            portal_cooldown = 90;
            dash_frames = 0;
            sc_t = 0; /* the scarecrow stays behind */
            if (map_id == 1 && !fortress_boss_defeated) fortress_boss_spawned = 0;
            memset(enemies, 0, sizeof(enemies));
            memset(shots, 0, sizeof(shots));
            memset(gems, 0, sizeof(gems));
            memset(effects, 0, sizeof(effects));
            memset(chests, 0, sizeof(chests));
            near_chest = open_chest = -1;
            boss_clear();
            zone_notice = 100;
            zone_now = -1;
            buddy_x = px - 26;
            buddy_y = py + 24;
            set_checkpoint();
            return;
        }
    }
    if (map_id == 0 && palace_open && fabsf(px - 2048) < 18 && py > 2048 - 20 && py < 2048 - 10 &&
        (ay < 0 || (dash_frames > 0 && dash_y < 0) || (pressed & PSP_CTRL_SQUARE))) {
        map_id = PALACE;
        px = 2048;
        py = 2360;
        gate_cooldown = 90;
        portal_cooldown = 90;
        dash_frames = 0;
        sc_t = 0;
        final_spawned = 0;
        final_dead = 0;
        memset(enemies, 0, sizeof(enemies));
        memset(shots, 0, sizeof(shots));
        memset(gems, 0, sizeof(gems));
        memset(effects, 0, sizeof(effects));
        memset(chests, 0, sizeof(chests));
        near_chest = open_chest = -1;
        boss_clear();
        hp = maxhp;
        zone_notice = 100;
        zone_now = -1;
        buddy_x = px - 26;
        buddy_y = py + 24;
        set_checkpoint();
        return;
    }
    {
        int z = zone_at(px, py);
        if (z != zone_now) {
            zone_now = z;
            zone_notice = 75;
        }
    }
    if (zone_notice > 0) zone_notice--;
    near_chest = -1;
    for (i = 0; i < CHESTS; i++)
        if (chests[i].on) {
            float dx = px - chests[i].x, dy = py - chests[i].y;
            if (dx * dx + dy * dy < 27 * 27) {
                reward_id = chest_reward(&chests[i]);
                award_chest(reward_id);
                toast_id = reward_id;
                toast_t = 100;
                chests[i].on = 0;
                near_chest = -1;
                break;
            }
            loot_pull(&chests[i].x, &chests[i].y);
        }
    if (map_id >= 1 && map_id <= BOYOS && bunker_cooldown == 0 && !boss_alive() &&
        (ay < 0 || (dash_frames > 0 && dash_y < 0)) && fabsf(px - campx[map_id - 1]) < 17 &&
        py > campy[map_id - 1] - 12 && py < campy[map_id - 1] - 4) {
        indoor_boyo = map_id - 1;
        bunker_ready = 0;
        quest_page = 0;
        scene = 7;
        px = campx[indoor_boyo];
        py = campy[indoor_boyo];
        room_enter(indoor_boyo);
        return;
    }
    nearcamp = nearpoi = -1;
    for (i = 0; i < BOYOS; i++)
        if (!camp_done[i] && challenge < 0 && (map_id == i + 1)) {
            float dx = px - campx[i], dy = py - campy[i];
            if (0) {
                nearcamp = i;
                if (pressed & PSP_CTRL_SQUARE) {
                    encounter = i;
                    if (map_id == i + 1) {
                        indoor_boyo = i;
                        scene = 7;
                        px = campx[i];
                        py = campy[i];
                    } else
                        scene = 2;
                    return;
                }
                break;
            }
        }
    orbs_update();
    update93();
    drops_update();
    if (nearcamp < 0 && near_chest < 0)
        for (i = 0; i < POIS; i++)
            if (!pois[i].used) {
                float dx = px - pois[i].x, dy = py - pois[i].y;
                if (pois[i].type == 0 && hp >= maxhp) continue; /* stays on the ground until needed */
                if (dx * dx + dy * dy < 27 * 27) {
                    nearpoi = i;
                    {
                        pois[i].used = 1;
                        pickup_show(1, pois[i].type,
                                    pois[i].type == 0   ? "HOT DOG THERMOS"
                                    : pois[i].type == 1 ? "POWER CRYSTAL"
                                                        : "HEART STONE",
                                    pois[i].type == 0   ? "FULL HEALTH"
                                    : pois[i].type == 1 ? "ALL DAMAGE +1"
                                                        : "MAX HEALTH +15");
                        if (pois[i].type == 0) {
                            hp = maxhp;
                            stat_n[ST_HOTDOGS]++;
                        }
                        if (pois[i].type == 1) stat_n[ST_CRYSTALS]++;
                        if (pois[i].type == 2) stat_n[ST_HEARTS]++;
                        if (pois[i].type == 1) damage++;
                        if (pois[i].type == 2) {
                            maxhp += 15;
                            hp += 15;
                        }
                        hp = CLAMP(hp, 0, maxhp);
                        nearpoi = -1;
                    }
                    break;
                }
                loot_pull(&pois[i].x, &pois[i].y);
            }
    if ((pressed & PSP_CTRL_SQUARE) && near_chest < 0 && nearcamp < 0 && nearpoi < 0) {
        int was = active_boyo >= 0 ? buddy_special_cooldown[active_boyo] : 1;
        boyo_special();
        if (active_boyo >= 0 && was == 0 && buddy_special_cooldown[active_boyo] > 0) show_tut(active_boyo);
    }
    {
        int cx = CLAMP((int)px / 64, 0, 63), cy = CLAMP((int)py / 64, 0, 63), ox, oy;
        for (oy = -2; oy <= 2; oy++)
            for (ox = -2; ox <= 2; ox++) {
                int nx = cx + ox, ny = cy + oy;
                if (nx >= 0 && nx < 64 && ny >= 0 && ny < 64 && ox * ox + oy * oy <= 5)
                    explored[map_id][ny * 64 + nx] = 1;
            }
    }
    if (frames % 15 == 0) update_navigation();
    if (frames % 30 == 0) {
        seconds++;
        if (map_id != 0) next_boss_time++;
    }
    if (map_id == 0) {
        if (seconds >= next_boss_time) {
            int type = (boss_wave % 3 == 0) ? 4 : (boss_wave % 3 == 1) ? 5 : 6;
            if (spawn_boss(type)) {
                boss_wave++;
                next_boss_time += 180;
            } else
                next_boss_time += 5;
        }
    } else if (map_id == 1 && !fortress_boss_spawned && !fortress_boss_defeated && !quest_done_t && recruited[0]) {
        if (spawn_boss(7)) {
            fortress_boss_spawned = 1;
            regional_boss_spawned[1] = 1;
        }
    } else if (map_id >= 2 && map_id <= 6 && !regional_boss_spawned[map_id] && !regional_boss_defeated[map_id] &&
               !quest_done_t && recruited[map_id - 1]) {
        if (spawn_boss(map_id + 6)) regional_boss_spawned[map_id] = 1;
    }
    if (map_id == PALACE && !final_spawned && py < 2190) {
        if (spawn_boss(FINAL)) {
            int k;
            for (k = 0; k < EN; k++)
                if (enemies[k].on && enemies[k].type == FINAL) {
                    enemies[k].x = 2048;
                    enemies[k].y = 1995;
                }
            final_spawned = 1;
            fb_intro = 90;
            memset(shots, 0, sizeof(shots));
        }
    }
    if (final_dead) {
        if (++final_dead > 75) {
            scene = 6;
            return;
        }
    }
    spawn += dt;
    {
        float sr = 1.25f - seconds / 600.0f;
        int alive = 0, most = 14 + seconds / 30, k;
        if (sr < 0.65f) sr = 0.65f;
        if (most > 26) most = 26;
        if (challenge >= 0 && map_id == challenge + 1) {
            sr = 0.7f;
            most = 26;
        }
        /* Jory's beacon: a real siege while Marc holds the circle, worse in the last third */
        if (challenge == 0 && map_id == 1 && quest_ready) {
            float dx = px - campx[0], dy = py - campy[0];
            if (dx * dx + dy * dy < 320 * 320) {
                float siege = quest_count * 3 >= challenge_targets[0] * 2 ? 0.35f : 0.45f;
                if (siege < sr) sr = siege;
                most = 34; /* EN is 48, so bosses still have room */
            }
        }
        if (map_id == PALACE && final_spawned) sr = 3.0f;
        for (k = 0; k < EN; k++)
            if (enemies[k].on && !ISBOSS(enemies[k].type)) alive++;
        if (spawn >= sr) {
            spawn = 0;
            if (alive < most) {
                spawn_enemy();
                if (alive + 1 < most && seconds > 90 && rf() < 0.15f) spawn_enemy();
            }
        }
    }
    fire += dt;
    if (evo93[6] && frames % 180 < 60) fire += dt;
    if (od_t > 0) fire += dt;
    if (active_boyo == 2) fire += dt * 0.25f;
    if (fire >= 0.75f / (1 + rate * 0.18f)) {
        fire = 0;
        fireat(0, 0);
        if (weapon[1] > 0) fireat(1, 0.22f);
        if (weapon[1] > 1) fireat(1, -0.22f);
        if (weapon[1] >= 3) fireat(1, 0.44f);
    }
    if (weapon[2] && frames % (80 - weapon[2] * 12) == 0) {
        int t = nearest(px, py, 150);
        if (t >= 0) {
            effect(px, py, enemies[t].x, enemies[t].y, 0);
            hit(t, 2 + weapon[2] + relic_lightning + relic_damage);
            if (weapon[2] >= 3) {
                int u = nearest(enemies[t].x + 20, enemies[t].y + 20, 100);
                if (u >= 0 && u != t) {
                    effect(enemies[t].x, enemies[t].y, enemies[u].x, enemies[u].y, 0);
                    hit(u, 1 + weapon[2]);
                }
            }
        }
    }
    if (weapon[3] && frames % turret_period() == 0) {
        int t = nearest(px, py, 220);
        if (t >= 0) {
            float gx = evo93[9] ? px : px + 24, gy = evo93[9] ? py - 22 : py + 2;
            effect(gx, gy, enemies[t].x, enemies[t].y, 3);
            turret_flash = 6;
            hit(t, 2 + weapon[3] + relic_turret + relic_damage);
            if (weapon[3] >= 3) {
                int u = nearest(px - 20, py - 20, 190);
                if (u >= 0 && u != t) {
                    effect(gx, gy, enemies[u].x, enemies[u].y, 3);
                    hit(u, 2 + weapon[3]);
                }
            }
        }
    }
    if (active_boyo >= 0 && recruited[active_boyo]) {
        float targetx = px - 27, targety = py + 23, dx, dy, d, mdx = buddy_x - px, mdy = buddy_y - py;
        /* A boss within 300 of Marc comes first. The extra 20 stops him dithering at the edge. */
        int t = -1, chase = 0, boss = near_boss(px, py, buddy_out > 0 ? 320 : 300);
        float leash_r, bossx = 0, bossy = 0;
        if (buddy_out > 0) buddy_out--;
        if (boss >= 0) {
            if (boyo_route(boss, &bossx, &bossy)) buddy_out = 90;
            chase = buddy_out > 70; /* keeps going for a moment if he loses the way */
        }
        /* Always leash to Marc, not to the current enemy target. After a boss he has time to walk back. */
        leash_r = buddy_out > 0 ? 420 : 200;
        if (mdx * mdx + mdy * mdy > leash_r * leash_r) {
            buddy_x = px - 27;
            buddy_y = py + 23;
        } else if (chase) {
            targetx = bossx;
            targety = bossy;
        } else if (mdx * mdx + mdy * mdy < 115 * 115) {
            t = nearest(buddy_x, buddy_y, 145);
            if (t >= 0) {
                float ex = enemies[t].x - px, ey = enemies[t].y - py;
                if (ex * ex + ey * ey < 160 * 160) {
                    targetx = enemies[t].x - 18;
                    targety = enemies[t].y + 12;
                }
            }
        }
        dx = targetx - buddy_x;
        dy = targety - buddy_y;
        d = sqrtf(dx * dx + dy * dy);
        jory_move = d > 1.2f;
        if (d > 1.2f) {
            if (fabsf(dx) > fabsf(dy))
                jory_face = dx > 0 ? 1 : 3;
            else
                jory_face = dy < 0 ? 2 : 0;
        } else
            jory_face = 0;
        if (d > 3) {
            float step = CLAMP(d, 0, 5.4f);
            if (!blocked(buddy_x + dx / d * step, buddy_y)) buddy_x += dx / d * step;
            if (!blocked(buddy_x, buddy_y + dy / d * step)) buddy_y += dy / d * step;
        }
        if (frames % (active_boyo == 1 ? 22 : active_boyo == 2 ? 28 : active_boyo == 5 ? 24 : 34) == 0) {
            float range = active_boyo == 4 ? 205 : active_boyo == 2 ? 190 : 135, limit = 210;
            /* the boss he's after, or else another one in range, or else anything */
            t = near_boss(buddy_x, buddy_y, range);
            if (boss >= 0) {
                float bx = enemies[boss].x - buddy_x, by = enemies[boss].y - buddy_y;
                if (bx * bx + by * by < range * range) t = boss;
            }
            if (t >= 0) {
                float bx = enemies[t].x - px, by = enemies[t].y - py;
                if (bx * bx + by * by < 340 * 340)
                    limit = 340;
                else
                    t = -1;
            }
            if (t < 0) t = nearest(buddy_x, buddy_y, range);
            if (t >= 0) {
                float ex = enemies[t].x - px, ey = enemies[t].y - py;
                if (ex * ex + ey * ey < limit * limit) {
                    float dmg = active_boyo == 0   ? 8
                                : active_boyo == 1 ? 6
                                : active_boyo == 2 ? 7
                                : active_boyo == 3 ? 5
                                : active_boyo == 4 ? 7
                                                   : 9;
                    effect(buddy_x, buddy_y, enemies[t].x, enemies[t].y, active_boyo == 2 ? 0 : 1);
                    hit(t, lscale(dmg + relic_damage));
                    if (active_boyo == 3) {
                        int j;
                        for (j = 0; j < EN; j++)
                            if (j != t && enemies[j].on) {
                                float a = enemies[j].x - buddy_x, b = enemies[j].y - buddy_y;
                                if (a * a + b * b < 65 * 65) hit(j, 2);
                            }
                    }
                }
            }
        }
    }
    if (wave_time > 0) {
        float radius = wave_time * 9.0f;
        for (i = 0; i < EN; i++)
            if (enemies[i].on && !wave_hit[i]) {
                float dx = enemies[i].x - wave_x, dy = enemies[i].y - wave_y;
                if (dx * dx + dy * dy < radius * radius) {
                    wave_hit[i] = 1;
                    hit(i, lscale(enemies[i].type >= 4 ? 12 : 18));
                }
            }
        wave_time++;
        if (wave_time > 29) wave_time = 0;
    }
    if (sky_time > 0) sky_time--;
    for (i = 0; i < 24; i++)
        if (effects[i].life > 0) effects[i].life--;
    if (regen && frames % 90 == 0) hp = CLAMP(hp + regen, 0, maxhp);
    if (hurt > 0) hurt -= dt;
    for (i = 0; i < EN; i++)
        if (enemies[i].on) {
            float dx = px - enemies[i].x, dy = py - enemies[i].y, d2 = dx * dx + dy * dy, d, vx, vy;
            if (!ISBOSS(enemies[i].type) && (fabsf(dx) > 300 || fabsf(dy) > 210)) {
                leash(&enemies[i]);
                continue;
            }
            if (ISBOSS(enemies[i].type)) {
                d = sqrtf(d2);
                if (enemies[i].type == FINAL)
                    final_step(i, dt);
                else
                    boss_step(i, dt);
                if (d < (enemies[i].type == FINAL ? (fb_act == F_SLAM ? 0 : 42) : 30) && hurt <= 0 &&
                    dash_frames == 0) {
                    hp -= god_mode ? 0 : absorb93(15 + CLAMP((boss_lv[i] - 1) * 0.7f, 0, 20));
                    hurt = 0.65f;
                    if (hp <= 0) player_down();
                }
                continue;
            }
            d = sqrtf(d2);
            vx = (enemies[i].type == 1    ? 53
                  : enemies[i].type == 2  ? 26
                  : enemies[i].type == 3  ? 21
                  : enemies[i].type >= 13 ? ((enemies[i].type - 13) % 3 == 0   ? 56
                                             : (enemies[i].type - 13) % 3 == 1 ? 34
                                                                               : 23)
                                          : 38) *
                 dt;
            vx *= pad_slow(i);
            if (!decoy_pull(&enemies[i], vx)) nav_move(&enemies[i], vx);
            (void)vy;
            if (d < (enemies[i].type >= 4   ? 29
                     : enemies[i].type == 3 ? 23
                     : enemies[i].type == 2 ? 18
                                            : 14) &&
                hurt <= 0 && dash_frames == 0) {
                hp -= god_mode ? 0 : absorb93(10);
                hurt = 0.65f;
                if (hp <= 0) player_down();
            }
        }
    for (i = 0; i < SHOTS; i++)
        if (shots[i].on) shot_step(i, dt);
    if (dash_sweep) dash_collect();
    for (i = 0; i < GEMS; i++)
        if (gems[i].on) {
            float dx = px - gems[i].x, dy = py - gems[i].y, d = sqrtf(dx * dx + dy * dy);
            if (d > 900) {
                gems[i].on = 0;
                continue;
            }
            if (d < 14) {
                gems[i].on = 0;
                xp += gems[i].value;
                total_xp_collected += gems[i].value;
                if (!upgrade && xp >= need) {
                    xp -= need;
                    level++;
                    hp = maxhp;
                    need *= 1.2f;
                    options();
                }
            } else if (d < magnet && d > 0.1f) {
                float speedgem = 240 + speed * 15;
                if (speedgem < 92 + speed * 14 + 80) speedgem = 92 + speed * 14 + 80;
                gems[i].x += dx / d * speedgem * dt;
                gems[i].y += dy / d * speedgem * dt;
            }
        }
    quest_update();
    if (challenge >= 0 && challenge_progress() >= challenge_targets[challenge]) {
        challenge_done = challenge;
        quest_done_t = 150;
        recruit_boyo(challenge);
    }
    if (challenge_complete_notice > 0) challenge_complete_notice--;
}
