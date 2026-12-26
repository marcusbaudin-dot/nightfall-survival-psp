#!/usr/bin/env python3
"""Nightfall Survival v0.6.8: three regional mobs, clear XP, safe interiors.
Apply after v063 through v067; standard library only; idempotent and fail-closed.
"""
from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'main.c'
try:
 s=p.read_text()
 if '/* NIGHTFALL_V068 */' in s:
  print('[v068] VERIFIED: already applied');sys.exit(0)
 if '/* NIGHTFALL_V067_REGIONS */' not in s:raise ValueError('Apply v067 before v068')
 def patch(old,new,label):
  global s
  n=s.count(old)
  if n!=1:raise ValueError(f'{label}: expected one match, found {n}; no changes saved')
  s=s.replace(old,new,1)
 patch('static int regional_boss_spawned[MAPS],regional_boss_defeated[MAPS];', '''/* NIGHTFALL_V068 */
static int indoor_boyo=0;
static int regional_boss_spawned[MAPS],regional_boss_defeated[MAPS];''','interior state')
 # Three mob classes per region, types 13..27. Existing 13..17 become scouts.
 patch('if(map_id>=2&&map_id<=6)type=13+(map_id-2);',
       'if(map_id>=2&&map_id<=6)type=13+(map_id-2)*3+(int)(rnd()%3);','mob distribution')
 patch('type>=13?2.0f:type==3?',
       'type>=13?((type-13)%3==0?1.0f:(type-13)%3==1?2.4f:5.0f):type==3?','mob durability')
 old='enemies[i].type>=13?34:'
 if s.count(old)!=2:raise ValueError(f'mob speed: expected 2 matches, found {s.count(old)}')
 s=s.replace(old,'enemies[i].type>=13?((enemies[i].type-13)%3==0?56:(enemies[i].type-13)%3==1?34:23):')
 # Preserve existing gem values for forest and bosses, assign 1/3/5 to regional mobs.
 patch('enemies[i].type==6?35:enemies[i].type>=4?20:',
       'enemies[i].type==6?35:enemies[i].type>=13?((enemies[i].type-13)%3==0?1:(enemies[i].type-13)%3==1?3:5):enemies[i].type>=4?20:','mob XP')
 # Preserve hit radius of normal creatures, including new types.
 patch('(enemies[j].type>=4&&enemies[j].type<=12)?625:enemies[j].type==3?225:100',
       '(enemies[j].type>=4&&enemies[j].type<=12)?625:enemies[j].type>=13&&((enemies[j].type-13)%3)==2?225:enemies[j].type==3?225:100','mob hitboxes')
 # Consistent cyan XP drops, distinct from environment crystals.
 patch('crystal(gx,gy,val>=20?0xff4de5ff:val>=5?0xff8bf78b:val>=3?0xffe7b5ff:0xffffff35);',
       '''crystal(gx,gy,0xfff0eaff);
 if(val>=3)rect(gx-3,gy-7,6,2,0xff35eaff);
 if(val>=5)rect(gx-5,gy-2,10,2,0xfff5ffff);''','XP colors')
 # Replace distance-based LOD branch from v065 with stable, region-aware art.
 start=s.index('/* NIGHTFALL_V065_ENEMY_PERF */')
 end=s.index('if(t>=13&&t<=17){ /* Zone-specific creature silhouettes. */',start)
 s=s[:start]+'''/* Regional mobs keep their own palette at every camera distance. */
'''+s[end:]
 patch('if(t>=13&&t<=17){ /* Zone-specific creature silhouettes. */',
       'if(t>=13&&t<=27){ /* Zone-specific creature silhouettes. */','regional sprite range')
 patch('unsigned int c=t==13?0xff7d8b9c:t==14?0xff6cdaed:t==15?0xff9860c3:t==16?0xff5c956d:0xffd2c779;',
       '''int region=(t-13)/3+2,variant=(t-13)%3;
 unsigned int c=region_trim[region];
 if(variant==0)c=0xffa8d8e8;
 else if(variant==2)c=0xffc8a5ee;''','regional palettes')
 patch('rect(x-11,y-10,22,19,0xff252938);rect(x-8,y-12,16,17,c);',
       '''if(variant==0){rect(x-6,y-7,12,13,c);rect(x-3,y+6,6,4,0xff242838);}
 else if(variant==1){rect(x-11,y-10,22,19,0xff252938);rect(x-8,y-12,16,17,c);}
 else {rect(x-14,y-15,28,27,0xff252938);rect(x-11,y-17,22,26,c);}''','mob silhouettes')
 # Enter local safe structures automatically; do not enter a base in the Forest.
 patch('if(map_id==1&&bunker_cooldown==0&&\n fabsf(px-campx[0])<19&&fabsf(py-campy[0])<21){\n scene=7;px=campx[0];py=campy[0];return;\n}',
       '''if(map_id>=1&&bunker_cooldown==0&&
 fabsf(px-campx[map_id-1])<19&&fabsf(py-campy[map_id-1])<21){
 indoor_boyo=map_id-1;scene=7;px=campx[indoor_boyo];py=campy[indoor_boyo];return;
}''','enter safe base')
 patch('if(pressed&PSP_CTRL_CROSS&&!recruited[0])bunker_ready=1;',
       'if(pressed&PSP_CTRL_CROSS&&!recruited[indoor_boyo])bunker_ready=1;','prepare challenge')
 patch('scene=1;px=campx[0];py=campy[0]+65;bunker_cooldown=90;',
       'scene=1;px=campx[indoor_boyo];py=campy[indoor_boyo]+65;bunker_cooldown=90;','leave safe base')
 patch('if(bunker_ready&&!recruited[0]&&challenge<0){\n   challenge=0;',
       'if(bunker_ready&&!recruited[indoor_boyo]&&challenge<0){\n   challenge=indoor_boyo;','start local challenge')
 patch('if(i==0&&map_id==1){scene=7;px=campx[0];py=campy[0];}else scene=2;',
       'if(map_id==i+1){indoor_boyo=i;scene=7;px=campx[i];py=campy[i];}else scene=2;','camp interaction')
 patch('if(scene==7){\n rect(0,26,SW,SH-26,0xff292b35);',
       'if(scene==7){\n rect(0,26,SW,SH-26,region_floor[indoor_boyo+1]);','interior palette')
 patch('boyo(245,135,0);\n text(104,40,"JORY KEEN BUNKER",2,0xffffdfa0);',
       'boyo(245,135,indoor_boyo);\n text(104,40,campnames[indoor_boyo],2,0xffffdfa0);','interior character')
 patch('recruited[0]?"JORY KEEN RECRUITED":bunker_ready?',
       'recruited[indoor_boyo]?"BOYO RECRUITED":bunker_ready?','interior text 1')
 patch('recruited[0]?"BUNKER IS SAFE":bunker_ready?',
       'recruited[indoor_boyo]?"BASE IS SAFE":bunker_ready?','interior text 2')
 patch('text(122,242,"SQUARE EXIT BUNKER",1,0xffffdc9d);',
       'text(122,242,"SQUARE EXIT BASE",1,0xffffdc9d);','interior exit label')
 patch('map_id=0;challenge=-1;', 'map_id=0;indoor_boyo=0;challenge=-1;','reset indoor character')
 # Prevent an old ready flag carrying between interiors.
 patch('indoor_boyo=map_id-1;scene=7;', 'indoor_boyo=map_id-1;bunker_ready=0;scene=7;','clear readiness')
 # Existing bunker and all other bases remain monster-free while scene==7.
 p.write_text(s)
 print('[v068] APPLIED: 3 mobs per Boyo region, 1/3/5 XP, stable sprite palettes, cyan XP, enterable safe bases')
except (ValueError,OSError) as e:
 print('[v068] ERROR:',e,file=sys.stderr);sys.exit(1)
