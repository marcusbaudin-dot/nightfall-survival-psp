"""v0.8.3: new title, leave a zone at its own entrance, doorways taken from the
building art (no added walls), no maxed-out weapon rewards, list of Boyos left."""
from pathlib import Path
p=Path('main.c'); s=p.read_text()
def rep(old,new,label,count=1):
    global s
    if s.count(old)!=count: raise SystemExit('v083: %s anchor found %d times'%(label,s.count(old)))
    s=s.replace(old,new)

# ---------- title ----------
rep(' text(28,20,"NIGHTFALL SURVIVAL",4,0xff8c2850);ctext(240,16,"NIGHTFALL SURVIVAL",4,0xffffe6f0);\n ctext(240,52,"CRYSTAL PALACE FARMS",2,C_CYAN);',
    ' ctext(240,8,"RETURN TO THE",3,0xffffe6f0);ctext(240,33,"CRYSTAL PALACE",4,0xffffe6f0);\n ctext(240,66,"UNITE THE BOYOS",2,C_CYAN);','title')
rep('"NIGHTFALL SURVIVAL COMPLETE"','"RETURN TO THE CRYSTAL PALACE"','victory')
make=Path('Makefile')
if make.exists():
    lines=make.read_text().split('\n')
    make.write_text('\n'.join('PSP_EBOOT_TITLE = Return to the Crystal Palace' if l.startswith('PSP_EBOOT_TITLE') else l for l in lines))

# ---------- leaving a zone puts Marc back at that zone's gate ----------
rep('map_id=destination;px=2048;py=destination==0?2124:2048;',
    '{int from=map_id-1;map_id=destination;px=destination?2048:gate_x[from];py=destination?2048:gate_y[from]+34;}','return point')

# ---------- walk up the steps into the doorway that is already in the picture ----------
rep('  porch(160,map_id,88,22,x-44,y+14);\n','','gate porch')
rep('porch(264,0,180,24,cx-90,cy+34);','','palace porch')
rep('porch(0,map_id,144,32,bx-72,by+28);','','bunker porches',3)
rep('static void porch(int u,int theme,int w,int h,float x,float y){art_sprite(nf90_porch,512,512,u,theme*64,w,h,x,y,w,h);}\n','','porch helper')
rep('\n  if(fabsf(dx)>=18&&fabsf(dx)<44&&dy>=14&&dy<36)return 1;','','gate wings',2)
rep('\n  if(fabsf(dx)>=24&&fabsf(dx)<72&&dy>=28&&dy<60)return 1;','','bunker wings')
rep('\n  {float ax=fabsf(x-2048),ay=y-2048;if(ax>=26&&ax<90&&ay>=34&&ay<58)return 1;}','','palace wings')
rep('if(dx>-36&&dx<36&&dy>-40&&dy<14)return 1;',
    'if(fabsf(dx)<36&&dy>-60&&dy<-11&&(fabsf(dx)>=16||dy<-28))return 1;','gate shape',2)
rep('if(dx>-70&&dx<70&&dy>-70&&dy<28)return 1;',
    'if(fabsf(dx)<70&&dy>-70&&dy<8&&(fabsf(dx)>=17||dy<-16))return 1;','bunker shape')
rep('y<2048+34)return 1; /* Crystal Palace */',
    'y<2048+6&&(fabsf(x-2048)>=18||y<2048-24))return 1; /* Crystal Palace */','palace shape')
rep('fabsf(px-gate_x[i])<18&&py>gate_y[i]+14&&py<gate_y[i]+27','fabsf(px-gate_x[i])<16&&py>gate_y[i]-24&&py<gate_y[i]-14','gate trigger')
rep('fabsf(px-2160)<18&&py>2048+14&&py<2048+27','fabsf(px-2160)<16&&py>2048-24&&py<2048-14','return trigger')
rep('fabsf(px-2048)<26&&py>2048+34&&py<2048+49','fabsf(px-2048)<18&&py>2048-20&&py<2048-10','palace trigger')
rep('fabsf(px-campx[map_id-1])<24&&\n py>campy[map_id-1]+28&&py<campy[map_id-1]+41',
    'fabsf(px-campx[map_id-1])<17&&\n py>campy[map_id-1]-12&&py<campy[map_id-1]-4','bunker trigger')
rep('py=campy[indoor_boyo]+82;','py=campy[indoor_boyo]+40;','bunker exit')
rep('if(dx*dx+dy*dy<38*38){nearcamp=i;','if(0){nearcamp=i;','no shortcut into bunkers')
rep('py<2048+120&&py>2048){','py<2048+120&&py>2048-24){','palace hint')

# enemies never path into a doorway, so they cannot wedge themselves in one
rep('static void nav_build(void){','''static int in_doorway(float x,float y){int k;float dx,dy;
 if(map_id==0){for(k=0;k<BOYOS;k++){dx=x-gate_x[k];dy=y-gate_y[k];if(fabsf(dx)<16&&dy>=-28&&dy<-11)return 1;}
  return fabsf(x-2048)<18&&y>=2024&&y<2054;}
 if(fabsf(x-2160)<16&&y>=2020&&y<2037)return 1;
 dx=x-campx[map_id-1];dy=y-campy[map_id-1];return fabsf(dx)<17&&dy>=-16&&dy<8;
}
static void nav_build(void){''','doorway helper')
rep('nav_open[y*NAV_W+x]=!solid_at(x*32+16,y*32+16);','nav_open[y*NAV_W+x]=!solid_at(x*32+16,y*32+16)&&!in_doorway(x*32+16,y*32+16);','doorway nav')

rep('stext((int)x-16,(int)y-38,','stext((int)x-16,(int)y-60,','gate name above the arch')

# ---------- no rewards for a weapon that is already maxed ----------
rep(' return (int)(hash((int)(x%65521u),(int)(y%65521u)+c->boss)%REWARDS);',
''' unsigned int h=hash((int)(x%65521u),(int)(y%65521u)+c->boss);
 int r=(int)(h%REWARDS);
 if((r==3&&weapon[2]>=5)||(r==4&&weapon[3]>=5)){static const int other[5]={0,1,2,5,6};r=other[(h/REWARDS)%5];}
 return r;''','rewards')

# ---------- gear menu names the Boyos still to find ----------
a=s.index(' snprintf(b,sizeof(b),"BOYOS %d/6",recruited_count());ctext(240,196,b,1,C_CYAN);')
b=s.index(' ctext(240,251,"TRIANGLE OR CIRCLE CLOSE",1,C_DIM);',a)
s=s[:a]+''' {int left=BOYOS-recruited_count(),n=0;char line[48];
  if(!left){ctext(240,206,"ALL BOYOS RECRUITED",2,C_GOLD);ctext(240,230,"ENTER THE CRYSTAL PALACE",1,C_CYAN);}
  else{snprintf(b,sizeof(b),"STILL TO RECRUIT: %d",left);ctext(240,194,b,1,C_GOLD);
   for(i=0;i<BOYOS;i++)if(!recruited[i]){int x=44+(n%2)*204,y=208+(n/2)*13;
    snprintf(line,sizeof(line),"%s - %s",names[i],zone_names[i]+4);stext(x,y,line,1,0xffffffff);n++;}}
 }
'''+s[b:]
p.write_text(s)
print('v083: applied')
