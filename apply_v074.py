#!/usr/bin/env python3
"""Nightfall Survival v0.7.4: Forest, Fortress and six region entrance art.
Run after v063-v073. Standard library only. Idempotent, fail closed.
"""
from pathlib import Path
import sys
root=Path(__file__).resolve().parent;p=root/'main.c'
try:
 for name in ('nf_v074_structures_0.h','nf_v074_structures_1.h','nf_v074_decor.h'):
  if not (root/name).is_file():raise ValueError('Missing '+name)
 s=p.read_text()
 if '/* NIGHTFALL_V074_ENV */' in s:
  print('[v074] VERIFIED: environment artwork already installed');sys.exit(0)
 if '/* NIGHTFALL_V073 */' not in s:raise ValueError('Apply v063 through v073 first')
 def patch(a,b,label):
  global s
  n=s.count(a)
  if n!=1:raise ValueError(f'{label}: expected one match, found {n}; main.c unchanged')
  s=s.replace(a,b,1)
 patch('#include "nf_forest_extra_bosses.h"','''#include "nf_forest_extra_bosses.h"
#include "nf_v074_structures_0.h"
#include "nf_v074_structures_1.h"
#include "nf_v074_decor.h"
/* NIGHTFALL_V074_ENV */''','art includes')
 # Helper picks one of the 8 images (palace, bunker, six gateways).
 patch('static void gem(float x,float y,int value){', '''static void nf_v074_structure(int index,float x,float y,float w,float h){
 const unsigned int *a=index<4?nf_v074_structures_0:nf_v074_structures_1;
 int slot=index%4;
 art_sprite(a,512,512,(slot%2)*256,(slot/2)*256,256,256,x-w/2,y-h+30,w,h);
}
static void nf_v074_environment(void){
 int gx,gy;
 if(map_id!=0&&map_id!=1)return;
 /* Sparse decorations on already impassable rock cells, so collision is unchanged. */
 for(gy=(int)camy/64-1;gy<((int)camy+SH)/64+2;gy++)
 for(gx=(int)camx/64-1;gx<((int)camx+SW)/64+2;gx++){
  float wx=gx*64+32,wy=gy*64+32;
  if(!rockcell(gx,gy)||hash(gx+19,gy+23)%11!=0)continue;
  if(wx<camx-60||wx>camx+SW+60||wy<camy-60||wy>camy+SH+60)continue;
  art_sprite(nf_v074_decor,256,128,map_id?128:0,0,128,128,
             wx-camx-26,wy-camy-38,52,52);
 }
 if(map_id==0){
  float x=2048-camx,y=2048-camy;
  if(x>-130&&x<SW+130&&y>-130&&y<SH+130)
   nf_v074_structure(0,x,y,148,128);
 }
}
static void gem(float x,float y,int value){''','environment helpers')
 # Existing gates remain the actual trigger and collision. Overlay the new art.
 patch('text((int)x-16,(int)y-28,map_id?"FOREST":names[g],1,0xffffffff);', '''/* Visual gateway uses the same south-facing threshold as the existing trigger. */
  nf_v074_structure(map_id?map_id+1:g+2,x,y,70,73);
  text((int)x-16,(int)y-38,map_id?"FOREST":names[g],1,0xffffffff);''','all six gateway artwork')
 patch('terrain_art();palace_gate();','terrain_art();palace_gate();nf_v074_environment();','draw environment')
 patch('if(dash_frames>0){rect(px-camx-11-dash_x*9,', '''if(map_id==1){float bx=campx[0]-camx,by=campy[0]-camy;
 if(bx>-100&&bx<SW+100&&by>-100&&by<SH+100)
  nf_v074_structure(1,bx,by,92,84);
}
if(dash_frames>0){rect(px-camx-11-dash_x*9,''','fortress bunker artwork')
 p.write_text(s)
 print('[v074] APPLIED: Crystal Palace, Fortress bunker, all six Forest gateways, regional return gates, sparse environmental decorations')
except (ValueError,OSError) as e:
 print('[v074] ERROR:',e,file=sys.stderr);sys.exit(1)
