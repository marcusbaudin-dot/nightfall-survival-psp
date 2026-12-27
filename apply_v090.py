#!/usr/bin/env python3
# v0.90: group jokes in the quests, a road to each bunker, hot dog thermos, tidier screen.
import base64, zlib, re, sys, struct

def data(b):
    return zlib.decompress(base64.b64decode(b))

ICON = data("""
eNpjYMAPxHhk/sMAiI0ujixGbYBsBz3thtmHCyO7Cd1t1LB734lLJGNquWHU/lH7T5ibg/HXijw4honhwqP2U6ccINd+aqUDSu2n
1A2Uhj+lbqCW/TA3kFpPUGL/Pm8jgpiQO8ixnxh7sbmDVvb/v46fT037cdmNiybkBkrsR7YDm73obqC2/YTigRb+Jzf9PVwQgDUv
0NN+mBsotR9mFin20sJ+cvBA20+t8pcafh8s9pPb/qTUbkrth2FC9hKq/yhtf+PrO1Kj/0muudgAAHBiWwo=""")
STORY, THANKS = data("""
eNp1VmFr3EYQ7Wf/ivF9OSiHaNPSwoUQYsdunMaxyaWEEEpZSaPT9lY76u7KsjD5732zurvagUIIyWp2Z+a9N28uJpNsRZX4mKhq
TaDv/xk4pr9ikjB9Obv5fLP588tP+ufFwwk9PCzOZJJT2kjHpdQTNdYb5ybqg+WaJhlImoZSy9SY0BWL1eIj/n0eppiMo5s7Dk5C
TZGNQ7zG9caZildkfE02UTI7jriGVynaezxHQ6QkVAVT7RBR0HuThqBZV3RFrbljMtQ744vF19UJ0cPitjWRSTyvqZuoZIP+CppP
0yhrxEfTMLUy4GS0qdWEnmwQTw17LScM3lu/pcqEiOKoGVDQ1oSafQ6ucdays5X0iUNBn1BF0KTUH7If61EI5irIM9dRi6DO+iFx
bm0EVDT0itYmmYkqJ1qpZHzKwe84ZHhacRmzTkHW6E84xbckonAfIFSoXUR2TX+k7GrZkZdE3VC1iqr2W7Oh7QAcO9HacYhHy8G6
/A6+FGAaIBsX2IBt/YQXBGKRRmGg0iS0r0AF01Ej4RGnVIuEeERh0ymnfZDScbfOcZ3qjkPEZZ+Fs+difiOkeHxRXw9S5xZjlZNy
PUd2pO/KHe9za+pj0rNcWwcYVT3PftAm5zt4SCGxXoG8FOdkzPdNCDIWaNqZkt1epV1B1+jaTRp8BPbahOoUzLsK46B8HXR+O/d/
CV7jCjfGFuUSo8QJuiAbyfQAgitrEtf65sV9xX2isRWN0og6GJsVKEOgXkaI7NDUVVrGXCuEAzWZIIN/PEwFXeZLkwO+mt4CoGpI
R+2swGT+35QFmSd/q7nKCQPl673CIdFZ1Sr+IrdDpUAumPMljlWyB3KTXsB1yLydM9Pgk3UQEorND+DVqyZ7BEjvyYyQOmS2Y+4j
Ojcpf9vqQGPMHwOtCi7oM742zA6FI7aR7UvSyYq26x08i/heXQCGJjqiNs5x54K5Q7fXKviI9rQstDooMk0QtMRgZcZvG5D92NQb
WISJ1BlvGyQAUC1eULOsLKzDcwT4KJ0N7gZVo8DZeEd37LdsvDJxtUQ7CU6zbROZUjLuKgBykpu8lRhtCQvVKdbhPKZ/Z/UO579j
bwOwQn9Qvs+uUQ7Bo6CjGTylQHWWlHfcwrxULUcNeoUQle1Lei1+iTHu2WMWJrqDGcgj09gA8HMMXTRTfIJhbWeogP9qr5ORVQ06
hX8P4GEriq9aNmZposyGszvOfCy1dS8BZqBAzIFI8vLQ9SVEVyixgTXWRVGrgvTgi6brQULJaWSUnRk03yh/78PqdCDI7DRDb2LK
yWdR7U0ZiwYONXr68ZdvbUF3T6VUDVpt1mm2iY9oR1/Onp2tN287AZeyI4ittBjIJ9LdiGKAqRGska24RkXooKeCzpAgT4c2uXc9
8aqEGRdVb95687AfludS2672ThNby64u6AZ0q72ACy0+hQF2Vxqdun2/14dhfuKW6DJE1DKrwcQdlsyoDRy515rVon02Jmf5qGK2
QWEKnCcbpQAZQ78+g1NgkSbymlEbKh5xW9Ozn3Nh8T+sdefnavSJg0q9rPQsHPjEbDhnt8Yf8D35+vzku/h/P2CAnt/F/S+YFw+L
tzcfPq/pLG/hpTKQTum9jKtjNwD70T5foODF24vN5mINLWbZ6kR1mOrDLiroHev5Vk5z9PmbP85/X9OnvSfP4spKnhdBPovwl3of
/+p6DaPe5idU829YwSjnXVXk7YTFAikcqvlwcY0ebuE2uFM5NvjdcVPeqRcBZJRj6v1amOYr5zevcWGTNaIrQzAIBf32RIWXIPB0
8fX5yb+SmVod""").decode().split('\x00')
ROAD = data("""
eNqlVktv4zYQvudXKCjW0IOq9YqsVFYORQ69LZA9FEVgLCiJjhXLUlamd8nd+L93hqRk59FugQaBNRzOi9+MPmruWj78WV+DX6+D
3yxqDT2trfXQ7yy+Ydb3vmMW6/hAu4pZvFfK8tBt2aD93PnFLzVbN2B2d2tFV6n17t/ctcL0SVi8adkenfac8qayDt2+eehYbVUb
Oqjcn3d0v72/u3Xvble5sWo6Pu49FX44qtdtT81GKYh+yvzitVPZ9tWW1TYqKkHUQzo/tLcoKuGmiRdHRBaVNGIJarp7EveQ8HNT
++GKlFKp5EmVX1jN2q7EMnh+rqT6FTdFmuBKPwdIXLG2BSMCKZ2B8cPQWaH2XNNyv7aFXwpneR3MZvKmlH4YoLQspRcGJ/s3YJ61
oeF71q4RU8vYj4GjMA2cZZpg6ChIMl9lWaKYv9sijPqNSquk1RYDHt9gWbWMDraGjgpiBGmEctSUgO+F6U8tilL4YFzLAg4Ixm2x
/zLwtV0LtxZeLd1aOqQTpJM5JmpIV2CzHLudZ44Xkr3Gq12GJ0Q6Ufi1nLduFOSdLGqhRUjaD3ZTBHmzLLq88TwHFXs1NcsCfkAz
tZ5CduE2887rhLuHAaASy1EK6WJazPtiiFRhYp4mREkSpKmvQX6cegA9ntD72je1hg8Uu6f/Cd8rjN5COU8RNC4Il+/h8fb05wfH
M6MLlya+9KPEmYdpzuVyVHmTyuDLhdkSk7UYrcVkLTA7xDcnY6Lgwg1TL/MFYbLgUi+wagU8h9cJJpZL/RDLu1tcqQcTLhMeky6D
gY7dKHZO5AGB7m49LlbQb+jI8b1OlIemrW1cY0lme7/pB67I7z5NgApW5MuBHdi4eKJ8Y+SRgqq+23P1evTiPlkVP0LihyQgwZH0
UilAJqg85mNH/xu5YMwNo3UREE6bFh4N2ULXAwKpB17EkeGqh562hZ5LG2gjCRycSdxUuhKHFXLv2G7PuD2hBGXtm++sX59UjpNP
LKsLyQ25wggaEYfwxVQpPPSLhrg1K3zVLjSIWNqqwN9cA4kn8TyjurC+beA6sPGUS9yZzZSXOt9qGTg/EAPKC+2LZuA7DugWsm+X
Sb7FoUJDGGj+AU4NjdiucKT5HFcSV7tCMbsYJ0txtqJsw9iGsFX+3Qrm7fnZ3l0WqpTZ7AUDCAJM7kDjedMdmIpo3CDlq3Pu8uNR
c/2Lg2mOmGBU+ry5VLDMZp3GFGBsCoOpo0avw5ANuJ1WBkjg7qdD2yoCxwtHWeBY9lbbdw8w3wNtHjYcBcarjb6DrYkK8EoAyKJg
EeQGdORS0yDKl50fapQfCxBz7TdSjG5I/nhDuRfmj77vjKyprwtAjNiq5sfVBzObMLijaj6pHKccGN2qkEgpb3xypKU3bvkZt2Iu
VZeTI73kSCs5HOcRmcB6ZQiEC29MHDjnEUal2c2c/B8opB7ot9cMovlg+qpBxNZN296nyARivb6iC3qdEhRjehUtMiWmSVbRQIkZ
tGBRKTEJ0+tMi4usTCp2JHAEVj+wKVwcJMmVDheyqEoSHTm7Cq5MjCyuEm0QRXGWGC1dJFmiwrU4FlO8RXZdlbqmq2QRmUqzjLJK
l0ej68RUmgZZVWrxuqoTliHD4YEV/KQqRi7Tt7deLcPnZy3d/P7xr4+fTq9CMxHR06VxxQ8oRT+XhjCr1aiSl4Ywq5VzxueOeafG
2wts5HR3TRrv0x/vX1+wKabLa9J4n/58eX+Nb426vXw0Ieb2woXMX7R/Y74iICacHQrBX2Cdu1tfrUfp8p376wXLbIoN3W8gjrsg
mCzGw8LnRsXVLIcp/qthA0xOW569mYWhQ6Rn25ubm8RRq4TERLfeGEOFmxl8vjujFxrDJ+i5b2icYxIRNYYn33eqh0vMmaqLsbif
+3iTjxfGP3eDPgMvjWCdQxH/u5f31gsTvnbE1/5vsTgezg==""").decode()

