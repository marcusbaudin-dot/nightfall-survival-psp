#!/usr/bin/env python3
"""v0.7.3 Forest/Fortress directional enemies and Forest bosses.
Run after v063-v072; no gameplay changes. Standard library only.
"""
from pathlib import Path
import sys
root=Path(__file__).resolve().parent
p=root/'main.c'
try:
 for name in ('nf_forest_directional.h','nf_fortress_directional.h','nf_forest_extra_bosses.h'):
  if not (root/name).is_file():raise ValueError('Missing '+name)
 s=p.read_text()
 if '/* NIGHTFALL_V073 */' in s:
  print('[v073] VERIFIED: already installed');sys.exit(0)
 if '/* NIGHTFALL_V072_ART */' not in s:raise ValueError('Apply v072 first')
 def patch(old,new,label):
  global s
  n=s.count(old)
  if n!=1:raise ValueError(f'{label}: expected one match, found {n}; main.c unchanged')
  s=s.replace(old,new,1)
 patch('#include "nf_fortress_art.h"', '''#include "nf_fortress_art.h"
#include "nf_forest_directional.h"
#include "nf_fortress_directional.h"
#include "nf_forest_extra_bosses.h"
/* NIGHTFALL_V073 */''','new sprite atlases')
 start=s.index('if((map_id==0&&(t==0||t==2||t==3||t==4)) ||')
 end=s.index('if(t>=13&&t<=27){ /* Zone-specific creature silhouettes. */',start)
 s=s[:start]+'''/* Facing comes from the direction the enemy is chasing Marc.
   Atlas rows: down/up/left/right. All enemy gameplay stays unchanged. */
if((map_id==0&&(t>=0&&t<=6)) ||
   (map_id==1&&((t>=0&&t<=3)||(t>=13&&t<=15)||t==7))){
 int col=0,row=0;float w=28,h=32;
 const unsigned int *atlas=map_id==0?nf_forest_directional:nf_fortress_directional;
 float dx=px-enemies[i].x,dy=py-enemies[i].y;
 if(fabsf(dx)>fabsf(dy))row=dx<0?2:3;
 else row=dy<0?1:0;
 if(map_id==0){
  col=t==0||t==1?0:t==2?1:t==3?2:3;
 }else{
  col=t==0||t==1||t==13?0:t==2||t==14?1:t==3||t==15?2:3;
 }
 if(col==1){w=34;h=40;}else if(col==2){w=40;h=46;}
 else if(col==3){w=70;h=78;}
 if(map_id==0&&(t==5||t==6)){
  art_sprite(nf_forest_extra_bosses,256,128,(t-5)*128,0,128,128,
             x-35,y-56,70,78);
 }else{
  /* Tiny bob gives movement feedback without adding animation frames. */
  float bob=(t>=4&&t<=12)?0.0f:((frames/8)&1)?1.0f:0.0f;
  art_sprite(atlas,512,512,col*128,row*128,128,128,
             x-w/2,y-h*0.72f+bob,w,h);
 }
 continue;
}
'''+s[end:]
 p.write_text(s)
 print('[v073] APPLIED: directional Forest/Fortress mobs, Fortress Golem, Nightfall Titan and Coconut Man')
except (ValueError,OSError) as e:
 print('[v073] ERROR:',e,file=sys.stderr);sys.exit(1)
