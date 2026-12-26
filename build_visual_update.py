#!/usr/bin/env python3
"""Idempotently install/verify the original Marc and terrain texture update.
Standard library only. Run from the repository root before `make`.
"""
from pathlib import Path
import re
import sys

SOURCE = Path('main.c')
ART = Path('nightfall_art.h')


def require(condition, message):
    if not condition:
        raise ValueError(message)


def count_def(src, name):
    return len(re.findall(r'\b(?:static\s+)?void\s+' + re.escape(name) + r'\s*\([^;{}]*\)\s*\{', src))


def check_art():
    require(ART.is_file(), 'Missing nightfall_art.h next to main.c')
    header = ART.read_text()
    for name, w, h in [('nightfall_marc', 128, 256), ('nightfall_ground', 128, 128)]:
        match = re.search(r'\b' + name + r'\s*\[\s*(\d+)\s*\]\s*=\s*\{(.*?)\};', header, re.S)
        require(match is not None, f'Missing {name} texture array in nightfall_art.h')
        declared = int(match.group(1))
        values = re.findall(r'0x[0-9a-fA-F]+[uU]?\b', match.group(2))
        require(declared == w*h and len(values) == w*h,
                f'{name}: expected {w}x{h} = {w*h} pixels; declared {declared}, found {len(values)}')
    print('[visual] Verified Marc 128x256 and ground 128x128 RGBA8888 arrays')


SPRITE = '''static void art_sprite(const unsigned int *atlas,int tw,int th,int u,int v,int uw,int vh,float x,float y,float w,float h){
 TV *q=(TV*)sceGuGetMemory(2*sizeof(TV));
 sceGuEnable(GU_TEXTURE_2D);sceGuEnable(GU_BLEND);
 sceGuBlendFunc(GU_ADD,GU_SRC_ALPHA,GU_ONE_MINUS_SRC_ALPHA,0,0);
 sceGuTexMode(GU_PSM_8888,0,0,0);sceGuTexImage(0,tw,th,tw,atlas);
 sceGuTexFunc(GU_TFX_REPLACE,GU_TCC_RGBA);sceGuTexFilter(GU_NEAREST,GU_NEAREST);
 sceGuTexWrap(GU_CLAMP,GU_CLAMP);sceGuColor(0xffffffff);
 q[0]=(TV){u,v,x,y,0};q[1]=(TV){u+uw,v+vh,x+w,y+h,0};
 sceGuDrawArray(GU_SPRITES,GU_TEXTURE_32BITF|GU_VERTEX_32BITF|GU_TRANSFORM_2D,2,0,q);
 sceGuDisable(GU_TEXTURE_2D);sceGuDisable(GU_BLEND);
}
'''
HERO = '''static void hero(float x,float y){
 int row=facing==1?1:facing==2?2:facing==3?3:0;
 int col=walking?1+((frames/7)&1):0;
 art_sprite(nightfall_marc,128,256,col*32,row*48,32,48,x-16,y-30,32,48);
}
'''
TERRAIN = '''static void terrain_art(void){
 int tx,ty;
 for(ty=(int)camy/32;ty<((int)camy+SH)/32+2;ty++)
 for(tx=(int)camx/32;tx<((int)camx+SW)/32+2;tx++){
  int cx=tx/2,cy=ty/2,z=zone_at(tx*32+16,ty*32+16);
  unsigned int n=hash(tx,ty);
  int tile=rockcell(cx,cy)?2:(z==1?1:(n%7==0?1:0));
  float x=tx*32-camx,y=ty*32-camy;
  art_sprite(nightfall_ground,128,128,(tile%4)*32,(tile/4)*32,32,32,x,y,32,32);
 }
}
'''


def replace_function(src, name, replacement):
    pattern = re.compile(r'\bstatic\s+void\s+' + re.escape(name) + r'\s*\([^;{}]*\)\s*\{')
    m = pattern.search(src)
    require(m is not None, f'Cannot find expected {name}() definition')
    depth = 0
    end = None
    for i in range(m.end()-1, len(src)):
        if src[i] == '{': depth += 1
        elif src[i] == '}':
            depth -= 1
            if depth == 0:
                end = i+1
                break
    require(end is not None, f'Unbalanced braces in {name}()')
    return src[:m.start()] + replacement.rstrip() + src[end:]


