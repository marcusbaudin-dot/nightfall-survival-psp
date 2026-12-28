// Walking around inside the bunkers.
// Part of main.c, which includes these files in order.

static int rm = 0, rm_face = 3, rm_walk = 0, rm_box = 0, rm_spot = -1, rm_near = -1, rm_seen = 0, rm_payoff = 0;
static float rmx = 240, rmy = 244;

enum { BOX_NONE, BOX_LINE, BOX_TALK, BOX_JER };

static const char *boyo_after[BOYOS] = {"Make yourself at home. Don't touch the plans.",
                                        "Ram's ready when you are. Probably.",
                                        "The Farms are safe. Everyone is appreciated.",
                                        "Fog's gone. My theories are not.",
                                        "Path's clear. You're welcome.",
                                        "Golf is life. I don't make the rules."};

static void room_enter(int who) {
    rm = who;
    rmx = 240;
    rmy = 244;
    rm_face = 3;
    rm_walk = 0;
    rm_box = BOX_NONE;
    rm_seen = 0;
    rm_payoff = 0;
    rm_near = -1;
}

static int room_blocked(float x, float y) {
    const Room *r = &rooms92[rm];
    int i, door = x >= 215 && x <= 265;
    if (x < 18 || x > 462 || y < r->top || y > (door ? 271 : 254)) return 1;
    for (i = 0; i < r->nsolid; i++) {
        const Box *b = &r->solid[i];
        if (x + 6 > b->x0 && x - 6 < b->x1 && y > b->y0 && y - 5 < b->y1) return 1;
    }
    if (r->bx >= 0 && fabsf(x - r->bx) < 13 && fabsf(y - r->by) < 8) return 1;
    return 0;
}

/* what Marc is standing next to: a spot index, 100 for the Boyo, -1 for nothing */
static int room_find(void) {
    const Room *r = &rooms92[rm];
    int i, best = -1;
    float bd = 19.0f * 19.0f;
    for (i = 0; i < r->nspot; i++) {
        const Box *b = &r->spot[i];
        float dx = rmx - CLAMP(rmx, b->x0, b->x1), dy = rmy - CLAMP(rmy, b->y0, b->y1), d = dx * dx + dy * dy;
        if (d < bd) {
            bd = d;
            best = i;
        }
    }
    if (r->bx >= 0) {
        float dx = rmx - r->bx, dy = rmy - r->by;
        if (dx * dx + dy * dy < 34 * 34) best = 100;
    }
    return best;
}

static void room_leave(void) {
    int who = indoor_boyo;
    if (rm == 6) {
        rm = 3;
        rmx = (rooms92[3].spot[2].x0 + rooms92[3].spot[2].x1) / 2;
        rmy = rooms92[3].spot[2].y1 + 9;
        rm_face = 0;
        rm_box = BOX_NONE;
        return;
    }
    scene = 1;
    px = campx[who];
    py = campy[who] + 40;
    bunker_cooldown = 90;
    set_checkpoint();
    if (bunker_ready && !recruited[who] && challenge < 0) {
        challenge = who;
        quest_ready = 0;
        quest_count = 0;
        quest_kills = kills;
        challenge_start_seconds = seconds;
        challenge_start_kills = kills;
        challenge_start_xp = total_xp_collected;
        challenge_start_shots = total_shots;
    }
}

static void room_update(SceCtrlData *p, unsigned int pressed) {
    float ax = 0, ay = 0;
    int who = indoor_boyo;
    if (rm_box) {
        rm_walk = 0;
        if (rm_box == BOX_TALK) {
            if (pressed & PSP_CTRL_CROSS) {
                if (!recruited[who] && challenge < 0 && quest_page < 3) {
                    if (++quest_page == 3) bunker_ready = 1;
                } else
                    rm_box = BOX_NONE;
            }
        } else if (pressed & PSP_CTRL_CROSS) {
            if (rm_box == BOX_JER)
                rm_box = BOX_NONE;
            else if (rm_payoff == 1) {
                rm_payoff = 2;
            } else if (rm_payoff == 2) {
                rm_payoff = 3;
                rm_box = BOX_JER;
            } else if (rm == 3 && rm_spot == 2) {
                rm = 6;
                rmx = 240;
                rmy = 244;
                rm_face = 3;
                rm_box = BOX_NONE;
            } else if (rm == 4 && rm_seen == 31 && !rm_payoff)
                rm_payoff = 1;
            else
                rm_box = BOX_NONE;
            if (rm_payoff == 1) rm_payoff = 2;
        }
        if (pressed & (PSP_CTRL_CIRCLE | PSP_CTRL_SQUARE)) rm_box = BOX_NONE;
        return;
    }
    if (p->Lx < 80 || (p->Buttons & PSP_CTRL_LEFT))
        ax = -1;
    else if (p->Lx > 175 || (p->Buttons & PSP_CTRL_RIGHT))
        ax = 1;
    if (p->Ly < 80 || (p->Buttons & PSP_CTRL_UP))
        ay = -1;
    else if (p->Ly > 175 || (p->Buttons & PSP_CTRL_DOWN))
        ay = 1;
    rm_walk = ax != 0 || ay != 0;
    if (rm_walk) {
        float s = ax && ay ? 2.0f : 2.8f;
        rm_face = ay < 0 ? 3 : ay > 0 ? 0 : ax < 0 ? 1 : 2;
        if (ax && !ay) rm_face = ax < 0 ? 1 : 2;
        if (!room_blocked(rmx + ax * s, rmy)) rmx += ax * s;
        if (!room_blocked(rmx, rmy + ay * s)) rmy += ay * s;
    }
    rm_near = room_find();
    if (rmy > 263 || (pressed & PSP_CTRL_SQUARE)) {
        room_leave();
        return;
    }
    if ((pressed & PSP_CTRL_CROSS) && rm_near >= 0) {
        rm_walk = 0;
        rm_payoff = 0;
        if (rm_near == 100) {
            rm_box = BOX_TALK;
            if (quest_page > 2 && challenge < 0 && !recruited[who]) quest_page = 3;
        } else {
            rm_box = BOX_LINE;
            rm_spot = rm_near;
            rm_seen |= 1 << rm_near;
            life_note = 0;
            if (rm == 6 && rm_near == 1 && diff93 == NORMAL && !(life_got & 1)) {
                life_got |= 1;
                lives93++;
                life_note = 1;
            }
        }
    }
}
