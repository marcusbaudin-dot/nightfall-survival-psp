"""v0.94: four level-up choices, Boyo Pile-On, partner passives, buff specials,
level scaling, ground-drop strikes, one-time tutorials, playtest fixes and
The Keeper of the Seaweed. Edits only the build copy."""
import zlib, base64
from pathlib import Path
CODE = {
'early':"""
eNpdkVuP2yAQhd/zK6iqVmDjBLqu2izxVqr2fVft4yqyqMFbtA4gIEnT1P+940vSix8MM8YfZ85ZZaiABx3Ycl3eok4fdIdiIztj
nyn67E4OeRmjOehI0XNwe6uQCs5D9Wg6XTxYitI+uWBkFydUtlq8Vro1VqP7Lw+PX1G5SCevoYViCvsmndvOyYR+0JMwNiFn6Yux
SvT3wF2XYhGTTKZBUzneti6fRtT2+nH4MX43ulN1qhh10xKP0teNgp0HcWNr3OxkeKkK/p5R0FqN7zpqbSt2BU6aumF0jadCkXPQ
aR8sUhnmS9bmbMk+thkeXSo4IaL/Ww8chfO118E4hQ/OAGDo++oDK45aemefbrYZZ2LGyiaBsfU3cLmq+Cef3azKW/8HOiBgSnes
QTAeUBaILX6F8WWCuztL3oKS86Xxq+KbjRXDnDbnov8X1mkJFw6W4ksI03qapBrRuoAN+GI2o+PC5DkZrpxjMNulAxHXqsJTTOQM
cVJOOcsHoQQHqzB5847087D/K2lASliXs007vYs64QlLIUjzU7t2rsHna9Rj0JeY55DHTEW/+A3+cvIl""",
'act':"""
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""",

}
C = {k: zlib.decompress(base64.b64decode(''.join(v.split()))).decode() for k, v in CODE.items()}
s = Path('main.c').read_text()
def rep(old, new, count=1):
    global s
    if s.count(old) != count: raise SystemExit('v094: anchor %r found %d times' % (old[:60], s.count(old)))
    s = s.replace(old, new)
def span(start, end, new):
    global s
    if s.count(start) != 1: raise SystemExit('v094: span ' + start)
    a = s.index(start); b = s.index(end, a + len(start)); s = s[:a] + new + s[b:]

# names and typos
rep('"THE CRYSTAL OVERLORD AWAKENS"', '"THE KEEPER OF THE SEAWEED AWAKENS"')
rep('"THE OVERLORD SHATTERS"', '"THE KEEPER SHATTERS"')
rep('"THE CRYSTAL OVERLORD"', '"THE KEEPER OF THE SEAWEED"')
rep('"THE CRYSTAL OVERLORD IS DEFEATED"', '"THE KEEPER OF THE SEAWEED IS DEFEATED"')
rep('"The Crystal Overlord sealed the palace, and it takes"', '"The Keeper of the Seaweed sealed the palace. It takes"')
rep('"the only thing that cracks the Overlord\'s"', '"the only thing that cracks the Keeper\'s"')
rep('approeciated', 'appreciated', 2)

rep('static int special_damage(int who){', C['early'] + 'static int special_damage(int who){')

# specials grow with level; Jory and Chuck are now timed buffs
span('static int special_damage(int who){', 'static int special_secs(int who){',
 'static int special_damage(int who){return (int)lscale(who==1?16+weapon[3]*4+relic_turret:who==2?0:who==3?20+relic_aura:who==4?14+damage:who==5?26+damage:0);}\n')
span('static const char *special_short[BOYOS]=', 'static int harvest_damage(void){',
 'static const char *special_short[BOYOS]={"NO DAMAGE FOR 6 SECONDS","TURRET BLASTS 4 FOES","DOUBLE FIRE FOR 8 SECONDS","GHOST NOVA AROUND CAM","SHOOTS 5 FOES","GOLF SHOCKWAVE"};\n')
rep('static int harvest_damage(void){return 14+damage*2+relic_damage;}', 'static int harvest_damage(void){return (int)lscale(14+damage*2+relic_damage);}')
rep('"CHAIN LIGHTNING"', '"OVERCHARGE"')
span(' case 0: /* Fortress shield:', ' case 1: /* Overcharged turret:', ' case 0: shield_t=180;break;\n')
rep('hit(i,16+weapon[3]*4+relic_turret);', 'hit(i,lscale(16+weapon[3]*4+relic_turret));')
span(' case 2: /* Chain lightning:', ' case 3: /* Haunted nova. */', ' case 2: od_t=240;spfx_t=0;break;\n')
rep('hit(i,20+relic_aura);', 'hit(i,lscale(20+relic_aura));')
rep('hit(i,14+damage);n++;', 'hit(i,lscale(14+damage));n++;')
rep('hit(i,26+damage);', 'hit(i,lscale(26+damage));')
rep('hit(t,dmg+relic_damage);', 'hit(t,lscale(dmg+relic_damage));')
rep('if(age<4)glass(0,26,SW,SH-26,0x50ffffff);', '')
rep('if(spfx_t>8){panel(112,58,256,26,C_GOLD);ctext(240,64,buddy_special_names[spfx_kind],2,C_GOLD);}', '')
# one tutorial window per move instead of a pop-up every time
rep('if(active_boyo>=0&&was==0&&buddy_special_cooldown[active_boyo]>0)special_tip(active_boyo);', 'if(active_boyo>=0&&was==0&&buddy_special_cooldown[active_boyo]>0)show_tut(active_boyo);')
rep('tip_show(0,2,"HARVEST SPIN",b);', '(void)b;show_tut(6);')

