from pathlib import Path
p=Path('main.c'); s=p.read_text()
def replace_once(old,new,label):
    global s
    if s.count(old)!=1: raise SystemExit('v078: %s anchor found %d times'%(label,s.count(old)))
    s=s.replace(old,new)

replace_once('#include "nf_v077_fortress.h"','#include "nf_v077_fortress.h"\n#include "nf_v078_power.h"','include')

# Power Station scenery (map 3 only). The ground in front of the bunker stays open.
replace_once('static int rockcell(int cx,int cy){unsigned int n;',
'''static const NF77Mark nf78_marks[]={
 /* transformer bank behind the bunker, pylons beside it */
 {26,27,2,2,120},{28,27,2,2,120},{34,27,2,2,120},{36,27,2,2,120},{28,29,1,1,112},{35,29,1,1,112},
 /* corner pylons and far southern cliffs */
 {25,26,1,1,112},{40,26,1,1,112},{25,37,1,1,112},{40,37,1,1,112},{27,37,2,4,128},{37,37,2,5,128},
 /* equipment yards, kept to the sides */
 {26,31,2,0,120},{26,32,1,32,52},{39,32,2,3,120},{39,33,1,17,60},{39,29,1,16,64},{26,35,2,2,120},{39,35,1,27,60}
};
#define NF78_MARKS ((int)(sizeof(nf78_marks)/sizeof(nf78_marks[0])))
static int nf78_mark_at(int cx,int cy){int i;for(i=0;i<NF78_MARKS;i++)
 if(cy==nf78_marks[i].cy&&cx>=nf78_marks[i].cx&&cx<nf78_marks[i].cx+nf78_marks[i].wc)return i;return -1;}
static int rockcell(int cx,int cy){unsigned int n;''','marks')
replace_once(' if(map_id==1&&nf77_mark_at(cx,cy)>=0)return 1;',
 ' if(map_id==1&&nf77_mark_at(cx,cy)>=0)return 1;\n if(map_id==3&&nf78_mark_at(cx,cy)>=0)return 1;','solid')
replace_once('if(map_id==1){if(dx>-70','if(map_id==1||map_id==3){if(dx>-70','bunker walls')

