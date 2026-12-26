#!/usr/bin/env python3
"""Nightfall Survival v0.7.0: recessed doors and automatic visible pickups.
Run after v063-v069. Standard library only. Abort without saving if source differs.
"""
from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'main.c'
try:
 s=p.read_text()
 if '/* NIGHTFALL_V070 */' in s:
  print('[v070] VERIFIED: already applied');sys.exit(0)
 if '/* NIGHTFALL_V069 */' not in s:raise ValueError('Run apply_v069.py before v070')
 def patch(a,b,name):
  global s
  n=s.count(a)
  if n!=1:raise ValueError(f'{name}: expected one match, found {n}; main.c unchanged')
  s=s.replace(a,b,1)
 # A reward is assigned deterministically by the chest's location and boss ID,
 # so the displayed icon always matches the reward actually collected.
 patch('static void award_chest(int id){int i;', '''/* NIGHTFALL_V070 */
static int chest_reward(const Chest *c){
 unsigned int x=(unsigned int)(c->x*3),y=(unsigned int)(c->y*7);
 return (int)(hash((int)(x%65521u),(int)(y%65521u)+c->boss)%REWARDS);
}
static const unsigned int reward_colors[REWARDS]={0xff78e7a0,0xffc8b6ff,0xff62f4ff,0xff62d4f8,0xffd8b66a,0xff8de78a,0xffffd46e};
static void award_chest(int id){int i;''','chest reward mapping')
 # Remove manual chest opening; auto-collect within 27 units.
 old='''if(dx*dx+dy*dy<38*38){near_chest=i;
 if(pressed&PSP_CTRL_SQUARE){open_chest=i;reward_id=(int)(rnd()%REWARDS);scene=5;return;}
 break;}'''
 new='''if(dx*dx+dy*dy<27*27){
  reward_id=chest_reward(&chests[i]);award_chest(reward_id);
  chests[i].on=0;near_chest=-1;break;
 }'''
 patch(old,new,'automatic chest collection')
 # Shrine powerups already have types 0-2; keep their bonuses unchanged.
 patch('if(dx*dx+dy*dy<38*38){nearpoi=i;if(pressed&PSP_CTRL_SQUARE){pois[i].used=1;',
       'if(dx*dx+dy*dy<27*27){nearpoi=i;{pois[i].used=1;','automatic shrine collection')
 # Visually encode reward before pickup. This uses existing drawing primitives.
 patch('rect(x-11,y-7,22,16,0xff62452c);rect(x-11,y-9,22,5,0xffb99a4d);\n rect(x-2,y-8,5,16,0xffe7c86d);',
       '''{int reward=chest_reward(&chests[i]);unsigned int c=reward_colors[reward];
 rect(x-11,y-7,22,16,0xff62452c);rect(x-11,y-9,22,5,c);
 rect(x-2,y-8,5,16,c);
 if(reward==0)rect(x-6,y-3,12,3,0xffb2ffb6);
 if(reward==1)crystal(x,y-12,0xffe0bbff);
 if(reward==2)crystal(x,y-12,0xff55ffff);
 if(reward==3)rect(x-7,y-13,14,3,0xff65dbff);
 if(reward==4)rect(x-8,y-12,16,3,0xffc9a76d);
 if(reward==5)rect(x-6,y-13,12,3,0xff82f68b);
 if(reward==6)crystal(x,y-12,0xffffd46e);
 }''','unique chest appearances')
 # Make the three POI powerups visually different, rather than just recolors.
 patch('if(type==0){rect(x-2,y-9,4,16,c);rect(x-8,y-3,16,4,c);}else if(type==1){crystal(x,y-3,c);}else{rect(x-9,y-5,18,12,0xff42607b);rect(x-9,y-5,18,3,c);}',
       '''if(type==0){rect(x-2,y-12,4,19,0xff6bf48e);rect(x-10,y-5,20,4,0xff6bf48e);}
 else if(type==1){crystal(x,y-7,0xff6fdcff);rect(x-7,y+4,14,3,0xffc6f8ff);}
 else{rect(x-9,y-9,18,17,0xff42607b);rect(x-9,y-9,18,4,0xffffd46e);rect(x-2,y-5,4,11,0xffffd46e);}''','unique shrine appearances')
 # Recess the door within a flush front wall; don't extend its bottom beyond
 # the building footprint. South trigger is inside the door opening.
 patch('rect(x-35,y-39,70,65,0xff171b28);', 'rect(x-35,y-39,70,73,0xff171b28);','gateway footprint')
 patch('rect(x-31,y-35,62,54,wall);', 'rect(x-31,y-35,62,69,wall);','gateway front wall')
 patch('rect(x-10,y+8,20,18,0xff0d111b); /* south doorway */',
       'rect(x-10,y+8,20,26,0xff0d111b); /* recessed south doorway */','gateway door')
 patch('rect(x-13,y+7,3,19,trim);rect(x+10,y+7,3,19,trim);',
       'rect(x-13,y+7,3,27,trim);rect(x+10,y+7,3,27,trim);','gateway door trim')
 patch('py>gate_y[i]+17&&py<gate_y[i]+34',
       'py>gate_y[i]+25&&py<gate_y[i]+38','forest door threshold')
 patch('py>2048+17&&py<2048+34',
       'py>2048+25&&py<2048+38','return door threshold')
 patch('rect(x-42,y-45,84,69,0xff24232e);rect(x-38,y-40,76,60,region_floor[map_id]);',
       'rect(x-42,y-45,84,77,0xff24232e);rect(x-38,y-40,76,72,region_floor[map_id]);','base footprint')
 patch('rect(x-8,y-3,16,20,0xff0d111b);rect(x-11,y-5,3,25,region_trim[map_id]);rect(x+8,y-5,3,25,region_trim[map_id]);',
       'rect(x-8,y-3,16,35,0xff0d111b);rect(x-11,y-5,3,37,region_trim[map_id]);rect(x+8,y-5,3,37,region_trim[map_id]);','base recessed door')
 patch('py>campy[map_id-1]+17&&py<campy[map_id-1]+34',
       'py>campy[map_id-1]+25&&py<campy[map_id-1]+38','base threshold')
 # Solid walls with an accessible central doorway; collision matches the art.
 patch('if(dx>-36&&dx<36&&dy>-40&&dy<17)return 1;',
       'if(dx>-36&&dx<36&&dy>-40&&dy<34&&!(dx>-10&&dx<10&&dy>=8))return 1;','forest building walls')
 patch('if(dx>-36&&dx<36&&dy>-40&&dy<17)return 1;',
       'if(dx>-36&&dx<36&&dy>-40&&dy<34&&!(dx>-10&&dx<10&&dy>=8))return 1;','return building walls')
 patch('if(dx>-42&&dx<42&&dy>-45&&dy<17)return 1;',
       'if(dx>-42&&dx<42&&dy>-45&&dy<32&&!(dx>-8&&dx<8&&dy>=-3))return 1;','base building walls')
 p.write_text(s)
 print('[v070] APPLIED: flush recessed south doors, automatic chest/shrine pickup, visible reward identities')
except (ValueError,OSError) as e:
 print('[v070] ERROR:',e,file=sys.stderr);sys.exit(1)
