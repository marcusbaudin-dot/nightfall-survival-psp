#!/usr/bin/env python3
"""Nightfall Survival v0.7.2 first Forest/Fortress art pass.
Requires v063-v071 and nf_forest_art.h, nf_fortress_art.h beside main.c.
"""
from pathlib import Path
import sys
root=Path(__file__).resolve().parent
p=root/'main.c'
try:
 for name in ('nf_forest_art.h','nf_fortress_art.h'):
  if not (root/name).is_file():raise ValueError(f'Missing {name} in repository root')
 s=p.read_text()
 if '/* NIGHTFALL_V072_ART */' in s:
  print('[v072] VERIFIED: Forest/Fortress art already integrated');sys.exit(0)
 if '/* NIGHTFALL_V071_BOSS_LOCK */' not in s:raise ValueError('Apply v063 through v071 first')
 def patch(old,new,label):
  global s
  n=s.count(old)
  if n!=1:raise ValueError(f'{label}: expected 1 match, found {n}; main.c unchanged')
  s=s.replace(old,new,1)
 patch('#include "nightfall_cast_alpha.h"', '''#include "nightfall_cast_alpha.h"
#include "nf_forest_art.h"
#include "nf_fortress_art.h"
/* NIGHTFALL_V072_ART */''','art includes')
 # v067 terrain renders forest original atlas and all other zones colored tiles.
 patch('if(map_id==0)art_sprite(nightfall_ground,128,128,tile*32,0,32,32,x,y,32,32);',
       '''if(map_id==0)art_sprite(nf_forest_ground,128,32,(n%4)*32,0,32,32,x,y,32,32);
   else if(map_id==1)art_sprite(nf_fortress_ground,128,32,(n%4)*32,0,32,32,x,y,32,32);''','regional ground textures')
 # Replace forest regulars and first forest boss, fortress mobs and golem.
 # Use a four-sprite strip in 512x128; each slot is 80px wide.
 patch('if(t>=13&&t<=27){ /* Zone-specific creature silhouettes. */', '''if((map_id==0&&(t==0||t==2||t==3||t==4)) ||
   (map_id==1&&(t==0||t==1||t==2||t==7))){
  int idx=0;const unsigned int *atlas;
  float w=28,h=32;
  if(map_id==0){atlas=nf_forest_actors;
   idx=t==0?0:t==2?1:t==3?2:3;
  }else{atlas=nf_fortress_actors;
   idx=t==0?0:t==1?1:t==2?2:3;
  }
  if(idx==1){w=34;h=40;}
  if(idx==2){w=40;h=46;}
  if(idx==3){w=70;h=78;}
  art_sprite(atlas,512,128,idx*80,0,80,128,x-w/2,y-h*0.72f,w,h);
  continue;
 }
if(t>=13&&t<=27){ /* Zone-specific creature silhouettes. */''','regional enemy sprites')
 p.write_text(s)
 print('[v072] APPLIED: Forest/Fortress textured floors, 3 Fortress mobs, Golem, Forest creatures and Warden')
except (ValueError,OSError) as e:
 print('[v072] ERROR:',e,file=sys.stderr);sys.exit(1)
