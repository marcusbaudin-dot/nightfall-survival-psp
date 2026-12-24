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
typedef struct __attribute__((aligned(4))) { unsigned int color; float x,y,z; } V;
typedef struct {float x,y,hp;int on;} E;
typedef struct {float x,y,vx,vy;int on;} S;
typedef struct {float x,y;int on;} G;
static unsigned int __attribute__((aligned(16))) list[262144];
static E e[EN]; static S s[SHOTS]; static G g[GEMS];
static unsigned int seed=0x5a17c9e3;
static float px=240,py=136,hp=100,xp=0,need=10,spawn=0,fire=0,hurt=0;
static int lvl=1,kills=0,secs=0,dmg=1,rate=1,spd=0,up=0,choice=0,dead=0,frames=0;
static unsigned int oldbuttons=0;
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
static void spawn_enemy(void){int i;for(i=0;i<EN;i++)if(!e[i].on){float a=rf()*2*PI,x=px+cosf(a)*175,y=py+sinf(a)*175;if(x<8)x=8;if(x>SW-8)x=SW-8;if(y<24)y=24;if(y>SH-8)y=SH-8;e[i]=(E){x,y,2.0f+(secs/45)*0.4f,1};return;}}
static void shoot(void){int i,t=-1;float best=1e12f;for(i=0;i<EN;i++)if(e[i].on){float dx=e[i].x-px,dy=e[i].y-py,d=dx*dx+dy*dy;if(d<best){best=d;t=i;}}if(t<0)return;for(i=0;i<SHOTS;i++)if(!s[i].on){float dx=e[t].x-px,dy=e[t].y-py,l=sqrtf(dx*dx+dy*dy);if(l<0.1f)l=0.1f;s[i]=(S){px,py,dx/l*210,dy/l*210,1};return;}}
static void gem(float x,float y){int i;for(i=0;i<GEMS;i++)if(!g[i].on){g[i]=(G){x,y,1};return;}}
static void reset(void){memset(e,0,sizeof(e));memset(s,0,sizeof(s));memset(g,0,sizeof(g));px=240;py=136;hp=100;xp=0;need=10;spawn=fire=hurt=0;lvl=1;kills=secs=0;dmg=rate=1;spd=up=choice=dead=0;frames=0;}
static void update(SceCtrlData *p){float dt=1.0f/30.0f;int i,j;unsigned int pressed=p->Buttons&~oldbuttons;oldbuttons=p->Buttons;
 if(dead){if(pressed&PSP_CTRL_START)reset();return;}
 if(up){if(pressed&PSP_CTRL_UP)choice=0;if(pressed&PSP_CTRL_DOWN)choice=1;
 if(pressed&PSP_CTRL_CROSS){if(choice==0){dmg++;rate++;}else{hp+=20;if(hp>120)hp=120;spd++;}up=0;}return;}
 float ax=0,ay=0;if(p->Lx<105)ax=-1;else if(p->Lx>150)ax=1;if(p->Ly<105)ay=-1;else if(p->Ly>150)ay=1;float l=sqrtf(ax*ax+ay*ay);if(l>0){ax/=l;ay/=l;}px+=ax*(112+spd*10)*dt;py+=ay*(112+spd*10)*dt;if(px<8)px=8;if(px>SW-8)px=SW-8;if(py<24)py=24;if(py>SH-8)py=SH-8;
 if(frames%30==0)secs++;spawn+=dt;{float sr=0.85f-secs/240.0f;if(sr<0.22f)sr=0.22f;if(spawn>=sr){spawn=0;spawn_enemy();if(secs>45&&rf()<0.3f)spawn_enemy();}}
 fire+=dt;if(fire>=0.75f/(1+rate*0.18f)){fire=0;shoot();}if(hurt>0)hurt-=dt;
 for(i=0;i<EN;i++)if(e[i].on){float dx=px-e[i].x,dy=py-e[i].y,d=sqrtf(dx*dx+dy*dy);if(d<0.1f)d=0.1f;e[i].x+=dx/d*38*dt;e[i].y+=dy/d*38*dt;if(d<14&&hurt<=0){hp-=10;hurt=0.65f;if(hp<=0){hp=0;dead=1;}}}
 for(i=0;i<SHOTS;i++)if(s[i].on){s[i].x+=s[i].vx*dt;s[i].y+=s[i].vy*dt;if(s[i].x<0||s[i].x>SW||s[i].y<0||s[i].y>SH){s[i].on=0;continue;}for(j=0;j<EN;j++)if(e[j].on){float dx=s[i].x-e[j].x,dy=s[i].y-e[j].y;if(dx*dx+dy*dy<100){e[j].hp-=dmg;s[i].on=0;if(e[j].hp<=0){gem(e[j].x,e[j].y);e[j].on=0;kills++;}break;}}}
 for(i=0;i<GEMS;i++)if(g[i].on){float dx=px-g[i].x,dy=py-g[i].y,d=sqrtf(dx*dx+dy*dy);if(d<14){g[i].on=0;xp++;if(xp>=need){xp-=need;lvl++;need*=1.25f;up=1;choice=0;}}else if(d<60&&d>0.1f){g[i].x+=dx/d*85*dt;g[i].y+=dy/d*85*dt;}}
}
static void draw(void){int i;char buf[64];sceGuStart(GU_DIRECT,list);sceGuClearColor(0xff10131c);sceGuClear(GU_COLOR_BUFFER_BIT);sceGuDisable(GU_DEPTH_TEST);sceGuDisable(GU_TEXTURE_2D);
 for(i=0;i<SW;i+=32)rect(i,25,1,SH-25,0xff222735);for(i=25;i<SH;i+=32)rect(0,i,SW,1,0xff222735);
 for(i=0;i<GEMS;i++)if(g[i].on)disk(g[i].x,g[i].y,3,0xffffcf45);
 for(i=0;i<EN;i++)if(e[i].on)disk(e[i].x,e[i].y,7,0xff555bd0);
 for(i=0;i<SHOTS;i++)if(s[i].on)disk(s[i].x,s[i].y,2,0xffe9f6ff);
 if(hurt<=0||frames%6<3)disk(px,py,8,0xff54e0a0);
 rect(0,0,SW,26,0xff211b2c);
 text(8,3,"HP",1,0xffe7f3ff);rect(24,4,96,7,0xff402a35);rect(24,4,96*(hp/120),7,0xff50dc89);
 text(130,3,"XP",1,0xffe7f3ff);rect(146,4,96,7,0xff26384d);rect(146,4,96*(xp/need),7,0xff55cfff);
 snprintf(buf,sizeof(buf),"LV %d",lvl);text(253,3,buf,1,0xffe7f3ff);
 snprintf(buf,sizeof(buf),"KILLS %d",kills);text(310,3,buf,1,0xffe7f3ff);
 snprintf(buf,sizeof(buf),"%02d:%02d",secs/60,secs%60);text(430,3,buf,1,0xffffd78a);
 snprintf(buf,sizeof(buf),"%d/120",(int)hp);text(24,15,buf,1,0xffd4e6f3);
 if(up){rect(73,62,334,155,0xff171323);rect(77,66,326,147,0xff332448);
 text(128,75,"CRYSTAL AWAKENING",2,0xff79eaff);
 text(104,100,"CHOOSE YOUR UPGRADE",1,0xffe9e4ff);
 rect(95,116,290,35,choice==0?0xff4e567d:0xff292b42);
 text(108,121,"SHARPENED SHARDS",1,0xffffffff);text(108,134,"MORE DAMAGE AND FASTER SHOTS",1,0xffa8d8f4);
 rect(95,158,290,35,choice==1?0xff4e567d:0xff292b42);
 text(108,163,"CRYSTAL VIGOR",1,0xffffffff);text(108,176,"HEAL 20 HP AND MOVE FASTER",1,0xffa8d8f4);
 text(131,201,"UP DOWN SELECT  X CONFIRM",1,0xffe8c8fa);
 }
 if(dead){rect(80,85,320,112,0xff28243a);text(144,100,"NIGHT HAS FALLEN",2,0xffee819b);
 snprintf(buf,sizeof(buf),"TIME %02d:%02d   KILLS %d",secs/60,secs%60,kills);text(130,136,buf,1,0xffffffff);
 text(145,168,"PRESS START TO RESTART",1,0xffe5c15a);}
 sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();}