s = open('main.c').read()
if 'road_mask' in s:
    sys.exit(0)

def rep(old, new, count=1):
    global s
    n = s.count(old)
    if n != count:
        sys.exit('v090: expected %r %d time(s), found %d' % (old, count, n))
    s = s.replace(old, new)

# ---- quest talk
for pat, new in ((r'static const char \*quest_story\[BOYOS\]\[3\]\[3\]=\{.*?\n\};\n', STORY),
                 (r'static const char \*quest_thanks\[BOYOS\]=\{.*?\};\n', THANKS)):
    s, n = re.subn(pat, lambda m: new, s, count=1, flags=re.S)
    if n != 1:
        sys.exit('v090: quest text not found')
rep('"ONE MORE FOR THE RAM"', '"ONE MORE PART FOR THE RAM ROD"')
rep('"HEALTH POTION"', '"HOT DOG THERMOS"')
rep('ctext(240,178,"PRESS START TO RESTART",1,C_GOLD);}',
    'ctext(240,162,"STILL NO HELICOPTER.",1,0xffffffff);ctext(240,178,"PRESS START TO RESTART",1,C_GOLD);}')

# ---- no more gate reminder
rep('else if(scene==1&&gate_cooldown==0)text(175,204,"GATES: WALK TO TRAVEL",1,0xffc8f4ff);', '')

