"""Fixes: wide entrances, enterable Crystal Palace, enemy path finding,
sealed pockets, and the Forest boss timer pausing while you are away."""
from pathlib import Path
p=Path('main.c'); s=p.read_text()
def replace_once(old,new,label):
    global s
    if s.count(old)!=1: raise SystemExit('v080: %s anchor found %d times'%(label,s.count(old)))
    s=s.replace(old,new)
def between(start,end,new,label):
    global s
    if s.count(start)!=1: raise SystemExit('v080: %s anchor found %d times'%(label,s.count(start)))
    a=s.index(start); b=s.index(end,a)
    s=s[:a]+new+s[b:]

# ---- solid shapes: whole fronts, no narrow notches, and a solid Palace
old='if(dx>-36&&dx<36&&dy>-40&&dy<34&&!(dx>-10&&dx<10&&dy>=8))return 1;'
if s.count(old)!=2: raise SystemExit('v080: gate walls not found')
s=s.replace(old,'if(dx>-36&&dx<36&&dy>-40&&dy<14)return 1;')
replace_once('if(map_id==1||map_id==3){if(dx>-70&&dx<70&&dy>-70&&dy<28&&!(dx>-18&&dx<18&&dy>=-3))return 1;}',
             'if(map_id==1||map_id==3){if(dx>-70&&dx<70&&dy>-70&&dy<28)return 1;}','bunker walls')
replace_once('else if(dx>-42&&dx<42&&dy>-45&&dy<32&&!(dx>-8&&dx<8&&dy>=-3))return 1;',
             'else if(dx>-42&&dx<42&&dy>-45&&dy<32)return 1;','hut walls')
replace_once('static int blocked(float x,float y){',
'''static unsigned char nav_closed[128*128];static int nav_map=-1;
static int solid_at(float x,float y);
/* Sealed pockets count as solid, so nothing spawns where you cannot get to it. */
static int blocked(float x,float y){
 if(solid_at(x,y))return 1;
 return nav_map==map_id&&nav_closed[((int)y/32)*128+(int)x/32];
}
static int solid_at(float x,float y){''','blocked')
replace_once('if(map_id==0){int k;for(k=0;k<BOYOS;k++){',
 '''if(map_id==0&&x>2048-84&&x<2048+84&&y>2048-100&&y<2048+34)return 1; /* Crystal Palace */
 if(map_id==0){int k;for(k=0;k<BOYOS;k++){''','palace walls')

# ---- path finding shared by every enemy and boss (32px grid, rebuilt twice a second)
between('static short navdist[64*64];','static void crystal(float x,float y,unsigned int c){',
r'''#define NAV_W 128
static short navdist[NAV_W*NAV_W];
static unsigned short navqueue[NAV_W*NAV_W];
static unsigned char nav_open[NAV_W*NAV_W];
static const int nav_ox[4]={1,-1,0,0},nav_oy[4]={0,0,1,-1};
static void nav_flood(int sx,int sy){
 int i,head=0,tail=0,k;
 for(i=0;i<NAV_W*NAV_W;i++)navdist[i]=-1;
 i=sy*NAV_W+sx;navdist[i]=0;navqueue[tail++]=(unsigned short)i;
 while(head<tail){
  int at=navqueue[head++],x=at%NAV_W,y=at/NAV_W;
  for(k=0;k<4;k++){int nx=x+nav_ox[k],ny=y+nav_oy[k],n=ny*NAV_W+nx;
   if(nx<0||ny<0||nx>=NAV_W||ny>=NAV_W||navdist[n]>=0||!nav_open[n])continue;
   navdist[n]=navdist[at]+1;navqueue[tail++]=(unsigned short)n;}
 }
}
static void update_navigation(void){
 int cx=CLAMP((int)px/32,0,NAV_W-1),cy=CLAMP((int)py/32,0,NAV_W-1),k,i=cy*NAV_W+cx;
 if(!nav_open[i])for(k=0;k<4;k++){int n=i+nav_ox[k]+nav_oy[k]*NAV_W;if(n>=0&&n<NAV_W*NAV_W&&nav_open[n]){cx=n%NAV_W;cy=n/NAV_W;break;}}
 nav_flood(cx,cy);
}
/* Once per region: find open ground, close sealed pockets, rescue any pickups. */
static void nav_build(void){
 int i,x,y;
 nav_map=-1;
 for(y=0;y<NAV_W;y++)for(x=0;x<NAV_W;x++)nav_open[y*NAV_W+x]=!solid_at(x*32+16,y*32+16);
 nav_flood(2048/32,(map_id==0?2124:2048)/32);
 for(i=0;i<NAV_W*NAV_W;i++){nav_closed[i]=nav_open[i]&&navdist[i]<0;if(nav_closed[i])nav_open[i]=0;}
 nav_map=map_id;
 for(i=0;i<POIS;i++)if(!pois[i].used&&blocked(pois[i].x,pois[i].y)){
  int best=-1;float bd=1e30f;
  for(y=1;y<NAV_W-1;y++)for(x=1;x<NAV_W-1;x++)if(navdist[y*NAV_W+x]>=0){
   float dx=x*32+16-pois[i].x,dy=y*32+16-pois[i].y,d=dx*dx+dy*dy;
   if(d<bd){bd=d;best=y*NAV_W+x;}}
  if(best>=0){pois[i].x=(best%NAV_W)*32+16;pois[i].y=(best/NAV_W)*32+16;}
 }
 update_navigation();
}
static int nav_clear(float x,float y,float tx,float ty){
 float dx=tx-x,dy=ty-y;int n=(int)(sqrtf(dx*dx+dy*dy)/12.0f)+1,i;
 for(i=1;i<n;i++)if(blocked(x+dx*i/n,y+dy*i/n))return 0;
 return 1;
}
/* Head straight for Marc when nothing is in the way, otherwise follow the path around. */
static void nav_move(Enemy *e,float step){
 float tx=px,ty=py,dx=px-e->x,dy=py-e->y,d;
 if(dx*dx+dy*dy>260*260||!nav_clear(e->x,e->y,px,py)){
  int cx=CLAMP((int)e->x/32,0,NAV_W-1),cy=CLAMP((int)e->y/32,0,NAV_W-1),k,best=-1,bd=32767;
  if(navdist[cy*NAV_W+cx]>0)bd=navdist[cy*NAV_W+cx];
  for(k=0;k<4;k++){int nx=cx+nav_ox[k],ny=cy+nav_oy[k],n=ny*NAV_W+nx;
   if(nx<0||ny<0||nx>=NAV_W||ny>=NAV_W)continue;
   if(navdist[n]>=0&&navdist[n]<bd){bd=navdist[n];best=k;}}
  if(best>=0){tx=(cx+nav_ox[best])*32+16;ty=(cy+nav_oy[best])*32+16;}
 }
 dx=tx-e->x;dy=ty-e->y;d=sqrtf(dx*dx+dy*dy);if(d<0.01f)return;
 if(step>d)step=d;
 if(!blocked(e->x+dx/d*step,e->y))e->x+=dx/d*step;
 if(!blocked(e->x,e->y+dy/d*step))e->y+=dy/d*step;
}
static void boss_step(int i,float dt){
 Enemy *b=&enemies[i];
 nav_move(b,(fabsf(px-b->x)+fabsf(py-b->y)>320?130.0f:85.0f)*dt);
}
''','path finding')

