#!/usr/bin/env python3
"""Nightfall Survival v0.6.6: seven maps, gates and exploration markers.
Run after v063/v064/v065. No external Python packages.
"""
from pathlib import Path
import sys
p=Path(__file__).resolve().parent/'main.c'
try:
 s=p.read_text()
 if '/* NIGHTFALL_V066_ZONES */' in s:
  print('[v066] VERIFIED: zones already installed');sys.exit(0)
 if '/* NIGHTFALL_V065_ENEMY_PERF */' not in s:
  raise ValueError('Run v063, v064 and v065 first')
 def patch(a,b,label):
  global s
  n=s.count(a)
  if n!=1:raise ValueError(f'{label}: expected 1 match, found {n}; main.c unchanged')
  s=s.replace(a,b,1)
 patch('static unsigned char explored[2][64*64];','''/* NIGHTFALL_V066_ZONES */
#define MAPS 7
static unsigned char explored[MAPS][64*64];
static const char *map_names[MAPS]={"THE FOREST","THE FORTRESS","THE WORKSHOP","THE POWER STATION","THE HAUNTED WOODS","THE WILDERNESS","THE LOST FAIRWAY"};
static const float gate_x[BOYOS]={2160,2320,2450,2160,1900,1770};
static const float gate_y[BOYOS]={2048,1940,2048,2320,2320,1940};
static int gate_cooldown=0;''','map state')
 patch('if(map_id==1)return 0;','if(map_id>0)return map_id-1;','zone identity')
 patch('if(cx>=29&&cx<=35&&cy>=29&&cy<=35)return 0;', '''if(cx>=28&&cx<=40&&cy>=28&&cy<=40)return 0;
 /* Gate and camp corridors are always navigable. */
 if(cx>=25&&cx<=42&&cy>=25&&cy<=39)return 0;''','safe central routes')
 patch('campx[0]=2048;campy[0]=1900;', '''/* Each Boyo has a fixed base in their own separately loaded region. */
 for(i=0;i<BOYOS;i++){campx[i]=2048;campy[i]=1900;}''','base positions')
 patch('portal_cooldown=bunker_cooldown=0;', 'portal_cooldown=bunker_cooldown=0;gate_cooldown=0;','reset gates')
 patch('if(portal_cooldown>0)portal_cooldown--;','if(portal_cooldown>0)portal_cooldown--;if(gate_cooldown>0)gate_cooldown--;','gate cooldown')
 start=s.index('if(fabsf(px-2160)<24&&fabsf(py-2048)<25&&portal_cooldown==0){')
 end=s.index('\nif(map_id==0&&palace_open',start)
 s=s[:start]+'''/* Walk onto any Forest gateway to load its Boyo region. Each region has
   a return gate at the same central location. Only one map is active. */
if(gate_cooldown==0){int destination=-1;
 if(map_id==0){for(i=0;i<BOYOS;i++)if(fabsf(px-gate_x[i])<22&&fabsf(py-gate_y[i])<22){destination=i+1;break;}}
 else if(fabsf(px-2160)<24&&fabsf(py-2048)<25)destination=0;
 if(destination>=0){
  map_id=destination;px=2048;py=2048;gate_cooldown=90;portal_cooldown=90;dash_frames=0;
  if(map_id==1&&!fortress_boss_defeated)fortress_boss_spawned=0;
  memset(enemies,0,sizeof(enemies));memset(shots,0,sizeof(shots));
  memset(gems,0,sizeof(gems));memset(effects,0,sizeof(effects));
  memset(chests,0,sizeof(chests));near_chest=open_chest=-1;
  zone_notice=100;zone_now=-1;buddy_x=px-26;buddy_y=py+24;return;
 }
}'''+s[end:]
 patch('if(map_id==1&&bunker_cooldown==0&&','if(map_id==1&&bunker_cooldown==0&&','bunker condition')
 patch('((map_id==1)==(i==0))){float dx=px-campx[i]', '(map_id==i+1)){float dx=px-campx[i]', 'recruitment location')
 patch('if(map_id==1){int gx,gy;', 'if(map_id>0){int gx,gy;','regional decoration')
 start=s.index('{float x=2160-camx,y=2048-camy;\n if(x>-35')
 end=s.index('\nfor(i=0;i<POIS;i++)',start)
 s=s[:start]+'''/* Distinct walk-on gates, including the Forest's six destinations. */
{int g,first=map_id==0?0:0,last=map_id==0?BOYOS:1;
 for(g=first;g<last;g++){
  float wx=map_id==0?gate_x[g]:2160,wy=map_id==0?gate_y[g]:2048;
  float x=wx-camx,y=wy-camy;
  if(x<-35||x>SW+35||y<20||y>SH+30)continue;
  rect(x-22,y-21,44,42,0xff181d2c);rect(x-18,y-18,36,34,0xff56627b);
  rect(x-12,y-14,24,28,map_id?0xff4b8259:accent_colors[g]);
  text((int)x-16,(int)y-28,map_id?"FOREST":names[g],1,0xffffffff);
 }
}'''+s[end:]
 patch('if(scene==1&&zone_notice>0){text(12,35,map_id?"THE FORTRESS":"THE FOREST",1,0xffffdc9d);}',
       'if(scene==1&&zone_notice>0){text(12,35,map_names[map_id],1,0xffffdc9d);}','zone HUD')
 patch('if(scene==1&&fabsf(px-2160)<55&&fabsf(py-2048)<55)text(100,204,"STEP ON GATE TO TRAVEL",1,0xffc8f4ff);',
       'if(scene==1&&gate_cooldown==0)text(175,204,"GATES: WALK TO TRAVEL",1,0xffc8f4ff);','gate HUD')
 patch('text(74,33,map_id?"FORTRESS MAP":"FOREST MAP",2,0xffd4c8ff);',
       'text(74,33,map_names[map_id],2,0xffd4c8ff);','map title')
 patch('if(map_id==1&&explored[1][(int)campy[0]/64*64+(int)campx[0]/64])rect(176+(int)campx[0]/64*2,58+(int)campy[0]/64*2,3,3,0xffffd46e);', '''/* Palace and gateways remain marked after discovery; bases in each zone. */
  if(map_id==0){
   rect(176+2048/64*2-1,58+2048/64*2-1,5,5,0xffb36aff);
   {int g;for(g=0;g<BOYOS;g++){
    int gx=(int)gate_x[g]/64,gy=(int)gate_y[g]/64;
    rect(176+gx*2,58+gy*2,3,3,0xff52e5e5);
   }}
  }else{
   rect(176+(int)campx[map_id-1]/64*2,58+(int)campy[map_id-1]/64*2,4,4,0xffffd46e);
   rect(176+2160/64*2,58+2048/64*2,3,3,0xff52e5e5);
  }''','map markers')
 patch('text(92,202,"CYAN YOU  GOLD BUNKER",1,0xffe7f6ff);',
       'text(57,202,"CYAN YOU/GATES GOLD BASE PURPLE PALACE",1,0xffe7f6ff);','map legend')
 # Boss remains exclusive to Fortress; forest timed bosses only in map 0.
 patch('}else if(!fortress_boss_spawned && !fortress_boss_defeated &&\n           recruited[0]){',
       '}else if(map_id==1&&!fortress_boss_spawned && !fortress_boss_defeated &&\n           recruited[0]){','fortress boss restriction')
 # Only draw local camp in each region, no camp on forest.
 patch('((map_id==1)==(i==0))){float x=campx[i]-camx', '(map_id==i+1)){float x=campx[i]-camx','camp rendering')
 p.write_text(s)
 print('[v066] APPLIED: seven separate map states, automatic gates, zone bases, Palace and gate map markers')
except (ValueError,OSError) as e:
 print('[v066] ERROR:',e,file=sys.stderr);sys.exit(1)
