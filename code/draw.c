// Bunker conversations, and drawing each frame.
// Part of main.c, which includes these files in order.

static void au_overlay(void);
static void god_overlay(void);

/* ---- v0.91: Marc has notes for Jory keen ---- */
static const char *jory_jabs[] = {"Looking a little out of breath there Jory keen",
                                  "Get your paddle in the water!",
                                  "Does that come in mens?",
                                  "Any day now, Jory keen.",
                                  "My scarecrow puts in more work than that.",
                                  "Was that your best swing, boyo?",
                                  "Less planning, more hitting, Jory keen.",
                                  "Is this phase one of helping?"};
#define JABS ((int)(sizeof(jory_jabs) / sizeof(jory_jabs[0])))
static int jab_wait = 150, jab_show = 0, jab_line = -1;

static void jab_hud(void) {
    int w, x, y;
    const char *t;
    if (!recruited[0] || active_boyo != 0) {
        if (!recruited[0]) {
            jab_wait = 150;
            jab_line = -1;
        }
        if (jab_wait < 150) jab_wait = 150;
        jab_show = 0;
        return;
    }
    if (jab_show <= 0) {
        if (--jab_wait > 0) return;
        /* the three originals in order first, then any but the last one */
        if (jab_line < 0)
            jab_line = 0;
        else if (jab_line < 2)
            jab_line++;
        else
            jab_line = (jab_line + 1 + rnd() % (JABS - 1)) % JABS;
        jab_show = 110;
        jab_wait = 750 + rnd() % 450;
    }
    jab_show--;
    t = jory_jabs[jab_line];
    w = (int)strlen(t) * 6 + 12;
    x = (int)(px - camx) - w / 2;
    y = (int)(py - camy) - 48;
    x = CLAMP(x, 4, SW - w - 4);
    y = CLAMP(y, 70, 200);
    rect(x - 2, y - 2, w + 4, 18, 0xff20141c);
    rect(x, y, w, 14, 0xfff4f4f4);
    rect((int)(px - camx) - 3, y + 16, 6, 4, 0xfff4f4f4);
    text(x + 6, y + 4, t, 1, 0xff20141c);
}

static void room_face(int who, int x, int y) {
    rect(x - 3, y - 3, 102, 126, 0xff140c10);
    rect(x - 2, y - 2, 100, 124, C_GOLD);
    art_sprite(nf90_face, 512, 256, (who % 5) * 96, (who / 5) * 120, 96, 120, x, y, 96, 120);
}

static void room_chat(int who, const char *name, const char *a, const char *b, const char *c, const char *hint) {
    panel(108, 190, 366, 78, C_GOLD);
    room_face(who, 8, 148);
    stext(120, 200, name, 1, C_GOLD);
    stext(120, 211, a, 1, 0xffffffff);
    stext(120, 222, b, 1, 0xffffffff);
    stext(120, 233, c, 1, 0xffffffff);
    stext(120, 253, hint, 1, C_CYAN);
}

static void room_marc_line(const char *t) {
    char a[64], b[64];
    int n = (int)strlen(t), cut = n;
    if (n > 54) {
        cut = 54;
        while (cut > 20 && t[cut] != ' ') cut--;
    }
    snprintf(a, sizeof(a), "%.*s", cut, t);
    snprintf(b, sizeof(b), "%s", cut < n ? t + cut + 1 : "");
    panel(108, 190, 366, 78, C_CYAN);
    rect(5, 145, 102, 126, 0xff140c10);
    rect(6, 146, 100, 124, C_CYAN);
    art_sprite(nf90_marc, 512, 256, 384, 0, 96, 120, 8, 148, 96, 120);
    stext(120, 200, "MARC", 1, C_CYAN);
    stext(120, 213, a, 1, 0xffffffff);
    stext(120, 225, b, 1, 0xffffffff);
    stext(120, 253, "X CLOSE", 1, C_DIM);
}

/* full size, to match Marc: Jeremy's boots are a little lower in his frame */
static void room_boyo(const Room *r, int who) {
    halo(r->bx, r->by, 10, 0x60000000);
    boyo_sized(r->bx, r->by - (who == 4 ? 47 : 46), who, 32, 48);
}

