"""v0.8.2: throwing axes, bunker interiors, new menus and treasure, dash fix,
Lockridge turret and lightning, visible Boyo specials, recessed entrances,
bosses that scale with Marc's level."""
from pathlib import Path
p=Path('main.c'); s=p.read_text()
def rep(old,new,label,count=1):
    global s
    if s.count(old)!=count: raise SystemExit('v082: %s anchor found %d times'%(label,s.count(old)))
    s=s.replace(old,new)
def span(start,end,new,label):
    """Replace from start up to (not including) end."""
    global s
    if s.count(start)!=1: raise SystemExit('v082: %s start found %d times'%(label,s.count(start)))
    a=s.index(start); b=s.index(end,a+len(start))
    s=s[:a]+new+s[b:]

rep('#include "nf_v081_fairway.h"','''#include "nf_v081_fairway.h"
#include "nf_v082_ui.h"
#include "nf_v082_rooms.h"''','include')
rep('static int recruited_count(void){','''static float boss_max[EN];static int boss_lv[EN];
static int spfx_kind=0,spfx_t=0,spfx_n=0,toast_t=0,toast_id=0,turret_flash=0;
static float spfx_x,spfx_y,spfx_tx[8],spfx_ty[8];
static int recruited_count(void){''','globals')

# ---------- drawing helpers ----------
rep('static void hero(float x,float y){',r'''#define C_GOLD 0xff46d6ffu
#define C_CYAN 0xffffe664u
#define C_PURPLE 0xffff82c8u
#define C_DIM 0xffc8b9b4u
#define C_RED 0xff5a5af0u
#define C_GREEN 0xff78e65au
static void blend_on(void){sceGuEnable(GU_BLEND);sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);}
static void blend_off(void){sceGuDisable(GU_BLEND);}
static void glass(float x,float y,float w,float h,unsigned int c){blend_on();rect(x,y,w,h,c);blend_off();}
static void boyo(float x,float y,int who);
static void icon(int col,int row,float x,float y,float size){art_sprite(nf90_ui,512,256,col*32,row,32,32,x,y,size,size);}
static void stext(int x,int y,const char *t,int scale,unsigned int c){text(x+scale,y+scale,t,scale,0xff140c10);text(x,y,t,scale,c);}
static void ctext(int cx,int y,const char *t,int scale,unsigned int c){stext(cx-((int)strlen(t)*6*scale-scale)/2,y,t,scale,c);}
/* Stone frame with crystal corners, shared by every menu. */
static void panel(int x,int y,int w,int h,unsigned int accent){
 int i,bh=(h-10)/4;
 rect(x,y,w,h,0xff140c10);rect(x+2,y+2,w-4,h-4,0xff726470);
 rect(x+2,y+2,w-4,1,0xffa89aa4);rect(x+2,y+h-3,w-4,1,0xff48383f);
 rect(x+5,y+5,w-10,h-10,0xff301c24);
 for(i=1;i<4;i++)rect(x+5,y+5+i*bh,w-10,(i==3?h-10-3*bh:bh),i==1?0xff381f2a:i==2?0xff422430:0xff4b2936);
 rect(x+6,y+6,w-12,1,accent);rect(x+6,y+h-7,w-12,1,accent);
 art_sprite(nf90_ui,512,256,64,0,16,16,x-5,y-5,16,16);art_sprite(nf90_ui,512,256,64,0,16,16,x+w-11,y-5,16,16);
 art_sprite(nf90_ui,512,256,64,0,16,16,x-5,y+h-11,16,16);art_sprite(nf90_ui,512,256,64,0,16,16,x+w-11,y+h-11,16,16);
}
static void stroke(float x1,float y1,float x2,float y2,float w,unsigned int c){
 float dx=x2-x1,dy=y2-y1,l=sqrtf(dx*dx+dy*dy),nx,ny;if(l<0.5f)return;nx=-dy/l*w*0.5f;ny=dx/l*w*0.5f;
 tri(x1+nx,y1+ny,x2+nx,y2+ny,x2-nx,y2-ny,c);tri(x1+nx,y1+ny,x2-nx,y2-ny,x1-nx,y1-ny,c);
}
static void zap(float x1,float y1,float x2,float y2,float w,unsigned int glow,int salt){
 float lx=x1,ly=y1,dx=x2-x1,dy=y2-y1,l=sqrtf(dx*dx+dy*dy);int k;if(l<1)return;
 for(k=1;k<=5;k++){
  float t=k/5.0f,o=k<5?(float)((int)(hash(frames/2+salt,k*7)%13)-6):0;
  float nx=x1+dx*t-dy/l*o,ny=y1+dy*t+dx/l*o;
  blend_on();stroke(lx,ly,nx,ny,w*3,glow);blend_off();stroke(lx,ly,nx,ny,w,0xffffffff);lx=nx;ly=ny;
 }
}
static void ring(float x,float y,float r,float w,unsigned int c,int n){
 int i;blend_on();for(i=0;i<n;i++){float a=i*2*PI/n,b=(i+1)*2*PI/n;stroke(x+cosf(a)*r,y+sinf(a)*r,x+cosf(b)*r,y+sinf(b)*r,w,c);}blend_off();
}
static void halo(float x,float y,float r,unsigned int c){
 int i;blend_on();for(i=0;i<20;i++){float a=i*PI/10,b=(i+1)*PI/10;tri(x,y,x+cosf(a)*r,y+sinf(a)*r,x+cosf(b)*r,y+sinf(b)*r,c);}blend_off();
}
/* The six Boyo specials, drawn large so they are hard to miss. */
static void special_fx(void){
 int i,age=36-spfx_t;float x=spfx_x-camx,y=spfx_y-camy;
 if(spfx_t<=0)return;
 if(age<4)glass(0,26,SW,SH-26,0x50ffffff);
 switch(spfx_kind){
 case 0:{float r=24+age*7;if(r>95)r=95;
  halo(x,y,r,0x3846d6ff);ring(x,y,r,7,0xd046d6ff,6);ring(x,y,r*0.72f,3,0xc0ffffff,6);
  for(i=0;i<6;i++){float a=i*PI/3+age*0.06f;icon(0,128,x+cosf(a)*r-16,y+sinf(a)*r-16,32);}break;}
 case 1:
  for(i=0;i<spfx_n;i++){float tx=spfx_tx[i]-camx,ty=spfx_ty[i]-camy;
   blend_on();stroke(px-camx+24,py-camy+2,tx,ty,14,0x90208cff);blend_off();
   zap(px-camx+24,py-camy+2,tx,ty,3,0x8040d0ff,i*11);icon(3,128,tx-20,ty-20,40);}
  ring(px-camx+24,py-camy+10,12+age*3,4,0xc0208cff,20);break;
 case 2:{float lx=x,ly=y;
  for(i=0;i<spfx_n;i++){float tx=spfx_tx[i]-camx,ty=spfx_ty[i]-camy;zap(lx,ly,tx,ty,4,0x90ffc040,i*13);icon(3,128,tx-18,ty-18,36);lx=tx;ly=ty;}
  for(i=0;i<6;i++){float a=i*PI/3+frames*0.3f;zap(x,y,x+cosf(a)*60,y+sinf(a)*60,2,0x70ffc040,i*5);}break;}
 case 3:{float r=age*9.0f;if(r>125)r=125;
  halo(x,y,r,0x48e050a0);for(i=0;i<3;i++){float q=r-i*26;if(q>8)ring(x,y,q,6-i,0xd0ff70c0,24);}
  for(i=0;i<10;i++){float a=i*PI/5+age*0.12f;icon(2,128,x+cosf(a)*r-14,y+sinf(a)*r-14,28);}break;}
 case 4:{float f=age/12.0f;if(f>1)f=1;
  for(i=0;i<(spfx_n?spfx_n:5);i++){
   float tx=spfx_n?spfx_tx[i]-camx:x+cosf(i*2*PI/5)*180,ty=spfx_n?spfx_ty[i]-camy:y+sinf(i*2*PI/5)*180;
   float hx=x+(tx-x)*f,hy=y+(ty-y)*f,dx=tx-x,dy=ty-y,l=sqrtf(dx*dx+dy*dy);if(l<1)continue;dx/=l;dy/=l;
   blend_on();stroke(x,y,hx,hy,7,0x6070ff90);blend_off();stroke(hx-dx*26,hy-dy*26,hx,hy,3,0xff3c6496);
   tri(hx+dx*9,hy+dy*9,hx-dy*6,hy+dx*6,hx+dy*6,hy-dx*6,0xfff0f8ff);
   if(f>=1&&spfx_n)icon(3,128,tx-16,ty-16,32);}
  break;}
 case 5:{float r=20+age*8.0f;if(r>165)r=165;
  halo(x,y,r,0x2878e65a);ring(x,y,r,8,0xd0ffffff,32);ring(x,y,r*0.7f,4,0xc078e65a,32);
  for(i=0;i<12;i++){float a=i*PI/6;blend_on();stroke(x+cosf(a)*r*0.5f,y+sinf(a)*r*0.5f,x+cosf(a)*r,y+sinf(a)*r,6,0x70ffffff);blend_off();icon(1,128,x+cosf(a)*r-12,y+sinf(a)*r-12,24);}
  ctext((int)x,(int)y-62,"FORE!",4,0xffffffff);break;}
 }
 if(spfx_t>8){panel(112,58,256,26,C_GOLD);ctext(240,64,buddy_special_names[spfx_kind],2,C_GOLD);}
}
static void porch(int u,int theme,int w,int h,float x,float y){art_sprite(nf90_porch,512,512,u,theme*64,w,h,x,y,w,h);}
static void big_boyo(float cx,float base,int who){
 const unsigned int *a=who==0?nf_jory:who==1?nf_jesse:who==2?nf_chuck:who==3?nf_cam:who==4?nf_jeremy:nf_cody;
 int tw=who<2?64:128,th=who<2?128:256,col=who<2?(frames/14)&1:(frames/14)%3;
 art_sprite(a,tw,th,col*32,0,32,48,cx-32,base-96,64,96);
}
static void room_scene(void){
 const unsigned int *rooms[6]={nf90_room0,nf90_room1,nf90_room2,nf90_room3,nf90_room4,nf90_room5};
 int who=indoor_boyo;float cx=who==3?150:240;
 art_sprite(rooms[who],512,256,0,0,480,246,0,26,480,246);
 halo(cx,190,28,0x60000000);big_boyo(cx,194,who);
 panel(40,198,400,74,C_GOLD);
 ctext(240,207,campnames[who],2,C_GOLD);
 ctext(240,226,recruited[who]?"BOYO RECRUITED - BASE IS SAFE":bunker_ready?"DEFENCE TEST READY":"SAFE FROM MONSTERS",1,0xffffffff);
 if(!recruited[who])ctext(240,240,bunker_ready?"LEAVE TO START CHALLENGE":"X PREPARE DEFENCE TEST",1,C_CYAN);
 ctext(240,254,"SQUARE EXIT BASE",1,C_DIM);
}
static void pips(int x,int y,int n,int max,unsigned int c){int i;for(i=0;i<max;i++)rect(x+i*6,y,4,5,i<n?c:0xff241820);}
static void upgrade_menu(void){
 static const int cap[10]={0,0,3,5,0,7,12,5,5,5};int i;char b[32];
 glass(0,0,SW,SH,0x90000000);panel(46,30,388,234,C_CYAN);
 ctext(240,40,"LEVEL UP!",3,C_GOLD);snprintf(b,sizeof(b),"LV %d",level);stext(378,44,b,1,C_CYAN);
 for(i=0;i<OPTIONS;i++){int yy=72+i*55,id=opts[i],on=choice==i,have=id==2?weapon[1]:id==3?aura:id==5?speed:id==6?rate-1:id==7?regen:id==8?weapon[2]:id==9?weapon[3]:0;
  rect(60,yy,360,50,on?C_GOLD:0xff140c10);rect(62,yy+2,356,46,on?0xff6a4258:0xff2a1a22);
  rect(68,yy+7,36,36,0xff140c10);icon(id,64,70,yy+9,32);
  stext(114,yy+9,upnames[id],2,on?0xffffffff:C_DIM);stext(114,yy+31,updesc[id],1,C_CYAN);
  if(id<10&&cap[id])pips(340,yy+33,have,cap[id]>12?12:cap[id],C_GOLD);
  else if(id>=10)stext(346,yy+31,"ONE USE",1,C_RED);
 }
 ctext(240,244,"UP DOWN CHOOSE   X CONFIRM",1,C_DIM);
}
static void inventory_menu(void){
 static const char *n[6]={"THROWING AXES","LIGHTNING STAFF","LOCKRIDGE TURRET","CRYSTAL AURA","SWIFT BOOTS","REGENERATION"};
 static const int ic[6]={2,8,9,3,5,7},cap[6]={3,5,5,5,7,5};
 int lv[6],i;char b[32];lv[0]=weapon[1];lv[1]=weapon[2];lv[2]=weapon[3];lv[3]=aura;lv[4]=speed;lv[5]=regen;
 glass(0,0,SW,SH,0x90000000);panel(30,30,420,236,C_PURPLE);
 ctext(240,39,"MARCS GEAR",2,C_GOLD);
 for(i=0;i<6;i++){int x=42+(i%2)*200,y=60+(i/2)*44;
  rect(x,y,194,40,0xff140c10);rect(x+2,y+2,190,36,0xff2a1a22);icon(ic[i],64,x+4,y+4,32);
  stext(x+40,y+6,n[i],1,lv[i]?0xffffffff:C_DIM);pips(x+40,y+18,lv[i],cap[i],C_CYAN);
  snprintf(b,sizeof(b),"LV %d",lv[i]);stext(x+154,y+18,b,1,C_GOLD);
  if(i==0&&lv[i]>=3)stext(x+40,y+28,"PRISMATIC STORM",1,C_PURPLE);
  if(i==1&&lv[i]>=3)stext(x+40,y+28,"STORMCALLER",1,C_PURPLE);
  if(i==2&&lv[i]>=3)stext(x+40,y+28,"TWIN TARGET MODE",1,C_PURPLE);
 }
 snprintf(b,sizeof(b),"BOYOS %d/6",recruited_count());ctext(240,196,b,1,C_CYAN);
 for(i=0;i<BOYOS;i++){int x=82+i*54;
  rect(x,208,46,40,recruited[i]?C_GOLD:0xff140c10);rect(x+2,210,42,36,0xff2a1a22);
  if(recruited[i])boyo(x+23,233,i);else ctext(x+23,221,"?",2,C_DIM);}
 ctext(240,251,"TRIANGLE OR CIRCLE CLOSE",1,C_DIM);
}
static void title_screen(void){
 art_sprite(nf90_title,512,512,0,0,480,272,0,0,480,272);
 text(28,20,"NIGHTFALL SURVIVAL",4,0xff8c2850);ctext(240,16,"NIGHTFALL SURVIVAL",4,0xffffe6f0);
 ctext(240,52,"CRYSTAL PALACE FARMS",2,C_CYAN);
 if(!((frames/20)&1)){glass(150,246,180,24,0xb0100810);ctext(240,251,"PRESS START",2,C_GOLD);}
}
static void hud(void){
 char b[48];
 rect(0,0,SW,26,0xff2a1a22);rect(0,26,SW,1,0xff726470);rect(0,27,SW,1,0xff140c10);
 stext(6,4,"HP",1,C_GREEN);rect(22,2,112,11,0xff140c10);rect(24,4,108*CLAMP(hp/maxhp,0,1),7,hp<maxhp*0.3f?C_RED:C_GREEN);rect(24,4,108*CLAMP(hp/maxhp,0,1),2,hp<maxhp*0.3f?0xff9696ffu:0xffb4ffc8u);
 snprintf(b,sizeof(b),"%d/%d",(int)hp,(int)maxhp);stext(24,16,b,1,0xffffffff);
 stext(144,4,"XP",1,C_CYAN);rect(160,2,100,11,0xff140c10);rect(162,4,96*CLAMP(xp/need,0,1),7,C_CYAN);
 rect(268,2,48,21,0xff140c10);rect(270,4,44,17,0xff6a4258);snprintf(b,sizeof(b),"LV %d",level);ctext(292,9,b,1,C_GOLD);
 snprintf(b,sizeof(b),"KILLS %d",kills);stext(326,4,b,1,0xffffffff);
 snprintf(b,sizeof(b),"%02d:%02d",seconds/60,seconds%60);stext(444,4,b,1,C_GOLD);
}
static void hero(float x,float y){''','helpers')

