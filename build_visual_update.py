from pathlib import Path
from PIL import Image
import re
p=Path('main.c')
s=p.read_text()
if 'nightfall_art.h' in s:
    print('Already updated');raise SystemExit
s=s.replace('#include <string.h>','#include <string.h>\n#include "nightfall_art.h"')
start=s.index('static void hero(float x,float y){')
end=s.index('static void boyo(',start)
s=s[:start]+'''static void art_sprite(const unsigned int *atlas,int tw,int th,int u,int v,int uw,int vh,float x,float y,float w,float h){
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
''' +s[end:]
# Terrain tile artwork applied as transparent overlay, retains existing biome colors and deterministic decorations.
needle='if(rockcell(cx,cy)){\n rect(x,y,16,16,0xff4b4856);'
replacement='if(rockcell(cx,cy)){\n rect(x,y,16,16,0xff4b4856);'
assert needle in s
# Overlay tiles after original terrain loops: one textured draw per visible cell, transparent regions show base colors.
mark='static void gem(float x,float y,int value)'
assert mark in s
s=s.replace(mark,'''static void terrain_art(void){
 int tx,ty;
 for(ty=(int)camy/32;ty<((int)camy+SH)/32+2;ty++)
 for(tx=(int)camx/32;tx<((int)camx+SW)/32+2;tx++){
  int cx=tx/2,cy=ty/2,z=zone_at(tx*32+16,ty*32+16);
  unsigned int n=hash(tx,ty);
  int tile=rockcell(cx,cy)?2:(z==1?1:(n%7==0?1:0));
  float x=tx*32-camx,y=ty*32-camy;
  art_sprite(nightfall_ground,128,128,(tile%4)*32,(tile/4)*32,32,32,x,y,32,32);
 }
}
''' +mark)
s=s.replace('terrain();palace_gate();','terrain();terrain_art();palace_gate();')
s=s.replace('sceGuInit();make_marc_atlas();','sceGuInit();sceKernelDcacheWritebackAll();')
p.write_text(s)
print('Updated main.c, original gameplay retained')