static void room_scene(void) {
    const unsigned int *pic[7] = {nf90_w0, nf90_w1, nf90_w2, nf90_w3, nf90_w4, nf90_w5, nf90_w6};
    const Room *r = &rooms92[rm];
    int who = indoor_boyo, f = facing, w = walking, boyo_first;
    art_sprite(pic[rm], 512, 512, 0, 0, 480, 272, 0, 0, 480, 272);
    boyo_first = r->bx >= 0 && r->by <= rmy;
    if (boyo_first) room_boyo(r, who);
    facing = rm_face;
    walking = rm_walk;
    halo(rmx, rmy, 10, 0x60000000);
    hero(rmx, rmy - 15);
    facing = f;
    walking = w;
    if (r->bx >= 0 && !boyo_first) room_boyo(r, who);
    stext(8, 6, rm == 6 ? "SUPER SECRET BACK ROOM" : campnames[who], 1, C_GOLD);
    if (!rm_box) {
        stext(8, 260, rm == 6 ? "SQUARE OR WALK OUT: BACK" : "SQUARE OR WALK OUT: LEAVE", 1, C_DIM);
        if (rm_near >= 0) {
            float x = 240, y = 0;
            if (rm_near == 100) {
                x = r->bx;
                y = r->by - 60;
            } else {
                const Box *b = &r->spot[rm_near];
                x = (b->x0 + b->x1) / 2;
                y = b->y0 + 8;
            }
            y += sinf(frames * 0.2f) * 2;
            tri(x - 7, y - 2, x + 7, y - 2, x, y + 9, 0xff140c10);
            tri(x - 5, y - 1, x + 5, y - 1, x, y + 6, C_GOLD);
            ctext(240, 246, rm_near == 100 ? "X TALK" : "X LOOK", 1, 0xffffffff);
        }
        if (quest_page == 3 && challenge < 0 && !recruited[who])
            ctext(240, 6, "QUEST ACCEPTED - HEAD OUTSIDE", 1, C_GREEN);
        return;
    }
    if (rm_box == BOX_LINE) {
        if (rm_payoff == 2)
            room_marc_line("Looks good in here, Jer.");
        else
            room_marc_line(life_note ? "A spare life, taped inside the fridge. +1 LIFE, Cam." : r->line[rm_spot]);
        return;
    }
    if (rm_box == BOX_JER) {
        room_chat(4, names[4], "...Yeah. Don't make it a thing.", "", "", "X CLOSE");
        return;
    }
    if (recruited[who])
        room_chat(who, names[who], boyo_after[who], "", "", "X CLOSE");
    else if (challenge >= 0) {
        char b[64];
        snprintf(b, sizeof(b), challenge == who ? "We're not done out there yet." : "Finish the job for %s first.",
                 names[challenge]);
        room_chat(who, names[who], b, "", "", "X CLOSE");
    } else if (quest_page < 3)
        room_chat(who, names[who], quest_story[who][quest_page][0], quest_story[who][quest_page][1],
                  quest_story[who][quest_page][2],
                  quest_page < 2 ? "X NEXT     O CLOSE" : "X ACCEPT QUEST     O CLOSE");
    else
        room_chat(who, names[who], "Quest accepted. Head outside when you're ready.", "", "", "X CLOSE");
}

