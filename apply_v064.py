#!/usr/bin/env python3
"""Nightfall Survival PSP v0.6.4 performance patch. Standard library only.
Run after apply_v063.py, before make. Idempotent and fail-closed.
"""
from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'main.c'
try:
 s=p.read_text()
 if '/* NIGHTFALL_V064_PERFORMANCE */' in s:
  print('[v064] VERIFIED: performance update already installed');sys.exit(0)
 if '/* NIGHTFALL_V063_COMPANION_UPDATE */' not in s:
  raise ValueError('v0.6.3 companion update missing: run apply_v063.py first')
 def replace(old,new,label):
  global s
  count=s.count(old)
  if count!=1: raise ValueError(f'{label}: expected 1 source section, found {count}. Source not modified.')
  s=s.replace(old,new,1)
 # The texture pass already draws all visible floor and rock cells. Avoid the
 # older procedural pass, which was completely overdrawn by terrain_art().
 replace('terrain();terrain_art();palace_gate();',
         '/* NIGHTFALL_V064_PERFORMANCE */ terrain_art();palace_gate();', 'single terrain pass')
 # Texture batches are not available in this legacy renderer. Reduce the number
 # of effect particles and skip invisible effects entirely.
 replace('for(j=0;j<8;j++){float t=(j+0.5f)/8.0f;',
         'for(j=0;j<3;j++){float t=(j+0.5f)/3.0f;', 'effect segment count')
 replace('if(f->kind==2){rect(x-3,y-3,6,4,0xffa8ffff);continue;}',
         'if((x<-50&&ex<-50)||(x>SW+50&&ex>SW+50)||(y<-50&&ey<-50)||(y>SH+50&&ey>SH+50))continue;\nif(f->kind==2){rect(x-3,y-3,6,4,0xffa8ffff);continue;}', 'effect culling')
 # Stop drawing invisible gems and projectiles.
 replace('crystal(gx,gy,val>=20?',
         'if(gx<-15||gx>SW+15||gy<20||gy>SH+15)continue;\n crystal(gx,gy,val>=20?', 'gem culling')
 replace('crystal(x,y,shots[i].kind?0xffe2a4ff:0xffe9f6ff);',
         'if(x>=-15&&x<=SW+15&&y>=20&&y<=SH+15)crystal(x,y,shots[i].kind?0xffe2a4ff:0xffe9f6ff);', 'projectile drawing')
 # Short circuit projectile collision when the projectile is nowhere near an
 # enemy. No change to hit radii, damage or projectile behavior.
 replace('float dx=shots[i].x-enemies[j].x,dy=shots[i].y-enemies[j].y;if(dx*dx+dy*dy<',
         'float dx=shots[i].x-enemies[j].x,dy=shots[i].y-enemies[j].y;if(fabsf(dx)>26||fabsf(dy)>26)continue;if(dx*dx+dy*dy<', 'projectile broad phase')
 # The 64x64 boss navigation grid is only needed when a boss exists.
 replace('if(frames%30==0)update_navigation();',
         'if(frames%30==0){int boss_active=0;for(i=0;i<EN;i++)if(enemies[i].on&&enemies[i].type>=4){boss_active=1;break;}if(boss_active)update_navigation();}', 'boss navigation')
 # Don't change combat mechanics; cap effect occupancy by reusing oldest slot
 # rather than dropping feedback entirely when all 24 slots are occupied.
 replace('static void effect(float x1,float y1,float x2,float y2,int kind){int k;for(k=0;k<24;k++)if(effects[k].life<=0){effects[k]=(Effect){x1,y1,x2,y2,kind==0?8:13,kind};return;}}',
 '''static void effect(float x1,float y1,float x2,float y2,int kind){int k,oldest=0;
 for(k=0;k<24;k++){
  if(effects[k].life<=0){effects[k]=(Effect){x1,y1,x2,y2,kind==0?6:9,kind};return;}
  if(effects[k].life<effects[oldest].life)oldest=k;
 }
 /* All slots busy: replace the oldest flash, never allocate more effects. */
 effects[oldest]=(Effect){x1,y1,x2,y2,kind==0?6:9,kind};
}''','bounded effects')
 p.write_text(s)
 print('[v064] APPLIED: one terrain pass, culled offscreen particles, cheaper effects, projectile broad phase, conditional boss navigation')
except (OSError,ValueError) as exc:
 print('[v064] ERROR:',exc,file=sys.stderr)
 sys.exit(1)
