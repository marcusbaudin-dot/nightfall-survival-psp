#!/usr/bin/env python3
"""Nightfall Survival v0.6.9: visible entrances, south-only approach, XP colors and varied terrain.
Run after v063-v068. Standard library; idempotent; aborts without writing on source mismatch.
"""
from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'main.c'
try:
 s=p.read_text()
 if '/* NIGHTFALL_V069 */' in s:
  print('[v069] VERIFIED: already applied');sys.exit(0)
 if '/* NIGHTFALL_V068 */' not in s:raise ValueError('Apply v068 first')
 def patch(a,b,label):
  global s
  n=s.count(a)
  if n!=1:raise ValueError(f'{label}: expected one match, found {n}; no changes saved')
  s=s.replace(a,b,1)
 # Restrict trigger to a doorway on the southern edge of the visible entrance.
 patch('fabsf(px-gate_x[i])<22&&fabsf(py-gate_y[i])<22',
       'fabsf(px-gate_x[i])<13&&py>gate_y[i]+17&&py<gate_y[i]+34','forest gate trigger')
 patch('fabsf(px-2160)<24&&fabsf(py-2048)<25)destination=0;',
       'fabsf(px-2160)<13&&py>2048+17&&py<2048+34)destination=0;','return gate trigger')
 patch('fabsf(px-campx[map_id-1])<19&&fabsf(py-campy[map_id-1])<21',
       'fabsf(px-campx[map_id-1])<13&&py>campy[map_id-1]+17&&py<campy[map_id-1]+34','base doorway trigger')
 # Draw building silhouettes and a contrasting south-facing door. Replace the
 # old gate rendering, preserving destination labels and camera culling.
 patch('rect(x-22,y-21,44,42,0xff181d2c);rect(x-18,y-18,36,34,0xff56627b);\n  rect(x-12,y-14,24,28,map_id?0xff4b8259:accent_colors[g]);',
       '''/* NIGHTFALL_V069 */
  {int z=map_id?map_id:g+1;unsigned int wall=region_floor[z],trim=region_trim[z];
   rect(x-35,y-39,70,65,0xff171b28);
   rect(x-31,y-35,62,54,wall);
   rect(x-37,y-40,74,9,trim);
   rect(x-10,y+8,20,18,0xff0d111b); /* south doorway */
   rect(x-13,y+7,3,19,trim);rect(x+10,y+7,3,19,trim);
   if(z==1){rect(x-25,y-27,14,13,0xff7c8b9d);rect(x+11,y-27,14,13,0xff7c8b9d);}
   if(z==2){rect(x-24,y-29,11,14,0xffbb8c57);rect(x+13,y-29,11,14,0xffbb8c57);}
   if(z==3){rect(x+21,y-58,7,19,0xff849da7);crystal(x+24,y-60,0xff66eaff);}
   if(z==4){rect(x-29,y-47,9,13,0xff574064);crystal(x-25,y-49,0xffbd78e8);}
   if(z==5){rect(x-36,y-52,9,26,0xff5e4b34);rect(x-42,y-57,23,10,0xff598b5e);}
   if(z==6){rect(x+24,y-48,3,20,0xffd8d8d8);rect(x+27,y-48,12,7,0xff7ab8df);}
  }''','gate artwork')
 # Base is already drawn in v067; highlight its south door so the trigger is legible.
 patch('rect(x-8,y-3,16,20,region_trim[map_id]);',
       'rect(x-8,y-3,16,20,0xff0d111b);rect(x-11,y-5,3,25,region_trim[map_id]);rect(x+8,y-5,3,25,region_trim[map_id]);','base door')
 # Distinct XP: the underlying sprite is white but tint and size accents now
 # encode value, including a clear gold mark for large drops.
 patch('crystal(gx,gy,0xfff0eaff);',
       'crystal(gx,gy,val>=20?0xff69a7ff:val>=5?0xff45eaff:val>=3?0xff42e89a:0xfff0f8ff);','XP value colors')
 patch('if(val>=5)rect(gx-5,gy-2,10,2,0xfff5ffff);',
       'if(val>=5)rect(gx-5,gy-2,10,2,0xffffdc66);','XP elite marker')
 # More irregular ridges, with the existing large safe central region intact.
 patch('return (n%13==0 || (n%19==1 && (cx+cy)%3!=0));',
       '''if(map_id>=1){
  unsigned int a=hash(cx/3+map_id*23,cy/3+map_id*41);
  unsigned int b=hash(cx/5+map_id*67,cy/2+map_id*19);
  return (a%17==0 || (b%23==2 && (cx+cy)%4!=0) || n%29==0);
 }
 return (n%13==0 || (n%19==1 && (cx+cy)%3!=0));''','regional terrain ridges')
 # gate_x/gate_y are defined after blocked() in the original source.
 patch('static int blocked(float x,float y){', 'static const float gate_x[BOYOS],gate_y[BOYOS];\nstatic int blocked(float x,float y){', 'gate declarations')
 # Prevent running through the solid upper part of structures; south doorway
 # remains walkable. This is evaluated after ordinary rock collision.
 patch('return rockcell(cx,cy);}',
       '''if(map_id==0){int k;for(k=0;k<BOYOS;k++){
  float dx=x-gate_x[k],dy=y-gate_y[k];
  if(dx>-36&&dx<36&&dy>-40&&dy<17)return 1;
 }}else{
  float dx=x-2160,dy=y-2048;
  if(dx>-36&&dx<36&&dy>-40&&dy<17)return 1;
  dx=x-campx[map_id-1];dy=y-campy[map_id-1];
  if(dx>-42&&dx<42&&dy>-45&&dy<17)return 1;
 }
 return rockcell(cx,cy);}''','structure collision')
 p.write_text(s)
 print('[v069] APPLIED: south-facing doors, solid building walls, regional ridges and XP color tiers')
except (OSError,ValueError) as e:
 print('[v069] ERROR:',e,file=sys.stderr);sys.exit(1)
