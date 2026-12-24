#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
PSP_MODULE_INFO("Nightfall Survival", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
#define SW 480
#define SH 272
#define BW 512
#define EN 48
#define SHOTS 32
#define GEMS 48
#define PI 3.14159265f
#define WORLD 4096.0f
typedef struct __attribute__((aligned(4))) { unsigned int color; float x,y,z; } V;
typedef struct {float x,y,hp;int on;} E;
typedef struct {float x,y,vx,vy;int on;} S;
typedef struct {float x,y;int on;} G;
static unsigned int __attribute__((aligned(16))) list[262144];
static E e[EN]; static S s[SHOTS]; static G g[GEMS];
static unsigned int seed=0x5a17c9e3;
static float px=2048,py=2048,hp=100,maxhp=120,xp=0,need=10,spawn=0,fire=0,hurt=0;
static int lvl=1,kills=0,secs=0,dmg=1,rate=1,spd=0,up=0,choice=0,dead=0,frames=0;
static unsigned int oldbuttons=0;
/* 0 title, 1 playing, 2 encounter, 3 game over */
static int scene=0, encounter=0, recruited[3]={0,0,0}, camp_done[3]={0,0,0};
static int companion=0, facing=0, walking=0;
static int twin=0,aura=0,poi_active=-1;
#define POIS 14
typedef struct {float x,y;int type,used;} POI;
static POI poi[POIS];
static const char *poi_names[3]={"HEALING SHRINE","CRYSTAL FORGE","SUPPLY CACHE"};
static const char *boyos[3]={"JORY", "JESSE", "CHUCK"};
static const char *wares[3]={"IRON FENCE", "LOCKRIDGE BOT", "FIELD FIX"};
static const char *greetings[3]={"I HAVE A FIVE STAGE PLAN", "I BUILT THIS YESTERDAY", "EVERYONE IS APPRECIATED"};
static const float campx[3]={1895,2330,2070}, campy[3]={2050,1920,2350};
static float camx=0,camy=0;

static unsigned int rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static float rf(void){return (rnd()&65535)/65535.0f;}
static void tri(float x1,float y1,float x2,float y2,float x3,float y3,unsigned int c){
 V *v=(V*)sceGuGetMemory(3*sizeof(V));
 v[0]=(V){c,x1,y1,0};v[1]=(V){c,x2,y2,0};v[2]=(V){c,x3,y3,0};
 sceGuDrawArray(GU_TRIANGLES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,3,0,v);
}
static void rect(float x,float y,float w,float h,unsigned int c){tri(x,y,x+w,y,x+w,y+h,c);tri(x,y,x+w,y+h,x,y+h,c);}
static void disk(float x,float y,float r,unsigned int c){int i;for(i=0;i<8;i++){float a=i*PI/4,b=(i+1)*PI/4;tri(x,y,x+cosf(a)*r,y+sinf(a)*r,x+cosf(b)*r,y+sinf(b)*r,c);}}
/* Verified 5x7 bitmap font: each row is five pixels, left to right. */
static const char glyph_chars[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 :./+-%!?";
static const unsigned char glyph_rows[][7]={
 {0x0e,0x11,0x11,0x1f,0x11,0x11,0x11}, /* A */
 {0x1e,0x11,0x11,0x1e,0x11,0x11,0x1e}, /* B */
 {0x0f,0x10,0x10,0x10,0x10,0x10,0x0f}, /* C */
 {0x1e,0x11,0x11,0x11,0x11,0x11,0x1e}, /* D */
 {0x1f,0x10,0x10,0x1e,0x10,0x10,0x1f}, /* E */
 {0x1f,0x10,0x10,0x1e,0x10,0x10,0x10}, /* F */
 {0x0f,0x10,0x10,0x17,0x11,0x11,0x0f}, /* G */
 {0x11,0x11,0x11,0x1f,0x11,0x11,0x11}, /* H */
 {0x1f,0x04,0x04,0x04,0x04,0x04,0x1f}, /* I */
 {0x07,0x02,0x02,0x02,0x12,0x12,0x0c}, /* J */
 {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* K */
 {0x10,0x10,0x10,0x10,0x10,0x10,0x1f}, /* L */
 {0x11,0x1b,0x15,0x15,0x11,0x11,0x11}, /* M */
 {0x11,0x19,0x15,0x13,0x11,0x11,0x11}, /* N */
 {0x0e,0x11,0x11,0x11,0x11,0x11,0x0e}, /* O */
 {0x1e,0x11,0x11,0x1e,0x10,0x10,0x10}, /* P */
 {0x0e,0x11,0x11,0x11,0x15,0x12,0x0d}, /* Q */
 {0x1e,0x11,0x11,0x1e,0x14,0x12,0x11}, /* R */
 {0x0f,0x10,0x10,0x0e,0x01,0x01,0x1e}, /* S */
 {0x1f,0x04,0x04,0x04,0x04,0x04,0x04}, /* T */
 {0x11,0x11,0x11,0x11,0x11,0x11,0x0e}, /* U */
 {0x11,0x11,0x11,0x11,0x11,0x0a,0x04}, /* V */
 {0x11,0x11,0x11,0x15,0x15,0x15,0x0a}, /* W */
 {0x11,0x11,0x0a,0x04,0x0a,0x11,0x11}, /* X */
 {0x11,0x11,0x0a,0x04,0x04,0x04,0x04}, /* Y */
 {0x1f,0x01,0x02,0x04,0x08,0x10,0x1f}, /* Z */
 {0x0e,0x11,0x13,0x15,0x19,0x11,0x0e}, /* 0 */
 {0x04,0x0c,0x04,0x04,0x04,0x04,0x0e}, /* 1 */
 {0x0e,0x11,0x01,0x02,0x04,0x08,0x1f}, /* 2 */
 {0x1e,0x01,0x01,0x0e,0x01,0x01,0x1e}, /* 3 */
 {0x02,0x06,0x0a,0x12,0x1f,0x02,0x02}, /* 4 */
 {0x1f,0x10,0x10,0x1e,0x01,0x01,0x1e}, /* 5 */
 {0x0e,0x10,0x10,0x1e,0x11,0x11,0x0e}, /* 6 */
 {0x1f,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
 {0x0e,0x11,0x11,0x0e,0x11,0x11,0x0e}, /* 8 */
 {0x0e,0x11,0x11,0x0f,0x01,0x01,0x0e}, /* 9 */
 {0x00,0x00,0x00,0x00,0x00,0x00,0x00}, /*   */
 {0x00,0x04,0x04,0x00,0x04,0x04,0x00}, /* : */
 {0x00,0x00,0x00,0x00,0x00,0x04,0x04}, /* . */
 {0x01,0x01,0x02,0x04,0x08,0x10,0x10}, /* / */
 {0x00,0x04,0x04,0x1f,0x04,0x04,0x00}, /* + */
 {0x00,0x00,0x00,0x1f,0x00,0x00,0x00}, /* - */
 {0x19,0x1a,0x02,0x04,0x08,0x0b,0x13}, /* % */
 {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, /* ! */
 {0x0e,0x11,0x01,0x02,0x04,0x00,0x04}, /* ? */
};
static void text(int x,int y,const char *str,int scale,unsigned int color){
 int ox=x; while(*str){char c=*str++;int k,row,col;if(c=='\n'){y+=8*scale;x=ox;continue;}
 if(c>='a'&&c<='z')c-=32;
 for(k=0;glyph_chars[k]&&glyph_chars[k]!=c;k++);
 if(glyph_chars[k])for(row=0;row<7;row++)for(col=0;col<5;col++)
 if(glyph_rows[k][row]&(1u<<(4-col)))rect(x+col*scale,y+row*scale,scale,scale,color);
 x+=6*scale;
 }
}
/* Pixel-art figures assembled from tiny opaque rectangles: no external textures. */
static void crystal(float x,float y,unsigned int c){
 rect(x-2,y-5,4,9,c);rect(x-4,y-2,2,4,c);rect(x+2,y-3,2,5,c);
 rect(x-1,y-4,1,6,0xffe7f7ff);
}
static void hero(float x,float y){
 int step=walking && ((frames/7)&1) ? 2 : 0;
 /* Marc: yellow toque, dark beard, glasses, red plaid, boots and axe. */
 rect(x-7,y+6+step,5,6,0xff4b3428);rect(x+2,y+6-step,5,6,0xff4b3428);
 rect(x-8,y-6,16,13,0xff252531);
 rect(x-9,y-4,2,8,0xffa8a1c7);rect(x+8,y-4,2,8,0xffa8a1c7);rect(x-8,y-5,7,11,0xff3030b8);
 rect(x+1,y-5,7,11,0xff3030b8);rect(x-7,y-4,14,2,0xff151724);
 rect(x-6,y+1,12,2,0xff191822);
 rect(x-6,y-13,12,9,0xffc18c65);rect(x-7,y-15,14,4,0xff36b4d7);
 rect(x-6,y-10,12,3,0xff322b22);
 if(facing==1)rect(x-7,y-10,5,3,0xffc18c65);
 if(facing==2)rect(x+2,y-10,5,3,0xffc18c65);
 if(facing==3)rect(x-6,y-10,12,7,0xff37261f);rect(x-5,y-9,4,2,0xff17151a);rect(x+1,y-9,4,2,0xff17151a);
 rect(x-5,y-5,10,4,0xff342922);
 rect(x+10,y-14,2,21,0xff37689b);rect(x+8,y-15,8,5,0xffc6c8d7);crystal(x+14,y-15,0xffec73db);
}
static void boyo(float x,float y,int who){
 unsigned int shirt=who==0?0xffddd9bf:who==1?0xff886044:0xff597b64;
 rect(x-6,y+5,5,6,0xff40343a);rect(x+1,y+5,5,6,0xff40343a);
 rect(x-7,y-6,14,12,shirt);rect(x-6,y-14,12,9,0xffc99b79);
 rect(x-7,y-16,14,4,who==2?0xffb6a47a:0xff3b2927);
 if(who==0){rect(x-6,y-11,12,3,0xff161820);rect(x-3,y+1,6,3,0xff987c62);}
 if(who==1){rect(x-5,y-11,4,2,0xff181a25);rect(x+1,y-11,4,2,0xff181a25);rect(x-4,y-3,8,9,0xff6b6852);}
 if(who==2){rect(x-4,y-5,8,4,0xff513b29);rect(x+8,y-11,2,16,0xff91dbef);}
}
static void camp(float x,float y,int who){
 rect(x-29,y-24,58,48,0xff29263e);rect(x-27,y-22,54,44,0xff45405a);
 rect(x-23,y-18,46,6,0xff73654b);rect(x-22,y+14,44,5,0xff71604b);
 crystal(x-19,y+8,0xffec73db);boyo(x+6,y+2,who);
}
/* Low-cost deterministic farm tiles and decorative crystal groves. */
static void terrain(void){
 int x,y,tx,ty;unsigned int n;
 rect(0,26,SW,SH-26,0xff242b24);
 /* Tiles are indexed in world space, so they remain fixed while camera moves. */
 for(ty=(int)camy/16;ty<((int)camy+SH)/16+2;ty++)
 for(tx=(int)camx/16;tx<((int)camx+SW)/16+2;tx++){
 x=tx*16-(int)camx;y=ty*16-(int)camy;
 n=(unsigned int)(tx*7919u+ty*104729u+0x12345u);n^=n>>11;n*=2654435761u;
 if((n&7u)==0)rect(x+2,y+7,5,2,0xff3c4930);
 if((n&15u)==1){rect(x+9,y+4,2,6,0xff477041);rect(x+7,y+6,6,2,0xff477041);}
 if((n&31u)==2){rect(x+4,y+10,5,3,0xff37393a);rect(x+6,y+9,3,1,0xff77717c);}
 if((n&127u)==12)crystal(x+8,y+10,0xffc55bea);
 if((n&255u)==36){rect(x+2,y+2,13,3,0xff51402d);rect(x+7,y-3,3,7,0xff477447);}
 }
 /* Farm fence and crop rows around the starting clearing. */
 for(x=1830;x<2290;x+=24){int sx=x-(int)camx,sy=1830-(int)camy;
 if(sx>-30&&sx<SW+30&&sy>-30&&sy<SH+30){
 rect(sx,sy,3,18,0xff685039);rect(sx,sy+6,23,3,0xff806344);
 }}
}
static void spawn_enemy(void){int i;for(i=0;i<EN;i++)if(!e[i].on){float a=rf()*2*PI,x=px+cosf(a)*175,y=py+sinf(a)*175;if(x<16)x=16;if(x>WORLD-16)x=WORLD-16;if(y<16)y=16;if(y>WORLD-16)y=WORLD-16;e[i]=(E){x,y,2.0f+(secs/45)*0.4f,1};return;}}
static void shoot(int extra){int i,t=-1;float best=1e12f;for(i=0;i<EN;i++)if(e[i].on){float dx=e[i].x-px,dy=e[i].y-py,d=dx*dx+dy*dy;if(d<best){best=d;t=i;}}if(t<0)return;for(i=0;i<SHOTS;i++)if(!s[i].on){float dx=e[t].x-px,dy=e[t].y-py,l=sqrtf(dx*dx+dy*dy);if(l<0.1f)l=0.1f;s[i]=(S){px,py,(dx/l+extra*(-dy/l)*0.22f)*210,(dy/l+extra*(dx/l)*0.22f)*210,1};return;}}
static void gem(float x,float y){int i;for(i=0;i<GEMS;i++)if(!g[i].on){g[i]=(G){x,y,1};return;}}
static void init_pois(void){
 int i;unsigned int h;
 for(i=0;i<POIS;i++){
 h=0x9e3779b9u^(unsigned int)(i*747796405u+2891336453u);
 h^=h>>16;h*=2246822519u;h^=h>>13;
 poi[i].x=180+(h%3730u);
 h=h*1664525u+1013904223u;
 poi[i].y=180+(h%3730u);
 /* Keep a few near the starting area, with no camp overlap. */
 if(i==0){poi[i].x=2160;poi[i].y=2130;}
 if(i==1){poi[i].x=1810;poi[i].y=2180;}
 poi[i].type=i%3;poi[i].used=0;
 }
}
static void draw_poi(float x,float y,int type){
 unsigned int c=type==0?0xff7cdb73:type==1?0xff57d6ff:0xff61c5e8;
 rect(x-13,y-7,26,18,0xff343143);
 rect(x-11,y+7,22,4,0xff817366);
 if(type==0){rect(x-2,y-9,4,16,c);rect(x-8,y-3,16,4,c);}
 else if(type==1){crystal(x,y-3,c);rect(x-9,y+4,18,3,0xff77758a);}
 else {rect(x-9,y-5,18,12,0xff42607b);rect(x-9,y-5,18,3,c);rect(x-2,y,4,5,0xffe7f7ff);}
}
static void reset(void){init_pois();scene=1;encounter=0;companion=0;memset(recruited,0,sizeof(recruited));memset(camp_done,0,sizeof(camp_done));memset(e,0,sizeof(e));memset(s,0,sizeof(s));memset(g,0,sizeof(g));px=2048;py=2048;camx=px-240;camy=py-145;hp=100;maxhp=120;xp=0;need=10;spawn=fire=hurt=0;lvl=1;kills=secs=0;dmg=rate=1;spd=up=choice=dead=0;twin=aura=0;poi_active=-1;frames=0;facing=walking=0;}
static void update(SceCtrlData *p){float dt=1.0f/30.0f;int i,j;unsigned int pressed=p->Buttons&~oldbuttons;oldbuttons=p->Buttons;
 if(scene==0){if(pressed&PSP_CTRL_START)reset();return;}
 if(scene==2){if(pressed&PSP_CTRL_CIRCLE){scene=1;return;}
 if(pressed&PSP_CTRL_CROSS){
 if(!recruited[encounter]){recruited[encounter]=1;companion++;}
 if(encounter==0){hp+=15;if(hp>maxhp)hp=maxhp;}
 if(encounter==1){dmg++;}
 if(encounter==2){hp+=35;if(hp>maxhp)hp=maxhp;}
 camp_done[encounter]=1;scene=1;
 }return;}
 if(dead){scene=3;if(pressed&PSP_CTRL_START)reset();return;}
 if(scene==3){if(pressed&PSP_CTRL_START)reset();return;}
 if(up){
 if(pressed&PSP_CTRL_UP)choice=(choice+3)%4;
 if(pressed&PSP_CTRL_DOWN)choice=(choice+1)%4;
 if(pressed&PSP_CTRL_CROSS){
 if(choice==0){dmg++;rate++;}
 if(choice==1){maxhp+=20;hp+=20;if(hp>maxhp)hp=maxhp;}
 if(choice==2){twin++;if(twin>3)twin=3;}
 if(choice==3){aura++;if(aura>5)aura=5;}
 up=0;}return;}
 float ax=0,ay=0;if(p->Lx<105)ax=-1;else if(p->Lx>150)ax=1;if(p->Ly<105)ay=-1;else if(p->Ly>150)ay=1;float l=sqrtf(ax*ax+ay*ay);
 walking=(l>0);if(l>0){ax/=l;ay/=l;if(fabsf(ax)>fabsf(ay))facing=ax>0?2:1;else facing=ay>0?0:3;}px+=ax*(112+spd*10)*dt;py+=ay*(112+spd*10)*dt;if(px<16)px=16;if(px>WORLD-16)px=WORLD-16;if(py<16)py=16;if(py>WORLD-16)py=WORLD-16;
 /* Three discoverable safe camps; stand near one and press Square. */
 for(i=0;i<3;i++)if(!camp_done[i]){
 float cx=px-campx[i],cy=py-campy[i];
 if(cx*cx+cy*cy<36*36 && (pressed&PSP_CTRL_SQUARE)){encounter=i;scene=2;return;}
 }
 poi_active=-1;
 for(i=0;i<POIS;i++)if(!poi[i].used){
 float dx=px-poi[i].x,dy=py-poi[i].y;
 if(dx*dx+dy*dy<38*38){poi_active=i;
 if(pressed&PSP_CTRL_SQUARE){
 poi[i].used=1;
 if(poi[i].type==0){hp+=45;if(hp>maxhp)hp=maxhp;}
 if(poi[i].type==1){dmg++;}
 if(poi[i].type==2){maxhp+=15;hp+=15;}
 poi_active=-1;
 }break;}
 }
 if(frames%30==0)secs++;spawn+=dt;{float sr=0.85f-secs/240.0f;if(sr<0.22f)sr=0.22f;if(spawn>=sr){spawn=0;spawn_enemy();if(secs>45&&rf()<0.3f)spawn_enemy();}}
 fire+=dt;if(fire>=0.75f/(1+rate*0.18f)){fire=0;shoot(0);if(twin>0)shoot(1);}if(hurt>0)hurt-=dt;
 /* Companions add modest periodic auto-damage without changing the weapon system. */
 if(companion>0 && frames%45==0){for(i=0;i<EN;i++)if(e[i].on){
 float dx=e[i].x-px,dy=e[i].y-py;if(dx*dx+dy*dy<110*110){
 e[i].hp-=companion;if(e[i].hp<=0){gem(e[i].x,e[i].y);e[i].on=0;kills++;}break;
 }}}

 if(aura>0 && frames%30==0){for(i=0;i<EN;i++)if(e[i].on){
 float dx=e[i].x-px,dy=e[i].y-py;
 if(dx*dx+dy*dy<(36+aura*12)*(36+aura*12)){
 e[i].hp-=aura;if(e[i].hp<=0){gem(e[i].x,e[i].y);e[i].on=0;kills++;}
 }}}
 for(i=0;i<EN;i++)if(e[i].on){float dx=px-e[i].x,dy=py-e[i].y,d=sqrtf(dx*dx+dy*dy);if(d>500){e[i].on=0;continue;}if(d<0.1f)d=0.1f;e[i].x+=dx/d*38*dt;e[i].y+=dy/d*38*dt;if(d<14&&hurt<=0){hp-=10;hurt=0.65f;if(hp<=0){hp=0;dead=1;}}}
 for(i=0;i<SHOTS;i++)if(s[i].on){s[i].x+=s[i].vx*dt;s[i].y+=s[i].vy*dt;if(s[i].x<0||s[i].x>WORLD||s[i].y<0||s[i].y>WORLD||
 (s[i].x-px)*(s[i].x-px)+(s[i].y-py)*(s[i].y-py)>330*330){s[i].on=0;continue;}for(j=0;j<EN;j++)if(e[j].on){float dx=s[i].x-e[j].x,dy=s[i].y-e[j].y;if(dx*dx+dy*dy<100){e[j].hp-=dmg;s[i].on=0;if(e[j].hp<=0){gem(e[j].x,e[j].y);e[j].on=0;kills++;}break;}}}
 for(i=0;i<GEMS;i++)if(g[i].on){float dx=px-g[i].x,dy=py-g[i].y,d=sqrtf(dx*dx+dy*dy);if(d>620){g[i].on=0;continue;}if(d<14){g[i].on=0;xp++;if(xp>=need){xp-=need;lvl++;need*=1.25f;up=1;choice=0;}}else if(d<60&&d>0.1f){g[i].x+=dx/d*85*dt;g[i].y+=dy/d*85*dt;}}
}
static void draw(void){int i;char buf[64];
 camx=px-240;camy=py-145;
 if(camx<0)camx=0;if(camy<0)camy=0;
 if(camx>WORLD-SW)camx=WORLD-SW;
 if(camy>WORLD-SH)camy=WORLD-SH;
 sceGuStart(GU_DIRECT,list);sceGuClearColor(0xff10131c);sceGuClear(GU_COLOR_BUFFER_BIT);sceGuDisable(GU_DEPTH_TEST);sceGuDisable(GU_TEXTURE_2D);
 terrain();
 for(i=0;i<POIS;i++)if(!poi[i].used){
 float sx=poi[i].x-camx,sy=poi[i].y-camy;
 if(sx>-24&&sx<SW+24&&sy>18&&sy<SH+24)draw_poi(sx,sy,poi[i].type);
 }
 for(i=0;i<GEMS;i++)if(g[i].on)crystal(g[i].x-camx,g[i].y-camy,0xffffff35);
 for(i=0;i<EN;i++)if(e[i].on){rect(e[i].x-camx-7,e[i].y-camy-4,14,9,0xff33417f);crystal(e[i].x-camx,e[i].y-camy-5,0xff278bef);rect(e[i].x-camx-4,e[i].y-camy,2,2,0xffb6faff);rect(e[i].x-camx+3,e[i].y-camy,2,2,0xffb6faff);}
 for(i=0;i<SHOTS;i++)if(s[i].on)disk(s[i].x-camx,s[i].y-camy,2,0xffe9f6ff);
 for(i=0;i<3;i++)if(!camp_done[i])camp(campx[i]-camx,campy[i]-camy,i);
 if(hurt<=0||frames%6<3)hero(px-camx,py-camy);
 for(i=0;i<3;i++)if(recruited[i])boyo(px-camx-25+i*14,py-camy+20,i);
 for(i=0;i<3;i++)if(!camp_done[i]){
 float dx=px-campx[i],dy=py-campy[i];
 if(dx*dx+dy*dy<36*36)text(160,242,"SQUARE TALK TO BOYO",1,0xffe8c8fa);
 }
 rect(0,0,SW,26,0xff211b2c);
 snprintf(buf,sizeof(buf),"X%d Y%d",(int)px,(int)py);text(8,258,buf,1,0xffa8c6a8);
 text(8,3,"HP",1,0xffe7f3ff);rect(24,4,96,7,0xff402a35);rect(24,4,96*(hp/maxhp),7,0xff50dc89);
 text(130,3,"XP",1,0xffe7f3ff);rect(146,4,96,7,0xff26384d);rect(146,4,96*(xp/need),7,0xff55cfff);
 snprintf(buf,sizeof(buf),"LV %d",lvl);text(253,3,buf,1,0xffe7f3ff);
 snprintf(buf,sizeof(buf),"KILLS %d",kills);text(310,3,buf,1,0xffe7f3ff);
 snprintf(buf,sizeof(buf),"%02d:%02d",secs/60,secs%60);text(430,3,buf,1,0xffffd78a);
 snprintf(buf,sizeof(buf),"%d/%d",(int)hp,(int)maxhp);text(24,15,buf,1,0xffd4e6f3);
 if(poi_active>=0 && scene==1 && !up){
 snprintf(buf,sizeof(buf),"SQUARE %s",poi_names[poi[poi_active].type]);
 text(130,232,buf,1,0xffa8f3ff);
 }
 if(aura>0 && scene==1){
 float radius=36+aura*12;
 for(i=0;i<12;i++){
 float a=(float)i*PI/6+frames*0.025f;
 crystal(px-camx+cosf(a)*radius,py-camy+sinf(a)*radius,0xffeacb65);
 }}
 if(scene==0){rect(40,42,400,180,0xff28213d);
 text(90,63,"NIGHTFALL SURVIVAL",2,0xffc6b1ff);
 text(112,111,"CRYSTAL PALACE FARMS",1,0xff7ee4ff);
 text(140,150,"PRESS START",2,0xffffd78a);
 text(110,193,"MARC AND THE BOYOS",1,0xffd3c2ed);}
 if(scene==2){rect(58,54,364,168,0xff201b34);rect(64,60,352,156,0xff423251);
 snprintf(buf,sizeof(buf),"%s SAFE CAMP",boyos[encounter]);text(110,74,buf,2,0xffa8f3ff);
 text(91,112,greetings[encounter],1,0xffffdc9d);
 snprintf(buf,sizeof(buf),"BONUS %s",wares[encounter]);text(91,143,buf,1,0xffe6b8ff);
 text(91,174,"X RECRUIT AND TAKE BONUS",1,0xffffffff);
 text(91,195,"O LEAVE CAMP",1,0xffe9b6c9);}
 if(up && scene==1){
 static const char *names[4]={"SHARPENED SHARDS","IRON HEART","TWIN SHOT","CRYSTAL AURA"};
 static const char *descs[4]={"DAMAGE AND FIRE RATE","MAX HP PLUS 20","EXTRA AUTO PROJECTILE","PULSE DAMAGE NEAR MARC"};
 rect(65,38,350,198,0xff171323);rect(69,42,342,190,0xff332448);
 text(127,49,"CRYSTAL AWAKENING",2,0xff79eaff);
 for(i=0;i<4;i++){
 int yy=81+i*35;
 rect(83,yy,314,32,choice==i?0xff4e567d:0xff292b42);
 text(97,yy+4,names[i],1,0xffffffff);
 text(97,yy+17,descs[i],1,0xffa8d8f4);
 }
 text(140,224,"UP DOWN SELECT  X CONFIRM",1,0xffe8c8fa);
 }
 if(scene==3){rect(80,85,320,112,0xff28243a);text(144,100,"NIGHT HAS FALLEN",2,0xffee819b);
 snprintf(buf,sizeof(buf),"TIME %02d:%02d   KILLS %d",secs/60,secs%60,kills);text(130,136,buf,1,0xffffffff);
 text(145,168,"PRESS START TO RESTART",1,0xffe5c15a);}
 sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();}
static int exit_cb(int a,int b,void*c){(void)a;(void)b;(void)c;sceKernelExitGame();return 0;}
static int cb_thread(SceSize a,void*b){(void)a;(void)b;int cb=sceKernelCreateCallback("Exit Callback",exit_cb,0);sceKernelRegisterExitCallback(cb);sceKernelSleepThreadCB();return 0;}
int main(void){int th=sceKernelCreateThread("Callback Thread",cb_thread,0x11,0xFA0,0,0);if(th>=0)sceKernelStartThread(th,0,0);sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);sceGuInit();sceGuStart(GU_DIRECT,list);sceGuDrawBuffer(GU_PSM_8888,(void*)0,BW);sceGuDispBuffer(SW,SH,(void*)0x88000,BW);sceGuDepthBuffer((void*)0x110000,BW);sceGuOffset(2048-SW/2,2048-SH/2);sceGuViewport(2048,2048,SW,SH);sceGuDepthRange(65535,0);sceGuScissor(0,0,SW,SH);sceGuEnable(GU_SCISSOR_TEST);sceGuDisable(GU_DEPTH_TEST);sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuDisplay(GU_TRUE);reset();scene=0;for(;;){SceCtrlData p;sceCtrlReadBufferPositive(&p,1);update(&p);draw();frames++;}return 0;}