# ---------- throwing axes ----------
rep('crystal(x,y,shots[i].kind?0xffe2a4ff:0xffe9f6ff);',
    'art_sprite(nf90_ui,512,256,((frames/2+i)&3)*16,0,16,16,x-8,y-8,16,16);','axes')
rep('"SHARPENED SHARDS"','"SHARPENED AXES"','axe name')
rep('"TWIN SHOT"','"TWIN AXES"','twin name')
rep('"SECOND PROJECTILE"','"THROW AN EXTRA AXE"','twin desc')

# ---------- dash carries on after a level up ----------
rep('apply(opts[choice]);upgrade=0;','apply(opts[choice]);upgrade=0;if(dash_frames>0){dash_frames=8;dash_cooldown=55;}','dash')

# ---------- turret and lightning ----------
rep('if(weapon[3]>0){float x=px-camx+18,y=py-camy+14;rect(x-7,y-4,14,9,0xff586075);rect(x-3,y-8,6,5,0xff72e9ff);rect(x-9,y+4,4,3,0xff242b3b);rect(x+5,y+4,4,3,0xff242b3b);}',
'''if(weapon[3]>0){int tier=weapon[3]>=5?2:weapon[3]>=3?1:0;float x=px-camx+24,y=py-camy+10;
 halo(x,y+12,13,0x50000000);if(turret_flash)halo(x,y-8,15,0x9040e0ff);
 art_sprite(nf90_ui,512,256,(tier*2+(turret_flash>0))*32,32,32,32,x-16,y-18+sinf(frames*0.12f),32,32);}''','turret')
