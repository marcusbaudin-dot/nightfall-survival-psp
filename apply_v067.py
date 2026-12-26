#!/usr/bin/env python3
"""Nightfall Survival v0.6.7 regional identity patch. Run after v063-v066."""
from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'main.c'
try:
 s=p.read_text()
 if '/* NIGHTFALL_V067_REGIONS */' in s:
  print('[v067] VERIFIED: regional content already installed');sys.exit(0)
 if '/* NIGHTFALL_V066_ZONES */' not in s:raise ValueError('Apply v066 before v067')
 def patch(a,b,name):
  global s
  n=s.count(a)
  if n!=1:raise ValueError(f'{name}: expected one source match, got {n}; main.c not changed')
  s=s.replace(a,b,1)
 patch('static int gate_cooldown=0;', '''static int gate_cooldown=0;
/* NIGHTFALL_V067_REGIONS */
static int regional_boss_spawned[MAPS],regional_boss_defeated[MAPS];
static const char *regional_boss_names[MAPS]={"","FORTRESS SIEGE GOLEM","SCRAP CONSTRUCT","STORM ELEMENTAL","PHANTOM STALKER","CRYSTAL BEAR","GROUNDSKEEPER"};
static const unsigned int region_floor[MAPS]={0xff313a32,0xff32343c,0xff40382e,0xff353b45,0xff30273c,0xff31453d,0xff46543a};
static const unsigned int region_trim[MAPS]={0xff6c8862,0xff9aa7b6,0xffc18c56,0xff63d4e7,0xffa979d4,0xff8bba88,0xffc6c076};''','regional state')
 patch('fortress_boss_spawned=fortress_boss_defeated=0;memset(explored',
       'fortress_boss_spawned=fortress_boss_defeated=0;memset(regional_boss_spawned,0,sizeof(regional_boss_spawned));memset(regional_boss_defeated,0,sizeof(regional_boss_defeated));memset(explored','reset bosses')
 patch('if(enemies[i].type==7)fortress_boss_defeated=1;',
       'if(enemies[i].type==7)fortress_boss_defeated=1;\n if(enemies[i].type>=7&&enemies[i].type<=12)regional_boss_defeated[enemies[i].type-6]=1;','boss completion')
 patch('if(blocked(x,y))return;for(i=0;i<EN;i++)if(!enemies[i].on){{int type=(rnd()%12==0)?3:(int)(rnd()%3);',
       '''if(blocked(x,y))return;for(i=0;i<EN;i++)if(!enemies[i].on){{int type=(rnd()%12==0)?3:(int)(rnd()%3);
 /* Each region has its own enemy variant: 13-17 are local creatures. */
 if(map_id>=2&&map_id<=6)type=13+(map_id-2);''','regional enemies')
 patch('type==4?90:type==5?170:type==7?340:230',
       'type==4?90:type==5?170:type==7?340:type>=8&&type<=12?280+35*(type-8):230','boss HP')
 patch('}else if(map_id==1&&!fortress_boss_spawned && !fortress_boss_defeated &&\n           recruited[0]){',
       '}else if(map_id==1&&!fortress_boss_spawned && !fortress_boss_defeated &&\n           recruited[0]){','fortress boss anchor')
 patch('if(spawn_boss(7))fortress_boss_spawned=1;\n }\n spawn+=dt;',
       '''if(spawn_boss(7)){fortress_boss_spawned=1;regional_boss_spawned[1]=1;}
 }else if(map_id>=2&&map_id<=6&&!regional_boss_spawned[map_id]&&!regional_boss_defeated[map_id]&&recruited[map_id-1]){
  if(spawn_boss(map_id+6))regional_boss_spawned[map_id]=1;
 }
 spawn+=dt;''','regional boss spawning')
 # New enemy IDs 13-17 must NOT be classified as bosses by legacy >=4 checks.
 patch('if(enemies[i].type>=4)drop_chest(', 'if(enemies[i].type>=4&&enemies[i].type<=12)drop_chest(', 'boss-only chest drops')
 patch('if(enemies[i].type>=4){d=sqrtf(d2);boss_step(i,dt);', 'if(enemies[i].type>=4&&enemies[i].type<=12){d=sqrtf(d2);boss_step(i,dt);', 'boss-only navigation')
 patch('if(enemies[i].on&&enemies[i].type>=4){boss_active=1;break;}', 'if(enemies[i].on&&enemies[i].type>=4&&enemies[i].type<=12){boss_active=1;break;}', 'boss-only nav scan')
 patch('if(enemies[i].on&&enemies[i].type>=4){\n float cap=', 'if(enemies[i].on&&enemies[i].type>=4&&enemies[i].type<=12){\n float cap=', 'boss-only health bar')
 patch('enemies[i].type>=4?625:', '(enemies[i].type>=4&&enemies[i].type<=12)?625:', 'projectile boss radius')
 # Enemy speed and durability variants; leave standard enemy rules unchanged.
 patch('enemies[i]=(Enemy){x,y,(2.0f+seconds/120.0f)*(type==3?5.0f:type==2?2.2f:1.0f),1,type};',
       'enemies[i]=(Enemy){x,y,(2.0f+seconds/120.0f)*(type>=13?2.0f:type==3?5.0f:type==2?2.2f:1.0f),1,type};','enemy HP')
 old='enemies[i].type==1?53:enemies[i].type==2?26:enemies[i].type==3?21:enemies[i].type>=4?19:38'
 if s.count(old)!=2:raise ValueError('enemy movement speed: expected two matches')
 s=s.replace(old,'enemies[i].type==1?53:enemies[i].type==2?26:enemies[i].type==3?21:enemies[i].type>=13?34:enemies[i].type>=4?19:38')
 # Region ground and obstacle texture tint via solid overlays, without altering collision.
 patch('if(rockcell(cx,cy)){\n   /* Solid charcoal rock across entire blocked cell.',
       'if(rockcell(cx,cy)){\n   /* Solid charcoal rock across entire blocked cell.','rock anchor')
 patch('art_sprite(nightfall_ground,128,128,tile*32,0,32,32,x,y,32,32);',
       '''if(map_id==0)art_sprite(nightfall_ground,128,128,tile*32,0,32,32,x,y,32,32);
   else {rect(x,y,32,32,region_floor[map_id]);
    if((n&3)==0)rect(x+4,y+7,12,3,region_trim[map_id]);
    if((n&15)==3)crystal(x+21,y+15,region_trim[map_id]);
    if(map_id==6&&(n&7)==2)rect(x,y+15,32,3,0xffd4c68a);
   }''','region ground')
 # Draw identifiable structures close to each local base.
 patch('for(i=0;i<POIS;i++)if(!pois[i].used){float x=pois[i].x-camx',
       '''if(map_id>=2){float x=campx[map_id-1]-camx,y=campy[map_id-1]-camy;
 if(x>-90&&x<SW+90&&y>-90&&y<SH+90){
  rect(x-42,y-45,84,69,0xff24232e);rect(x-38,y-40,76,60,region_floor[map_id]);
  rect(x-38,y-40,76,9,region_trim[map_id]);
  rect(x-12,y-6,24,26,0xff171b28);
  rect(x-8,y-3,16,20,region_trim[map_id]);
  if(map_id==3){rect(x+24,y-69,7,31,0xff728b9a);crystal(x+27,y-71,0xff73f3ff);}
  if(map_id==4){rect(x-50,y-51,12,76,0xff44354e);crystal(x-44,y-57,0xffb36aff);}
  if(map_id==5){rect(x-53,y-56,10,80,0xff584b39);rect(x-66,y-63,36,12,0xff4e825b);}
  if(map_id==6){rect(x+25,y-51,3,43,0xffe7e7e7);rect(x+28,y-51,20,12,0xff81bbdc);}
 }}
for(i=0;i<POIS;i++)if(!pois[i].used){float x=pois[i].x-camx''','base structures')
 patch('if(t==0){ /* Crystal crawler */', '''if(t>=13&&t<=17){ /* Zone-specific creature silhouettes. */
 unsigned int c=t==13?0xff7d8b9c:t==14?0xff6cdaed:t==15?0xff9860c3:t==16?0xff5c956d:0xffd2c779;
 rect(x-11,y-10,22,19,0xff252938);rect(x-8,y-12,16,17,c);
 crystal(x,y-15,c);rect(x-5,y-3,3,3,0xff101720);rect(x+3,y-3,3,3,0xff101720);
}else if(t==0){ /* Crystal crawler */''','regional enemy visuals')
 patch('}else if(t==7){ /* Fortress Siege Golem */', '''}else if(t>=8&&t<=12){ /* Region boss */
 unsigned int c=region_trim[t-6];
 rect(x-24,y-23,48,47,0xff202334);rect(x-19,y-20,38,38,c);
 rect(x-13,y-8,8,6,0xff121820);rect(x+5,y-8,8,6,0xff121820);
 crystal(x,y-26,0xffe3f5ff);rect(x-20,y+21,13,8,0xff303747);rect(x+7,y+21,13,8,0xff303747);
 }else if(t==7){ /* Fortress Siege Golem */''','boss art')
 patch('enemies[i].type==7?340.0f:230.0f;',
       'enemies[i].type==7?340.0f:enemies[i].type>=8&&enemies[i].type<=12?280.0f+35.0f*(enemies[i].type-8):230.0f;','boss health bar')
 patch('enemies[i].type==7?"FORTRESS SIEGE GOLEM":"COCONUT MAN"',
       'enemies[i].type==7?"FORTRESS SIEGE GOLEM":enemies[i].type>=8&&enemies[i].type<=12?regional_boss_names[enemies[i].type-6]:"COCONUT MAN"','boss label')
 # v065 distant simplification must include the new local enemy types.
 patch('if(t<4 && (x<55||x>SW-55||y<65||y>SH-55)){',
       'if((t<4||t>=13) && (x<55||x>SW-55||y<65||y>SH-55)){','distant enemy optimization')
 p.write_text(s)
 print('[v067] APPLIED: five regional enemy variants, five regional bosses, region terrain and base structures')
except (ValueError,OSError) as e:
 print('[v067] ERROR:',e,file=sys.stderr);sys.exit(1)