static int exit_cb(int a,int b,void*c){(void)a;(void)b;(void)c;sceKernelExitGame();return 0;}
static int cb_thread(SceSize a,void*b){(void)a;(void)b;int cb=sceKernelCreateCallback("Exit Callback",exit_cb,0);sceKernelRegisterExitCallback(cb);sceKernelSleepThreadCB();return 0;}
int main(void){int th=sceKernelCreateThread("Callback Thread",cb_thread,0x11,0xFA0,0,0);if(th>=0)sceKernelStartThread(th,0,0);sceCtrlSetSamplingCycle(0);sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);sceGuInit();sceGuStart(GU_DIRECT,list);sceGuDrawBuffer(GU_PSM_8888,(void*)0,BW);sceGuDispBuffer(SW,SH,(void*)0x88000,BW);sceGuDepthBuffer((void*)0x110000,BW);sceGuOffset(2048-SW/2,2048-SH/2);sceGuViewport(2048,2048,SW,SH);sceGuDepthRange(65535,0);sceGuScissor(0,0,SW,SH);sceGuEnable(GU_SCISSOR_TEST);sceGuDisable(GU_DEPTH_TEST);sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuDisplay(GU_TRUE);reset();for(;;){SceCtrlData p;sceCtrlReadBufferPositive(&p,1);update(&p);draw();frames++;}return 0;}