replace_once('static void terrain_art(void){\n',
r'''static void nf78_prop(int id,float x,float bottom,float size){
 int u,v,c;
 if(id<8){u=(id%4)*128;v=(id/4)*128;c=128;}
 else{u=((id-8)%8)*64;v=256+((id-8)/8)*64;c=64;}
 art_sprite(nf78_props,512,512,u,v,c,c,x-size/2,bottom-size,size,size);
}
static void nf78_power_scene(void){
 int tx,ty,cx,cy;
 for(ty=(int)camy/32;ty<((int)camy+SH)/32+2;ty++)
 for(tx=(int)camx/32;tx<((int)camx+SW)/32+2;tx++){
  float wx=tx*32+16,wy=ty*32+16;unsigned int h=hash(tx,ty),patch=hash(tx/4+29,ty/3+11);int tile;
  if(fabsf(wx-2048)<80&&fabsf(wy-2064)<48)tile=2;
  else if((fabsf(wx-2048)<32&&wy>1900&&wy<2500)||(wy>2080&&wy<2144&&wx>2048&&wx<2200))tile=3;
  else if((fabsf(wx-2048)<64&&wy>1900&&wy<2500)||(wy>2048&&wy<2176&&wx>2048&&wx<2200))tile=7;
  else if(fabsf(wx-2048)<160&&wy>1872&&wy<2000)tile=4;
  else if(patch%9==0)tile=2;
  else if(patch%13==0)tile=4;
  else if(patch%11==0)tile=5;
  else if(h%113==0)tile=6;
  else tile=(h%5==0)?1:0;
  art_sprite(nf78_ground,512,64,tile*64+(tx&1)*32,(ty&1)*32,32,32,tx*32-camx,ty*32-camy,32,32);
  if(!rockcell(tx/2,ty/2)&&tile<2&&h%29==0)nf78_prop((h&256)?37:38,wx-camx,wy-camy+8,16);
  /* stray sparks jumping across the yard */
  if(tile<2&&h%61==7&&((frames/4+(h>>8))%23)<3)crystal(wx-camx,wy-camy,0xffffe27a);
 }
 for(cy=(int)camy/64-1;cy<((int)camy+SH)/64+3;cy++)
 for(cx=(int)camx/64-2;cx<((int)camx+SW)/64+3;cx++){
  unsigned int r;float x=cx*64+32-camx,b=cy*64+64-camy;int m;
  if(!rockcell(cx,cy))continue;
  m=nf78_mark_at(cx,cy);
  if(m>=0){const NF77Mark *k=&nf78_marks[m];
   if(cx==k->cx)nf78_prop(k->id,x+(k->wc-1)*32,b,k->size);
   continue;}
  r=hash(cx+53,cy+19);
  if(r%37==0){nf78_prop((r>>9)%4,x,b,96);continue;}
  switch((r>>4)%12){
   case 0: case 1: nf78_prop(4+((r>>12)&1),x,b,76);break;
   case 2: nf78_prop(7,x,b,76);break;
   case 3: nf78_prop(8,x,b,66);break;
   case 4: nf78_prop(9+((r>>12)%2),x,b,66);break;
   case 5: nf78_prop(11+((r>>12)&1),x,b,66);break;
   case 6: case 7: nf78_prop(13+((r>>12)%3),x,b,66);break;
   case 8: nf78_prop(18,x-13,b-14,52);nf78_prop(19,x+13,b,54);break;
   case 9: nf78_prop(20,x-12,b-16,50);nf78_prop(21,x+12,b,48);break;
   case 10: nf78_prop(24+((r>>12)%3),x-13,b-16,52);nf78_prop(32+((r>>16)&1),x+13,b,48);break;
   default: nf78_prop(28+((r>>12)%4),x-10,b-18,54);nf78_prop(34+((r>>16)&1),x+14,b,40);
  }
 }
}
static void terrain_art(void){
''','scene')
replace_once(' if(map_id==1){nf77_fortress_scene();return;}\n',
 ' if(map_id==1){nf77_fortress_scene();return;}\n if(map_id==3){nf78_power_scene();return;}\n','call')
replace_once('if(map_id>1){int gx,gy;','if(map_id>1&&map_id!=3){int gx,gy;','old supply pads')
replace_once('if(map_id!=1)camp(x,y,i);}','if(map_id!=1&&map_id!=3)camp(x,y,i);}','old tent')
replace_once('if(map_id>=2){float x=campx',
'''if(map_id==3){float bx=campx[2]-camx,by=campy[2]-camy;
 if(bx>-100&&bx<SW+100&&by>-100&&by<SH+120){
  art_sprite(nf78_bunker,256,256,0,0,256,256,bx-76,by-116,152,152);boyo(bx+46,by+44,2);}}
if(map_id>=2&&map_id!=3){float x=campx''','bunker')

replace_once('if((map_id==0&&(t>=0&&t<=6)) ||',
'''if(map_id==3&&((t>=16&&t<=18)||t==9)){
 int col=t==9?3:t-16,row;float dx=px-enemies[i].x,dy=py-enemies[i].y;
 if(fabsf(dx)>fabsf(dy))row=dx<0?2:3;else row=dy<0?1:0;
 if(col==0){ /* the wisp hovers and flickers instead of walking */
  float hover=sinf((frames+i*7)*0.25f)*3.0f,pulse=((frames/3+i)&1)?1.5f:0.0f;
  art_sprite(nf78_dirs,512,512,0,row*128,128,128,x-14-pulse/2,y-25+hover-pulse,28+pulse,32+pulse);
 }else{
  float w=col==1?36:col==2?42:84,h=col==1?42:col==2?48:92;
  int pace=col==1?6:col==2?7:9;
  nf77_walk(nf78_dirs,512,512,col*128,row*128,90,x-w/2,y-h*0.72f,w,h,(frames/pace+i)&3);
 }
 continue;
}
if((map_id==0&&(t>=0&&t<=6)) ||''','enemies')
p.write_text(s)
print('v078: Power Station art applied')
