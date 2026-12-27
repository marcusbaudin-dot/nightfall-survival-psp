#!/usr/bin/env python3
# v0.86: sound. Music and effects are generated in code (no audio files).
import base64, zlib, sys

SOUND = zlib.decompress(base64.b64decode(
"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"
"Q3AVbknWT1p9TGd9wg/IzYPNQz8u4nO/vgzYoXSsbL5VKAhTrGQFRanDBfJqZzfXl3DrresbvVD4UMysb7tWBA80/6p5F7vmv3CI"
"SMZc45CKLIu2Gjl6ylmy/NIA1eGmuHVakiYgaGYh6QqCZPp/k/+W9HwhvRQR57w8W0x944zVUysoWe2k1XR/dbu2ltbijut2ZT0j"
"n2/CegfZia70EfkhSW+mxqU80v0ph1YijZUV0/5BuVA5xZIztTwhXj+WIbRcexU3pW7+/LlZ4GwX1CD+OFWS1E0KYe7vQ4JzXJxi"
"omVTrtL33Z8/03Qjl7Z//syASCs36XG3CWxsF9gIjpTbl5eBXY4BU4koyGoOTtwRtsz9kPXtTuq5pvJ68HttnRwo310WgIpX0rXD"
"yGQPsiDXStx8tjbW9B9yLd9tiOvQbr5Rro2aSVIpiWyuMV+ptnVlgspxn0p4lc+1UDeuxV4It4IZpz0g/R7XdphmZfoyWpxIBKPF"
"NisbemZnqD7dC0gXxW0hnNSZKEh2LLkR0NVvZwv2JA/7lmMQ3RqXm6s7WrTOYyB209f3c6hUYTY+kcuLQF6Br2cE8eSuqOdMDp5v"
"zrsZ8EvKkZc8WrpP72RQHAMoQM7kYOlKfjODpQDh1ExVjrInYrkn4fk+fi1rIIIHhV3k8logLuI3ctQgskiJQToHrO7vY4cnw0+R"
"R4qeMrtGnYIXRXySGwCHKxiAvkesKUWT15SgyWsOkv7zgARUN/iwXoMvj8WmPbdGbJDZNjK59vz/DfKDQXCQqnDw1zZNOa5SXKAg"
"Kb1FVA6SAqrUAodMjCr82rvqXLXFAb0IvFD04/qi+53csSro3n7/3rnaRzVbXp7Z4v9L4JZDpv0pltbl7U07ZfswObFdpgTLJNvV"
"92PZRoKV1m33Jo/k66+YxK/bCpPM5mYpiS5vo8SgRo5EEVAqborcf8egpLFmL55OgruLTPx3jyU1UYccG2ea4ghijq1Y/+1jF7P9"
"l2Pt+2334kwrae2vX9tnN11ceJMVskDrXF3+MyvtfP36cZ3udSHcOhULGaQQHDwiYI+LFh3L2Daf3lk4tnnpmzj96pPeYj3wkhRt"
"lwAaOPyU8ds9HZG9DOVP50sOB/8L8FeRwQ==")).decode()

s = open('main.c').read()
if 'au_watch' in s:
    sys.exit(0)

def rep(old, new, last=False):
    global s
    n = s.count(old)
    if n < 1 or (n > 1 and not last):
        sys.exit('v086: expected to find %r once, found %d' % (old, n))
    i = s.rfind(old)
    s = s[:i] + new + s[i + len(old):]

rep('#include <pspge.h>\n', '#include <pspge.h>\n#include <pspaudio.h>\n')
rep('static void draw(void){', 'static void au_overlay(void);\nstatic void draw(void){')
rep('int main(void){', SOUND + 'int main(void){')
rep('reset();scene=0;for(;;){', 'reset();scene=0;au_start();for(;;){')
rep('update(&p);draw();', 'update(&p);au_watch(p.Buttons);draw();')
rep('sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();',
    'au_overlay();sceGuFinish();sceGuSync(0,0);sceDisplayWaitVblankStart();sceGuSwapBuffers();', last=True)
open('main.c', 'w').write(s)

m = open('Makefile').read()
if '-lpspaudio' not in m:
    if 'LIBS =' not in m:
        sys.exit('v086: no LIBS line in Makefile')
    m = m.replace('LIBS =', 'LIBS = -lpspaudio', 1)
    open('Makefile', 'w').write(m)
print('v0.86 sound applied')
