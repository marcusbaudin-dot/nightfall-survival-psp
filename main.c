// Return to the Crystal Palace, by Marc.
// The game is one program split into parts. Order matters: a part can only use what comes before it.
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspge.h>
#include <pspaudio.h>
#include <psprtc.h>
static int god_mode = 0;
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "art.h"
/* NIGHTFALL_V075 */
/* NIGHTFALL_V074_ENV */
/* NIGHTFALL_V073 */
/* NIGHTFALL_V072_ART */
PSP_MODULE_INFO("Nightfall Survival", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#include "code/state.c"
/* defined further on, but needed by the files before */
static void run_begin(void);
static void run_tick(void);
static void sword(int frame, float x, float y, float size);
static void backpack(float x, float y);
static void stats_draw(void);
static void extras_tick(void);
static void extras_hud(void);
static void shield_draw(void);
static void evo_offer(void);
static void evo_update(unsigned int pressed);
static void evo_screen(void);
static void evo_banner(void);
static void cards_menu(void);
static int pot_heal(int lv);
static int pot_secs(int lv);
static int on_pad(int i);
static float pad_slow(int i);
static float pad_bonus(void);
static void pad_draw(void);
static void pot_drink(void);
static void chime(int which); /* the sounds live in sound.c, included last */
#include "code/map.c"
#include "code/menus.c"
#include "code/scenery.c"
#include "code/combat.c"
#include "code/bosses.c"
#include "code/quests.c"
#include "code/rooms.c"
#include "code/talents.c"
#include "code/extras.c"
#include "code/update.c"
#include "code/draw.c"
#include "code/sound.c"

static void chime(int which) {
    static const int s[4] = {S_HEAL, S_BOOM, S_BLIP, S_RECRUIT};
    au_sfx(s[which]);
}

/* Up Up Down Down Left Right Left Right Circle Cross on the title screen */
static unsigned int code_held = 0;
static int code_at = 0, god_note = 0;

static void konami(unsigned int b) {
    static const unsigned int code[10] = {PSP_CTRL_UP,     PSP_CTRL_UP,    PSP_CTRL_DOWN, PSP_CTRL_DOWN,
                                          PSP_CTRL_LEFT,   PSP_CTRL_RIGHT, PSP_CTRL_LEFT, PSP_CTRL_RIGHT,
                                          PSP_CTRL_CIRCLE, PSP_CTRL_CROSS};
    unsigned int mask = PSP_CTRL_UP | PSP_CTRL_DOWN | PSP_CTRL_LEFT | PSP_CTRL_RIGHT | PSP_CTRL_CIRCLE | PSP_CTRL_CROSS,
                 p = b & ~code_held & mask;
    code_held = b;
    if (scene != 0) {
        code_at = 0;
        return;
    }
    if (!p) return;
    if (p == code[code_at])
        code_at++;
    else if (p == PSP_CTRL_UP)
        code_at = code_at == 2 ? 2 : 1;
    else
        code_at = 0;
    if (code_at == 10) {
        code_at = 0;
        god_mode = !god_mode;
        god_note = 90;
        au_sfx(god_mode ? S_RECRUIT : S_HURT);
    }
}

static void god_overlay(void) {
    if (scene == 0) {
        if (god_note > 0) {
            god_note--;
            glass(150, 4, 180, 16, 0xe0140c10);
            ctext(240, 9, god_mode ? "INVINCIBILITY ON" : "INVINCIBILITY OFF", 1, C_GOLD);
        } else if (god_mode) {
            glass(186, 4, 108, 16, 0xc0140c10);
            ctext(240, 9, "INVINCIBLE", 1, C_GOLD);
        }
    } else if (god_mode && scene == 1)
        stext(414, 16, "INVINCIBLE", 1, C_GOLD);
}

/* sounds for pickups */
static void quest_audio(void) {
    static int last = 0, spun = 0;
    if (harv_t > spun) au_sfx(S_SPECIAL);
    spun = harv_t;
    if (pick_t > last) au_sfx(pick_art && challenge >= 0 ? S_CHEST : S_HEAL);
    last = pick_t;
}

int main(void) {
    int th = sceKernelCreateThread("Callback Thread", cb_thread, 0x11, 0xFA0, 0, 0);
    if (th >= 0) sceKernelStartThread(th, 0, 0);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    sceGuInit();
    sceKernelDcacheWritebackAll();
    sceGuStart(GU_DIRECT, list);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, BW);
    sceGuDispBuffer(SW, SH, (void *)0x88000, BW);
    sceGuDepthBuffer((void *)0x110000, BW);
    sceGuOffset(2048 - SW / 2, 2048 - SH / 2);
    sceGuViewport(2048, 2048, SW, SH);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SW, SH);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
    stir_seed();
    reset();
    scene = 0;
    au_start();
    sv_start();
    for (;;) {
        SceCtrlData p;
        sceCtrlReadBufferPositive(&p, 1);
        konami(p.Buttons);
        update(&p);
        au_watch(p.Buttons);
        quest_audio();
        draw();
        frames++;
    }
    return 0;
}