static void draw(void) {
    int i;
    char buf[80];
    camx = CLAMP(px - 240, 0, WORLD - SW);
    camy = CLAMP(py - 145, 0, WORLD - SH);
    sceGuStart(GU_DIRECT, list);
    sceGuClearColor(0xff10131c);
    sceGuClear(GU_COLOR_BUFFER_BIT);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_TEXTURE_2D); /* NIGHTFALL_V064_PERFORMANCE */
    terrain_art();
    palace_gate();
    {
        float cx = 2048 - camx, cy = 2048 - camy;
        if (map_id == 0 && cx > -140 && cx < SW + 140 && cy > -140 && cy < SH + 140) {
            art_sprite(nf76_palace, 256, 256, 0, 0, 256, 256, cx - 90, cy - 140, 180, 180);
        }
    }
    if (0) {
        int gx, gy;
        for (gy = (int)camy / 96; gy < ((int)camy + SH) / 96 + 2; gy++)
            for (gx = (int)camx / 96; gx < ((int)camx + SW) / 96 + 2; gx++) {
                float wx = gx * 96 + 48, wy = gy * 96 + 48, x = wx - camx, y = wy - camy;
                if (!blocked(wx, wy) && hash(gx + 91, gy + 47) % 5 == 0) {
                    rect(x - 19, y - 11, 38, 21, 0xff252d38);
                    rect(x - 16, y - 8, 32, 13, 0xff606c78);
                    rect(x - 16, y + 4, 32, 4, 0xffc9a45c);
                    rect(x - 12, y - 4, 5, 6, 0xffa8c8dc);
                    rect(x + 7, y - 4, 5, 6, 0xffa8c8dc);
                }
            }
    }
    /* Distinct walk-on gates, including the Forest's six destinations. */
    {
        int g, first = map_id == 0 ? 0 : 0, last = map_id == 0 ? BOYOS : 1;
        for (g = first; g < last; g++) {
            float wx = map_id == 0 ? gate_x[g] : 2160, wy = map_id == 0 ? gate_y[g] : 2048;
            float x = wx - camx, y = wy - camy;
            if (x < -60 || x > SW + 60 || y < -50 || y > SH + 70) continue;
            /* NIGHTFALL_V069: visual geometry replaced in v075 */

            /* Visual gateway uses the same south-facing threshold as the existing trigger. */
            {
                int region = map_id ? (map_id > BOYOS ? 0 : map_id - 1) : g;
                art_sprite(recruited[region] ? nf90_gates2 : nf_v075_gates, 512, 256, (region % 4) * 128,
                           (region / 4) * 128, 128, 128, x - 56, y - 68, 112, 116);
            }
            stext((int)x - 16, (int)y - 78, map_id ? "FOREST" : recruited[g] ? names[g] : "????", 1, 0xffffffff);
        }
    }
    if (map_id == 3) {
        float bx = campx[2] - camx, by = campy[2] - camy;
        if (bx > -100 && bx < SW + 100 && by > -100 && by < SH + 120) {
            art_sprite(nf78_bunker, 256, 256, 0, 0, 256, 256, bx - 76, by - 116, 152, 152);
            if (!recruited[2]) boyo(bx + 90, by + 44, 2);
        }
    }
    if (map_id == PALACE) {
        float x = 2048 - camx, y = 1920 - camy;
        if (x > -220 && x < SW + 220 && y > 0 && y < SH + 400)
            art_sprite(nf87_bunker, 256, 256, 0, 0, 256, 256, x - 200, y - 398, 400, 400);
    } else if (NF81_ZONE(map_id)) {
        float bx = campx[map_id - 1] - camx, by = campy[map_id - 1] - camy;
        if (bx > -100 && bx < SW + 100 && by > -100 && by < SH + 120) {
            art_sprite(nf81_zone()->bunker, 256, 256, 0, 0, 256, 256, bx - 76, by - 116, 152, 152);
            if (!recruited[map_id - 1]) boyo(bx + 90, by + 44, map_id - 1);
        }
    }
    if (0) {
        float x = campx[map_id - 1] - camx, y = campy[map_id - 1] - camy;
        if (x > -90 && x < SW + 90 && y > -90 && y < SH + 90) {
            rect(x - 42, y - 45, 84, 77, 0xff24232e);
            rect(x - 38, y - 40, 76, 72, region_floor[map_id]);
            rect(x - 38, y - 40, 76, 9, region_trim[map_id]);
            rect(x - 12, y - 6, 24, 26, 0xff171b28);
            rect(x - 8, y - 3, 16, 35, 0xff0d111b);
            rect(x - 11, y - 5, 3, 37, region_trim[map_id]);
            rect(x + 8, y - 5, 3, 37, region_trim[map_id]);
            if (map_id == 3) {
                rect(x + 24, y - 69, 7, 31, 0xff728b9a);
                crystal(x + 27, y - 71, 0xff73f3ff);
            }
            if (map_id == 4) {
                rect(x - 50, y - 51, 12, 76, 0xff44354e);
                crystal(x - 44, y - 57, 0xffb36aff);
            }
            if (map_id == 5) {
                rect(x - 53, y - 56, 10, 80, 0xff584b39);
                rect(x - 66, y - 63, 36, 12, 0xff4e825b);
            }
            if (map_id == 6) {
                rect(x + 25, y - 51, 3, 43, 0xffe7e7e7);
                rect(x + 28, y - 51, 20, 12, 0xff81bbdc);
            }
        }
    }
    for (i = 0; i < POIS; i++)
        if (!pois[i].used) {
            float x = pois[i].x - camx, y = pois[i].y - camy;
            if (x > -30 && x < SW + 30 && y > 20 && y < SH + 30) drawpoi(x, y, pois[i].type);
        }
    for (i = 0; i < CHESTS; i++)
        if (chests[i].on) {
            float x = chests[i].x - camx, y = chests[i].y - camy;
            if (x > -20 && x < SW + 20 && y > 20 && y < SH + 20) {
                halo(x, y + 9, 13, 0x60000000);
                art_sprite(nf90_ui, 512, 256, 112, 0, 32, 32, x - 22 + sinf(frames * 0.2f) * 1.5f, y - 26, 44, 44);
                art_sprite(nf90_ui, 512, 256, 80, 0, 32, 32, x - 16, y - 20 + sinf(frames * 0.15f) * 2.0f, 32, 32);
            }
        }
    for (i = 0; i < GEMS; i++)
        if (gems[i].on) {
            float gx = gems[i].x - camx, gy = gems[i].y - camy;
            int val = gems[i].value;
            if (gx < -15 || gx > SW + 15 || gy < 20 || gy > SH + 15) continue;
            crystal(gx, gy, val >= 20 ? 0xff69a7ff : val >= 5 ? 0xff45eaff : val >= 3 ? 0xff42e89a : 0xfff0f8ff);
            if (val >= 3) rect(gx - 3, gy - 7, 6, 2, 0xff35eaff);
            if (val >= 5) rect(gx - 5, gy - 2, 10, 2, 0xffffdc66);
            if (val >= 5) rect(gx - 3, gy + 5, 6, 2, 0xffffffff);
        }
    quest_world();
    draw_warnings();
    draw_final_ground();
    pad_draw();
    draw93_ground();
    drops_draw();
    orbs_draw();
    for (i = 0; i < EN; i++)
        if (enemies[i].on) {
            float x = enemies[i].x - camx, y = enemies[i].y - camy - boss_lift(i);
            int t = enemies[i].type;
            spr_flash = flash92[i] > 3;
            spr_shade = on_pad(i) ? 0xffff80e0 : 0;
            if (x < -70 || x > SW + 70 || y < 20 || y > SH + 110) continue;
            /* Regional mobs keep their own palette at every camera distance. */
            /* Facing comes from the direction the enemy is chasing Marc.
               Atlas rows: down/up/left/right. All enemy gameplay stays unchanged. */
            if (NF81_ZONE(map_id) && ((t >= 13 && t <= 31) || (t >= 8 && t <= 12))) {
                const NF81Zone *z = nf81_zone();
                int col = t == FINAL ? 3 : t >= 13 ? (t - 13) % 3 : 3, row;
                float dx = look_x(i) - enemies[i].x, dy = look_y(i) - enemies[i].y;
                float w = col == 0   ? 30
                          : col == 1 ? 36
                          : col == 2 ? 42
                                     : 84,
                      h = col == 0   ? 34
                          : col == 1 ? 42
                          : col == 2 ? 48
                                     : 92;
                if (t == FINAL) {
                    w = 132;
                    h = 146;
                    if (fb_act == F_THRUST && fb_t < FB_FIRE) {
                        x += sinf(fb_t * 0.9f) * 9;
                        h -= fabsf(sinf(fb_t * 0.9f)) * 14;
                    }
                }
                if (fabsf(dx) > fabsf(dy))
                    row = dx < 0 ? 2 : 3;
                else
                    row = dy < 0 ? 1 : 0;
                if (t == FINAL) row = dy < -60 ? 1 : 0;
                if (z->flyers & (1 << col)) {
                    float hover = sinf((frames + i * 7) * 0.25f) * 3.0f;
                    art_sprite(z->dirs, 512, 512, col * 128, row * 128, 128, 128, x - w / 2, y - h * 0.76f + hover, w,
                               h);
                } else {
                    int pace = col == 0 ? 3 : col == 1 ? 6 : col == 2 ? 7 : 9;
                    nf77_walk(z->dirs, 512, 512, col * 128, row * 128, col == 0 ? 84 : 90, x - w / 2, y - h * 0.72f, w,
                              h, (frames / pace + i) & 3);
                }
                continue;
            }
            if (map_id == 3 && ((t >= 16 && t <= 18) || t == 9)) {
                int col = t == 9 ? 3 : t - 16, row;
                float dx = look_x(i) - enemies[i].x, dy = look_y(i) - enemies[i].y;
                if (fabsf(dx) > fabsf(dy))
                    row = dx < 0 ? 2 : 3;
                else
                    row = dy < 0 ? 1 : 0;
                if (col == 0) { /* the wisp hovers and flickers instead of walking */
                    float hover = sinf((frames + i * 7) * 0.25f) * 3.0f, pulse = ((frames / 3 + i) & 1) ? 1.5f : 0.0f;
                    art_sprite(nf78_dirs, 512, 512, 0, row * 128, 128, 128, x - 14 - pulse / 2, y - 25 + hover - pulse,
                               28 + pulse, 32 + pulse);
                } else {
                    float w = col == 1 ? 36 : col == 2 ? 42 : 84, h = col == 1 ? 42 : col == 2 ? 48 : 92;
                    int pace = col == 1 ? 6 : col == 2 ? 7 : 9;
                    nf77_walk(nf78_dirs, 512, 512, col * 128, row * 128, 90, x - w / 2, y - h * 0.72f, w, h,
                              (frames / pace + i) & 3);
                }
                continue;
            }
            if ((map_id == 0 && (t >= 0 && t <= 6)) ||
                (map_id == 1 && ((t >= 0 && t <= 3) || (t >= 13 && t <= 15) || t == 7))) {
                int col = 0, row = 0;
                float w = 28, h = 32;
                const unsigned int *atlas = map_id == 0 ? nf_forest_directional : nf_fortress_directional;
                float dx = look_x(i) - enemies[i].x, dy = look_y(i) - enemies[i].y;
                if (fabsf(dx) > fabsf(dy))
                    row = dx < 0 ? 2 : 3;
                else
                    row = dy < 0 ? 1 : 0;
                if (map_id == 0) {
                    col = t == 0 || t == 1 ? 0 : t == 2 ? 1 : t == 3 ? 2 : 3;
                } else {
                    col = t == 0 || t == 1 || t == 13 ? 0 : t == 2 || t == 14 ? 1 : t == 3 || t == 15 ? 2 : 3;
                }
                if (col == 1) {
                    w = 34;
                    h = 40;
                } else if (col == 2) {
                    w = 40;
                    h = 46;
                } else if (col == 3) {
                    w = 70;
                    h = 78;
                }
                if (map_id == 0 && (t == 5 || t == 6)) {
                    nf77_walk(nf76_bosses, 256, 512, (t - 5) * 128, row * 128, 90, x - 35, y - 56, 70, 78,
                              (frames / 9 + i) & 3);
                } else {
                    int pace = col == 0 ? 3 : col == 1 ? 6 : col == 2 ? 7 : 9;
                    nf77_walk(atlas, 512, 512, col * 128, row * 128, col == 0 ? 80 : 90, x - w / 2, y - h * 0.72f, w, h,
                              (frames / pace + i) & 3);
                }
                continue;
            }
            if (t >= 13 && t <= 27) { /* Zone-specific creature silhouettes. */
                int region = (t - 13) / 3 + 2, variant = (t - 13) % 3;
                unsigned int c = region_trim[region];
                if (variant == 0)
                    c = 0xffa8d8e8;
                else if (variant == 2)
                    c = 0xffc8a5ee;
                if (variant == 0) {
                    rect(x - 6, y - 7, 12, 13, c);
                    rect(x - 3, y + 6, 6, 4, 0xff242838);
                } else if (variant == 1) {
                    rect(x - 11, y - 10, 22, 19, 0xff252938);
                    rect(x - 8, y - 12, 16, 17, c);
                } else {
                    rect(x - 14, y - 15, 28, 27, 0xff252938);
                    rect(x - 11, y - 17, 22, 26, c);
                }
                crystal(x, y - 15, c);
                rect(x - 5, y - 3, 3, 3, 0xff101720);
                rect(x + 3, y - 3, 3, 3, 0xff101720);
            } else if (t == 0) { /* Crystal crawler */
                rect(x - 7, y - 3, 14, 8, 0xff33417f);
                crystal(x, y - 6, 0xff278bef);
                rect(x - 5, y + 4, 3, 3, 0xff575064);
                rect(x + 3, y + 4, 3, 3, 0xff575064);
            } else if (t == 1) { /* Fast red wisp */
                disk(x, y, 5, 0xff4646d8);
                rect(x - 2, y - 2, 4, 4, 0xffa8c8ff);
                rect(x - 1, y + 5, 2, 3, 0xff4646d8);
            } else if (t >= 8 && t <= 12) { /* Region boss */
                unsigned int c = region_trim[t - 6];
                rect(x - 24, y - 23, 48, 47, 0xff202334);
                rect(x - 19, y - 20, 38, 38, c);
                rect(x - 13, y - 8, 8, 6, 0xff121820);
                rect(x + 5, y - 8, 8, 6, 0xff121820);
                crystal(x, y - 26, 0xffe3f5ff);
                rect(x - 20, y + 21, 13, 8, 0xff303747);
                rect(x + 7, y + 21, 13, 8, 0xff303747);
            } else if (t == 7) { /* Fortress Siege Golem */
                rect(x - 25, y - 24, 50, 48, 0xff252c3d);
                rect(x - 21, y - 20, 42, 34, 0xff697385);
                rect(x - 15, y - 14, 30, 12, 0xff8b969e);
                rect(x - 12, y - 2, 7, 6, 0xff58e9ff);
                rect(x + 5, y - 2, 7, 6, 0xff58e9ff);
                rect(x - 23, y + 20, 16, 8, 0xff343948);
                rect(x + 7, y + 20, 16, 8, 0xff343948);
                crystal(x, y - 25, 0xffb36aff);
            } else if (t == 6) { /* Secret Coconut Man */
                disk(x, y, 25, 0xff366a8c);
                disk(x - 4, y - 5, 20, 0xff578eaa);
                rect(x - 11, y - 7, 7, 7, 0xff121820);
                rect(x + 5, y - 7, 7, 7, 0xff121820);
                rect(x - 5, y + 7, 10, 4, 0xff222b39);
                crystal(x, y - 25, 0xff8bf78b);
            } else if (t >= 4) { /* Two timed crystal bosses */
                unsigned int body = t == 4 ? 0xff7441a0 : 0xff3e6c96;
                rect(x - 22, y - 21, 44, 42, body);
                rect(x - 17, y - 26, 34, 10, 0xffb27adf);
                crystal(x, y - 25, t == 4 ? 0xffef6cff : 0xff79eaff);
                rect(x - 12, y - 7, 7, 6, 0xffe8faff);
                rect(x + 5, y - 7, 7, 6, 0xffe8faff);
                rect(x - 17, y + 21, 12, 7, 0xff39344e);
                rect(x + 5, y + 21, 12, 7, 0xff39344e);
            } else if (t == 3) { /* Rare giant */
                rect(x - 16, y - 16, 32, 32, 0xff365c77);
                crystal(x, y - 18, 0xffb75bea);
                rect(x - 9, y - 4, 5, 5, 0xffa9ffff);
                rect(x + 4, y - 4, 5, 5, 0xffa9ffff);
            } else { /* Slow amber brute */
                rect(x - 10, y - 8, 20, 17, 0xff355c91);
                rect(x - 8, y - 11, 16, 5, 0xff65bde4);
                rect(x - 7, y + 9, 5, 4, 0xff34445c);
                rect(x + 2, y + 9, 5, 4, 0xff34445c);
                rect(x - 4, y - 3, 3, 3, 0xffb6faff);
                rect(x + 2, y - 3, 3, 3, 0xffb6faff);
            }
        }
    spr_shade = 0;
    for (i = 0; i < SHOTS; i++)
        if (shots[i].on) {
            float x = shots[i].x - camx, y = shots[i].y - camy;
            if (x >= -15 && x <= SW + 15 && y >= 20 && y <= SH + 15)
                {
                    if (evo93[2] || weapon[1] >= 3) {
                        float tx = shots[i].vx, ty = shots[i].vy, len = sqrtf(tx * tx + ty * ty);
                        if (len > 0) {
                            tx /= len;
                            ty /= len;
                            disk(x - tx * 9, y - ty * 9, 4, 0x90ff50d0u);
                            disk(x - tx * 16, y - ty * 16, 2.5f, 0x60ff50d0u);
                        }
                        halo(x, y, 10, 0x80ff40c0u);
                        spr_shade = 0xffff70f0;
                    }
                    art_sprite(nf90_ui, 512, 256, ((frames / 2 + i) & 3) * 16, 0, 16, 16, x - 8, y - 8, 16, 16);
                    spr_shade = 0;
                }
        }
    /* Visible lightning, turret bolts and short hit flashes. */
    for (i = 0; i < 12; i++)
        if (effects[(i + frames) % 24].life > 0) {
            Effect *f = &effects[(i + frames) % 24];
            float x = f->x1 - camx, y = f->y1 - camy, ex = f->x2 - camx, ey = f->y2 - camy;
            if ((x < -50 && ex < -50) || (x > SW + 50 && ex > SW + 50) || (y < -50 && ey < -50) ||
                (y > SH + 50 && ey > SH + 50))
                continue;
            if (f->kind == 2) {
                rect(x - 3, y - 3, 6, 4, 0xffa8ffff);
                continue;
            }
            if (f->kind == 0) {
                zap(x, y, ex, ey, (evo93[8] || weapon[2] >= 3) ? 4.0f : 2.5f, (evo93[8] || weapon[2] >= 3) ? 0xc0ff40c0u : 0x80ffd060u, i * 3);
                if (evo93[8] || weapon[2] >= 3) halo(ex, ey, 15, 0x90ff40c0u);
                spr_shade = (evo93[8] || weapon[2] >= 3) ? 0xffff70f0 : 0;
                icon(3, 128, ex - 12, ey - 12, 24);
                spr_shade = 0;
            } else if (f->kind == 3) {
                zap(x, y, ex, ey, (evo93[9] || weapon[3] >= 3) ? 3.5f : 2.0f, (evo93[9] || weapon[3] >= 3) ? 0xc0ff40c0u : 0x9030b0ffu, i * 5);
                if (evo93[9] || weapon[3] >= 3) halo(ex, ey, 13, 0x90ff40c0u);
                spr_shade = (evo93[9] || weapon[3] >= 3) ? 0xffff70f0 : 0;
                icon(3, 128, ex - 9, ey - 9, 18);
                spr_shade = 0;
            } else {
                blend_on();
                stroke(x, y, ex, ey, 6, 0x70ffd860);
                blend_off();
                stroke(x, y, ex, ey, 2, 0xffffffff);
                rect(ex - 3, ey - 3, 6, 6, 0xffffffff);
            }
        }
    spr_flash = 0;
    if (weapon[3] > 0 && !evo93[9]) { /* the super turret rides on Marc instead */
        int tier = weapon[3] >= 5 ? 2 : weapon[3] >= 3 ? 1 : 0;
        float x = px - camx + 24, y = py - camy + 10;
        halo(x, y + 12, 13, 0x50000000);
        if (turret_flash) halo(x, y - 8, 15, 0x9040e0ff);
        art_sprite(nf90_ui, 512, 256, (tier * 2 + (turret_flash > 0)) * 32, 32, 32, 32, x - 16,
                   y - 18 + sinf(frames * 0.12f), 32, 32);
    }
    for (i = 0; i < BOYOS; i++)
        if ((!camp_done[i] || (map_id == 1 && i == 0)) && (map_id == i + 1)) {
            float x = campx[i] - camx, y = campy[i] - camy;
            if (x > -50 && x < SW + 50 && y > -50 && y < SH + 50)
                if (0) camp(x, y, i);
        }
    if (map_id == 1) {
        float bx = campx[0] - camx, by = campy[0] - camy;
        if (bx > -100 && bx < SW + 100 && by > -100 && by < SH + 100) {
            art_sprite(nf77_bunker, 256, 256, 0, 0, 256, 256, bx - 76, by - 116, 152, 152);
            if (!recruited[0]) boyo(bx + 90, by + 44, 0);
        }
    }
    if (dash_frames > 0) {
        rect(px - camx - 11 - dash_x * 9, py - camy - 10 - dash_y * 9, 20, 18, 0xff4a556c);
    }
    if (hurt <= 0 || frames % 6 < 3) {
        if (facing != 3) backpack(px - camx, py - camy);
        hero(px - camx, py - camy);
        if (facing == 3) backpack(px - camx, py - camy);
    }
    if (active_boyo >= 0 && recruited[active_boyo]) {
        /* Smaller on-screen scale; all six passive recruitment bonuses remain active. */
        jory_draw = jory_face;
        buddy_drawing = 1;
        boyo(buddy_x - camx, buddy_y - camy, active_boyo);
        jory_draw = 0;
        buddy_drawing = 0;
    }
    spr_flash = 0;
    draw_bolts();
    draw_final_top();
    harvest_draw();
    if (scene == 1) draw93_top();
    if (scene == 1) special_fx();
    /* One-use screen-clearing attacks, kept lightweight for PSP-1000. */
    if (wave_time > 0) {
        int k;
        float r = wave_time * 9.0f;
        for (k = 0; k < 48; k++) {
            float a = k * PI / 24.0f;
            float x = wave_x - camx + cosf(a) * r, y = wave_y - camy + sinf(a) * r;
            rect(x - 3, y - 3, 6, 6, 0xffe7f6ff);
        }
    }
    if (sky_time > 0) {
        int k, j;
        for (k = 0; k < sky_count; k++) {
            float x = sky_x[k] - camx, y = sky_y[k] - camy;
            if (x < -30 || x > SW + 30 || y < -30 || y > SH + 30) continue;
            for (j = 0; j < 8; j++) {
                float yy = y - 160 + j * 20, xx = x + ((j & 1) ? 5 : -5);
                rect(xx - 2, yy, 4, 22, 0xffa8faff);
            }
            rect(x - 9, y - 9, 18, 18, 0xfff0ffff);
        }
    }
    hud();
    if (scene == 1 && !upgrade) {
        if (near_chest >= 0)
            text(132, 242, "SQUARE OPEN BOSS CHEST", 1, 0xffffdc9d);
        else if (nearcamp >= 0) {
            snprintf(buf, sizeof(buf), "SQUARE TALK TO %s", names[nearcamp]);
            text(80, 242, buf, 1, 0xffffe1a0);
        } else if (nearpoi >= 0)
            text(120, 242, "SQUARE ACTIVATE SHRINE", 1, 0xffa8f3ff);
    }
    if (scene == 1 && zone_notice > 0) {
        text(12, 35, map_names[map_id], 1, 0xffffdc9d);
    }
    if (scene == 1 && fb_intro > 0) {
        ctext(240, 92, "THE KEEPER OF THE SEAWEED AWAKENS", 2, 0xffff90f0u);
    }
    if (scene == 1 && final_dead) {
        ctext(240, 92, "THE KEEPER SHATTERS", 3, C_GOLD);
    }
    if (scene == 1 && map_id == 0 && fabsf(px - 2048) < 110 && py < 2048 + 120 && py > 2048 - 24) {
        text(130, 224, palace_open ? "WALK IN TO ENTER THE PALACE" : "RECRUIT ALL SIX BOYOS", 1, 0xffd4b8ff);
    }
    if (scene == 1 && map_id == 0) {
        snprintf(buf, sizeof(buf), "NEXT BOSS %02d:%02d", CLAMP(next_boss_time - seconds, 0, 9999) / 60,
                 CLAMP(next_boss_time - seconds, 0, 9999) % 60);
        text(310, 15, buf, 1, 0xfff5b7d8);
    }
    if (scene == 1 && boss_alive()) {
        int near_lock = 0, k;
        if (map_id == 0) {
            for (k = 0; k < BOYOS; k++)
                if (fabsf(px - gate_x[k]) < 60 && fabsf(py - gate_y[k]) < 65) near_lock = 1;
        } else if ((fabsf(px - 2160) < 60 && fabsf(py - 2048) < 65) ||
                   (map_id <= BOYOS && fabsf(px - campx[map_id - 1]) < 65 && fabsf(py - campy[map_id - 1]) < 70))
            near_lock = 1;
        if (near_lock) text(135, 204, "DEFEAT BOSS TO ENTER", 1, 0xffff9b9b);
    }
    if (scene == 1) {
        glass(0, 254, SW, 18, 0x90100810);
        if (active_boyo >= 0) glass(2, 211, 132, 37, 0x90100810);
        text(202, 258, "SELECT MAP", 1, 0xffb9e7ff);
        if (active_boyo >= 0) {
            char buddybuf[80];
            snprintf(buddybuf, sizeof(buddybuf), "ACTIVE %s", names[active_boyo]);
            text(8, 215, buddybuf, 1, 0xffffd78a);
            text(8, 226, buddy_special_names[active_boyo], 1, 0xffa8f3ff);
            if (buddy_special_cooldown[active_boyo] == 0 && any_cd == 0)
                text(8, 237, "SQUARE SPECIAL READY", 1, 0xffd4c8ff);
            else {
                snprintf(buddybuf, sizeof(buddybuf), "SPECIAL %dS", ((buddy_special_cooldown[active_boyo] > any_cd ? buddy_special_cooldown[active_boyo] : any_cd) + 29) / 30);
                text(8, 237, buddybuf, 1, 0xffd4c8ff);
            }
        }
    }
    if (scene == 1 && dash_cooldown == 0) text(370, 258, "O DASH READY", 1, 0xffb4f6ff);
    if (scene == 1) {
        snprintf(buf, sizeof(buf), "BOYOS %d/6", recruited_count());
        text(8, 258, buf, 1, 0xffa8f3ff);
    }
    if (scene == 1) {
        hud93();
        quest_hud();
        pickup_hud();
        jab_hud();
        tip_hud();
        hud94();
        extras_hud();
        quest_arrow();
    }
    if (scene == 1 && toast_t > 0) {
        panel(108, 96 + (quest_done_t > 0 ? 36 : 0), 264, 44, C_GOLD);
        {
            int yy = 96 + (quest_done_t > 0 ? 36 : 0);
            icon(toast_id, 96, 118, yy + 6, 32);
            stext(156, yy + 9, reward_names[toast_id], 1, C_GOLD);
            stext(156, yy + 25, reward_desc[toast_id], 1, 0xffffffff);
        }
    }
    /* Boss indicator: health bar and timed encounter warning. */
    for (i = 0; i < EN; i++)
        if (enemies[i].on && ISBOSS(enemies[i].type)) {
            char bn[64];
            snprintf(bn, sizeof(bn), "%s  LV %d",
                     enemies[i].type == FINAL                        ? "THE KEEPER OF THE SEAWEED"
                     : enemies[i].type == 4                          ? "CRYSTAL WARDEN"
                     : enemies[i].type == 5                          ? "NIGHTFALL TITAN"
                     : enemies[i].type == 7                          ? "FORTRESS SIEGE GOLEM"
                     : enemies[i].type >= 8 && enemies[i].type <= 12 ? regional_boss_names[enemies[i].type - 6]
                                                                     : "COCONUT MAN",
                     boss_lv[i]);
            rect(128, 31, 224, 13, 0xff140c10);
            rect(130, 33, 220, 9, 0xff301c24);
            rect(130, 33, 220 * CLAMP(enemies[i].hp / boss_max[i], 0, 1), 9, 0xff4650e6);
            rect(130, 33, 220 * CLAMP(enemies[i].hp / boss_max[i], 0, 1), 3, 0xff8c96ff);
            ctext(240, 47, bn, 1, 0xffffe6f0);
            if (enemies[i].type == FINAL) {
                if (fb_act) ctext(240, 60, fb_names[fb_act], 2, 0xff46d6ffu);
            } else if (boss_act[i] == BA_SIG)
                ctext(240, 60, sig_names[enemies[i].type - 4], 2, 0xff46d6ffu);
            break;
        }
    if (scene == 0) title_screen();
    if (scene == 2) {
        panel(58, 54, 364, 170, C_CYAN);
        ctext(240, 70, campnames[encounter], 2, C_CYAN);
        ctext(240, 104, challenge_titles[encounter], 1, C_GOLD);
        ctext(240, 128, challenge_goals[encounter], 1, 0xffffffff);
        ctext(240, 154, "COMPLETE TO RECRUIT", 1, C_PURPLE);
        ctext(240, 182, "X START CHALLENGE", 1, 0xffffffff);
        ctext(240, 200, "O LEAVE CAMP", 1, C_DIM);
    }
    if (upgrade && scene == 1) upgrade_menu();
    if (scene == 5) {
        rect(65, 55, 350, 160, 0xff171323);
        rect(70, 60, 340, 150, 0xff44304d);
        text(130, 72, "BOSS TREASURE", 2, 0xffffd78a);
        text(99, 123, reward_names[reward_id], 1, 0xffffffff);
        text(99, 144, reward_desc[reward_id], 1, 0xffa8f3ff);
        text(118, 185, "X TAKE REWARD", 1, 0xffe9c6ff);
    }
    if (scene == 4) inventory_menu();
    if (scene == 6) {
        int k;
        char b[48];
        /* the badge names the difficulty: heart, shield or crown */
        static const char *mode[3] = {"CASUAL MODE BEATEN", "NORMAL MODE BEATEN", "HARDCORE MODE BEATEN"};
        static const unsigned int mode_color[3] = {C_GREEN, C_GOLD, C_RED};
        static const int mode_col[3] = {1, 0, 2}, mode_row[3] = {64, 128, 128};
        title_painting();
        panel(70, 14, 340, 122, mode_color[diff93]);
        panel(70, 236, 340, 36, mode_color[diff93]);
        icon(mode_col[diff93], mode_row[diff93], 76, 238, 32);
        icon(mode_col[diff93], mode_row[diff93], 372, 238, 32);
        ctext(240, 247, mode[diff93], 2, mode_color[diff93]);
        ctext(240, 24, "CRYSTAL PALACE", 3, C_CYAN);
        ctext(240, 56, "THE SIX BOYOS ARE REUNITED", 1, C_GOLD);
        ctext(240, 74, "THE KEEPER OF THE SEAWEED IS DEFEATED", 1, 0xffffffff);
        snprintf(b, sizeof(b), "TIME %02d:%02d   KILLS %d   LV %d", seconds / 60, seconds % 60, kills, level);
        ctext(240, 94, b, 1, C_PURPLE);
        ctext(240, 116, "X FOR YOUR STATS    START FOR A NEW RUN", 1, C_GOLD);
        (void)k;
        if (stats_page) stats_draw();
    }
    if (scene == 7) room_scene();
    if (scene == 8) {
        explored[map_id][CLAMP((int)py / 64, 0, 63) * 64 + CLAMP((int)px / 64, 0, 63)] = 1;
        glass(0, 0, SW, SH, 0x90000000);
        panel(35, 28, 410, 226, C_CYAN);
        rect(172, 54, 136, 136, 0xff140c10);
        ctext(240, 36, map_names[map_id], 2, C_GOLD);
        {
            int mx, my;
            for (my = 0; my < 64; my++)
                for (mx = 0; mx < 64; mx++) {
                    if (explored[map_id][my * 64 + mx]) {
                        unsigned int color = rockcell(mx, my) ? 0xff7c8294 : 0xff3d7557;
                        rect(176 + mx * 2, 58 + my * 2, 2, 2, color);
                    }
                }

            /* Palace and gateways remain marked after discovery; bases in each zone. */
            if (map_id == 0) {
                rect(176 + 2048 / 64 * 2 - 1, 58 + 2048 / 64 * 2 - 1, 5, 5, 0xffb36aff);
                {
                    int g;
                    for (g = 0; g < BOYOS; g++) {
                        int gx = (int)gate_x[g] / 64, gy = (int)gate_y[g] / 64;
                        if (explored[0][gy * 64 + gx])
                            rect(176 + gx * 2 - 1, 58 + gy * 2 - 1, 5, 5, recruited[g] ? C_GREEN : 0xff52e5e5);
                    }
                }
            } else if (map_id <= BOYOS) {
                if (explored[map_id][((int)campy[map_id - 1] / 64) * 64 + (int)campx[map_id - 1] / 64])
                    rect(176 + (int)campx[map_id - 1] / 64 * 2, 58 + (int)campy[map_id - 1] / 64 * 2, 4, 4, 0xffffd46e);
                rect(176 + 2160 / 64 * 2, 58 + 2048 / 64 * 2, 3, 3, 0xff52e5e5);
            }
        }
        {
            int mx = 176 + CLAMP((int)px / 64, 0, 63) * 2, my = 58 + CLAMP((int)py / 64, 0, 63) * 2;
            rect(mx - 2, my - 2, 7, 7, 0xffffffff);
            rect(mx - 1, my - 1, 5, 5, (frames / 8) & 1 ? 0xff2828ffu : 0xffffffffu);
            stext(46, 58, "RED: MARC", 1, C_RED);
        }
        ctext(240, 204, "EXPLORE TO REVEAL GATES AND BUNKERS", 1, 0xffffffff);
        ctext(240, 232, "SELECT CLOSE", 1, C_DIM);
    }
    if (scene == 3) {
        char b[48];
        int up = can_rise();
        glass(0, 0, SW, SH, 0xa0100840);
        panel(80, 66, 320, up ? 166 : 150, C_RED);
        ctext(240, 80, "NIGHT HAS FALLEN", 2, C_RED);
        snprintf(b, sizeof(b), "TIME %02d:%02d   KILLS %d", seconds / 60, seconds % 60, kills);
        ctext(240, 116, b, 1, 0xffffffff);
        snprintf(b, sizeof(b), "LEVEL %d   BOYOS %d/6", level, recruited_count());
        ctext(240, 134, b, 1, C_CYAN);
        ctext(240, 152, "STILL NO HELICOPTER.", 1, 0xffffffff);
        if (diff93 == CASUAL)
            snprintf(b, sizeof(b), "UNLIMITED LIVES");
        else if (diff93 == HARDCORE)
            snprintf(b, sizeof(b), "HARDCORE. THAT WAS THE ONE.");
        else if (up)
            snprintf(b, sizeof(b), "%d %s LEFT", lives93, lives93 == 1 ? "LIFE" : "LIVES");
        else
            snprintf(b, sizeof(b), "OUT OF LIVES");
        ctext(240, 176, b, 1, C_GOLD);
        ctext(240, 194, up ? "PRESS START TO GET BACK UP" : "PRESS START FOR TITLE", 1, C_GOLD);
        if (up)
            ctext(240, 212, quit_t > 0 ? "SELECT AGAIN TO QUIT THIS RUN" : "SELECT TO QUIT TO TITLE", 1,
                  quit_t > 0 ? C_RED : C_DIM);
    }
    if (scene == 1 && !upgrade) {
        pile_draw();
        tut_draw();
    }
    if (scene == 1) {
        evo_banner();
        evo_screen();
    }
    au_overlay();
    god_overlay();
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}
