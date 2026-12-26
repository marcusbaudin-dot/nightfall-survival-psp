#!/usr/bin/env python3
"""Nightfall Survival v0.7.1: lock zone and base doors while a boss is alive.
Run after v063-v070. Standard library only; idempotent and fail-closed.
"""
from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'main.c'
try:
 s=p.read_text(encoding='utf-8')
 if '/* NIGHTFALL_V071_BOSS_LOCK */' in s:
  print('[v071] VERIFIED: boss door locks already installed');sys.exit(0)
 if '/* NIGHTFALL_V070 */' not in s:
  raise ValueError('v070 update missing; run earlier patches first')
 def patch(old,new,label):
  global s
  n=s.count(old)
  if n!=1:raise ValueError(f'{label}: expected 1 match, found {n}. No changes written.')
  s=s.replace(old,new,1)
 # Only actual bosses 4..12 count, not regional mobs 13..27.
 patch('static int nearest(float x,float y,float maxdist){', '''/* NIGHTFALL_V071_BOSS_LOCK */
static int boss_alive(void){
 int k;
 for(k=0;k<EN;k++)if(enemies[k].on&&enemies[k].type>=4&&enemies[k].type<=12)return 1;
 return 0;
}
static int nearest(float x,float y,float maxdist){''','boss predicate')
 # Prevent automatic region transitions. The player can still fight and move.
 patch('if(gate_cooldown==0){int destination=-1;',
       'if(gate_cooldown==0&&!boss_alive()){int destination=-1;','zone gates')
 # Prevent entering safe bases during a boss encounter.
 patch('if(map_id>=1&&bunker_cooldown==0&&',
       'if(map_id>=1&&bunker_cooldown==0&&!boss_alive()&&','base entry')
 # If a boss was already present when a player entered a base, prevent exit
 # until it is defeated. Normally this situation cannot arise after this patch.
 patch('if(pressed&PSP_CTRL_SQUARE){\n  scene=1;px=campx[indoor_boyo];',
       'if((pressed&PSP_CTRL_SQUARE)&&!boss_alive()){\n  scene=1;px=campx[indoor_boyo];','base exit')
 # A clear, compact notice when standing near a locked gateway or base.
 patch('if(scene==1&&gate_cooldown==0)text(175,204,"GATES: WALK TO TRAVEL",1,0xffc8f4ff);',
       '''if(scene==1&&boss_alive()){
  int near_lock=0,k;
  if(map_id==0){for(k=0;k<BOYOS;k++)if(fabsf(px-gate_x[k])<60&&fabsf(py-gate_y[k])<65)near_lock=1;}
  else if((fabsf(px-2160)<60&&fabsf(py-2048)<65)||
          (fabsf(px-campx[map_id-1])<65&&fabsf(py-campy[map_id-1])<70))near_lock=1;
  if(near_lock)text(135,204,"DEFEAT BOSS TO ENTER",1,0xffff9b9b);
 }else if(scene==1&&gate_cooldown==0)text(175,204,"GATES: WALK TO TRAVEL",1,0xffc8f4ff);''','locked door HUD')
 p.write_text(s,encoding='utf-8')
 print('[v071] APPLIED: zone gates and safe-base doors locked during active bosses; unlocked on defeat')
except (ValueError,OSError) as exc:
 print('[v071] ERROR:',exc,file=sys.stderr);sys.exit(1)