rep('effect(px+18,py+14,enemies[t].x,enemies[t].y,1);','effect(px+24,py+2,enemies[t].x,enemies[t].y,3);turret_flash=6;','turret bolt')
rep('effect(px+18,py+14,enemies[u].x,enemies[u].y,1);','effect(px+24,py+2,enemies[u].x,enemies[u].y,3);','turret bolt 2')
span('if(f->kind==2){rect(x-3,y-3,6,4,0xffa8ffff);continue;}','if(weapon[3]>0){int tier',
'''if(f->kind==2){rect(x-3,y-3,6,4,0xffa8ffff);continue;}
if(f->kind==0){zap(x,y,ex,ey,2.5f,0x80ffd060,i*3);icon(3,128,ex-12,ey-12,24);}
else if(f->kind==3){zap(x,y,ex,ey,2.0f,0x9030b0ff,i*5);icon(3,128,ex-9,ey-9,18);}
else{blend_on();stroke(x,y,ex,ey,6,0x70ffd860);blend_off();stroke(x,y,ex,ey,2,0xffffffff);rect(ex-3,ey-3,6,6,0xffffffff);}
}
''','effects')

# ---------- Boyo specials ----------
rep(' buddy_special_flash=22;\n switch(active_boyo){',
''' buddy_special_flash=22;
 spfx_kind=active_boyo;spfx_t=36;spfx_n=0;
 spfx_x=(active_boyo==2||active_boyo==3||active_boyo==4)?buddy_x:px;
 spfx_y=(active_boyo==2||active_boyo==3||active_boyo==4)?buddy_y:py;
 {float r=active_boyo==1?230:active_boyo==2?220:active_boyo==4?245:0;
  for(i=0;i<EN&&spfx_n<(active_boyo==1?4:5);i++)if(enemies[i].on){float dx=enemies[i].x-(active_boyo==2?buddy_x:px),dy=enemies[i].y-(active_boyo==2?buddy_y:py);
   if(dx*dx+dy*dy<r*r){spfx_tx[spfx_n]=enemies[i].x;spfx_ty[spfx_n]=enemies[i].y;spfx_n++;}}}
 if(active_boyo==1)turret_flash=20;
 switch(active_boyo){''','special record')