# strikes are found on the ground and grow with level
rep('hit(i,enemies[i].type>=4?12:18);', 'hit(i,lscale(enemies[i].type>=4?12:18));', 2)
rep('enemies[i].on=0;flash92[i]=0;kills++;}}', 'if(enemies[i].type>=4&&enemies[i].type<=12)leave_drop(enemies[i].x,enemies[i].y+22);else if(rnd()%90==0)leave_drop(enemies[i].x,enemies[i].y);enemies[i].on=0;flash92[i]=0;kills++;}}')
rep('static void hit(int i,float dmg){if(!enemies[i].on)return;', 'static void hit(int i,float dmg){if(!enemies[i].on)return;if(active_boyo==4)dmg*=1.1f;')

# bosses keep up at high levels; the Warden starts much sturdier
rep('type==4?90:type==5?170', 'type==4?200:type==5?170')
rep('h*=1.0f+0.18f*(level-1);', 'h*=1.0f+0.18f*(level-1)+0.006f*(level-1)*(level-1);')

# four choices; the two strikes are no longer on the menu
rep('#define OPTIONS 3', '#define OPTIONS 4')
rep(' if(rnd()%8==0)pool[n++]=10+rnd()%2;       /* rare one-use screen clearers */\n', '')
rep('static const int spare[3]={28,10,11};', 'static const int spare[4]={28,29,30,31};')
rep('if(got<0)for(k=0;k<3;k++)', 'if(got<0)for(k=0;k<4;k++)')
rep('if(id==28)return "HOT DOG BREAK";', 'if(id==28)return "HOT DOG BREAK";\n if(id==29)return "SHARPER STILL";if(id==30)return "THICKER PLAID";if(id==31)return "LOOT SENSE";')
rep('if(id==28)return "FULL HEALTH";', 'if(id==28)return "FULL HEALTH";\n if(id==29)return "ALL DAMAGE +1";if(id==30)return "MAX HEALTH +20";if(id==31)return "WIDER PICKUP RANGE";')
rep('else if(id==23)art_sprite', 'else if(id>=29)icon(id==29?0:id==30?1:4,64,x,y,size);\n else if(id==23)art_sprite')
rep('case 28:hp=maxhp;break;}', 'case 28:hp=maxhp;break;case 29:damage++;break;case 30:maxhp+=20;hp+=20;break;case 31:magnet+=18;break;}')
span('static void upgrade_menu(void){', '\nstatic ', '''static void upgrade_menu(void){
 int i;char b[32];
 glass(0,0,SW,SH,0x90000000);panel(46,22,388,248,C_CYAN);
 ctext(240,30,"LEVEL UP!",2,C_GOLD);snprintf(b,sizeof(b),"LV %d",level);stext(378,34,b,1,C_CYAN);
 for(i=0;i<OPTIONS;i++){int yy=50+i*51,id=opts[i],on=choice==i;
  rect(60,yy,360,48,on?C_GOLD:(id>=16&&id<28)?0xff30a0e0:0xff140c10);rect(62,yy+2,356,44,on?0xff6a4258:0xff2a1a22);
  rect(68,yy+6,36,36,0xff140c10);up_icon(id,70,yy+8,32);
  stext(114,yy+8,name93(id),2,on?0xffffffff:(id>=16&&id<28)?C_GOLD:C_DIM);stext(114,yy+29,stat93(id),1,C_CYAN);
  if(id<16&&max93(id))pips(414-max93(id)*6,yy+38,lv93(id),max93(id),C_GOLD);
  else if(id>=16&&id<28)stext(362,yy+37,"EVOLVE",1,C_GOLD);
 }
 ctext(240,256,"UP DOWN CHOOSE   X CONFIRM",1,C_DIM);
}''')

