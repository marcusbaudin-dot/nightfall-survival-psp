#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspctrl.h>
#include <pspge.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "nightfall_art.h"
#include "nightfall_boyos.h"
#include "nightfall_cast_alpha.h"
PSP_MODULE_INFO("Nightfall Survival",0,1,0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
#define SW 480
#define SH 272
#define BW 512
#define WORLD 4096
#define EN 48
#define SHOTS 64
#define GEMS 96
#define POIS 16
#define BOYOS 6
#define PI 3.14159265f
#define OPTIONS 3
#define UPGRADES 12
#define CLAMP(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
typedef struct __attribute__((aligned(4))) {unsigned int c;float x,y,z;} V;
typedef struct {float x,y,hp;int on,type;} Enemy;
typedef struct {float x,y,vx,vy;int on,kind;} Shot;
typedef struct {float x,y;int on,value;} Gem;
typedef struct {float x,y;int type,used;} Poi;
static unsigned int __attribute__((aligned(16))) list[262144];
typedef struct {float x1,y1,x2,y2;int life,kind;} Effect;
static Effect effects[24];
static Enemy enemies[EN];static Shot shots[SHOTS];static Gem gems[GEMS];static Poi pois[POIS];
static unsigned int seed=0x5a17c9e3,oldbuttons=0;
static float px=2048,py=2048,camx,camy,hp=100,maxhp=120,xp=0,need=10,spawn=0,fire=0,hurt=0,magnet=35;
static int level=1,kills=0,seconds=0,frames=0,damage=1,rate=1,speed=0,dead=0,scene=0,upgrade=0,choice=0,opts[OPTIONS];
static int facing=0,walking=0,weapon[4]={1,0,0,0},aura=0,regen=0,companions=0;
#define CHESTS 4
#define REWARDS 7
typedef struct {float x,y;int on,boss;} Chest;
static Chest chests[CHESTS];
static int near_chest=-1,open_chest=-1,reward_id=0;
static int relic_damage=0,relic_lightning=0,relic_turret=0,relic_aura=0;
static int dash_frames=0,dash_cooldown=0;
static float dash_x=0,dash_y=0;
static const char *reward_names[REWARDS]={"PRISMATIC HEART","LUMBERJACK BLESSING","CRYSTAL VACUUM","OVERCHARGED CORE","LOCKRIDGE PROTOTYPE","COCONUT RELIC","EVOLUTION STONE"};
static const char *reward_desc[REWARDS]={"MAX HP PLUS 30","ALL WEAPONS HIT HARDER","COLLECT NEARBY XP","LIGHTNING DAMAGE BOOST","TURRET DAMAGE BOOST","AURA AND MAGNET BOOST","EVOLVE A WEAPON"};
static int wave_time=0, wave_hit[EN],sky_time=0,sky_count=0;
static float sky_x[EN],sky_y[EN],wave_x,wave_y;
static int recruited[BOYOS],camp_done[BOYOS],encounter=0,nearpoi=-1,nearcamp=-1;
static float campx[BOYOS],campy[BOYOS];
static int palace_open=0, zone_now=-1, zone_notice=0;
static int map_id=0; /* 0 forest, 1 fortress */
static unsigned char explored[2][64*64];
static int map_visible=0,bunker_ready=0;
static int next_boss_time=180,boss_wave=0;
static int active_boyo=-1,fortress_boss_spawned=0,fortress_boss_defeated=0;
static float buddy_x=2048,buddy_y=2048;
static int portal_cooldown=0,bunker_cooldown=0;
static const char *buddy_abilities[BOYOS]={"SHIELD BASH","TURRET BURST","ARC LIGHTNING","SPIRIT AURA","TRAIL SHOT","FORE DRIVE"};
static int challenge=-1, challenge_start_seconds=0, challenge_start_kills=0;
static int challenge_start_xp=0, challenge_start_shots=0, total_xp_collected=0,total_shots=0;
static int challenge_complete_notice=0;
static const char *challenge_titles[BOYOS]={"DEFEND JORY KEEN BUNKER","TEST JESSE TURRET","CHARGE POWER STATION","ENDURE HAUNTED WOODS","CLEAR FOREST TRAIL","CODY TARGET PRACTICE"};
static const char *challenge_goals[BOYOS]={"SURVIVE 20 SECONDS","DEFEAT 8 ENEMIES","COLLECT 12 XP","SURVIVE 30 SECONDS","DEFEAT 12 ENEMIES","FIRE 20 PROJECTILES"};
static const int challenge_targets[BOYOS]={20,8,12,30,12,20};

static const char *zone_names[BOYOS]={"THE FORTRESS","THE WORKSHOP","THE POWER STATION","THE HAUNTED WOODS","THE WILDERNESS","THE LOST FAIRWAY"};
static const unsigned int ground_colors[BOYOS]={0xff313a32,0xff383332,0xff3c3930,0xff342a3a,0xff293c30,0xff354333};
static const unsigned int accent_colors[BOYOS]={0xff8f7954,0xff6f8796,0xff5fc3e5,0xff9a61bc,0xff648a63,0xffb6a75b};
static int recruited_count(void){int i,n=0;for(i=0;i<BOYOS;i++)n+=recruited[i]!=0;return n;}
static int zone_at(float x,float y){int i,z=0;float best=1e30f;
 if(map_id==1)return 0;
 for(i=0;i<BOYOS;i++){float dx=x-campx[i],dy=y-campy[i],d=dx*dx+dy*dy;
 if(d<best){best=d;z=i;}}
 return z;
}

static const char *names[BOYOS]={"JORY KEEN","JESSE LOCKRIDGE","CHUCK","CAMDAWG","JEREMY","CODY"};
static const char *campnames[BOYOS]={"JORY KEEN BUNKER","JESSE WORKSHOP","CHUCK SUPPLIES","HAUNTED CAMP","FOREST LOOKOUT","GOLF COURSE"};
static const char *upnames[UPGRADES]={"SHARPENED SHARDS","IRON HEART","TWIN SHOT","CRYSTAL AURA","CRYSTAL MAGNET","SWIFT BOOTS","RAPID FIRE","REGENERATION","LIGHTNING STAFF","LOCKRIDGE TURRET","CRYSTAL SHOCKWAVE","SKYFIRE STRIKE"};
static const char *updesc[UPGRADES]={"MORE DAMAGE","MAX HP PLUS 20","SECOND PROJECTILE","DAMAGE NEAR MARC","BIGGER XP PICKUP RANGE","MOVE FASTER","SHOOT MORE OFTEN","RECOVER HEALTH","AUTOMATIC LIGHTNING","AUTOMATIC TURRET","ONE SHOT EXPANDING BLAST","STRIKE ALL VISIBLE ENEMIES"};
static unsigned int rnd(void){seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;return seed;}
static float rf(void){return (rnd()&65535)/65535.0f;}
static void tri(float x,float y,float a,float b,float d,float e,unsigned int c){V *v=(V*)sceGuGetMemory(3*sizeof(V));v[0]=(V){c,x,y,0};v[1]=(V){c,a,b,0};v[2]=(V){c,d,e,0};sceGuDrawArray(GU_TRIANGLES,GU_COLOR_8888|GU_VERTEX_32BITF|GU_TRANSFORM_2D,3,0,v);}
static void rect(float x,float y,float w,float h,unsigned int c){tri(x,y,x+w,y,x+w,y+h,c);tri(x,y,x+w,y+h,x,y+h,c);}
static void disk(float x,float y,float r,unsigned int c){int i;for(i=0;i<8;i++){float a=i*PI/4,b=(i+1)*PI/4;tri(x,y,x+cosf(a)*r,y+sinf(a)*r,x+cosf(b)*r,y+sinf(b)*r,c);}}
/* Small self-contained 5x7 bitmap font, rows are five bits wide. */
static const char letters[]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 :./+-%!?";
static const unsigned char font[][7]={
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
{15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
{7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
{17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
{14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
{30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
{14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
{14,17,17,15,1,1,14},{0,0,0,0,0,0,0},{0,4,4,0,4,4,0},
{0,0,0,0,0,4,4},{1,1,2,4,8,16,16},{0,4,4,31,4,4,0},
{0,0,0,31,0,0,0},{25,26,2,4,8,11,19},{4,4,4,4,4,0,4},
{14,17,1,2,4,0,4}};
static void text(int x,int y,const char *s,int scale,unsigned int c){int origin=x;while(*s){int k,row,col;char ch=*s++;if(ch=='\n'){x=origin;y+=8*scale;continue;}if(ch>='a'&&ch<='z')ch-=32;for(k=0;letters[k]&&letters[k]!=ch;k++);if(letters[k])for(row=0;row<7;row++)for(col=0;col<5;col++)if(font[k][row]&(1<<(4-col)))rect(x+col*scale,y+row*scale,scale,scale,c);x+=6*scale;}}
static unsigned int hash(int x,int y){unsigned int n=(unsigned int)x*374761393u+(unsigned int)y*668265263u+0x12345u;n=(n^(n>>13))*1274126177u;return n^(n>>16);}
/* Mountains are 64x64 world cells. Safe central clearing, otherwise deterministic ridges. */
static int rockcell(int cx,int cy){unsigned int n;if(cx<0||cy<0||cx>=64||cy>=64)return 1;if(cx>=29&&cx<=35&&cy>=29&&cy<=35)return 0;n=hash(cx/2+map_id*113,cy/2+map_id*59);return (n%13==0 || (n%19==1 && (cx+cy)%3!=0));}
static int blocked(float x,float y){int cx=(int)x/64,cy=(int)y/64;if(x<16||y<16||x>WORLD-16||y>WORLD-16)return 1;return rockcell(cx,cy);}
/* Low-cost 64x64 navigation field. Rebuilt every 15 frames for bosses.
   No teleporting: bosses follow open terrain cells around mountains. */
static short navdist[64*64];
static unsigned short navqueue[64*64];
static void update_navigation(void){
 int i,head=0,tail=0,cx=CLAMP((int)px/64,0,63),cy=CLAMP((int)py/64,0,63);
 for(i=0;i<4096;i++)navdist[i]=-1;
 if(rockcell(cx,cy))return;
 i=cy*64+cx;navdist[i]=0;navqueue[tail++]=(unsigned short)i;
 while(head<tail){
 int at=navqueue[head++],x=at%64,y=at/64,k;
 static const int ox[4]={1,-1,0,0},oy[4]={0,0,1,-1};
 for(k=0;k<4;k++){int nx=x+ox[k],ny=y+oy[k],next=ny*64+nx;
 if(nx<0||nx>=64||ny<0||ny>=64)continue;
 if(navdist[next]>=0||rockcell(nx,ny))continue;
 navdist[next]=navdist[at]+1;navqueue[tail++]=(unsigned short)next;
 }
 }
}
static void boss_step(int i,float dt){
 Enemy *b=&enemies[i];int cx=(int)b->x/64,cy=(int)b->y/64,k,best=-1,bd=32767;
 static const int ox[4]={1,-1,0,0},oy[4]={0,0,1,-1};
 float tx=px,ty=py,dx,dy,d,step;
 if(cx>=0&&cx<64&&cy>=0&&cy<64){
 int here=cy*64+cx;
 if(navdist[here]>0){
 for(k=0;k<4;k++){int nx=cx+ox[k],ny=cy+oy[k],n=ny*64+nx;
 if(nx<0||nx>=64||ny<0||ny>=64)continue;
 if(navdist[n]>=0&&navdist[n]<bd){bd=navdist[n];best=k;}
 }
 if(best>=0){tx=(cx+ox[best]+0.5f)*64;ty=(cy+oy[best]+0.5f)*64;}
 }
 }
 dx=tx-b->x;dy=ty-b->y;d=sqrtf(dx*dx+dy*dy);if(d<0.01f)return;
 step=(fabsf(px-b->x)+fabsf(py-b->y)>320?130.0f:85.0f)*dt;
 if(step>d)step=d;
 if(!blocked(b->x+dx/d*step,b->y))b->x+=dx/d*step;
 if(!blocked(b->x,b->y+dy/d*step))b->y+=dy/d*step;
}
static void crystal(float x,float y,unsigned int c){rect(x-2,y-5,4,9,c);rect(x-4,y-2,2,4,c);rect(x+2,y-3,2,5,c);rect(x-1,y-4,1,6,0xffe7f7ff);}
/* Four 16x24 frames packed in a 64x32 RGBA8888 texture.
   Generated once at startup, not drawn as dozens of GU rectangles per frame. */
typedef struct __attribute__((aligned(4))) {float u,v,x,y,z;} TV;
static unsigned int __attribute__((aligned(16))) marc_atlas[128*32];
static void pix(int frame,int x,int y,unsigned int c){
 if(x>=0&&x<16&&y>=0&&y<24)marc_atlas[y*128+frame*16+x]=c;
}
static void box(int f,int x,int y,int w,int h,unsigned int c){
 int i,j;for(j=0;j<h;j++)for(i=0;i<w;i++)pix(f,x+i,y+j,c);
}
static void make_marc_atlas(void){
 int f,step;
 memset(marc_atlas,0,sizeof(marc_atlas));
 for(f=0;f<8;f++){
 int direction=f%4;
 step=(f>=4)?2:0;
 /* Boots, brown trousers, red-and-black plaid jacket. */
 box(f,3,19+step,4,5,0xff463127);box(f,9,19-step,4,5,0xff463127);
 box(f,3,15,10,6,0xff5c4938);
 box(f,2,10,12,8,0xff272baf);
 box(f,2,11,12,2,0xff252330);
 box(f,5,10,2,8,0xff252330);box(f,10,10,2,8,0xff252330);
 box(f,2,14,12,2,0xff252330);
 box(f,1,11,2,7,0xffbd8b68);box(f,13,11,2,7,0xffbd8b68);
 /* Beard, glasses and bright ochre toque. */
 box(f,3,3,10,10,0xffbb8c65);
 box(f,3,8,10,5,0xff35251e);
 box(f,2,2,12,4,0xff2cb4d9);
 box(f,4,6,3,2,0xff151820);box(f,9,6,3,2,0xff151820);
 box(f,7,6,2,1,0xff151820);
 box(f,6,10,4,1,0xffc9b7a0);
 /* Whole-body direction cues: rear pack, side profile and tool position. */
 if(direction==3){
 box(f,3,5,10,8,0xff382820); /* back of head */
 box(f,4,11,8,7,0xff654b35); /* backpack */
 box(f,6,13,4,3,0xff967451);
 }
 if(direction==1){
 box(f,2,10,5,8,0xff272baf);box(f,9,10,5,8,0xff252330);
 box(f,2,6,3,3,0xffbb8c65);box(f,9,6,4,4,0xff35251e);
 box(f,2,17,4,4,0xff5c4938);
 }
 if(direction==2){
 box(f,2,10,5,8,0xff252330);box(f,9,10,5,8,0xff272baf);
 box(f,11,6,3,3,0xffbb8c65);box(f,3,6,4,4,0xff35251e);
 box(f,10,17,4,4,0xff5c4938);
 }
 /* Axe with amethyst head. */
 box(f,15,5,1,15,0xff9b7040);box(f,12,4,4,4,0xffbec4d5);
 pix(f,13,4,0xffeb7ce5);pix(f,14,5,0xffeb7ce5);
 }
 sceKernelDcacheWritebackAll();
}
static void art_sprite(const unsigned int *atlas,int tw,int th,int u,int v,int uw,int vh,float x,float y,float w,float h){
 TV *q=(TV*)sceGuGetMemory(2*sizeof(TV));
 sceGuEnable(GU_TEXTURE_2D);sceGuEnable(GU_BLEND);
 sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
 sceGuTexMode(GU_PSM_8888,0,0,0);sceGuTexImage(0,tw,th,tw,atlas);
 sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);sceGuTexFilter(GU_NEAREST,GU_NEAREST);
 sceGuTexWrap(GU_CLAMP,GU_CLAMP);sceGuColor(0xffffffff);
 q[0]=(TV){u,v,x,y,0};q[1]=(TV){u+uw,v+vh,x+w,y+h,0};
 sceGuDrawArray(GU_SPRITES,GU_TEXTURE_32BITF|GU_VERTEX_32BITF|GU_TRANSFORM_2D,2,0,q);
 sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_BLEND);
}
static void hero(float x,float y){
 int row=facing==1?1:facing==2?2:facing==3?3:0;
 int col=walking?1+((frames/7)&1):0;
 art_sprite(nightfall_marc,128,256,col*32,row*48,32,48,x-16,y-30,32,48);
}
static void boyo(float x,float y,int who){if(who>=2&&who<BOYOS){
 const unsigned int *a=who==2?nf_chuck:who==3?nf_cam:who==4?nf_jeremy:nf_cody;
 int col=(frames/14)%3;
 /* Companions use front-facing idle/walk art until individual facing is tracked. */
 art_sprite(a,128,256,col*32,0,32,48,x-12,y-23,24,36);
 return;
}if(who==0||who==1){
 const unsigned int *a=who==0?nf_jory:nf_jesse;
 int col=(frames/14)&1;
 art_sprite(a,64,128,col*32,0,32,48,x-12,y-23,24,36);
 return;
}unsigned int shirt[6]={0xffddd9bf,0xff886044,0xff597b64,0xff753c93,0xff668856,0xffe1ba57};rect(x-6,y+5,5,6,0xff40343a);rect(x+1,y+5,5,6,0xff40343a);rect(x-7,y-6,14,12,shirt[who]);rect(x-6,y-14,12,9,0xffc99b79);rect(x-7,y-16,14,4,who==2?0xffb6a47a:0xff3b2927);if(who==0)rect(x-6,y-11,12,3,0xff161820);if(who==1){rect(x-5,y-11,4,2,0xff181a25);rect(x+1,y-11,4,2,0xff181a25);}if(who==2)rect(x+8,y-11,2,16,0xff91dbef);if(who==5)disk(x+10,y-3,3,0xffffffff);}
static void camp(float x,float y,int who){rect(x-29,y-24,58,48,0xff29263e);rect(x-27,y-22,54,44,0xff45405a);rect(x-23,y-18,46,6,0xff73654b);rect(x-22,y+14,44,5,0xff71604b);crystal(x-19,y+8,accent_colors[who]);boyo(x+6,y+2,who);
 if(who==0){rect(x-26,y-22,4,44,0xff8d8179);rect(x+22,y-22,4,44,0xff8d8179);}
 if(who==1){rect(x-24,y-17,11,10,0xff738898);rect(x-20,y-23,3,6,0xffd0d6d8);}
 if(who==2){rect(x-24,y-20,5,28,0xff6c849a);crystal(x-21,y-24,0xff73f3ff);}
 if(who==3){disk(x-22,y-15,8,0xff7c5b9b);}
 if(who==4){rect(x-24,y-25,5,26,0xff70503a);rect(x-29,y-29,16,9,0xff4b8654);}
 if(who==5){rect(x-24,y-24,2,32,0xffe7e7e7);rect(x-22,y-24,13,8,0xff82b7dc);}
}
static void palace_gate(void){float x=2048-camx,y=2048-camy;
 if(map_id!=0)return;
 if(x<-90||x>SW+90||y<-90||y>SH+90)return;
 rect(x-40,y-36,80,68,0xff342d47);
 rect(x-34,y-31,68,61,0xff4f3d68);
 crystal(x-29,y-28,0xffb36aff);crystal(x+29,y-28,0xffb36aff);
 rect(x-17,y-24,34,53,palace_open?0xff62b5bb:0xff2c243b);
 rect(x-3,y-25,6,55,palace_open?0xffb9faff:0xffac5db7);
 if(!palace_open)rect(x-18,y+4,36,5,0xffb74c7a);
}
static void drawpoi(float x,float y,int type){unsigned int c=type==0?0xff7cdb73:type==1?0xff57d6ff:0xff61c5e8;rect(x-13,y-7,26,18,0xff343143);rect(x-11,y+7,22,4,0xff817366);if(type==0){rect(x-2,y-9,4,16,c);rect(x-8,y-3,16,4,c);}else if(type==1){crystal(x,y-3,c);}else{rect(x-9,y-5,18,12,0xff42607b);rect(x-9,y-5,18,3,c);}}
static void terrain(void){int tx,ty,x,y,cx,cy,z;unsigned int n;
 z=zone_at(px,py);
 rect(0,26,SW,SH-26,ground_colors[z]);
 for(ty=(int)camy/16;ty<((int)camy+SH)/16+2;ty++)
 for(tx=(int)camx/16;tx<((int)camx+SW)/16+2;tx++){
 float wx=tx*16+8,wy=ty*16+8;
 x=tx*16-(int)camx;y=ty*16-(int)camy;cx=tx/4;cy=ty/4;
 z=zone_at(wx,wy);
 if(rockcell(cx,cy)){
 rect(x,y,16,16,0xff4b4856);rect(x+1,y+1,14,3,0xff777080);
 if((tx+ty)%4==0)rect(x+3,y+6,6,3,0xff383846);
 }else{
 n=hash(tx,ty);rect(x,y,16,16,ground_colors[z]);
 if((n&7u)==0)rect(x+2,y+7,5,2,accent_colors[z]);
 if((n&15u)==1){rect(x+9,y+4,2,6,accent_colors[z]);rect(x+7,y+6,6,2,accent_colors[z]);}
 if((n&31u)==2)rect(x+4,y+10,5,3,0xff77717c);
 if((n&127u)==12)crystal(x+8,y+10,z==3?0xffa75bea:z==2?0xff72e9ff:0xffc55bea);
 if(z==5&&(n&31u)==8)rect(x,y+8,16,2,0xffd4c68a);
 if(z==1&&(n&63u)==5){rect(x+2,y+4,12,8,0xff5c6772);rect(x+6,y+1,4,3,0xff9bb7c8);}
 if(z==4&&(n&63u)==6){rect(x+7,y+3,3,11,0xff614a34);rect(x+2,y,13,6,0xff4c7654);}
 }
 }
}
static void terrain_art(void){
 int tx,ty;
 for(ty=(int)camy/32;ty<((int)camy+SH)/32+2;ty++)
 for(tx=(int)camx/32;tx<((int)camx+SW)/32+2;tx++){
  int cx=tx/2,cy=ty/2,z=zone_at(tx*32+16,ty*32+16);
  unsigned int n=hash(tx,ty);
  float x=tx*32-camx,y=ty*32-camy;
  if(rockcell(cx,cy)){
   /* Solid charcoal rock across entire blocked cell. White edges are deliberately high contrast. */
   rect(x,y,32,32,0xff20202c);
   rect(x+2,y+2,28,25,0xff393b4a);
   rect(x+4,y+4,23,5,0xff858b9c);
   rect(x+6,y+12,19,2,0xff565d6f);
   rect(x+8,y+19,14,2,0xff252938);
   if(!rockcell(cx,cy-1))rect(x,y,32,4,0xffc2c8d0);
   if(!rockcell(cx-1,cy))rect(x,y,4,32,0xffaab2c0);
   if(!rockcell(cx+1,cy))rect(x+28,y,4,32,0xff161822);
   if(!rockcell(cx,cy+1))rect(x,y+28,32,4,0xff131622);
  }else{
   int tile=z==1?1:(n%7==0?1:0);
   art_sprite(nightfall_ground,128,128,tile*32,0,32,32,x,y,32,32);
  }
 }
}
static void gem(float x,float y,int value){int i;for(i=0;i<GEMS;i++)if(!gems[i].on){gems[i]=(Gem){x,y,1,value};return;}}
static void effect(float x1,float y1,float x2,float y2,int kind){int k;for(k=0;k<24;k++)if(effects[k].life<=0){effects[k]=(Effect){x1,y1,x2,y2,kind==0?8:13,kind};return;}}
static void drop_chest(float x,float y,int boss){int k;
 for(k=0;k<CHESTS;k++)if(!chests[k].on){chests[k]=(Chest){x,y,1,boss};return;}
}
static void hit(int i,float dmg){if(!enemies[i].on)return;enemies[i].hp-=dmg;effect(enemies[i].x,enemies[i].y-5,enemies[i].x,enemies[i].y-12,2);if(enemies[i].hp<=0){
 if(enemies[i].type==7)fortress_boss_defeated=1;
 if(enemies[i].type>=4)drop_chest(enemies[i].x,enemies[i].y,enemies[i].type);
 gem(enemies[i].x,enemies[i].y,enemies[i].type==6?35:enemies[i].type>=4?20:enemies[i].type==3?5:enemies[i].type==2?3:enemies[i].type==1?1:2);enemies[i].on=0;kills++;}}
static int nearest(float x,float y,float maxdist){int i,t=-1;float best=maxdist*maxdist;for(i=0;i<EN;i++)if(enemies[i].on){float dx=enemies[i].x-x,dy=enemies[i].y-y,d=dx*dx+dy*dy;if(d<best){best=d;t=i;}}return t;}
static void fireat(int kind,float angle){int i,t=nearest(px,py,320);float dx,dy,l;if(t<0)return;dx=enemies[t].x-px;dy=enemies[t].y-py;l=sqrtf(dx*dx+dy*dy);if(l<0.1f)return;for(i=0;i<SHOTS;i++)if(!shots[i].on){float vx=dx/l,vy=dy/l;shots[i]=(Shot){px,py,(vx-vy*angle)*210,(vy+vx*angle)*210,1,kind};total_shots++;return;}}
static void spawn_enemy(void){int i;float a=rf()*2*PI,x=px+cosf(a)*210,y=py+sinf(a)*210;if(blocked(x,y))return;for(i=0;i<EN;i++)if(!enemies[i].on){{int type=(rnd()%12==0)?3:(int)(rnd()%3);
 enemies[i]=(Enemy){x,y,(2.0f+seconds/120.0f)*(type==3?5.0f:type==2?2.2f:1.0f),1,type};}return;}}
static int boss_spawned[3]={0,0,0};
static int coconut_enabled=0;
static int spawn_boss(int type){int i;float x=px+190,y=py+80;
 if(blocked(x,y)){x=px-190;y=py-80;}
 if(blocked(x,y))return 0;
 for(i=0;i<EN;i++)if(!enemies[i].on){enemies[i]=(Enemy){x,y,type==4?90:type==5?170:type==7?340:230,1,type};return 1;}return 0;
}
static void options(void){int i,j,t,ok;
 for(i=0;i<OPTIONS;i++){
 for(j=0;j<100;j++){
 /* Each slot has a 1/24 chance of offering a one-use screen clearer. */
 t=(rnd()%24==0)?10+(int)(rnd()%2):(int)(rnd()%10);
 ok=1;
 if(t==2&&weapon[1]>=3)ok=0;
 if(t==3&&aura>=5)ok=0;
 if(t==8&&weapon[2]>=5)ok=0;
 if(t==9&&weapon[3]>=5)ok=0;
 {int k;for(k=0;k<i;k++)if(opts[k]==t)ok=0;}
 if(ok)break;
 }
 opts[i]=t;
 }
 choice=0;upgrade=1;
}
static void shockwave(void){int i;wave_time=1;wave_x=px;wave_y=py;
 for(i=0;i<EN;i++)wave_hit[i]=0;
}
static void skyfire(void){int i;sky_time=14;sky_count=0;
 for(i=0;i<EN;i++)if(enemies[i].on){
 float dx=enemies[i].x-px,dy=enemies[i].y-py;
 if(fabsf(dx)<235&&fabsf(dy)<122){
 if(sky_count<EN){sky_x[sky_count]=enemies[i].x;sky_y[sky_count]=enemies[i].y;sky_count++;}
 hit(i,enemies[i].type>=4?12:18);
 }
 }
}
static void apply(int id){switch(id){case 0:damage++;break;case 1:maxhp+=20;hp+=20;break;case 2:if(weapon[1]<3)weapon[1]++;break;case 3:if(aura<5)aura++;break;case 4:magnet+=18;break;case 5:if(speed<7)speed++;break;case 6:if(rate<12)rate++;break;case 7:if(regen<5)regen++;break;case 8:if(weapon[2]<5)weapon[2]++;break;case 9:if(weapon[3]<5)weapon[3]++;break;case 10:shockwave();break;case 11:skyfire();break;}if(hp>maxhp)hp=maxhp;}
static void award_chest(int id){int i;
 switch(id){
 case 0:maxhp+=30;hp=CLAMP(hp+30,0,maxhp);break;
 case 1:relic_damage++;break;
 case 2:for(i=0;i<GEMS;i++)if(gems[i].on){float dx=gems[i].x-px,dy=gems[i].y-py;
 if(dx*dx+dy*dy<600*600){xp+=gems[i].value;gems[i].on=0;}}break;
 case 3:relic_lightning+=2;if(weapon[2]==0)weapon[2]=1;break;
 case 4:relic_turret+=2;if(weapon[3]==0)weapon[3]=1;break;
 case 5:relic_aura++;if(aura<5)aura++;magnet+=20;break;
 case 6:if(weapon[2]>0&&weapon[2]<3)weapon[2]=3;
 else if(weapon[3]>0&&weapon[3]<3)weapon[3]=3;
 else if(weapon[1]<3)weapon[1]=3;
 else damage+=2;break;
 }
}
static void initworld(void){int i,j,k;
 for(i=0;i<BOYOS;i++){
 int ok=0;for(j=0;j<500&&!ok;j++){
 float x=250+(rnd()%3590),y=250+(rnd()%3590);
 float dx=x-2048,dy=y-2048;
 if(dx*dx+dy*dy<550*550)continue;
 if(blocked(x,y)||blocked(x-24,y-20)||blocked(x+24,y+20))continue;
 ok=1;for(k=0;k<i;k++){dx=x-campx[k];dy=y-campy[k];if(dx*dx+dy*dy<400*400){ok=0;break;}}
 if(ok){campx[i]=x;campy[i]=y;}
 }
 if(!ok){campx[i]=400+i*550;campy[i]=400+i*450;}
 }
 campx[0]=2048;campy[0]=1900;
 for(i=0;i<POIS;i++){pois[i].used=1;for(j=0;j<200;j++){
 float x=180+(rnd()%3730),y=180+(rnd()%3730);
 if(i==0){x=2160;y=2130;}
 if(!blocked(x,y)){pois[i]=(Poi){x,y,i%3,0};break;}
 }}
}
static int challenge_progress(void){int progress=0;
 if(challenge<0)return 0;
 switch(challenge){
 case 0:case 3:progress=seconds-challenge_start_seconds;break;
 case 1:case 4:progress=kills-challenge_start_kills;break;
 case 2:progress=total_xp_collected-challenge_start_xp;break;
 case 5:progress=total_shots-challenge_start_shots;break;
 }
 return CLAMP(progress,0,challenge_targets[challenge]);
}
static void recruit_boyo(int who){
 if(!recruited[who]){recruited[who]=1;companions++;if(active_boyo<0){active_boyo=who;buddy_x=px-28;buddy_y=py+22;}}
 if(who==0)hp+=15;
 if(who==1)damage++;
 if(who==2)hp+=35;
 if(who==3&&aura<5)aura++;
 if(who==4)rate++;
 if(who==5&&weapon[1]<3)weapon[1]++;
 hp=CLAMP(hp,0,maxhp);
 camp_done[who]=1;
 palace_open=recruited_count()==BOYOS;
 zone_notice=90;challenge_complete_notice=120;
 challenge=-1;
}
static void reset(void){active_boyo=-1;buddy_x=buddy_y=2048;portal_cooldown=bunker_cooldown=0;fortress_boss_spawned=fortress_boss_defeated=0;memset(explored,0,sizeof(explored));map_visible=0;bunker_ready=0;next_boss_time=180;boss_wave=0;map_id=0;challenge=-1;challenge_complete_notice=0;total_xp_collected=total_shots=0;palace_open=0;zone_now=-1;zone_notice=0;memset(chests,0,sizeof(chests));near_chest=open_chest=-1;relic_damage=relic_lightning=relic_turret=relic_aura=0;dash_frames=dash_cooldown=0;dash_x=dash_y=0;boss_spawned[0]=boss_spawned[1]=boss_spawned[2]=0;
 coconut_enabled=(rnd()%100)<40;wave_time=sky_time=sky_count=0;memset(enemies,0,sizeof(enemies));memset(effects,0,sizeof(effects));memset(shots,0,sizeof(shots));memset(gems,0,sizeof(gems));memset(recruited,0,sizeof(recruited));memset(camp_done,0,sizeof(camp_done));px=py=2048;camx=px-240;camy=py-145;hp=120;maxhp=120;xp=0;need=10;spawn=fire=hurt=0;level=1;kills=seconds=frames=0;damage=rate=1;speed=dead=upgrade=choice=0;magnet=35;aura=regen=companions=0;weapon[0]=1;weapon[1]=weapon[2]=weapon[3]=0;nearpoi=nearcamp=-1;scene=1;initworld();}
static void update(SceCtrlData *p){int i,j;const float dt=1.0f/30.0f;unsigned int pressed=p->Buttons&~oldbuttons;float ax=0,ay=0,l;oldbuttons=p->Buttons;if(scene==0){if(pressed&PSP_CTRL_START)reset();return;}if(scene==3){if(pressed&PSP_CTRL_START)reset();return;}
if(scene==5){if(pressed&PSP_CTRL_CROSS){award_chest(reward_id);chests[open_chest].on=0;scene=1;
 if(xp>=need){xp-=need;level++;need*=1.25f;options();}}return;}
if(scene==4){if(pressed&(PSP_CTRL_TRIANGLE|PSP_CTRL_CIRCLE))scene=1;return;}
if(scene==7){ /* Jory Keen bunker: no monsters or combat updates indoors. */
 if(pressed&PSP_CTRL_CROSS&&!recruited[0])bunker_ready=1;
 if(pressed&PSP_CTRL_SQUARE){
  scene=1;px=campx[0];py=campy[0]+65;bunker_cooldown=90;
  if(bunker_ready&&!recruited[0]&&challenge<0){
   challenge=0;challenge_start_seconds=seconds;challenge_start_kills=kills;
   challenge_start_xp=total_xp_collected;challenge_start_shots=total_shots;
  }
 }
 return;
}
if(scene==8){if(pressed&(PSP_CTRL_SELECT|PSP_CTRL_CIRCLE))scene=1;return;}
if(scene==1&&!upgrade&&(pressed&PSP_CTRL_SELECT)){scene=8;return;}
if(scene==6){if(pressed&PSP_CTRL_START)reset();return;}
if(scene==1&&!upgrade&&(pressed&PSP_CTRL_TRIANGLE)){scene=4;return;}
if(scene==2){
 if(pressed&PSP_CTRL_CIRCLE){scene=1;return;}
 if(pressed&PSP_CTRL_CROSS){
 challenge=encounter;challenge_start_seconds=seconds;challenge_start_kills=kills;
 challenge_start_xp=total_xp_collected;challenge_start_shots=total_shots;
 scene=1;return;
 }
 return;
}
if(upgrade){if(pressed&PSP_CTRL_UP)choice=(choice+OPTIONS-1)%OPTIONS;if(pressed&PSP_CTRL_DOWN)choice=(choice+1)%OPTIONS;if(pressed&PSP_CTRL_CROSS){apply(opts[choice]);upgrade=0;if(xp>=need){xp-=need;level++;need*=1.25f;options();}}return;}
if(pressed&(PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER)){
 int step=(pressed&PSP_CTRL_RTRIGGER)?1:-1,k;
 for(k=1;k<=BOYOS;k++){int n=(active_boyo+BOYOS+step*k)%BOYOS;
  if(recruited[n]){active_boyo=n;buddy_x=px-26;buddy_y=py+24;break;}}
}
if(portal_cooldown>0)portal_cooldown--;
if(bunker_cooldown>0)bunker_cooldown--;
if(dash_cooldown>0)dash_cooldown--;
if(pressed&PSP_CTRL_CIRCLE && dash_cooldown==0){
 dash_x=facing==1?-1:facing==2?1:0;
 dash_y=facing==3?-1:facing==0?1:0;
 if(p->Lx<105)dash_x=-1;else if(p->Lx>150)dash_x=1;
 if(p->Ly<105)dash_y=-1;else if(p->Ly>150)dash_y=1;
 {float dl=sqrtf(dash_x*dash_x+dash_y*dash_y);if(dl>0){dash_x/=dl;dash_y/=dl;}}
 dash_frames=8;dash_cooldown=55;
}
if(p->Lx<105)ax=-1;else if(p->Lx>150)ax=1;if(p->Ly<105)ay=-1;else if(p->Ly>150)ay=1;l=sqrtf(ax*ax+ay*ay);walking=l>0;if(l>0){ax/=l;ay/=l;if(fabsf(ax)>fabsf(ay))facing=ax>0?2:1;else facing=ay>0?0:3;}
/* Resolve X and Y independently: walls stop movement, but allow sliding. */
{float vx=dash_frames>0?dash_x*360:ax*(112+speed*10);
 float vy=dash_frames>0?dash_y*360:ay*(112+speed*10);
 float nx=px+vx*dt,ny=py+vy*dt;
 if(!blocked(nx-7,py-7)&&!blocked(nx+7,py+7))px=nx;
 if(!blocked(px-7,ny-7)&&!blocked(px+7,ny+7))py=ny;
 if(dash_frames>0)dash_frames--;
}
if(fabsf(px-2160)<24&&fabsf(py-2048)<25&&portal_cooldown==0){
 map_id=1-map_id;px=2048;py=2048;portal_cooldown=75;dash_frames=0;
 if(!fortress_boss_defeated)fortress_boss_spawned=0;
 memset(enemies,0,sizeof(enemies));memset(shots,0,sizeof(shots));
 memset(gems,0,sizeof(gems));memset(effects,0,sizeof(effects));
 memset(chests,0,sizeof(chests));near_chest=open_chest=-1;
 zone_notice=100;zone_now=-1;buddy_x=px-26;buddy_y=py+24;return;
}
if(map_id==0&&palace_open&&fabsf(px-2048)<52&&fabsf(py-2048)<48&&(pressed&PSP_CTRL_SQUARE)){
 scene=6;return;
}
{int z=zone_at(px,py);if(z!=zone_now){zone_now=z;zone_notice=75;}}
if(zone_notice>0)zone_notice--;
near_chest=-1;
for(i=0;i<CHESTS;i++)if(chests[i].on){float dx=px-chests[i].x,dy=py-chests[i].y;
 if(dx*dx+dy*dy<38*38){near_chest=i;
 if(pressed&PSP_CTRL_SQUARE){open_chest=i;reward_id=(int)(rnd()%REWARDS);scene=5;return;}
 break;}}
if(map_id==1&&bunker_cooldown==0&&
 fabsf(px-campx[0])<19&&fabsf(py-campy[0])<21){
 scene=7;px=campx[0];py=campy[0];return;
}
nearcamp=nearpoi=-1;for(i=0;i<BOYOS;i++)if(!camp_done[i]&&challenge<0&&((map_id==1)==(i==0))){float dx=px-campx[i],dy=py-campy[i];if(dx*dx+dy*dy<38*38){nearcamp=i;if(pressed&PSP_CTRL_SQUARE){encounter=i;if(i==0&&map_id==1){scene=7;px=campx[0];py=campy[0];}else scene=2;return;}break;}}
if(nearcamp<0&&near_chest<0)for(i=0;i<POIS;i++)if(!pois[i].used){float dx=px-pois[i].x,dy=py-pois[i].y;if(dx*dx+dy*dy<38*38){nearpoi=i;if(pressed&PSP_CTRL_SQUARE){pois[i].used=1;if(pois[i].type==0)hp+=45;if(pois[i].type==1)damage++;if(pois[i].type==2){maxhp+=15;hp+=15;}hp=CLAMP(hp,0,maxhp);nearpoi=-1;}break;}}
{int cx=CLAMP((int)px/64,0,63),cy=CLAMP((int)py/64,0,63),ox,oy;
 for(oy=-2;oy<=2;oy++)for(ox=-2;ox<=2;ox++){
  int nx=cx+ox,ny=cy+oy;
  if(nx>=0&&nx<64&&ny>=0&&ny<64&&ox*ox+oy*oy<=5)explored[map_id][ny*64+nx]=1;
 }}
if(frames%15==0)update_navigation();
if(frames%30==0)seconds++;
 if(map_id==0){
  if(seconds>=next_boss_time){
   int type=(boss_wave%3==0)?4:(boss_wave%3==1)?5:6;
   if(spawn_boss(type)){boss_wave++;next_boss_time+=180;}
   else next_boss_time+=5;
  }
 }else if(!fortress_boss_spawned && !fortress_boss_defeated &&
           recruited[0]){
  if(spawn_boss(7))fortress_boss_spawned=1;
 }
 spawn+=dt;{float sr=0.85f-seconds/240.0f;if(sr<0.22f)sr=0.22f;if(spawn>=sr){spawn=0;spawn_enemy();if(seconds>45&&rf()<0.3f)spawn_enemy();}}
fire+=dt;if(fire>=0.75f/(1+rate*0.18f)){fire=0;fireat(0,0);if(weapon[1]>0)fireat(1,0.22f);if(weapon[1]>1)fireat(1,-0.22f);if(weapon[1]>=3)fireat(1,0.44f);}
if(weapon[2]&&frames%(80-weapon[2]*12)==0){int t=nearest(px,py,150);if(t>=0){effect(px,py,enemies[t].x,enemies[t].y,0);hit(t,2+weapon[2]+relic_lightning+relic_damage);
 if(weapon[2]>=3){int u=nearest(enemies[t].x+20,enemies[t].y+20,100);
 if(u>=0&&u!=t){effect(enemies[t].x,enemies[t].y,enemies[u].x,enemies[u].y,0);hit(u,1+weapon[2]);}}
}}
if(weapon[3]&&frames%(70-weapon[3]*10)==0){int t=nearest(px,py,220);if(t>=0){effect(px+18,py+14,enemies[t].x,enemies[t].y,1);hit(t,2+weapon[3]+relic_turret+relic_damage);
 if(weapon[3]>=3){int u=nearest(px-20,py-20,190);if(u>=0&&u!=t){effect(px+18,py+14,enemies[u].x,enemies[u].y,1);hit(u,2+weapon[3]);}}
}}
if(active_boyo>=0&&recruited[active_boyo]){
 float targetx=px-27,targety=py+23,dx,dy,d;
 int t=nearest(buddy_x,buddy_y,175);
 if(t>=0){targetx=enemies[t].x-24;targety=enemies[t].y+12;}
 dx=targetx-buddy_x;dy=targety-buddy_y;d=sqrtf(dx*dx+dy*dy);
 if(d>300){buddy_x=px-27;buddy_y=py+23;}
 else if(d>3){float step=CLAMP(d,0,5.4f);
  if(!blocked(buddy_x+dx/d*step,buddy_y))buddy_x+=dx/d*step;
  if(!blocked(buddy_x,buddy_y+dy/d*step))buddy_y+=dy/d*step;}
 if(frames%(active_boyo==1?22:active_boyo==2?28:active_boyo==5?24:34)==0){
  t=nearest(buddy_x,buddy_y,active_boyo==4?205:active_boyo==2?190:135);
  if(t>=0){float dmg=active_boyo==0?8:active_boyo==1?6:active_boyo==2?7:active_boyo==3?5:active_boyo==4?7:9;
   effect(buddy_x,buddy_y,enemies[t].x,enemies[t].y,active_boyo==2?0:1);
   hit(t,dmg+relic_damage);
   if(active_boyo==3){int j;for(j=0;j<EN;j++)if(j!=t&&enemies[j].on){float a=enemies[j].x-buddy_x,b=enemies[j].y-buddy_y;
    if(a*a+b*b<65*65)hit(j,2);}}
  }
 }
}
if(aura&&frames%30==0)for(i=0;i<EN;i++)if(enemies[i].on){float dx=px-enemies[i].x,dy=py-enemies[i].y,r=36+aura*12;if(dx*dx+dy*dy<r*r)hit(i,aura+relic_aura+relic_damage);}
if(wave_time>0){
 float radius=wave_time*9.0f;
 for(i=0;i<EN;i++)if(enemies[i].on&&!wave_hit[i]){
 float dx=enemies[i].x-wave_x,dy=enemies[i].y-wave_y;
 if(dx*dx+dy*dy<radius*radius){wave_hit[i]=1;hit(i,enemies[i].type>=4?12:18);}
 }
 wave_time++;if(wave_time>29)wave_time=0;
 }
 if(sky_time>0)sky_time--;
 for(i=0;i<24;i++)if(effects[i].life>0)effects[i].life--;
if(regen&&frames%90==0)hp=CLAMP(hp+regen,0,maxhp);if(hurt>0)hurt-=dt;
for(i=0;i<EN;i++)if(enemies[i].on){float dx=px-enemies[i].x,dy=py-enemies[i].y,d=sqrtf(dx*dx+dy*dy),vx,vy;if(enemies[i].type>=4){boss_step(i,dt);
 if(d<30&&hurt<=0&&dash_frames==0){hp-=15;hurt=0.65f;if(hp<=0){hp=0;dead=1;scene=3;}}
 continue;}
 if(d>500){enemies[i].on=0;continue;}if(d<0.1f)d=0.1f;vx=dx/d*(enemies[i].type==1?53:enemies[i].type==2?26:enemies[i].type==3?21:enemies[i].type>=4?19:38)*dt;vy=dy/d*(enemies[i].type==1?53:enemies[i].type==2?26:enemies[i].type==3?21:enemies[i].type>=4?19:38)*dt;if(!blocked(enemies[i].x+vx,enemies[i].y))enemies[i].x+=vx;if(!blocked(enemies[i].x,enemies[i].y+vy))enemies[i].y+=vy;if(d<(enemies[i].type>=4?29:enemies[i].type==3?23:enemies[i].type==2?18:14)&&hurt<=0&&dash_frames==0){hp-=10;hurt=0.65f;if(hp<=0){hp=0;dead=1;scene=3;}}}
for(i=0;i<SHOTS;i++)if(shots[i].on){shots[i].x+=shots[i].vx*dt;shots[i].y+=shots[i].vy*dt;{float dx=shots[i].x-px,dy=shots[i].y-py;if(dx*dx+dy*dy>330*330||blocked(shots[i].x,shots[i].y)){shots[i].on=0;continue;}}for(j=0;j<EN;j++)if(enemies[j].on){float dx=shots[i].x-enemies[j].x,dy=shots[i].y-enemies[j].y;if(dx*dx+dy*dy<(enemies[j].type>=4?625:enemies[j].type==3?225:100)){hit(j,damage+relic_damage);shots[i].on=0;break;}}}
for(i=0;i<GEMS;i++)if(gems[i].on){float dx=px-gems[i].x,dy=py-gems[i].y,d=sqrtf(dx*dx+dy*dy);if(d>900){gems[i].on=0;continue;}if(d<14){gems[i].on=0;xp+=gems[i].value;total_xp_collected+=gems[i].value;if(xp>=need){xp-=need;level++;need*=1.25f;options();}}else if(d<magnet&&d>0.1f){float speedgem=240+speed*15;if(speedgem<112+speed*10+80)speedgem=112+speed*10+80;gems[i].x+=dx/d*speedgem*dt;gems[i].y+=dy/d*speedgem*dt;}}
if(challenge>=0&&challenge_progress()>=challenge_targets[challenge]){
 recruit_boyo(challenge);
}
if(challenge_complete_notice>0)challenge_complete_notice--;

}
static void draw(void){int i;char buf[80];camx=CLAMP(px-240,0,WORLD-SW);camy=CLAMP(py-145,0,WORLD-SH);sceGuStart(GU_DIRECT,list);sceGuClearColor(0xff10131c);sceGuClear(GU_COLOR_BUFFER_BIT);sceGuDisable(GU_DEPTH_TEST);sceGuDisable(GU_TEXTURE_2D);terrain();terrain_art();palace_gate();
if(map_id==1){int gx,gy;
 for(gy=(int)camy/96;gy<((int)camy+SH)/96+2;gy++)
 for(gx=(int)camx/96;gx<((int)camx+SW)/96+2;gx++){
  float wx=gx*96+48,wy=gy*96+48,x=wx-camx,y=wy-camy;
  if(!blocked(wx,wy)&&hash(gx+91,gy+47)%5==0){
   rect(x-19,y-11,38,21,0xff252d38);rect(x-16,y-8,32,13,0xff606c78);
   rect(x-16,y+4,32,4,0xffc9a45c);rect(x-12,y-4,5,6,0xffa8c8dc);
   rect(x+7,y-4,5,6,0xffa8c8dc);
  }
 }
}
{float x=2160-camx,y=2048-camy;
 if(x>-35&&x<SW+35&&y>20&&y<SH+30){
 rect(x-22,y-21,44,42,0xff181d2c);rect(x-18,y-18,36,34,0xff56627b);
 rect(x-12,y-14,24,28,map_id?0xff4b8259:0xff7760b0);
 text((int)x-16,(int)y-28,map_id?"FOREST":"FORT",1,0xffffffff);
 }}
for(i=0;i<POIS;i++)if(!pois[i].used){float x=pois[i].x-camx,y=pois[i].y-camy;if(x>-30&&x<SW+30&&y>20&&y<SH+30)drawpoi(x,y,pois[i].type);}
for(i=0;i<CHESTS;i++)if(chests[i].on){float x=chests[i].x-camx,y=chests[i].y-camy;
 if(x>-20&&x<SW+20&&y>20&&y<SH+20){
 rect(x-11,y-7,22,16,0xff62452c);rect(x-11,y-9,22,5,0xffb99a4d);
 rect(x-2,y-8,5,16,0xffe7c86d);rect(x-12,y+7,24,3,0xff372b29);
 }}
for(i=0;i<GEMS;i++)if(gems[i].on){float gx=gems[i].x-camx,gy=gems[i].y-camy;int val=gems[i].value;
 crystal(gx,gy,val>=20?0xff4de5ff:val>=5?0xff8bf78b:val>=3?0xffe7b5ff:0xffffff35);
 if(val>=5)rect(gx-3,gy+5,6,2,0xffffffff);
}
for(i=0;i<EN;i++)if(enemies[i].on){float x=enemies[i].x-camx,y=enemies[i].y-camy;int t=enemies[i].type;
if(t==0){ /* Crystal crawler */
rect(x-7,y-3,14,8,0xff33417f);crystal(x,y-6,0xff278bef);rect(x-5,y+4,3,3,0xff575064);rect(x+3,y+4,3,3,0xff575064);
}else if(t==1){ /* Fast red wisp */
disk(x,y,5,0xff4646d8);rect(x-2,y-2,4,4,0xffa8c8ff);rect(x-1,y+5,2,3,0xff4646d8);
}else if(t==7){ /* Fortress Siege Golem */
 rect(x-25,y-24,50,48,0xff252c3d);rect(x-21,y-20,42,34,0xff697385);
 rect(x-15,y-14,30,12,0xff8b969e);rect(x-12,y-2,7,6,0xff58e9ff);
 rect(x+5,y-2,7,6,0xff58e9ff);rect(x-23,y+20,16,8,0xff343948);
 rect(x+7,y+20,16,8,0xff343948);crystal(x,y-25,0xffb36aff);
 }else if(t==6){ /* Secret Coconut Man */
 disk(x,y,25,0xff366a8c);disk(x-4,y-5,20,0xff578eaa);
 rect(x-11,y-7,7,7,0xff121820);rect(x+5,y-7,7,7,0xff121820);
 rect(x-5,y+7,10,4,0xff222b39);crystal(x,y-25,0xff8bf78b);
 }else if(t>=4){ /* Two timed crystal bosses */
 unsigned int body=t==4?0xff7441a0:0xff3e6c96;
 rect(x-22,y-21,44,42,body);rect(x-17,y-26,34,10,0xffb27adf);
 crystal(x,y-25,t==4?0xffef6cff:0xff79eaff);
 rect(x-12,y-7,7,6,0xffe8faff);rect(x+5,y-7,7,6,0xffe8faff);
 rect(x-17,y+21,12,7,0xff39344e);rect(x+5,y+21,12,7,0xff39344e);
 }else if(t==3){ /* Rare giant */
 rect(x-16,y-16,32,32,0xff365c77);crystal(x,y-18,0xffb75bea);
 rect(x-9,y-4,5,5,0xffa9ffff);rect(x+4,y-4,5,5,0xffa9ffff);
 }else{ /* Slow amber brute */
rect(x-10,y-8,20,17,0xff355c91);rect(x-8,y-11,16,5,0xff65bde4);rect(x-7,y+9,5,4,0xff34445c);rect(x+2,y+9,5,4,0xff34445c);rect(x-4,y-3,3,3,0xffb6faff);rect(x+2,y-3,3,3,0xffb6faff);
}}
for(i=0;i<SHOTS;i++)if(shots[i].on){float x=shots[i].x-camx,y=shots[i].y-camy;crystal(x,y,shots[i].kind?0xffe2a4ff:0xffe9f6ff);}
/* Visible lightning, turret bolts and short hit flashes. */
for(i=0;i<24;i++)if(effects[i].life>0){Effect *f=&effects[i];float x=f->x1-camx,y=f->y1-camy,ex=f->x2-camx,ey=f->y2-camy;
if(f->kind==2){rect(x-3,y-3,6,4,0xffa8ffff);continue;}
{int j;float dx=ex-x,dy=ey-y;unsigned int c=f->kind==0?0xffa8ffff:0xff55d8ff;
for(j=0;j<8;j++){float t=(j+0.5f)/8.0f;float zig=(j%2?3:-3);float xx=x+dx*t+(f->kind==0?zig:0);float yy=y+dy*t+(f->kind==0?zig:0);rect(xx-2,yy-2,4,4,c);}
rect(ex-4,ey-4,8,8,0xffffffff);
}}
if(weapon[3]>0){float x=px-camx+18,y=py-camy+14;rect(x-7,y-4,14,9,0xff586075);rect(x-3,y-8,6,5,0xff72e9ff);rect(x-9,y+4,4,3,0xff242b3b);rect(x+5,y+4,4,3,0xff242b3b);}
for(i=0;i<BOYOS;i++)if((!camp_done[i]|| (map_id==1&&i==0))&&((map_id==1)==(i==0))){float x=campx[i]-camx,y=campy[i]-camy;if(x>-50&&x<SW+50&&y>-50&&y<SH+50)camp(x,y,i);}
if(dash_frames>0){rect(px-camx-11-dash_x*9,py-camy-10-dash_y*9,20,18,0xff4a556c);}
if(hurt<=0||frames%6<3)hero(px-camx,py-camy);
if(active_boyo>=0&&recruited[active_boyo]){
 /* Smaller on-screen scale; all six passive recruitment bonuses remain active. */
 boyo(buddy_x-camx,buddy_y-camy,active_boyo);
}
if(aura&&scene==1)for(i=0;i<8;i++){float a=i*PI/4+frames*0.025f,r=36+aura*12;crystal(px-camx+cosf(a)*r,py-camy+sinf(a)*r,0xffeacb65);}
/* One-use screen-clearing attacks, kept lightweight for PSP-1000. */
if(wave_time>0){int k;float r=wave_time*9.0f;
 for(k=0;k<48;k++){
 float a=k*PI/24.0f;
 float x=wave_x-camx+cosf(a)*r,y=wave_y-camy+sinf(a)*r;
 rect(x-3,y-3,6,6,0xffe7f6ff);
 }}
if(sky_time>0){int k,j;
 for(k=0;k<sky_count;k++){
 float x=sky_x[k]-camx,y=sky_y[k]-camy;
 if(x<-30||x>SW+30||y<-30||y>SH+30)continue;
 for(j=0;j<8;j++){
 float yy=y-160+j*20,xx=x+((j&1)?5:-5);
 rect(xx-2,yy,4,22,0xffa8faff);
 }
 rect(x-9,y-9,18,18,0xfff0ffff);
 }}
rect(0,0,SW,26,0xff211b2c);text(8,3,"HP",1,0xffe7f3ff);rect(24,4,96,7,0xff402a35);rect(24,4,96*(hp/maxhp),7,0xff50dc89);text(130,3,"XP",1,0xffe7f3ff);rect(146,4,96,7,0xff26384d);rect(146,4,96*(xp/need),7,0xff55cfff);snprintf(buf,sizeof(buf),"LV %d",level);text(253,3,buf,1,0xffe7f3ff);snprintf(buf,sizeof(buf),"KILLS %d",kills);text(310,3,buf,1,0xffe7f3ff);snprintf(buf,sizeof(buf),"%02d:%02d",seconds/60,seconds%60);text(430,3,buf,1,0xffffd78a);snprintf(buf,sizeof(buf),"%d/%d",(int)hp,(int)maxhp);text(24,15,buf,1,0xffd4e6f3);
if(scene==1&&!upgrade){if(near_chest>=0)text(132,242,"SQUARE OPEN BOSS CHEST",1,0xffffdc9d);else if(nearcamp>=0){snprintf(buf,sizeof(buf),"SQUARE TALK TO %s",names[nearcamp]);text(80,242,buf,1,0xffffe1a0);}else if(nearpoi>=0)text(120,242,"SQUARE ACTIVATE SHRINE",1,0xffa8f3ff);}
if(scene==1&&zone_notice>0){text(12,35,map_id?"THE FORTRESS":"THE FOREST",1,0xffffdc9d);}
if(scene==1&&map_id==0&&fabsf(px-2048)<80&&fabsf(py-2048)<80){
 text(130,224,palace_open?"SQUARE ENTER CRYSTAL PALACE":"RECRUIT ALL SIX BOYOS",1,0xffd4b8ff);
}
if(scene==1&&map_id==0){snprintf(buf,sizeof(buf),"NEXT BOSS %02d:%02d",CLAMP(next_boss_time-seconds,0,9999)/60,CLAMP(next_boss_time-seconds,0,9999)%60);text(310,15,buf,1,0xfff5b7d8);}
if(scene==1&&fabsf(px-2160)<55&&fabsf(py-2048)<55)text(100,204,"STEP ON GATE TO TRAVEL",1,0xffc8f4ff);
if(scene==1){text(202,258,"SELECT MAP",1,0xffb9e7ff);
 if(active_boyo>=0){char buddybuf[80];snprintf(buddybuf,sizeof(buddybuf),"ACTIVE %s",names[active_boyo]);
 text(8,215,buddybuf,1,0xffffd78a);text(8,226,buddy_abilities[active_boyo],1,0xffa8f3ff);
 text(8,237,"L R SWITCH BOYO",1,0xffd4c8ff);}
}
if(scene==1&&dash_cooldown==0)text(370,258,"O DASH READY",1,0xffb4f6ff);
if(scene==1){snprintf(buf,sizeof(buf),"BOYOS %d/6",recruited_count());text(8,258,buf,1,0xffa8f3ff);}
if(scene==1&&challenge>=0){
 text(8,36,challenge_titles[challenge],1,0xffffdc9d);
 snprintf(buf,sizeof(buf),"%d/%d",challenge_progress(),challenge_targets[challenge]);
 text(8,47,buf,1,0xffa8f3ff);
}
if(scene==1&&challenge_complete_notice>0)text(105,102,"BOYO RECRUITED",2,0xffffdc9d);
/* Boss indicator: health bar and timed encounter warning. */
for(i=0;i<EN;i++)if(enemies[i].on&&enemies[i].type>=4){
 float cap=enemies[i].type==4?90.0f:enemies[i].type==5?170.0f:enemies[i].type==7?340.0f:230.0f;
 rect(145,31,190,12,0xff24203a);
 rect(148,34,184*CLAMP(enemies[i].hp/cap,0,1),6,0xff6b65e8);
 text(154,46,enemies[i].type==4?"CRYSTAL WARDEN":enemies[i].type==5?"NIGHTFALL TITAN":enemies[i].type==7?"FORTRESS SIEGE GOLEM":"COCONUT MAN",1,0xffe7d0ff);
 break;
}
if(scene==0){rect(40,42,400,180,0xff28213d);text(90,63,"NIGHTFALL SURVIVAL",2,0xffc6b1ff);text(112,111,"CRYSTAL PALACE FARMS",1,0xff7ee4ff);text(140,150,"PRESS START",2,0xffffd78a);text(110,193,"MARC AND THE BOYOS",1,0xffd3c2ed);}
if(scene==2){
 rect(58,54,364,168,0xff201b34);rect(64,60,352,156,0xff423251);
 text(96,75,campnames[encounter],1,0xffa8f3ff);
 text(91,105,challenge_titles[encounter],1,0xffffdc9d);
 text(91,129,challenge_goals[encounter],1,0xffe6b8ff);
 text(91,155,"COMPLETE TO RECRUIT",1,0xffffffff);
 text(91,182,"X START CHALLENGE",1,0xffffffff);
 text(91,201,"O LEAVE CAMP",1,0xffe9b6c9);
}
if(upgrade&&scene==1){rect(65,43,350,184,0xff171323);rect(69,47,342,176,0xff332448);text(128,55,"CRYSTAL AWAKENING",2,0xff79eaff);for(i=0;i<OPTIONS;i++){int yy=89+i*41;rect(83,yy,314,37,choice==i?0xff4e567d:0xff292b42);text(97,yy+4,upnames[opts[i]],1,0xffffffff);text(97,yy+19,updesc[opts[i]],1,0xffa8d8f4);}text(142,215,"UP DOWN SELECT X CONFIRM",1,0xffe8c8fa);}
if(scene==5){
 rect(65,55,350,160,0xff171323);rect(70,60,340,150,0xff44304d);
 text(130,72,"BOSS TREASURE",2,0xffffd78a);
 text(99,123,reward_names[reward_id],1,0xffffffff);
 text(99,144,reward_desc[reward_id],1,0xffa8f3ff);
 text(118,185,"X TAKE REWARD",1,0xffe9c6ff);
}
if(scene==4){
 rect(65,35,350,208,0xff171323);rect(69,39,342,200,0xff332448);
 text(130,48,"MARC WEAPON INVENTORY",1,0xffa8f3ff);
 text(89,76,"CRYSTAL SHARDS",1,0xffffffff);
 snprintf(buf,sizeof(buf),"LV %d",weapon[1]);text(320,76,buf,1,0xffa8d8f4);
 if(weapon[1]>=3)text(89,88,"PRISMATIC STORM",1,0xffffdc9d);
 text(89,111,"LIGHTNING STAFF",1,0xffffffff);
 snprintf(buf,sizeof(buf),"LV %d",weapon[2]);text(320,111,buf,1,0xffa8d8f4);
 if(weapon[2]>=3)text(89,123,"STORMCALLER",1,0xffffdc9d);
 text(89,146,"LOCKRIDGE TURRET",1,0xffffffff);
 snprintf(buf,sizeof(buf),"LV %d",weapon[3]);text(320,146,buf,1,0xffa8d8f4);
 if(weapon[3]>=3)text(89,158,"TWIN TARGET MODE",1,0xffffdc9d);
 snprintf(buf,sizeof(buf),"AURA LV %d",aura);text(89,183,buf,1,0xffffffff);
 snprintf(buf,sizeof(buf),"BOYOS %d/6",recruited_count());text(250,183,buf,1,0xffffd78a);
text(90,217,"TRIANGLE OR CIRCLE CLOSE",1,0xffe7c8fa);
}
if(scene==6){
 rect(36,42,408,190,0xff211a3b);rect(42,48,396,178,0xff493566);
 text(104,67,"CRYSTAL PALACE",2,0xffa8f3ff);
 text(139,103,"THE SIX BOYOS",1,0xffffdc9d);
 text(130,121,"ARE REUNITED",1,0xffffdc9d);
 text(100,150,"NIGHTFALL SURVIVAL COMPLETE",1,0xffffffff);
 snprintf(buf,sizeof(buf),"TIME %02d:%02d KILLS %d",seconds/60,seconds%60,kills);
 text(130,174,buf,1,0xffe6d5ff);
 text(125,207,"START NEW RUN",1,0xffffdc9d);
}
if(scene==7){
 rect(0,26,SW,SH-26,0xff292b35);
 rect(28,38,424,198,0xff493b37);
 rect(37,46,406,180,0xff69564a);
 /* Reinforced bunker interior with workbench, storage, lamps and exit. */
 rect(45,58,390,10,0xff9a9186);rect(48,69,42,66,0xff343b47);
 rect(56,77,26,8,0xff9f8c6a);rect(56,94,26,8,0xff9f8c6a);
 rect(330,83,90,15,0xff3b4048);rect(337,98,78,32,0xff79674f);
 rect(352,106,17,12,0xffb8a37a);rect(380,105,21,14,0xff5aa9b8);
 rect(175,190,130,36,0xff222b39);rect(185,198,110,26,0xff505f72);
 crystal(105,83,0xffc8a4ff);crystal(395,79,0xffc8a4ff);
 boyo(245,135,0);
 text(104,40,"JORY KEEN BUNKER",2,0xffffdfa0);
 text(84,154,recruited[0]?"JORY KEEN RECRUITED":bunker_ready?"DEFENCE TEST READY":"SAFE FROM MONSTERS",1,0xffe7f6ff);
 text(67,171,recruited[0]?"BUNKER IS SAFE":bunker_ready?"LEAVE TO START CHALLENGE":"X PREPARE DEFENCE TEST",1,0xffa8f3ff);
 text(122,242,"SQUARE EXIT BUNKER",1,0xffffdc9d);
}
if(scene==8){
 explored[map_id][CLAMP((int)py/64,0,63)*64+CLAMP((int)px/64,0,63)]=1;
 rect(35,28,410,221,0xff181b29);
 text(74,33,map_id?"FORTRESS MAP":"FOREST MAP",2,0xffd4c8ff);
 {int mx,my;for(my=0;my<64;my++)for(mx=0;mx<64;mx++){
   if(explored[map_id][my*64+mx]){
    unsigned int color=rockcell(mx,my)?0xff7c8294:0xff3d7557;
    rect(176+mx*2,58+my*2,2,2,color);
   }
  }
  rect(176+CLAMP((int)px/64,0,63)*2,58+CLAMP((int)py/64,0,63)*2,3,3,0xff43eaff);
  if(map_id==1&&explored[1][(int)campy[0]/64*64+(int)campx[0]/64])rect(176+(int)campx[0]/64*2,58+(int)campy[0]/64*2,3,3,0xffffd46e);
 }
 text(92,202,"CYAN YOU  GOLD BUNKER",1,0xffe7f6ff);
 text(120,232,"SELECT CLOSE",1,0xffffdc9d);
}
if(scene==3){rect(80,85,320,112,0xff28243a);text(144,100,"NIGHT HAS FALLEN",2,0xffee819b);snprintf(buf,sizeof(buf),"TIME %02d:%02d KILLS %d",seconds/60,seconds%60,kills);text(130,136,buf,1,0xffffffff);text(145,168,"PRESS START TO RESTART",1,0xffe5c15a);}
sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();}
static int exit_cb(int a,int b,void*c){(void)a;(void)b;(void)c;sceKernelExitGame();return 0;}
static int cb_thread(SceSize a,void*b){(void)a;(void)b;int cb=sceKernelCreateCallback("Exit Callback",exit_cb,0);sceKernelRegisterExitCallback(cb);sceKernelSleepThreadCB();return 0;}
int main(void){int th=sceKernelCreateThread("Callback Thread",cb_thread,0x11,0xFA0,0,0);if(th>=0)sceKernelStartThread(th,0,0);sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);sceGuInit();sceKernelDcacheWritebackAll();sceGuStart(GU_DIRECT,list);sceGuDrawBuffer(GU_PSM_8888,(void*)0,BW);sceGuDispBuffer(SW,SH,(void*)0x88000,BW);sceGuDepthBuffer((void*)0x110000,BW);sceGuOffset(2048-SW/2,2048-SH/2);sceGuViewport(2048,2048,SW,SH);sceGuDepthRange(65535,0);sceGuScissor(0,0,SW,SH);sceGuEnable(GU_SCISSOR_TEST);sceGuDisable(GU_DEPTH_TEST);sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuDisplay(GU_TRUE);reset();scene=0;for(;;){SceCtrlData p;sceCtrlReadBufferPositive(&p,1);update(&p);draw();frames++;}return 0;}