rep('if(buddy_special_flash>0)buddy_special_flash--;',
    'if(buddy_special_flash>0)buddy_special_flash--;\nif(spfx_t>0)spfx_t--;if(toast_t>0)toast_t--;if(turret_flash>0)turret_flash--;','timers')
rep('if(aura&&scene==1)for(i=0;i<8;i++)','if(scene==1)special_fx();\nif(aura&&scene==1)for(i=0;i<8;i++)','special draw')
rep('static void reset(void){','static void reset(void){spfx_t=toast_t=turret_flash=0;','reset')

# ---------- treasure ----------
span(' {int reward=chest_reward(&chests[i]);','\n }}\nfor(i=0;i<GEMS',
''' halo(x,y+9,13,0x60000000);
 art_sprite(nf90_ui,512,256,112,0,32,32,x-22+sinf(frames*0.2f)*1.5f,y-26,44,44);
 art_sprite(nf90_ui,512,256,80,0,32,32,x-16,y-20+sinf(frames*0.15f)*2.0f,32,32);''','chest art')
rep('reward_id=chest_reward(&chests[i]);award_chest(reward_id);',
    'reward_id=chest_reward(&chests[i]);award_chest(reward_id);toast_id=reward_id;toast_t=100;','toast')

# ---------- bosses scale with level ----------
rep('for(i=0;i<EN;i++)if(!enemies[i].on){enemies[i]=(Enemy){x,y,type==4?90:type==5?170:type==7?340:type>=8&&type<=12?280+35*(type-8):230,1,type};return 1;}return 0;',
'''for(i=0;i<EN;i++)if(!enemies[i].on){float h=type==4?90:type==5?170:type==7?340:type>=8&&type<=12?280+35*(type-8):230;
 h*=1.0f+0.18f*(level-1);boss_max[i]=h;boss_lv[i]=level;enemies[i]=(Enemy){x,y,h,1,type};return 1;}return 0;''','boss hp')
