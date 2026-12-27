#!/usr/bin/env python3
"""Nightfall Survival v0.7.5 visual patch DRAFT.
Run after apply_v074.py. Requires nf_v075_gates.h and existing v074 headers.
Fail closed: never writes main.c if an expected anchor is missing.
"""
from pathlib import Path
import sys
p = Path(__file__).resolve().parent / 'main.c'
try:
    if not (p.parent / 'nf_v075_gates.h').is_file():
        raise ValueError('Missing nf_v075_gates.h')
    s = p.read_text()
    if '/* NIGHTFALL_V075 */' in s:
        print('[v075] already applied'); sys.exit(0)
    if '/* NIGHTFALL_V074_ENV */' not in s:
        raise ValueError('Apply v074 first')

    def replace_once(old, new, label):
        global s
        n = s.count(old)
        if n != 1:
            raise ValueError(f'{label}: expected 1 anchor, found {n}; no file written')
        s = s.replace(old, new, 1)

    # Reuse existing artwork for Palace and bunker. Six gates get their own atlas.
    replace_once('#include "nf_v074_decor.h"',
                 '#include "nf_v074_decor.h"\n#include "nf_v075_gates.h"\n/* NIGHTFALL_V075 */',
                 'include')

    # Remove the old rectangular gate silhouette introduced in v069.
    # Match the precise drawing block, leaving triggers, labels and collision untouched.
    start = s.find('/* NIGHTFALL_V069 */')
    if start < 0:
        raise ValueError('v069 gateway artwork marker not found')
    a = s.find('{int z=map_id?map_id:g+1;', start)
    if a < 0 or a - start > 100:
        raise ValueError('v069 gateway block not found')
    depth = 0
    b = None
    for k in range(a, len(s)):
        if s[k] == '{': depth += 1
        elif s[k] == '}':
            depth -= 1
            if depth == 0:
                b = k+1; break
    if b is None or b-a > 2500:
        raise ValueError('v069 gateway block invalid')
    s = s[:start] + '/* NIGHTFALL_V069: visual geometry replaced in v075 */\n  ' + s[b:]

    # Replace v074's stone gate overlays with destination-specific art.
    replace_once('nf_v074_structure(map_id?map_id+1:g+2,x,y,70,73);',
                 '''{int region=map_id?map_id-1:g;
   art_sprite(nf_v075_gates,512,512,(region%2)*256,(region/2)*256,
              256,256,x-37,y-51,74,77);
  }''', 'gateway sprites')

    # Replace the original rock rectangles in terrain_art() with natural sprites.
    # Keep ground tile rendering in the else branch and rockcell collision unchanged.
    fn = s.find('static void terrain_art(void){')
    if fn < 0: raise ValueError('terrain_art() not found')
    boundary = s.find('static void ', fn+10)
    if boundary < 0: raise ValueError('terrain_art boundary not found')
    section = s[fn:boundary]
    begin = section.find('if(rockcell(cx,cy)){')
    if begin < 0: raise ValueError('rockcell rendering branch missing')
    branch = section.find('}else{', begin)
    if branch < 0: raise ValueError('rockcell else branch missing')
    # A 64px rock cell is rendered once rather than four times at 32px.
    replacement = '''if(rockcell(cx,cy)){
   if((tx&1)==0 && (ty&1)==0){
    /* Cover the underlying legacy 16px rock blocks with a ground tile. */
    int ox=cx*64-(int)camx,oy=cy*64-(int)camy;
    int xx,yy;
    for(yy=0;yy<2;yy++)for(xx=0;xx<2;xx++)
      art_sprite(nightfall_ground,128,128,0,0,32,32,
                 ox+xx*32,oy+yy*32,32,32);
    art_sprite(nf_v074_decor,256,128,map_id==1?128:0,0,128,128,
               ox-4,oy-14,72,78);
   }
  }else{'''
    section = section[:begin] + replacement + section[branch+len('}else{'):]
    s = s[:fn] + section + s[boundary:]

    # Remove v074 sparse overlays, since every blocked cell is now represented.
    replace_once('terrain_art();palace_gate();nf_v074_environment();',
                 'terrain_art();palace_gate();', 'remove sparse decor')
    # Keep the Palace itself: it was previously drawn by nf_v074_environment.
    replace_once('terrain_art();palace_gate();',
                 '''terrain_art();palace_gate();
{float cx=2048-camx,cy=2048-camy;
 if(map_id==0 && cx>-140 && cx<SW+140 && cy>-140 && cy<SH+140)
  nf_v074_structure(0,cx,cy,148,128);
}''', 'preserve Palace')

    p.write_text(s)
    print('[v075] DRAFT APPLIED: distinct region sprites, old gateway geometry removed, obstacle sprites replace blocks')
except (OSError, ValueError) as e:
    print('[v075] ERROR:', e, file=sys.stderr)
    sys.exit(1)
