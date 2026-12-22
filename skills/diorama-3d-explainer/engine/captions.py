"""Caption track: big heading + short lines, each rising out of a mask. Timed by film.json."""
import os, numpy as np
from PIL import Image, ImageDraw, ImageFont, features
HERE = os.path.dirname(os.path.abspath(__file__)); FONTS = os.path.join(HERE, '..', 'assets', 'fonts')
cl = lambda x: 0. if x < 0 else 1. if x > 1 else x
eo = lambda t: 1 - (1 - cl(t)) ** 4
def pop(t):
    t = cl(t); u = t - 1; return 1 + 4 * u ** 3 + 3 * u * u
def rgb(h): h = h.lstrip('#'); return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))

class Captions:
    def __init__(self, film, W, H):
        self.W, self.H, self.k = W, H, min(H / 1080, W / 1080 if W < H else 9)
        self.items = []; self.problems = []
        f = film.get('fonts', {}); base = film.get('_dir', '.')
        path = lambda key, d: os.path.join(base, f[key]) if key in f else os.path.join(FONTS, d)
        self.fh, self.fb = path('heading', 'A900.ttf'), path('body', 'A600.ttf')
        self.maxw = film.get('text_width', 720 if W >= H else 940) * self.k
        for i, c in enumerate(film.get('captions', [])): self._add(i, c, film)
        for a, b in zip(self.items, self.items[1:]):
            if b['in'] < a['out'] + .2: self.problems.append(f"caption at {b['in']}s starts before the previous one has left ({a['out']}s + 0.25s fade)")
    def _line(self, text, font, color):
        kw = {'direction': 'rtl'} if any('\u0590' <= ch <= '\u08ff' for ch in text) and features.check('raqm') else {}
        x0, y0, x1, y1 = font.getbbox(text, anchor='ls', **kw); pad = 6
        im = Image.new('RGBA', (int(x1 - x0) + 2 * pad, int(y1 - y0) + 2 * pad), (*color, 0))
        ImageDraw.Draw(im).text((pad - x0, pad - y0), text, font=font, fill=(*color, 255), anchor='ls', **kw)
        return np.asarray(im).astype(np.float32), int(x0 - pad), int(y0 - pad), font.getlength(text, **kw)
    def _add(self, i, c, film):
        k = self.k; col = rgb(c.get('color', '#141218')); head = c['heading'] if isinstance(c['heading'], list) else [c['heading']]; body = c.get('body', [])
        size = c.get('size', 130 if len(head) > 1 else 108) * k
        while size > 40 * k and max(ImageFont.truetype(self.fh, int(size)).getlength(s) for s in head) + size * .3 > self.maxw: size -= 2
        bs = c.get('body_size', 46) * k
        while bs > 24 * k and body and max(ImageFont.truetype(self.fb, int(bs)).getlength(s) for s in body) > self.maxw: bs -= 1
        if bs < 34 * k: self.problems.append(f"caption {i + 1}: body text had to shrink to {bs / k:.0f}px; shorten or split the lines")
        words = sum(len(s.split()) for s in head + body); dur = c['out'] - c['in']
        if words / max(dur, .1) > 3.6: self.problems.append(f"caption {i + 1}: {words} words in {dur:.1f}s is too fast to read; cut words or hold longer")
        fh, fb = ImageFont.truetype(self.fh, int(size)), ImageFont.truetype(self.fb, int(bs))
        x = c.get('x', 90) * k; y = c.get('y', 190 if len(head) == 1 else 330) * k + (0 if len(head) == 1 else size - 130 * k)
        L = []
        for j, s in enumerate(head):
            dot = j == len(head) - 1 and c.get('dot', True) and s.endswith('.')
            im, ox, oy, w = self._line(s[:-1] if dot else s, fh, col)
            L.append(dict(im=im, x=x + ox, y=y + oy, base=y, rise=size * 1.3, d=j * .12, dur=.45, dot=(x + w + size * .15, y - size * .1, size * .115, rgb(c.get('dot_color', '#FF4A1C'))) if dot else None)); y += size * 1.04
        y += -size * 1.04 + (100 if len(head) > 1 else 82) * k
        for j, s in enumerate(body):
            im, ox, oy, w = self._line(s, fb, col); L.append(dict(im=im, x=x + ox, y=y + oy, base=y, rise=bs * 1.5, d=.3 + j * .16, dur=.4, dot=None)); y += bs * 1.35
        self.items.append({'in': c['in'], 'out': c['out'], 'L': L, 'first': c['in'] <= .05})
    def _blend(self, fr, im, x, y, alpha, clip_bottom):
        x, y = int(round(x)), int(round(y)); h, w = im.shape[:2]
        y1 = min(y + h, self.H, int(clip_bottom)); x1 = min(x + w, self.W); y0, x0 = max(y, 0), max(x, 0)
        if y1 <= y0 or x1 <= x0: return
        s = im[y0 - y:y1 - y, x0 - x:x1 - x]; a = s[..., 3:4] / 255 * alpha; d = fr[y0:y1, x0:x1]; d[:] = (d * (1 - a) + s[..., :3] * a + .5).astype(np.uint8)
    def draw(self, fr, t):
        for it in self.items:
            if t < it['in'] or t > it['out'] + .25: continue
            out = cl((t - it['out']) / .25) ** 3; tt = t - it['in'] + (.3 if it['first'] else 0)
            for l in it['L']:
                e = eo((tt - l['d']) / l['dur'])
                if tt < l['d']: continue
                self._blend(fr, l['im'], l['x'] - 60 * out * self.k, l['y'] + (1 - e) * l['rise'], 1 - out, l['base'] + l['rise'] * .28)
                if l['dot'] and tt > l['d'] + .28:
                    cx, cy, r, c = l['dot']; r *= max(0, pop((tt - l['d'] - .28) / .3)); cx -= 60 * out * self.k; n = int(r) + 3
                    X0, Y0 = int(cx) - n, int(cy) - n; yy, xx = np.mgrid[0:2 * n, 0:2 * n]; a = np.clip(r - np.hypot(xx + X0 + .5 - cx, yy + Y0 + .5 - cy) + .5, 0, 1)
                    self._blend(fr, np.dstack([np.full(a.shape, v, np.float32) for v in c] + [a.astype(np.float32) * 255]), X0, Y0, 1 - out, self.H)
