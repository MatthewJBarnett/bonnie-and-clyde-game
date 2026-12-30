"""Two contact sheets from the finished atlases, under 500 KB each, for docs/unreal/shots/art: python3 assets-src/brands/signs_sheets.py [out folder]"""
import sys, json, io, os
import numpy as np
from PIL import Image
import logos_draw as D
O = D.OUT; out = sys.argv[1] if len(sys.argv) > 1 else D.ROOT + '/docs/unreal/shots/art'; _p = {}
def page(p):
    if p not in _p: _p[p] = Image.open(p); _p[p].load()
    return _p[p]
def cell(p, uv): im = page(p); W, H = im.size; x, y, w, h = uv; return im.crop((round(x * W), round(y * H), round((x + w) * W), round((y + h) * H)))
def save(im, name):
    q = 88
    while True:
        b = io.BytesIO(); im.save(b, 'JPEG', quality=q, optimize=True)
        if b.tell() < 495000 or q < 40: break
        q -= 4
    open(f'{out}/{name}', 'wb').write(b.getvalue()); print(name, im.size, b.tell() // 1000, 'KB, quality', q)
def main():
    J = json.load(open(O + '/logos/logos.json'))['logos']; K = list(J); save(D.sheet([cell(f"{O}/logos/T_logos_{J[k]['page']}_BC.png", J[k]['uv']) for k in K], 20, (104, 104), '#6f675b', 5), 'brand_marks.jpg')
    S = json.load(open(O + '/signs/signs.json'))['sets']; Y = 10; W = 1900; C = Image.new('RGB', (W, 3000), '#5b5147')
    def row(f, keys, w, h, bg=None, tex=None):
        nonlocal Y
        n = (W - 10) // (w + 10); keys = [k for k in keys if k in S[f]['items']]
        if len(keys) > n * 4: raise SystemExit('too many')
        for j, k in enumerate(keys):
            if j and j % n == 0: Y += h + 10
            it = S[f]['items'][k]; t = tex or S[f]['texture'].replace('<page>', str(it['page'])); im = cell(f"{O}/signs/{t.replace('#', str(it['page']))}", it['uv']).resize((w, h), Image.LANCZOS); x = 10 + j % n * (w + 10); bg and C.paste(Image.new('RGB', (w, h), bg), (x, Y)); C.paste(im.convert('RGB'), (x, Y), im if im.mode == 'RGBA' else None)
        Y += h + 10
    B = list(S['boards']['items']); q = lambda f, n, o=0: [list(S[f]['items'])[int(i)] for i in np.linspace(o, len(S[f]['items']) - 1, n)]
    row('boards', q('boards', 20, 3), 368, 69); row('painted', q('painted', 5, 11), 368, 69, '#7d4f40'); row('barn', ['jolt_cola', 'boltaway', 'hen_ambition', 'gusset_drench'], 462, 231); row('ghost', ['jolt_cola', 'sweeney_no', 'mighty_fine', 'gripwell', 'colonel_buttrick', 'golden_acre'], 305, 305, '#84503f')
    row('enamel', ['throatsman', 'tt_and_e', 'ozark_short', 'purrfect_motor_oil', 'cutlass'], 368, 184); row('neon', ['gold_lung', 'tooth_fairway', 'radiant_subscription', 'economy_arms', 'ott_east', 'slumbereze', 'derrick_arms'], 260, 260); Y -= 0; row('neon', ['gold_lung', 'tooth_fairway', 'radiant_subscription', 'economy_arms', 'ott_east', 'slumbereze', 'derrick_arms'], 260, 260, tex='T_neon_#_light.png')
    row('globe', q('globe', 8), 226, 226); row('window', q('window', 5, 4), 368, 138, '#2b2f31'); row('door', ['percolator_pete', 'piano_movers', 'bed_bug', 'soup_to_nuts', 'regretfully'], 368, 184, '#26332c'); row('privy', q('privy', 7), 260, 130, '#6b5a45'); row('mailbox', q('mailbox', 7), 260, 65, '#9a9c98'); row('cutout', list(S['cutout']['items']), 108, 108)
    save(C.crop((0, 0, W, Y)), 'brand_signs.jpg')
if __name__ == '__main__': main()