rep('if(d<30&&hurt<=0&&dash_frames==0){hp-=15;','if(d<30&&hurt<=0&&dash_frames==0){hp-=15+CLAMP((boss_lv[i]-1)*0.7f,0,20);','boss damage')
span(' float cap=enemies[i].type==4?','\n break;\n}',
''' char bn[64];
 snprintf(bn,sizeof(bn),"%s  LV %d",enemies[i].type==4?"CRYSTAL WARDEN":enemies[i].type==5?"NIGHTFALL TITAN":enemies[i].type==7?"FORTRESS SIEGE GOLEM":enemies[i].type>=8&&enemies[i].type<=12?regional_boss_names[enemies[i].type-6]:"COCONUT MAN",boss_lv[i]);
 rect(128,31,224,13,0xff140c10);rect(130,33,220,9,0xff301c24);
 rect(130,33,220*CLAMP(enemies[i].hp/boss_max[i],0,1),9,0xff4650e6);rect(130,33,220*CLAMP(enemies[i].hp/boss_max[i],0,1),3,0xff8c96ff);
 ctext(240,47,bn,1,0xffffe6f0);''','boss bar')

# ---------- entrances: flat front wall, doorway set back ----------
rep('if(dx>-36&&dx<36&&dy>-40&&dy<14)return 1;\n }}else{',
    'if(dx>-36&&dx<36&&dy>-40&&dy<14)return 1;\n  if(fabsf(dx)>=18&&fabsf(dx)<44&&dy>=14&&dy<36)return 1;\n }\n  {float ax=fabsf(x-2048),ay=y-2048;if(ax>=26&&ax<90&&ay>=34&&ay<58)return 1;}\n }else{','gate walls')
