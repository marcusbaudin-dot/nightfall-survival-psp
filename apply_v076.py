from pathlib import Path
p=Path('main.c'); s=p.read_text()
def replace_once(old,new,label):
    global s
    if s.count(old)!=1: raise SystemExit('v076: %s anchor found %d times'%(label,s.count(old)))
    s=s.replace(old,new)

replace_once('#include "nf_v075_gates.h"','#include "nf_v075_gates.h"\n#include "nf_v076_forest.h"','include')

# Solid scenery in the starting clearing (Forest only). cell x, cell y, width in cells, sprite, size
replace_once('static int rockcell(int cx,int cy){unsigned int n;if(cx<0||cy<0||cx>=64||cy>=64)return 1;',
'''typedef struct {short cx,cy,wc,id,size;} NF76Mark;
/* id 0-7: large sprites (cabin, shed, tower, shelter, cliff, cliff, pond, bridge); 8+: small */
static const NF76Mark nf76_marks[]={
 {26,32,2,0,112},{39,35,2,1,112},{32,26,1,2,104},{26,35,2,3,96},
 {28,29,2,6,104},{26,28,1,16,76},{35,28,1,16,68},{36,27,1,17,56},
 {31,35,1,29,56},{25,30,1,12,88},{25,37,1,12,80},{39,30,1,8,88},
 {27,32,1,9,76},{31,37,1,10,84},{38,28,1,11,80},{27,33,1,33,60},
 {37,34,1,34,56},{30,27,1,8,76},{34,38,2,7,104},{41,33,1,10,80}
};
#define NF76_MARKS ((int)(sizeof(nf76_marks)/sizeof(nf76_marks[0])))
static int nf76_mark_at(int cx,int cy){int i;for(i=0;i<NF76_MARKS;i++)
 if(cy==nf76_marks[i].cy&&cx>=nf76_marks[i].cx&&cx<nf76_marks[i].cx+nf76_marks[i].wc)return i;return -1;}
static int rockcell(int cx,int cy){unsigned int n;if(cx<0||cy<0||cx>=64||cy>=64)return 1;
 if(map_id==0&&nf76_mark_at(cx,cy)>=0)return 1;''','solid scenery')

replace_once('static void terrain_art(void){\n int tx,ty;\n',
r'''static void nf76_prop(int id,float x,float bottom,float size){
 int u,v,c;
 if(id<8){u=(id%4)*128;v=(id/4)*128;c=128;}
 else{u=((id-8)%8)*64;v=256+((id-8)/8)*64;c=64;}
 art_sprite(nf76_props,512,512,u,v,c,c,x-size/2,bottom-size,size,size);
}
static float nf76_noise(int tx,int ty,int salt){
 int gx=tx/5,gy=ty/5;float fx=(tx%5)/5.0f,fy=(ty%5)/5.0f;
 float a=(hash(gx+salt,gy)&255)/255.0f,b=(hash(gx+1+salt,gy)&255)/255.0f;
 float c=(hash(gx+salt,gy+1)&255)/255.0f,d=(hash(gx+1+salt,gy+1)&255)/255.0f;
 return (a+(b-a)*fx)*(1-fy)+(c+(d-c)*fx)*fy;
}
static float nf76_trail(float x,float y){
 int i;float best=1e30f;
 for(i=0;i<BOYOS;i++){
  float ax=2048,ay=2100,bx=gate_x[i]-ax,by=gate_y[i]+44-ay;
  float t=((x-ax)*bx+(y-ay)*by)/(bx*bx+by*by),dx,dy,d;
  t=t<0?0:t>1?1:t;dx=x-ax-bx*t;dy=y-ay-by*t;d=dx*dx+dy*dy;if(d<best)best=d;
 }
 return best;
}
static void nf76_forest_scene(void){
 int tx,ty,cx,cy;
 /* Ground, trails and small walk-over decoration. */
 for(ty=(int)camy/32;ty<((int)camy+SH)/32+2;ty++)
 for(tx=(int)camx/32;tx<((int)camx+SW)/32+2;tx++){
  float wx=tx*32+16,wy=ty*32+16,d=nf76_trail(wx,wy),n=nf76_noise(tx,ty,0);
  unsigned int h=hash(tx,ty);int tile;
  if(rockcell(tx/2,ty/2))tile=1;
  else if(fabsf(wx-2048)<96&&wy>2064&&wy<2160)tile=7;
  else if(d<24*24)tile=3;
  else if(d<44*44)tile=4;
  else if(nf76_noise(tx,ty,91)>0.76f)tile=5;
  else if(n<0.32f)tile=2;
  else if(n<0.48f)tile=1;
  else tile=(n>0.66f&&h%3==0)?6:0;
  art_sprite(nf76_ground,512,64,tile*64+(tx&1)*32,(ty&1)*32,32,32,tx*32-camx,ty*32-camy,32,32);
  if(!rockcell(tx/2,ty/2)&&d>52*52&&h%13==0){
   static const int flat[6]={22,23,24,25,26,27};
   int id=flat[(h>>8)%6];
   nf76_prop(id,wx-camx,wy-camy+10,id==26?22:20);
  }
 }
 /* Tall scenery, back to front. Only blocked cells, so what looks solid is solid. */
 for(cy=(int)camy/64-1;cy<((int)camy+SH)/64+3;cy++)
 for(cx=(int)camx/64-2;cx<((int)camx+SW)/64+3;cx++){
  unsigned int r;float x=cx*64+32-camx,b=cy*64+64-camy;int m;
  if(!rockcell(cx,cy))continue;
  m=nf76_mark_at(cx,cy);
  if(m>=0){const NF76Mark *k=&nf76_marks[m];
   if(cx==k->cx)nf76_prop(k->id,x+(k->wc-1)*32,b,k->size);
   continue;}
  r=hash(cx+7,cy+3);
  if(r%43==0){nf76_prop((r>>8)%4,x,b,92);continue;}
  switch((r>>4)%16){
   case 8: case 9: nf76_prop(14,x,b,72);break;
   case 10: nf76_prop(4+((r>>12)&1),x,b,72);break;
   case 11: nf76_prop(15,x-8,b-14,52);nf76_prop(20,x+14,b,40);break;
   case 12: nf76_prop(12,x,b,80);break;
   case 13: nf76_prop(16+((r>>12)&1),x,b,60);break;
   case 14: nf76_prop(6,x,b,68);break;
   case 15: nf76_prop(13,x,b,72);break;
   default: nf76_prop(8+((r>>12)&3),x-13,b-18,62);nf76_prop(8+((r>>16)&3),x+13,b,72);
  }
 }
}
static void terrain_art(void){
 int tx,ty;
 if(map_id==0){nf76_forest_scene();return;}
''','forest scene')

replace_once('  nf_v074_structure(0,cx,cy,148,128);\n}',
             '  art_sprite(nf76_palace,256,256,0,0,256,256,cx-90,cy-140,180,180);\n}','palace')

old=s[s.index('  art_sprite(nf_forest_extra_bosses,'):]
old=old[:old.index(';')+1]
replace_once(old,'  art_sprite(nf76_bosses,256,512,(t-5)*128,row*128,128,128,x-35,y-56,70,78);','bosses')
# gate_x/gate_y are used by the scene code; nothing else changes.
p.write_text(s)
print('v076: Forest art applied')
