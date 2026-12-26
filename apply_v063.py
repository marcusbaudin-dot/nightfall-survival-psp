#!/usr/bin/env python3
"""Nightfall Survival v0.6.3: narrowly patch the user's working v0.6.2 main.c.
Standard library only. Idempotent; fails on unfamiliar source layouts.
"""
from pathlib import Path
import re
import sys
p=Path(__file__).with_name('main.c')
s=p.read_text()
TAG='/* NIGHTFALL_V063_COMPANION_UPDATE */'
if TAG in s:
    print('[v063] Already applied; no changes')
    sys.exit(0)

def change(old,new,label):
    global s
    n=s.count(old)
    if n!=1: raise ValueError(f'{label}: expected exactly one source match, found {n}; main.c unchanged')
    s=s.replace(old,new,1)

try:
    change('static int portal_cooldown=0,bunker_cooldown=0;', '''static int portal_cooldown=0,bunker_cooldown=0;
/* NIGHTFALL_V063_COMPANION_UPDATE */
static int buddy_special_cooldown[BOYOS];
static int buddy_special_flash=0;
static const char *buddy_special_names[BOYOS]={"FORTRESS SHIELD","OVERCHARGED TURRET","CHAIN LIGHTNING","HAUNTED NOVA","HUNTERS VOLLEY","FORE!"};''','state')
    change('static void options(void){int i,j,t,ok;', '''static void options(void){int i,j,t,ok;''','options signature')
    change(' opts[i]=t;\n }\n choice=0;upgrade=1;', ''' opts[i]=t;
 }
 /* Once the turret is owned, guarantee a chance to level it at every third player level. */
 if(weapon[3]>0&&weapon[3]<5&&level%3==0){
  int found=0;for(i=0;i<OPTIONS;i++)if(opts[i]==9)found=1;
  if(!found)opts[OPTIONS-1]=9;
 }
 choice=0;upgrade=1;''','turret options')
    change('static void reset(void){active_boyo=-1;', '''static void reset(void){memset(buddy_special_cooldown,0,sizeof(buddy_special_cooldown));buddy_special_flash=0;active_boyo=-1;''','reset')
    change('if(portal_cooldown>0)portal_cooldown--;', '''for(i=0;i<BOYOS;i++)if(buddy_special_cooldown[i]>0)buddy_special_cooldown[i]--;
if(buddy_special_flash>0)buddy_special_flash--;
if(portal_cooldown>0)portal_cooldown--;''','cooldowns')
    start=s.index('if(active_boyo>=0&&recruited[active_boyo]){\n float targetx=')
    end=s.index('\nif(aura&&frames%30==0)',start)
    old=s[start:end]
    new='''if(active_boyo>=0&&recruited[active_boyo]){
 float targetx=px-27,targety=py+23,dx,dy,d,mdx=buddy_x-px,mdy=buddy_y-py;
 int t=-1;
 /* Always leash to Marc, not to the current enemy target. */
 if(mdx*mdx+mdy*mdy>200*200){buddy_x=px-27;buddy_y=py+23;}
 else if(mdx*mdx+mdy*mdy<115*115){
  t=nearest(buddy_x,buddy_y,145);
  if(t>=0){float ex=enemies[t].x-px,ey=enemies[t].y-py;
   if(ex*ex+ey*ey<160*160){targetx=enemies[t].x-18;targety=enemies[t].y+12;}
  }
 }
 dx=targetx-buddy_x;dy=targety-buddy_y;d=sqrtf(dx*dx+dy*dy);
 if(d>3){float step=CLAMP(d,0,5.4f);
  if(!blocked(buddy_x+dx/d*step,buddy_y))buddy_x+=dx/d*step;
  if(!blocked(buddy_x,buddy_y+dy/d*step))buddy_y+=dy/d*step;}
 if(frames%(active_boyo==1?22:active_boyo==2?28:active_boyo==5?24:34)==0){
  t=nearest(buddy_x,buddy_y,active_boyo==4?205:active_boyo==2?190:135);
  if(t>=0){float ex=enemies[t].x-px,ey=enemies[t].y-py;
   if(ex*ex+ey*ey<210*210){
    float dmg=active_boyo==0?8:active_boyo==1?6:active_boyo==2?7:active_boyo==3?5:active_boyo==4?7:9;
    effect(buddy_x,buddy_y,enemies[t].x,enemies[t].y,active_boyo==2?0:1);
    hit(t,dmg+relic_damage);
    if(active_boyo==3){int j;for(j=0;j<EN;j++)if(j!=t&&enemies[j].on){float a=enemies[j].x-buddy_x,b=enemies[j].y-buddy_y;
     if(a*a+b*b<65*65)hit(j,2);}}
   }
  }
 }
}'''
    s=s[:start]+new+s[end:]
    anchor='static void initworld(void){int i,j,k;'
    special='''/* Square activates a recruited Boyo special when no nearby interactable is selected. */
static void boyo_special(void){int i,t,n=0;float radius;
 if(active_boyo<0||!recruited[active_boyo]||buddy_special_cooldown[active_boyo]>0)return;
 buddy_special_cooldown[active_boyo]=30*(active_boyo==1?18:active_boyo==5?16:20);
 buddy_special_flash=22;
 switch(active_boyo){
 case 0: /* Fortress shield: heal Marc and knock down nearby enemies. */
  hp=CLAMP(hp+18,0,maxhp);
  for(i=0;i<EN;i++)if(enemies[i].on){float dx=enemies[i].x-px,dy=enemies[i].y-py;
   if(dx*dx+dy*dy<95*95)hit(i,14+relic_damage);}
  break;
 case 1: /* Overcharged turret: burst against up to four nearby targets. */
  for(i=0;i<EN&&n<4;i++)if(enemies[i].on){float dx=enemies[i].x-px,dy=enemies[i].y-py;
   if(dx*dx+dy*dy<230*230){effect(px+18,py+14,enemies[i].x,enemies[i].y,1);hit(i,16+weapon[3]*4+relic_turret);n++;}}
  break;
 case 2: /* Chain lightning: up to five nearby enemies. */
  for(i=0;i<EN&&n<5;i++)if(enemies[i].on){float dx=enemies[i].x-buddy_x,dy=enemies[i].y-buddy_y;
   if(dx*dx+dy*dy<220*220){effect(buddy_x,buddy_y,enemies[i].x,enemies[i].y,0);hit(i,18+relic_lightning);n++;}}
  break;
 case 3: /* Haunted nova. */
  radius=125;
  for(i=0;i<EN;i++)if(enemies[i].on){float dx=enemies[i].x-buddy_x,dy=enemies[i].y-buddy_y;
   if(dx*dx+dy*dy<radius*radius)hit(i,20+relic_aura);}
  break;
 case 4: /* Hunter's volley: damage nearest five within range. */
  for(i=0;i<EN&&n<5;i++)if(enemies[i].on){float dx=enemies[i].x-px,dy=enemies[i].y-py;
   if(dx*dx+dy*dy<245*245){effect(buddy_x,buddy_y,enemies[i].x,enemies[i].y,1);hit(i,14+damage);n++;}}
  break;
 case 5: /* FORE!: golf-club shockwave around Marc. */
  for(i=0;i<EN;i++)if(enemies[i].on){float dx=enemies[i].x-px,dy=enemies[i].y-py;
   if(dx*dx+dy*dy<165*165)hit(i,26+damage);}
  break;
 }
}
'''
    change(anchor,special+anchor,'special function')
    change('nearcamp=nearpoi=-1;for(i=0;i<BOYOS;i++)', 'nearcamp=nearpoi=-1;for(i=0;i<BOYOS;i++)','camp anchor')
    change('if(nearcamp<0&&near_chest<0)for(i=0;i<POIS;i++)', 'if(nearcamp<0&&near_chest<0)for(i=0;i<POIS;i++)','poi anchor')
    change('{int cx=CLAMP((int)px/64,0,63),cy=CLAMP((int)py/64,0,63),ox,oy;', '''if((pressed&PSP_CTRL_SQUARE)&&near_chest<0&&nearcamp<0&&nearpoi<0)boyo_special();
{int cx=CLAMP((int)px/64,0,63),cy=CLAMP((int)py/64,0,63),ox,oy;''','special input')
    change('if(frames%15==0)update_navigation();','if(frames%30==0)update_navigation();','navigation frequency')
    change('if(t==0){ /* Crystal crawler */', 'if(x<-45||x>SW+45||y<20||y>SH+45)continue;\nif(t==0){ /* Crystal crawler */','enemy culling')
    change('text(8,237,"L R SWITCH BOYO",1,0xffd4c8ff);', '''if(buddy_special_cooldown[active_boyo]==0)text(8,237,"SQUARE SPECIAL READY",1,0xffd4c8ff);
 else {snprintf(buddybuf,sizeof(buddybuf),"SPECIAL %dS",(buddy_special_cooldown[active_boyo]+29)/30);text(8,237,buddybuf,1,0xffd4c8ff);}''','HUD')
    change('text(8,226,buddy_abilities[active_boyo],1,0xffa8f3ff);','text(8,226,buddy_special_names[active_boyo],1,0xffa8f3ff);','special HUD name')
except (ValueError,Exception) as e:
    print('[v063] ERROR:',e,file=sys.stderr)
    sys.exit(1)
p.write_text(s)
print('[v063] APPLIED: companion leash, turret choices, six specials, cooldown HUD, boss navigation and enemy draw optimizations')