def run():
    require(SOURCE.is_file(), 'Missing main.c in working directory')
    check_art()
    original = SOURCE.read_text()
    s = original
    for name in ['art_sprite', 'hero', 'terrain_art']:
        require(count_def(s, name) <= 1, f'Duplicate {name}() definitions; refusing to patch')
    require(count_def(s, 'hero') == 1, 'Cannot find hero()')
    require(count_def(s, 'draw') == 1, 'Cannot find draw()')
    require('terrain();' in s, 'Cannot find terrain() call in draw()')
    require('sceGuInit();' in s, 'Cannot find sceGuInit()')

    # Header presence is not a completion marker.
    if not re.search(r'^\s*#include\s+"nightfall_art\.h"', s, re.M):
        require('#include <string.h>' in s, 'Cannot find insertion point for artwork header')
        s = s.replace('#include <string.h>', '#include <string.h>\n#include "nightfall_art.h"', 1)

    if count_def(s, 'art_sprite') == 0:
        require('typedef struct __attribute__((aligned(4))) {float u,v,x,y,z;} TV;' in s,
                'Missing TV vertex type for art_sprite()')
        s = s.replace('static void hero(float x,float y){', SPRITE + 'static void hero(float x,float y){', 1)
    else:
        require('sceGuTexImage(0,tw,th,tw,atlas)' in s, 'Existing art_sprite() has unexpected texture binding; review manually')

    # Update only the legacy hero. Do not overwrite a custom hero that already uses the artwork.
    hero_start = s.index('static void hero(')
    hero_end = s.find('static void boyo(', hero_start)
    require(hero_end >= 0, 'Cannot find boyo() following hero()')
    current_hero = s[hero_start:hero_end]
    if 'art_sprite(nightfall_marc,128,256' not in current_hero:
        require('sceGuTexImage(0,128,32,128,marc_atlas)' in current_hero,
                'Unknown hero() implementation; refusing to overwrite it')
        s = replace_function(s, 'hero', HERO)

    if count_def(s, 'terrain_art') == 0:
        marker = 'static void gem(float x,float y,int value)'
        require(marker in s, 'Cannot find insertion point before gem() for terrain_art()')
        s = s.replace(marker, TERRAIN + marker, 1)
    else:
        require('nightfall_ground' in s[s.index('static void terrain_art('):s.index('static void gem(')],
                'Existing terrain_art() does not reference nightfall_ground')

    # A single call directly after terrain() is required, including when palace_gate() differs.
    draw_start = s.index('static void draw(')
    draw_end = s.find('static int exit_cb(', draw_start)
    require(draw_end > draw_start, 'Cannot find end of draw()')
    drawing = s[draw_start:draw_end]
    calls = len(re.findall(r'\bterrain_art\s*\(\s*\)\s*;', drawing))
    require(calls <= 1, 'Duplicate terrain_art() calls in draw()')
    if calls == 0:
        require('terrain();' in drawing, 'Missing terrain() call in draw()')
        drawing = drawing.replace('terrain();', 'terrain();terrain_art();', 1)
        s = s[:draw_start] + drawing + s[draw_end:]

    # The texture arrays are static const data in cached RAM. Flush once before GE rendering.
    # Preserve make_marc_atlas() if other code uses it; do not replace unrelated startup logic.
    if 'sceKernelDcacheWritebackAll();' not in s[s.index('int main(void)'):]:
        s = s.replace('sceGuInit();', 'sceGuInit();sceKernelDcacheWritebackAll();', 1)

    require(count_def(s, 'art_sprite') == 1 and count_def(s, 'hero') == 1 and count_def(s, 'terrain_art') == 1,
            'Final function verification failed')
    require(len(re.findall(r'\bterrain_art\s*\(\s*\)\s*;', s[s.index('static void draw('):])) == 1,
            'Final terrain call verification failed')
    require('art_sprite(nightfall_marc,128,256' in s, 'Marc texture call missing')
    require('art_sprite(nightfall_ground,128,128' in s, 'Ground texture call missing')
    require('sceKernelDcacheWritebackAll();' in s[s.index('int main(void)'):], 'Texture cache flush missing')
    if s != original:
        SOURCE.write_text(s)
        print('[visual] APPLIED: updated main.c with Marc and ground artwork')
    else:
        print('[visual] VERIFIED: visual update already present; no changes necessary')
    print('[visual] PASS: art_sprite(), hero(), terrain_art(), single draw call, texture dimensions, cache flush')


if __name__ == '__main__':
    try:
        run()
    except (ValueError, OSError) as exc:
        print(f'[visual] ERROR: {exc}', file=sys.stderr)
        sys.exit(1)