# passives, switch cooldown, buffs
rep('if(recruited[n]){active_boyo=n;buddy_x', 'if(recruited[n]){if(n!=active_boyo)swap_cd=300;active_boyo=n;buddy_x')
rep('if(pressed&PSP_CTRL_LTRIGGER){', 'if((pressed&PSP_CTRL_LTRIGGER)&&swap_cd==0){')
rep('if(who==1)damage++;', 'if(who==1){damage++;if(weapon[3]<1)weapon[3]=1;}')
rep('if(evo93[1]&&shield_cd==0){', 'if(shield_t>0)return 0;\n if(active_boyo==0)dmg=(dmg*85+50)/100;\n if(evo93[1]&&shield_cd==0){')
rep('fire+=dt;if(evo93[6]&&frames%180<60)fire+=dt;', 'fire+=dt;if(evo93[6]&&frames%180<60)fire+=dt;if(od_t>0)fire+=dt;if(active_boyo==2)fire+=dt*0.25f;')
rep('frames%(70-weapon[3]*10)==0', 'frames%turret_period()==0')
rep('float vx=dash_frames>0?dash_x*360:ax*(92+speed*14);', 'float vx=dash_frames>0?dash_x*360:ax*(92+speed*14)*(active_boyo==5?1.12f:1.0f);')
rep('float vy=dash_frames>0?dash_y*360:ay*(92+speed*14);', 'float vy=dash_frames>0?dash_y*360:ay*(92+speed*14)*(active_boyo==5?1.12f:1.0f);')

# update loop
rep('static void update(SceCtrlData *p){', C['act'] + 'static void update(SceCtrlData *p){')
rep('if(upgrade){if(pressed&PSP_CTRL_UP)', 'if(scene==1&&!upgrade&&hold94(pressed))return;\nif(scene==1&&!upgrade&&(pressed&PSP_CTRL_UP))pile_start();\nif(upgrade){if(pressed&PSP_CTRL_UP)')
rep('orbs_update();update93();', 'orbs_update();update93();drops_update();')
rep('memset(trail93,0,sizeof(trail93));memset(chick,0,sizeof(chick));memset(coco,0,sizeof(coco));memset(bm_t,0,sizeof(bm_t));',
    'memset(trail93,0,sizeof(trail93));memset(chick,0,sizeof(chick));memset(coco,0,sizeof(coco));memset(bm_t,0,sizeof(bm_t));clear94();pile_mark=-150;')
rep('gate_cooldown=portal_cooldown=bunker_cooldown=90;', 'clear94();gate_cooldown=portal_cooldown=bunker_cooldown=90;')

# drawing: pickup banner moves to the top, arrow goes over everything
rep('draw93_ground();', 'draw93_ground();drops_draw();')
rep('if(pick_t>0){int y=196;panel(108,y,264,38,C_GOLD);', 'if(pick_t>0){int y=boss_alive()?78:43;panel(172,y,296,38,C_GOLD);')
rep('up_icon(pick_col,116,y+3,32);else if(pick_art)quest_item(pick_col,132,y+32,32);else icon(pick_col,64,116,y+3,32);\n  stext(156,y+8,pick_title,1,C_GOLD);stext(156,y+21,pick_desc,1,0xffffffff);}',
    'up_icon(pick_col,180,y+3,32);else if(pick_art)quest_item(pick_col,196,y+32,32);else icon(pick_col,64,180,y+3,32);\n  stext(220,y+8,pick_title,1,C_GOLD);stext(220,y+21,pick_desc,1,0xffffffff);}')
rep('  if(z!=0&&quest_target(&x,&y))guide_arrow(x,y,"GO",C_GOLD);\n', '  (void)x;(void)y;\n')
span('static void guide_arrow(float wx,float wy,const char *label,unsigned int c){', 'static void quest_hud(void){',
 '''static void guide_arrow(float wx,float wy,const char *label,unsigned int c){
 float dx=wx-px,dy=wy-py,d=sqrtf(dx*dx+dy*dy),ux,uy,x,y,r;
 if(d<130)return;ux=dx/d;uy=dy/d;r=74+sinf(frames*0.2f)*4;x=px-camx+ux*r;y=py-camy+uy*r;
#define AX(f,s) (x+ux*(f)-uy*(s)),(y+uy*(f)+ux*(s))
 tri(AX(27,0),AX(-12,17),AX(-1,0),0xff140c10);tri(AX(27,0),AX(-1,0),AX(-12,-17),0xff140c10);
 tri(AX(22,0),AX(-8,12),AX(1,0),c);tri(AX(22,0),AX(1,0),AX(-8,-12),c);
 tri(AX(23,0),AX(8,6),AX(8,-6),0xff2828ffu);
#undef AX
 ctext((int)(x-ux*22),(int)(y-uy*22)-3,label,1,c);
}
static void quest_arrow(void){float x,y;if(challenge>0&&quest_target(&x,&y))guide_arrow(x,y,"GO",C_GOLD);}
''')
rep('static void jab_hud(void){', 'static void jab_hud(void){') 
rep('if(scene==1){hud93();quest_hud();pickup_hud();jab_hud();tip_hud();}',
    'if(scene==1){hud93();quest_hud();pickup_hud();jab_hud();tip_hud();hud94();quest_arrow();}')
# chat names sat under the gold trim line
rep('stext(120,196,name,1,C_GOLD);', 'stext(120,200,name,1,C_GOLD);')
rep('stext(120,196,"MARC",1,C_CYAN);', 'stext(120,200,"MARC",1,C_CYAN);')
rep('au_overlay();god_overlay();sceGuFinish();', 'if(scene==1&&!upgrade){pile_draw();tut_draw();}au_overlay();god_overlay();sceGuFinish();')
Path('main.c').write_text(s)
