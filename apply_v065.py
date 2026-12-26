#!/usr/bin/env python3
"""Nightfall Survival v0.6.5: enemy-heavy combat optimization.
Run after v063 and v064, before make. Standard library only; idempotent.
"""
from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'main.c'
try:
 s=p.read_text()
 if '/* NIGHTFALL_V065_ENEMY_PERF */' in s:
  print('[v065] VERIFIED: already applied');sys.exit(0)
 if '/* NIGHTFALL_V064_PERFORMANCE */' not in s:
  raise ValueError('v064 patch missing: run apply_v064.py first')
 def change(old,new,label):
  global s
  n=s.count(old)
  if n!=1:raise ValueError(f'{label}: expected exactly one match, found {n}; no file changed')
  s=s.replace(old,new,1)
 # Fast distance rejection for targeting. Do not alter max range or priority.
 change('if(enemies[i].on){float dx=enemies[i].x-x,dy=enemies[i].y-y,d=dx*dx+dy*dy;if(d<best)',
        'if(enemies[i].on){float dx=enemies[i].x-x,dy=enemies[i].y-y,d;if(fabsf(dx)>=maxdist||fabsf(dy)>=maxdist)continue;d=dx*dx+dy*dy;if(d<best)', 'target broad phase')
 # Projectile collision: skip enemies outside the projectile's small bounding box
 # before computing squared distance. v064 already introduced the 26-pixel guard.
 change('if(fabsf(dx)>26||fabsf(dy)>26)continue;if(dx*dx+dy*dy<',
        'if(dx>26||dx< -26||dy>26||dy< -26)continue;if(dx*dx+dy*dy<', 'projectile broad phase')
 # Enemy movement: avoid sqrt on entities already far away, and avoid
 # computing it twice. Boss navigation stays unchanged.
 change('float dx=px-enemies[i].x,dy=py-enemies[i].y,d=sqrtf(dx*dx+dy*dy),vx,vy;if(enemies[i].type>=4){boss_step(i,dt);',
        'float dx=px-enemies[i].x,dy=py-enemies[i].y,d2=dx*dx+dy*dy,d,vx,vy;\n if(enemies[i].type<4&&d2>500*500){enemies[i].on=0;continue;}\n if(enemies[i].type>=4){d=sqrtf(d2);boss_step(i,dt);', 'enemy movement precheck')
 change('if(d>500){enemies[i].on=0;continue;}if(d<0.1f)d=0.1f;vx=',
        'd=sqrtf(d2);if(d<0.1f)d=0.1f;vx=', 'enemy movement sqrt')
 # Draw distant normal enemies with one compact body and one crystal highlight,
 # while keeping nearby enemy visuals and every boss unchanged. This only
 # changes appearance at distance, not enemy count, HP, movement or damage.
 change('if(t==0){ /* Crystal crawler */',
        '''/* NIGHTFALL_V065_ENEMY_PERF */
if(t<4 && (x<55||x>SW-55||y<65||y>SH-55)){
 rect(x-7,y-7,14,14,t==1?0xff4646d8:t==2?0xff355c91:t==3?0xff365c77:0xff33417f);
 rect(x-2,y-9,4,5,0xff8bdfff);
 continue;
}
if(t==0){ /* Crystal crawler */''','distant enemy drawing')
 # Limit repeated effect draw costs in dense encounters: render at most 12
 # active effect slots per frame. Gameplay hits remain unaffected.
 change('for(i=0;i<24;i++)if(effects[i].life>0){Effect *f=&effects[i];',
        'for(i=0;i<12;i++)if(effects[(i+frames)%24].life>0){Effect *f=&effects[(i+frames)%24];', 'effect drawing budget')
 p.write_text(s)
 print('[v065] APPLIED: enemy movement precheck, faster targeting/collision, simplified distant enemy art, bounded effect drawing')
except (ValueError,OSError) as e:
 print('[v065] ERROR:',e,file=sys.stderr);sys.exit(1)
