"""Artwork for the Workshop, Haunted Woods, Wilderness and Fairway."""
from pathlib import Path
p=Path('main.c'); s=p.read_text()
def replace_once(old,new,label):
    global s
    if s.count(old)!=1: raise SystemExit('v081: %s anchor found %d times'%(label,s.count(old)))
    s=s.replace(old,new)

replace_once('#include "nf_v078_power.h"','''#include "nf_v078_power.h"
#include "nf_v081_workshop.h"
#include "nf_v081_haunted.h"
#include "nf_v081_wilderness.h"
#include "nf_v081_fairway.h"''','include')

# Scenery layout shared by the four zones; each picks its own sprites. Front stays open.
replace_once('static int rockcell(int cx,int cy){unsigned int n;',
'''typedef struct {short cx,cy,wc,role,size;} NF81Mark;
static const NF81Mark nf81_marks[]={
 {26,27,2,0,120},{28,27,2,1,120},{34,27,2,1,120},{36,27,2,0,120},{28,29,1,2,112},{35,29,1,2,112},
 {25,26,1,2,112},{40,26,1,2,112},{25,37,1,2,112},{40,37,1,2,112},{27,37,2,10,128},{37,37,2,11,128},
 {26,31,2,3,120},{26,32,1,6,52},{39,32,2,4,120},{39,33,1,7,56},{39,29,1,8,56},{26,35,2,5,120},{39,35,1,9,56}
};
#define NF81_MARKS ((int)(sizeof(nf81_marks)/sizeof(nf81_marks[0])))
#define NF81_ZONE(m) ((m)==2||(m)==4||(m)==5||(m)==6)
static int nf81_mark_at(int cx,int cy){int i;for(i=0;i<NF81_MARKS;i++)
 if(cy==nf81_marks[i].cy&&cx>=nf81_marks[i].cx&&cx<nf81_marks[i].cx+nf81_marks[i].wc)return i;return -1;}
static int rockcell(int cx,int cy){unsigned int n;''','marks')
replace_once(' if(map_id==3&&nf78_mark_at(cx,cy)>=0)return 1;',
 ' if(map_id==3&&nf78_mark_at(cx,cy)>=0)return 1;\n if(NF81_ZONE(map_id)&&nf81_mark_at(cx,cy)>=0)return 1;','solid')

# every region now has a full-size bunker with a wide entrance
replace_once('if(map_id==1||map_id==3){if(dx>-70','if(map_id>=1){if(dx>-70','bunker walls')
replace_once('((map_id==1||map_id==3)?72:46)','72','door width')
replace_once('((map_id==1||map_id==3)?28:32)','28','door top')
replace_once('((map_id==1||map_id==3)?47:51)','47','door bottom')