# regular enemies use the same path finding
between('d=sqrtf(d2);if(d<0.1f)d=0.1f;vx=','if(d<(enemies[i].type>=4?29:',
 '''d=sqrtf(d2);vx=(enemies[i].type==1?53:enemies[i].type==2?26:enemies[i].type==3?21:enemies[i].type>=13?((enemies[i].type-13)%3==0?56:(enemies[i].type-13)%3==1?34:23):38)*dt;nav_move(&enemies[i],vx);(void)vy;''','enemy movement')
replace_once('if(frames%30==0){int boss_active=0;for(i=0;i<EN;i++)if(enemies[i].on&&enemies[i].type>=4&&enemies[i].type<=12){boss_active=1;break;}if(boss_active)update_navigation();}',
             'if(frames%15==0)update_navigation();','refresh')
replace_once('for(i=0;i<BOYOS;i++)if(buddy_special_cooldown[i]>0)',
             'if(nav_map!=map_id)nav_build();\nfor(i=0;i<BOYOS;i++)if(buddy_special_cooldown[i]>0)','build')

# ---- entrances: walk north into any part of the front
replace_once('if(gate_cooldown==0&&!boss_alive()){int destination=-1;',
 'if(gate_cooldown==0&&!boss_alive()&&(ay<0||(dash_frames>0&&dash_y<0))){int destination=-1;','gate heading')
replace_once('if(fabsf(px-gate_x[i])<13&&py>gate_y[i]+25&&py<gate_y[i]+38)',
             'if(fabsf(px-gate_x[i])<42&&py>gate_y[i]+14&&py<gate_y[i]+31)','forest gates')
replace_once('else if(fabsf(px-2160)<13&&py>2048+25&&py<2048+38)destination=0;',
             'else if(fabsf(px-2160)<42&&py>2048+14&&py<2048+31)destination=0;','return gate')
replace_once('map_id=destination;px=2048;py=2048;','map_id=destination;px=2048;py=destination==0?2124:2048;','arrival')
replace_once(''' fabsf(px-campx[map_id-1])<13&&py>campy[map_id-1]+25&&py<campy[map_id-1]+38){''',
''' (ay<0||(dash_frames>0&&dash_y<0))&&fabsf(px-campx[map_id-1])<((map_id==1||map_id==3)?72:46)&&
 py>campy[map_id-1]+((map_id==1||map_id==3)?28:32)&&py<campy[map_id-1]+((map_id==1||map_id==3)?47:51)){''','bunker door')
replace_once('if(map_id==0&&palace_open&&fabsf(px-2048)<52&&fabsf(py-2048)<48&&(pressed&PSP_CTRL_SQUARE)){',
 '''if(map_id==0&&palace_open&&fabsf(px-2048)<86&&py>2048+34&&py<2048+53&&
 (ay<0||(dash_frames>0&&dash_y<0)||(pressed&PSP_CTRL_SQUARE))){''','palace door')
replace_once('map_id==0&&fabsf(px-2048)<80&&fabsf(py-2048)<80){',
             'map_id==0&&fabsf(px-2048)<110&&py<2048+120&&py>2048){','palace prompt')
replace_once('palace_open?"SQUARE ENTER CRYSTAL PALACE":','palace_open?"WALK IN TO ENTER THE PALACE":','prompt text')

# ---- the Forest boss countdown only runs in the Forest
replace_once('if(frames%30==0)seconds++;','if(frames%30==0){seconds++;if(map_id!=0)next_boss_time++;}','boss timer')
replace_once('px=py=2048;camx','px=2048;py=2124;camx','start position')
replace_once('gate_x[BOYOS]={2160,','gate_x[BOYOS]={2190,','move Jory gate clear of the Palace')
p.write_text(s)
print('v080: gameplay fixes applied')