rep('  dx=x-campx[map_id-1];dy=y-campy[map_id-1];',
    '  if(fabsf(dx)>=18&&fabsf(dx)<44&&dy>=14&&dy<36)return 1;\n  dx=x-campx[map_id-1];dy=y-campy[map_id-1];\n  if(fabsf(dx)>=24&&fabsf(dx)<72&&dy>=28&&dy<60)return 1;','bunker walls')
rep('fabsf(px-gate_x[i])<42&&py>gate_y[i]+14&&py<gate_y[i]+31','fabsf(px-gate_x[i])<18&&py>gate_y[i]+14&&py<gate_y[i]+27','gate trigger')
rep('fabsf(px-2160)<42&&py>2048+14&&py<2048+31','fabsf(px-2160)<18&&py>2048+14&&py<2048+27','return trigger')
rep('fabsf(px-2048)<86&&py>2048+34&&py<2048+53','fabsf(px-2048)<26&&py>2048+34&&py<2048+49','palace trigger')
rep('fabsf(px-campx[map_id-1])<72&&\n py>campy[map_id-1]+28&&py<campy[map_id-1]+47',
    'fabsf(px-campx[map_id-1])<24&&\n py>campy[map_id-1]+28&&py<campy[map_id-1]+41','bunker trigger')