replace_once('static void terrain_art(void){\n',
r'''typedef struct {
 const unsigned int *ground,*props,*dirs,*bunker;
 short mark[10];      /* sprite used for each scenery role */
 short flat[3];       /* walk-over decoration */
 short flyers;        /* bit set: that enemy column hovers instead of walking */
} NF81Zone;
static const NF81Zone nf81_zones[4]={
 {nf82_ground,nf82_props,nf82_dirs,nf82_bunker,{2,0,3,1,6,7,25,31,32,33},{21,23,24},0},
 {nf84_ground,nf84_props,nf84_dirs,nf84_bunker,{2,1,3,0,6,7,22,23,25,13},{33,38,39},1|4},
 {nf85_ground,nf85_props,nf85_dirs,nf85_bunker,{4,0,7,1,2,3,32,33,35,31},{24,25,39},0},
 {nf86_ground,nf86_props,nf86_dirs,nf86_bunker,{4,1,7,0,3,2,24,26,28,30},{11,22,23},0}
};
static const NF81Zone *nf81_zone(void){return &nf81_zones[map_id==2?0:map_id-3];}
static void nf81_prop(int id,float x,float bottom,float size){
 int u,v,c;
 if(id<8){u=(id%4)*128;v=(id/4)*128;c=128;}
 else{u=((id-8)%8)*64;v=256+((id-8)/8)*64;c=64;}
 art_sprite(nf81_zone()->props,512,512,u,v,c,c,x-size/2,bottom-size,size,size);
}
static int nf81_solid(unsigned int r){
 const NF81Zone *z=nf81_zone();int id=8+(int)(r%32),k;
 for(k=0;k<3;k++)if(id==z->flat[k]){id=8;k=-1;break;}
 return id;
}
static void nf81_scene(void){
 int tx,ty,cx,cy;const NF81Zone *z=nf81_zone();
 for(ty=(int)camy/32;ty<((int)camy+SH)/32+2;ty++)
 for(tx=(int)camx/32;tx<((int)camx+SW)/32+2;tx++){
  float wx=tx*32+16,wy=ty*32+16;unsigned int h=hash(tx,ty),patch=hash(tx/4+29+map_id*7,ty/4+11);int tile;
  if(fabsf(wx-2048)<80&&fabsf(wy-2064)<48)tile=5;
  else if((fabsf(wx-2048)<32&&wy>1900&&wy<2500)||(wy>2080&&wy<2144&&wx>2048&&wx<2200))tile=3;
  else if((fabsf(wx-2048)<64&&wy>1900&&wy<2500)||(wy>2048&&wy<2176&&wx>2048&&wx<2200))tile=4;
  else if(fabsf(wx-2048)<160&&wy>1872&&wy<2000)tile=5;
  else if(hash(tx/2+3,ty/2+9)%53==0)tile=6;
  else if(patch%7==0)tile=2;
  else if(patch%11==0)tile=7;
  else tile=(patch%3==0)?1:0;
  if(map_id==5&&tile==6)tile=2; /* the cloud tile reads badly on the ground */
  art_sprite(z->ground,512,64,tile*64+(tx&1)*32,(ty&1)*32,32,32,tx*32-camx,ty*32-camy,32,32);
  if(!rockcell(tx/2,ty/2)&&tile<3&&h%23==0)nf81_prop(z->flat[(h>>8)%3],wx-camx,wy-camy+8,18);
 }
 for(cy=(int)camy/64-1;cy<((int)camy+SH)/64+3;cy++)
 for(cx=(int)camx/64-2;cx<((int)camx+SW)/64+3;cx++){
  unsigned int r;float x=cx*64+32-camx,b=cy*64+64-camy;int m;
  if(!rockcell(cx,cy))continue;
  m=nf81_mark_at(cx,cy);
  if(m>=0){const NF81Mark *k=&nf81_marks[m];
   if(cx==k->cx)nf81_prop(k->role>=10?k->role-6:z->mark[k->role],x+(k->wc-1)*32,b,k->size);
   continue;}
  r=hash(cx+53,cy+19);
  if(r%37==0){nf81_prop((r>>9)%4,x,b,96);continue;}
  switch((r>>4)%12){
   case 0: case 1: case 2: case 3: nf81_prop(4+((r>>12)&1),x,b,76);break;
   case 4: case 5: case 6: case 7: nf81_prop(nf81_solid(r>>12),x,b,68);break;
   default: nf81_prop(nf81_solid(r>>12),x-13,b-16,54);nf81_prop(nf81_solid(r>>20),x+13,b,52);
  }
 }
}
static void terrain_art(void){
''','scene')
replace_once(' if(map_id==3){nf78_power_scene();return;}\n',
 ' if(map_id==3){nf78_power_scene();return;}\n if(NF81_ZONE(map_id)){nf81_scene();return;}\n','call')
replace_once('if(map_id>1&&map_id!=3){int gx,gy;','if(0){int gx,gy;','old supply pads')
replace_once('if(map_id!=1&&map_id!=3)camp(x,y,i);}','if(0)camp(x,y,i);}','old tent')
replace_once('if(map_id>=2&&map_id!=3){float x=campx',
'''if(NF81_ZONE(map_id)){float bx=campx[map_id-1]-camx,by=campy[map_id-1]-camy;
 if(bx>-100&&bx<SW+100&&by>-100&&by<SH+120){
  art_sprite(nf81_zone()->bunker,256,256,0,0,256,256,bx-76,by-116,152,152);boyo(bx+46,by+44,map_id-1);}}
if(0){float x=campx''','bunker')

replace_once('if(map_id==3&&((t>=16&&t<=18)||t==9)){',
'''if(NF81_ZONE(map_id)&&((t>=13&&t<=27)||(t>=8&&t<=12))){
 const NF81Zone *z=nf81_zone();
 int col=t>=13?(t-13)%3:3,row;float dx=px-enemies[i].x,dy=py-enemies[i].y;
 float w=col==0?30:col==1?36:col==2?42:84,h=col==0?34:col==1?42:col==2?48:92;
 if(fabsf(dx)>fabsf(dy))row=dx<0?2:3;else row=dy<0?1:0;
 if(z->flyers&(1<<col)){
  float hover=sinf((frames+i*7)*0.25f)*3.0f;
  art_sprite(z->dirs,512,512,col*128,row*128,128,128,x-w/2,y-h*0.76f+hover,w,h);
 }else{
  int pace=col==0?3:col==1?6:col==2?7:9;
  nf77_walk(z->dirs,512,512,col*128,row*128,col==0?84:90,x-w/2,y-h*0.72f,w,h,(frames/pace+i)&3);
 }
 continue;
}
if(map_id==3&&((t>=16&&t<=18)||t==9)){''','enemies')
p.write_text(s)
print('v081: four zones applied')