# ---- the road replaces the bunker arrow
s, n = re.subn(r'\n /\* three minutes in a zone without recruiting:.*?guide_arrow\(campx\[map_id-1\],campy\[map_id-1\],"BUNKER",C_CYAN\);', '', s, flags=re.S)
if n != 1:
    sys.exit('v090: bunker arrow not found')
rep('if(quest_target(&x,&y))guide_arrow(x,y,z==0?"BUNKER":"GO",C_GOLD);', 'if(z!=0&&quest_target(&x,&y))guide_arrow(x,y,"GO",C_GOLD);')
for name in ('nf77_fortress_scene', 'nf78_power_scene', 'nf81_scene'):
    a = s.index('static void %s(void){' % name)
    k = s.index(' for(cy=(int)camy/64-1;', a)
    s = s[:k] + ' road_draw();\n' + s[k:]
rep('static void nf77_fortress_scene(void){', ROAD + 'static void nf77_fortress_scene(void){')

# ---- hot dog thermos picture
px = struct.unpack('<1024I', ICON)
h = open('nf_v088_art.h').read()
m = re.search(r'nf90_new\[(\d+)\]=\{(.*?)\};', h, re.S)
if not m:
    sys.exit('v090: item art not found')
art = [int(v, 16) for v in re.findall(r'0x([0-9A-Fa-f]+)', m.group(2))]
for y in range(32):
    art[y * 512 + 64:y * 512 + 96] = px[y * 32:y * 32 + 32]
body = '\n' + ''.join(','.join('0x%08Xu' % v for v in art[k:k+12]) + ',\n' for k in range(0, len(art), 12))
open('nf_v088_art.h', 'w').write(h[:m.start(2)] + body + h[m.end(2):])
open('main.c', 'w').write(s)
print('v0.90 applied')
