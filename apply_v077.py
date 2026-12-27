from pathlib import Path
p=Path('main.c'); s=p.read_text()
def replace_once(old,new,label):
    global s
    if s.count(old)!=1: raise SystemExit('v077: %s anchor found %d times'%(label,s.count(old)))
    s=s.replace(old,new)

replace_once('#include "nf_v076_forest.h"','#include "nf_v076_forest.h"\n#include "nf_v077_fortress.h"','include')

# Fortress defences (map 1 only): cell x, cell y, width, sprite, size. 0-7 large, 8+ small.
replace_once('static int rockcell(int cx,int cy){unsigned int n;',
'''typedef struct {short cx,cy,wc,id,size;} NF77Mark;
static const NF77Mark nf77_marks[]={
 /* rear wall and watchtowers */
 {26,27,2,4,128},{28,27,2,4,128},{34,27,2,4,128},{36,27,2,4,128},{28,29,1,3,104},{35,29,1,3,104},
 /* corner towers */
 {25,26,1,3,104},{40,26,1,3,104},{25,37,1,3,104},{40,37,1,3,104},
 /* broken outer wall, far south */
 {26,37,2,4,128},{37,37,2,5,128},
 /* supply yards, kept to the sides */
 {26,31,2,8,80},{26,32,1,14,48},{39,32,2,9,80},{39,33,1,11,64},{39,29,1,12,72},{26,35,2,10,76}
};
#define NF77_MARKS ((int)(sizeof(nf77_marks)/sizeof(nf77_marks[0])))
static int nf77_mark_at(int cx,int cy){int i;for(i=0;i<NF77_MARKS;i++)
 if(cy==nf77_marks[i].cy&&cx>=nf77_marks[i].cx&&cx<nf77_marks[i].cx+nf77_marks[i].wc)return i;return -1;}
static int rockcell(int cx,int cy){unsigned int n;''','marks')
replace_once(' if(map_id==0&&nf76_mark_at(cx,cy)>=0)return 1;',
 ' if(map_id==0&&nf76_mark_at(cx,cy)>=0)return 1;\n if(map_id==1&&nf77_mark_at(cx,cy)>=0)return 1;','solid')

# The Jory bunker is wider than the old hut, so its walls are too.
replace_once('if(dx>-42&&dx<42&&dy>-45&&dy<32&&!(dx>-8&&dx<8&&dy>=-3))return 1;',
'''if(map_id==1){if(dx>-70&&dx<70&&dy>-70&&dy<28&&!(dx>-18&&dx<18&&dy>=-3))return 1;}
  else if(dx>-42&&dx<42&&dy>-45&&dy<32&&!(dx>-8&&dx<8&&dy>=-3))return 1;''','bunker walls')

replace_once('static void terrain_art(void){\n',
r'''static void nf77_prop(int id,float x,float bottom,float size){
 int u,v,c;
 if(id<8){u=(id%4)*128;v=(id/4)*128;c=128;}
 else{u=((id-8)%8)*64;v=256+((id-8)/8)*64;c=64;}
 art_sprite(nf77_props,512,512,u,v,c,c,x-size/2,bottom-size,size,size);
}
static void nf77_fortress_scene(void){
 int tx,ty,cx,cy;
 for(ty=(int)camy/32;ty<((int)camy+SH)/32+2;ty++)
 for(tx=(int)camx/32;tx<((int)camx+SW)/32+2;tx++){
  float wx=tx*32+16,wy=ty*32+16;unsigned int h=hash(tx,ty),patch=hash(tx/4+17,ty/3+5);int tile;
  /* concrete roads: bunker, gate and southern breach; striped edges */
  if(fabsf(wx-2048)<80&&fabsf(wy-2064)<48)tile=3;
  else if((fabsf(wx-2048)<32&&wy>1900&&wy<2500)||(wy>2080&&wy<2144&&wx>2048&&wx<2200))tile=3;
  else if((fabsf(wx-2048)<64&&wy>1900&&wy<2500)||(wy>2048&&wy<2176&&wx>2048&&wx<2200))tile=4;
  else if(fabsf(wx-2048)<160&&wy>1872&&wy<2000)tile=5;
  else if(patch%9==0)tile=6;
  else if(patch%7==0)tile=2;
  else if(patch%11==0)tile=7;
  else tile=(h%5==0)?1:0;
  art_sprite(nf77_ground,512,64,tile*64+(tx&1)*32,(ty&1)*32,32,32,tx*32-camx,ty*32-camy,32,32);
  if(!rockcell(tx/2,ty/2)&&(tile<3||tile>5)&&h%29==0){
   static const int flat[5]={28,29,30,35,36};
   nf77_prop(flat[(h>>8)%5],wx-camx,wy-camy+8,18);
  }
 }
 for(cy=(int)camy/64-1;cy<((int)camy+SH)/64+3;cy++)
 for(cx=(int)camx/64-2;cx<((int)camx+SW)/64+3;cx++){
  unsigned int r;float x=cx*64+32-camx,b=cy*64+64-camy;int m;
  if(!rockcell(cx,cy))continue;
  m=nf77_mark_at(cx,cy);
  if(m>=0){const NF77Mark *k=&nf77_marks[m];
   if(cx==k->cx)nf77_prop(k->id,x+(k->wc-1)*32,b,k->size);
   continue;}
  r=hash(cx+31,cy+13);
  if(r%37==0){nf77_prop(3,x,b,96);continue;}
  if(r%41==1){nf77_prop(6+((r>>9)&1),x,b,88);continue;}
  switch((r>>4)%12){
   case 0: case 1: nf77_prop((r>>12)&1,x,b,76);break;
   case 2: case 3: nf77_prop(2,x,b,76);break;
   case 4: nf77_prop(20+((r>>12)&1),x,b,64);break;
   case 5: nf77_prop(22,x-14,b-16,52);nf77_prop(29,x+12,b,54);break;
   case 6: nf77_prop(24+((r>>12)&1),x,b,76);break;
   case 7: nf77_prop(26,x-12,b-14,56);nf77_prop(27,x+14,b,46);break;
   case 8: nf77_prop(34+((r>>12)%3),x,b,62);break;
   default: nf77_prop(28+((r>>12)&1),x-12,b-18,56);nf77_prop(30+((r>>16)&1),x+10,b,62);
  }
 }
}
static void terrain_art(void){
''','scene')
replace_once(' if(map_id==0){nf76_forest_scene();return;}\n',
 ' if(map_id==0){nf76_forest_scene();return;}\n if(map_id==1){nf77_fortress_scene();return;}\n','call')
