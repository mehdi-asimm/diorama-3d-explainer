"""Score and ambience made from code, driven by film.json:
 "bpm", "key" (C..B), "sections":[{"t":0,"mood":"question"},...]   moods: question rise gather fall flow tense burst calm end
 "beds":[{"kind":"waves|wind|rain|stream|rumble|fire","from":0,"to":5,"db":-28}]   "sfx":[{"kind":"whoosh|thump|boom|drop|pop|tick","t":3.0,"db":-16}]
 "files":[{"file":"voice.wav","t":0.2,"db":0,"duck":true}]   your own audio; duck lowers the music under it"""
import sys, os, json, numpy as np, subprocess, wave
from scipy.signal import butter, sosfilt, fftconvolve
SR = 48000
def flt(x, fc, k='low', o=2): return sosfilt(butter(o, np.array(fc) / (SR / 2), k, output='sos'), x, axis=0)
def T(d): return np.arange(int(d * SR)) / SR
hz = lambda m: 440 * 2 ** ((m - 69) / 12)
def make(film, out):
    D = film['duration']; N = int(D * SR); rg = np.random.default_rng(film.get('seed', 7)); B = 60 / film.get('bpm', 96); BAR = 4 * B
    root = 48 + 'C C# D D# E F F# G G# A A# B'.split().index(film.get('key', 'D').upper().replace('DB', 'C#').replace('EB', 'D#').replace('GB', 'F#').replace('AB', 'G#').replace('BB', 'A#'))
    bus = lambda: np.zeros((N + 4 * SR, 2)); dr, bs, ch, ml, pad, bed, fx = [bus() for _ in range(7)]
    def put(b, x, t, g=1., p=0.):
        i = int(round(t * SR))
        if i < 0: x = x[-i:]; i = 0
        if x.ndim == 1: a = (p + 1) * np.pi / 4; x = np.stack([x * np.cos(a), x * np.sin(a)], 1) * 1.3
        n = min(len(x), len(b) - i)
        if n > 0: b[i:i + n] += x[:n] * g
    def bell(m, d=.6): t = T(d); f = hz(m); return (np.sin(2 * np.pi * f * t) * np.exp(-t * 7) + .35 * np.sin(2 * np.pi * f * 3.93 * t) * np.exp(-t * 25)) * np.minimum(1, t / .002) * np.clip((d - t) / .04, 0, 1)
    def keys(ms, d):
        t = T(d); o = np.zeros((len(t), 2))
        for k, m in enumerate(ms):
            f = hz(m); x = np.sin(2 * np.pi * f * t + 1.3 * np.exp(-t * 4) * np.sin(2 * np.pi * f * t)); p = (k % 3 - 1) * .35; o[:, 0] += x * (1 - p); o[:, 1] += x * (1 + p)
        return o * (np.exp(-t * 1.4) * np.minimum(1, t / .004) * np.clip((d - t) / .06, 0, 1))[:, None] * .12
    def padn(ms, d, fc):
        t = T(d); o = np.zeros((len(t), 2))
        for m in ms:
            for c in (0, 1):
                for dt in (-.07, .06): o[:, c] += ((hz(m + dt * (1 + c * .5)) * t + rg.random()) % 1) * 2 - 1
        return flt(flt(o, fc), fc) * (np.minimum(1, t / .5) * np.clip((d - t) / .6, 0, 1))[:, None] * .05
    def bass(m, d): t = T(d); f = hz(m); return np.tanh(1.2 * (np.sin(2 * np.pi * f * t) + .45 * np.sin(4 * np.pi * f * t) * np.exp(-t * 7))) * np.minimum(1, t / .008) * np.exp(-t * 2.2) * np.clip((d - t) / .04, 0, 1)
    def kick(): t = T(.3); return np.tanh(1.5 * np.sin(2 * np.pi * (52 * t + 80 * (1 - np.exp(-t * 28)) / 28)) * np.exp(-t * 10))
    def tap(): t = T(.2); return flt(rg.normal(size=len(t)), [700, 2600], 'band') * np.exp(-t * 24)
    def hat(): t = T(.08); return flt(rg.normal(size=len(t)), 7500, 'high') * np.exp(-t * 60) * .5
    BR = {'major': [[0, 4, 7, 11], [-3, 0, 4, 7], [-7, -3, 0, 4], [-5, -1, 2, 5]], 'dark': [[-3, 0, 4, 7], [-7, -3, 0, 4], [-3, 0, 4, 7], [-5, -1, 2, 5]]}
    sec = film.get('sections') or [{'t': 0, 'mood': 'question'}, {'t': D * .85, 'mood': 'end'}]; ends = [s['t'] for s in sec[1:]] + [D]
    PEN = [0, 2, 4, 7, 9]; pent = lambda i: root + 12 + 12 * (i // 5) + PEN[i % 5]
    mood_at = lambda t: [s['mood'] for s in sec if s['t'] <= t + 1e-3][-1] if sec[0]['t'] <= t else sec[0]['mood']
    b = 0
    while b * BAR < D - .2:                                             # harmony and rhythm
        t0 = b * BAR; m = mood_at(t0); dark = m in ('tense', 'burst'); c = BR['dark' if dark else 'major'][0 if m == 'end' else b % 4]; ms = [root + 12 + x for x in c]
        put(pad, padn(ms + [ms[0] + 12], BAR + .5, {'gather': 1300, 'burst': 1700, 'tense': 520}.get(m, 900)), t0, 1)
        put(ch, keys(ms, min(1.6, BAR)), t0, .8)
        if m not in ('end', 'tense'): put(ch, keys(ms, .8), t0 + 2.5 * B, .45)
        r = root - 12 + c[0]; r += 12 if r < 33 else 0
        for bt, d in ((0, 1.), (1.5, .4), (2.5, .6)):
            if t0 + bt * B < D - 1.2: put(bs, bass(r, d), t0 + bt * B, .5)
        for q in range(4):
            tq = t0 + q * B; mq = mood_at(tq)
            if tq > D - 1 or mq in ('question', 'end', 'calm'): continue
            if mq == 'tense': put(dr, kick(), tq, .5 + .1 * q); continue
            put(dr, kick(), tq, .7) if q % 2 == 0 or mq == 'burst' else put(dr, tap(), tq, .35)
            for h in (0, .5): put(dr, hat(), tq + h * B, .16, .3 if h else -.3)
        b += 1
    for s, e in zip(sec, ends):                                          # melody follows the picture
        t0, m = s['t'], s['mood']; n = max(1, int((e - t0) / (B / 4)))
        if m == 'question': [put(ml, bell(pent(k), .9), t0 + .15 + i * B / 2, .34, (i - 2) * .3) for i, k in enumerate((5, 7, 8, 11, 12))]
        elif m == 'rise': [put(ml, bell(pent((i % 6) + 3 + i * 7 // n), .4), t0 + i * B / 4, .13 + .1 * i / n, np.sin(i) * .7) for i in range(n)]
        elif m == 'fall': [put(ml, bell(pent(13 - (i % 8)), .25), t0 + i * B / 4 / 1.6, .12, rg.uniform(-.8, .8)) for i in range(int(n * 1.6))]
        elif m == 'flow': [put(ml, bell(pent([9, 8, 7, 5, 7, 8, 9, 10][i % 8]), .35), t0 + i * B / 4, .18, np.sin(i * .7) * .6) for i in range(n)]
        elif m in ('gather', 'calm'): [put(ml, bell(pent([8, 10, 12, 11, 9, 10][i % 6]), 1.1), t0 + i * B * .8, .25, (-1) ** i * .4) for i in range(int((e - t0) / (B * .8)))]
        elif m == 'tense': [put(ml, bell(root + 12 + (i % 2), .3), t0 + i * B / 2, .08 + .18 * i * 2 / n, (-1) ** i * .3) for i in range(n // 2)]
        elif m == 'burst': [put(ml, bell(pent([5, 8, 10, 12, 10, 8][i % 6]), .4), t0 + i * B / 4, .20, (-1) ** i * .5) for i in range(n)]
        elif m == 'end': [put(ml, bell(pent(k), 1.5), t0 + i * .09, .32, (i - 2) * .25) for i, k in enumerate((5, 7, 8, 10, 12))]
    def noise(kind, d):
        n = int(d * SR); w = rg.normal(size=(n, 2)); t = np.arange(n)[:, None] / SR
        if kind == 'waves': return flt(w, [150, 2500], 'band') * (.35 + .65 * (.5 + .5 * np.sin(2 * np.pi * t / 4.2 - 1.2)) ** 2)
        if kind == 'wind': return flt(w, [180, 900], 'band', 1) * (.6 + .4 * np.sin(2 * np.pi * t / 3.1))
        if kind == 'rain':
            x = flt(w, 2200, 'high') * .5; hit = (rg.random((n, 2)) > .9985) * rg.uniform(.3, 1, (n, 2)); return x + 9 * flt(hit, [1200, 6000], 'band')
        if kind == 'stream':
            x = flt(w, [500, 3500], 'band') * .4
            for _ in range(int(d * 22)):
                i = rg.integers(0, max(1, n - 6000)); tt = np.arange(5000) / SR; f = rg.uniform(500, 1500); x[i:i + 5000] += (np.sin(2 * np.pi * (f * tt + f * 2 * tt * tt)) * np.exp(-tt * 45))[:, None] * rg.uniform(.2, .8)
            return x
        if kind == 'rumble': return flt(w, 90) * (.75 + .25 * np.sin(2 * np.pi * t * 7))
        if kind == 'fire': return flt(w, [90, 700], 'band') * .6 + 7 * flt((rg.random((n, 2)) > .9994) * 1., [900, 5000], 'band')
        raise SystemExit(f'unknown bed "{kind}"')
    for q in film.get('beds', []):
        d = min(q['to'], D) - q['from']; x = noise(q['kind'], d); x /= np.sqrt((x ** 2).mean()) + 1e-9; t = np.arange(len(x)) / SR
        put(bed, x * (np.clip(t / .5, 0, 1) * np.clip((d - t) / .8, 0, 1))[:, None] * 10 ** (q.get('db', -28) / 20), q['from'])
    def hit(kind):
        if kind == 'whoosh': t = T(.5); return flt(rg.normal(size=len(t)), [400, 3000], 'band') * np.sin(np.pi * np.clip(t / .5, 0, 1)) ** 3, .25
        if kind == 'thump': t = T(.3); return np.sin(2 * np.pi * 70 * t) * np.exp(-t * 18), 0
        if kind == 'boom': t = T(2.8); return np.tanh(2 * np.sin(2 * np.pi * (34 * t + 30 * (1 - np.exp(-t * 9)) / 9)) * np.exp(-t * 1.9)) + flt(rg.normal(size=len(t)), 420) * 2.2 * np.exp(-t * 2.1), 0
        if kind == 'drop': t = T(.18); return np.sin(2 * np.pi * (700 * t + 2600 * t * t)) * np.exp(-t * 26), 0
        if kind == 'pop': t = T(.1); return np.sin(2 * np.pi * (420 * t - 900 * t * t)) * np.exp(-t * 45), 0
        if kind == 'tick': t = T(.03); return flt(rg.normal(size=len(t)), 3000, 'high') * np.exp(-t * 220), 0
        raise SystemExit(f'unknown sfx "{kind}"')
    for q in film.get('sfx', []): x, lead = hit(q['kind']); put(fx, x / abs(x).max(), q['t'] - lead, 10 ** (q.get('db', -14) / 20), q.get('pan', 0))
    t = T(2.); ir = rg.normal(size=(len(t), 2)) * np.exp(-t * 3.2)[:, None]; ir = flt(flt(ir, 300, 'high'), 5500); ir /= np.sqrt((ir ** 2).sum(0))
    rv = lambda x, w: x + w * np.stack([fftconvolve(x[:, c], ir[:, c])[:len(x)] for c in (0, 1)], 1)
    mus = dr * .5 + bs * .62 + rv(ch, .3) * .95 + rv(ml, .45) * 1.05 + pad; duck = np.ones(len(mus)); voice = bus()
    for q in film.get('files', []):
        p = os.path.join(film.get('_dir', '.'), q['file']); raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', p, '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True, check=True).stdout
        x = np.frombuffer(raw, np.float32).reshape(-1, 2).astype(float); put(voice, x, q['t'], 10 ** (q.get('db', 0) / 20))
        if q.get('duck'): i = int(q['t'] * SR); duck[max(0, i - SR // 8):i + len(x)] = .35
    k = np.ones(SR // 8) / (SR // 8); duck = np.convolve(duck, k, 'same')
    mix = flt(mus * duck[:, None] + bed * 1.4 + fx, 28, 'high')[:N]; a, z = int(.1 * N), int(.9 * N); mix /= np.sqrt((mix[a:z] ** 2).mean()) / .13; mix += voice[:N] * .9
    mix = np.tanh(mix); f = min(int(.8 * SR), N // 4); mix[-f:] *= np.linspace(1, 0, f)[:, None] ** 1.2; mix *= .8 / abs(mix).max()
    with wave.open(out, 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((mix * 32767).astype('<i2').tobytes())
if __name__ == '__main__': f = json.load(open(sys.argv[1])); f['_dir'] = os.path.dirname(os.path.abspath(sys.argv[1])); make(f, sys.argv[2])