rep('py=campy[indoor_boyo]+65;','py=campy[indoor_boyo]+82;','bunker exit')
rep('  text((int)x-16,(int)y-38,map_id?"FOREST":names[g],1,0xffffffff);',
    '  porch(160,map_id,88,22,x-44,y+14);\n  stext((int)x-16,(int)y-38,map_id?"FOREST":names[g],1,0xffffffff);','gate porch')
rep('  art_sprite(nf76_palace,256,256,0,0,256,256,cx-90,cy-140,180,180);',
    '  {art_sprite(nf76_palace,256,256,0,0,256,256,cx-90,cy-140,180,180);porch(264,0,180,24,cx-90,cy+34);}','palace porch')
# bunkers: add the porch, and a recruited Boyo no longer waits outside
rep('boyo(bx+46,by+44,0);}','porch(0,map_id,144,32,bx-72,by+28);if(!recruited[0])boyo(bx+90,by+44,0);}','fortress bunker')
rep('boyo(bx+46,by+44,2);}}','porch(0,map_id,144,32,bx-72,by+28);if(!recruited[2])boyo(bx+90,by+44,2);}}','power bunker')
rep('boyo(bx+46,by+44,map_id-1);}}','porch(0,map_id,144,32,bx-72,by+28);if(!recruited[map_id-1])boyo(bx+90,by+44,map_id-1);}}','zone bunkers')

# ---------- menus ----------
span('rect(0,0,SW,26,0xff211b2c);text(8,3,"HP"','\nif(scene==1&&!upgrade){if(near_chest>=0)','hud();','hud')
rep('if(scene==1){text(202,258,"SELECT MAP",1,0xffb9e7ff);',
    'if(scene==1){glass(0,254,SW,18,0x90100810);\n if(active_boyo>=0)glass(2,211,132,37,0x90100810);\n text(202,258,"SELECT MAP",1,0xffb9e7ff);','footer')
rep('if(scene==1&&challenge_complete_notice>0)text(105,102,"BOYO RECRUITED",2,0xffffdc9d);',
'''if(scene==1&&challenge_complete_notice>0){panel(120,92,240,34,C_GREEN);ctext(240,102,"BOYO RECRUITED!",2,C_GOLD);}
if(scene==1&&toast_t>0){panel(108,96+(challenge_complete_notice>0?36:0),264,44,C_GOLD);{int yy=96+(challenge_complete_notice>0?36:0);
 icon(toast_id,96,118,yy+6,32);stext(156,yy+9,reward_names[toast_id],1,C_GOLD);stext(156,yy+25,reward_desc[toast_id],1,0xffffffff);}}''','notices')