replace_once('if(map_id>0){int gx,gy;','if(map_id>1){int gx,gy;','old supply pads')
replace_once('camp(x,y,i);}\nif(map_id==1)','if(map_id!=1)camp(x,y,i);}\nif(map_id==1)','old tent')
replace_once('  nf_v074_structure(1,bx,by,92,84);',
 '  {art_sprite(nf77_bunker,256,256,0,0,256,256,bx-76,by-116,152,152);boyo(bx+46,by+44,0);}','bunker')
# Movement checks all four corners, so Marc can no longer snag on an unchecked corner.
replace_once('if(!blocked(nx-7,py-7)&&!blocked(nx+7,py+7))px=nx;',
 'if(!blocked(nx-7,py-7)&&!blocked(nx+7,py+7)&&!blocked(nx+7,py-7)&&!blocked(nx-7,py+7))px=nx;','move x')
replace_once('if(!blocked(px-7,ny-7)&&!blocked(px+7,ny+7))py=ny;',
 'if(!blocked(px-7,ny-7)&&!blocked(px+7,ny+7)&&!blocked(px+7,ny-7)&&!blocked(px-7,ny+7))py=ny;','move y')

# Walk cycle: the legs of each sprite step alternately and the body bobs.
replace_once('static void terrain_art(void){\n',
r"""static void nf77_walk(const unsigned int *a,int tw,int th,int u,int v,int split,
                      float x,float y,float w,float h,int phase){
 float cut=h*split/128.0f,lift=h*0.07f,stride=w*0.03f,l=0,r=0,s=0,bob=0;
 if(lift<2)lift=2;
 if(stride<1)stride=1;
 if(phase==0){l=lift;s=stride;bob=-1;}
 else if(phase==2){r=lift;s=-stride;bob=-1;}
 art_sprite(a,tw,th,u,v+split,64,128-split,x+s,y+cut-l,w/2,h-cut);
 art_sprite(a,tw,th,u+64,v+split,64,128-split,x+w/2-s,y+cut-r,w/2,h-cut);
 art_sprite(a,tw,th,u,v,128,split+4,x,y+bob,w,h*(split+4)/128.0f);
}
static void terrain_art(void){
""",'walk helper')
a=s.index('  art_sprite(nf76_bosses,256,512,(t-5)*128');
b=s.index('  art_sprite(atlas,512,512,col*128,row*128,128,128,',a)
b=s.index(';',b)+1
s=s[:a]+"""  nf77_walk(nf76_bosses,256,512,(t-5)*128,row*128,90,x-35,y-56,70,78,(frames/9+i)&3);
 }else{
  int pace=col==0?3:col==1?6:col==2?7:9;
  nf77_walk(atlas,512,512,col*128,row*128,col==0?80:90,x-w/2,y-h*0.72f,w,h,(frames/pace+i)&3);"""+s[b:]
p.write_text(s)
print('v077: Fortress art applied')
