#!/usr/bin/env python3
# v0.87: no more pinched corners, and a Konami code on the title screen.
import re, sys

s = open('main.c').read()
if 'corner_cut' in s:
    sys.exit(0)

def rep(old, new):
    global s
    n = s.count(old)
    if n != 1:
        sys.exit('v087: expected to find %r once, found %d' % (old, n))
    s = s.replace(old, new)

# ---- corners: open the gap where two solid tiles only touch diagonally,
# ---- and round off the other outside corners so nobody snags on them
rep('static int blocked(float x,float y){', '''static int corner_cut(int cx,int cy,float x,float y){
 float lx=x-cx*64,ly=y-cy*64;
 int sx=lx<32?-1:1,sy=ly<32?-1:1;
 float d=(lx<32?lx:64-lx)+(ly<32?ly:64-ly);   /* distance in from the corner */
 if(d>=40||rockcell(cx+sx,cy)||rockcell(cx,cy+sy))return 0;
 return rockcell(cx+sx,cy+sy)?1:d<14;
}
static int blocked(float x,float y){''')
rep(' return rockcell(cx,cy);}', ' return rockcell(cx,cy)&&!corner_cut(cx,cy,x,y);}')

# ---- invincibility
rep('#include <pspaudio.h>\n', '#include <pspaudio.h>\nstatic int god_mode=0;\n')
for pat in (r'(?<![\w.>])hp-=10;', r'(?<![\w.>])hp-=(16\+CLAMP\([^;]*\));', r'(?<![\w.>])hp-=(15\+CLAMP\([^;]*\));'):
    s, n = re.subn(pat, lambda m: 'hp-=god_mode?0:(%s);' % (m.group(1) if m.groups() else '10'), s)
    if n < 1:
        sys.exit('v087: damage line not found: ' + pat)

rep('int main(void){', '''/* Up Up Down Down Left Right Left Right Circle Cross on the title screen */
static unsigned int code_held=0;static int code_at=0,god_note=0;
static void konami(unsigned int b){
 static const unsigned int code[10]={PSP_CTRL_UP,PSP_CTRL_UP,PSP_CTRL_DOWN,PSP_CTRL_DOWN,PSP_CTRL_LEFT,PSP_CTRL_RIGHT,PSP_CTRL_LEFT,PSP_CTRL_RIGHT,PSP_CTRL_CIRCLE,PSP_CTRL_CROSS};
 unsigned int mask=PSP_CTRL_UP|PSP_CTRL_DOWN|PSP_CTRL_LEFT|PSP_CTRL_RIGHT|PSP_CTRL_CIRCLE|PSP_CTRL_CROSS,p=b&~code_held&mask;
 code_held=b;
 if(scene!=0){code_at=0;return;}
 if(!p)return;
 if(p==code[code_at])code_at++;
 else if(p==PSP_CTRL_UP)code_at=code_at==2?2:1;
 else code_at=0;
 if(code_at==10){code_at=0;god_mode=!god_mode;god_note=90;au_sfx(god_mode?S_RECRUIT:S_HURT);}
}
static void god_overlay(void){
 if(scene==0){
  if(god_note>0){god_note--;glass(150,4,180,16,0xe0140c10);ctext(240,9,god_mode?"INVINCIBILITY ON":"INVINCIBILITY OFF",1,C_GOLD);}
  else if(god_mode){glass(186,4,108,16,0xc0140c10);ctext(240,9,"INVINCIBLE",1,C_GOLD);}
 }else if(god_mode&&scene==1)stext(4,30,"INVINCIBLE",1,C_GOLD);
}

int main(void){''')
rep('static void draw(void){', 'static void god_overlay(void);\nstatic void draw(void){')
rep('update(&p);au_watch', 'konami(p.Buttons);update(&p);au_watch')
rep('au_overlay();sceGuFinish();', 'au_overlay();god_overlay();sceGuFinish();')
open('main.c', 'w').write(s)
print('v0.87 corners and cheat code applied')