span('if(scene==0){rect(40,42,400,180','if(scene==2){\n rect(58,54','if(scene==0)title_screen();\n','title')
span('if(scene==2){\n rect(58,54','if(scene==5){',
'''if(scene==2){
 panel(58,54,364,170,C_CYAN);
 ctext(240,70,campnames[encounter],2,C_CYAN);ctext(240,104,challenge_titles[encounter],1,C_GOLD);
 ctext(240,128,challenge_goals[encounter],1,0xffffffff);ctext(240,154,"COMPLETE TO RECRUIT",1,C_PURPLE);
 ctext(240,182,"X START CHALLENGE",1,0xffffffff);ctext(240,200,"O LEAVE CAMP",1,C_DIM);
}
if(upgrade&&scene==1)upgrade_menu();
''','challenge and upgrade')
span('if(scene==4){\n rect(65,35','if(scene==6){','if(scene==4)inventory_menu();\n','inventory')
span('if(scene==6){\n rect(36,42','if(scene==7){\n rect(0,26',
'''if(scene==6){int k;char b[48];
 art_sprite(nf90_title,512,512,0,0,480,272,0,0,480,272);
 panel(70,14,340,122,C_GOLD);
 ctext(240,24,"CRYSTAL PALACE",3,C_CYAN);ctext(240,56,"THE SIX BOYOS ARE REUNITED",1,C_GOLD);
 ctext(240,74,"NIGHTFALL SURVIVAL COMPLETE",1,0xffffffff);
 snprintf(b,sizeof(b),"TIME %02d:%02d   KILLS %d   LV %d",seconds/60,seconds%60,kills,level);ctext(240,94,b,1,C_PURPLE);
 ctext(240,116,"PRESS START FOR A NEW RUN",1,C_GOLD);(void)k;
}
''','victory')
span('if(scene==7){\n rect(0,26','if(scene==8){\n explored','if(scene==7)room_scene();\n','rooms')
rep(' rect(35,28,410,221,0xff181b29);\n text(74,33,map_names[map_id],2,0xffd4c8ff);',
    ' glass(0,0,SW,SH,0x90000000);panel(35,28,410,226,C_CYAN);\n rect(172,54,136,136,0xff140c10);\n ctext(240,36,map_names[map_id],2,C_GOLD);','map frame')
rep('text(57,202,"CYAN YOU/GATES GOLD BASE PURPLE PALACE",1,0xffe7f6ff);\n text(120,232,"SELECT CLOSE",1,0xffffdc9d);',
    'ctext(240,204,"CYAN YOU/GATES  GOLD BASE  PURPLE PALACE",1,0xffffffff);\n ctext(240,232,"SELECT CLOSE",1,C_DIM);','map text')
span('if(scene==3){rect(80,85','sceGuFinish();sceGuSync',
'''if(scene==3){char b[48];glass(0,0,SW,SH,0xa0100840);panel(80,76,320,130,C_RED);
 ctext(240,90,"NIGHT HAS FALLEN",2,C_RED);
 snprintf(b,sizeof(b),"TIME %02d:%02d   KILLS %d",seconds/60,seconds%60,kills);ctext(240,128,b,1,0xffffffff);
 snprintf(b,sizeof(b),"LEVEL %d   BOYOS %d/6",level,recruited_count());ctext(240,146,b,1,C_CYAN);
 ctext(240,178,"PRESS START TO RESTART",1,C_GOLD);}
''','death')
# ---------- cheaper text: one draw call per string, so busy menus fit the display list ----------
span('static void text(int x,int y,const char *s,int scale,unsigned int c){','static unsigned int hash(',
r'''static void text(int x,int y,const char *s,int scale,unsigned int c){
 V *v=0;int pass,n=0;
 for(pass=0;pass<2;pass++){const char *p;int cx=x,cy=y,m=0;
  for(p=s;*p;p++){char ch=*p;int k,row,col,end;
   if(ch=='\n'){cx=x;cy+=8*scale;continue;}
   if(ch>='a'&&ch<='z')ch-=32;
   for(k=0;letters[k]&&letters[k]!=ch;k++);
   if(letters[k])for(row=0;row<7;row++)for(col=0;col<5;col=end+1){
    for(end=col;end<5&&(font[k][row]&(1<<(4-end)));end++);
    if(end>col){
     if(v){v[m]=(V){c,(float)(cx+col*scale),(float)(cy+row*scale),0};v[m+1]=(V){c,(float)(cx+end*scale),(float)(cy+(row+1)*scale),0};}
     m+=2;}
   }
   cx+=6*scale;
  }
  if(!pass){n=m;if(!n)return;v=(V*)sceGuGetMemory(n*sizeof(V));}
 }
 sceGuDrawArray(GU_SPRITES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,n,0,v);
}
''','text')
p.write_text(s)
print('v082: applied')
