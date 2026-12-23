#!/usr/bin/env python3
"""python3 make.py <project folder> check | preview [t t t ...] | render | finish | all
  check    compile the scene, test the captions, estimate the render time
  preview  labelled contact sheet with captions -> out/preview.jpg (no times given: 9 spread over the film)
  render   the 3D frames -> out/plates/*.mp4 (slow step; rerun only what changed with --from S --to S)
  finish   captions + sound over the rendered frames -> out/film.mp4 (fast; rerun freely)"""
import sys, os, json, subprocess as sp, time, shutil, io
import numpy as np
from PIL import Image, ImageDraw, ImageFont
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from captions import Captions, FONTS
def main():
    a = sys.argv[1:]
    if len(a) < 2: raise SystemExit(__doc__)
    d, cmd = os.path.abspath(a[0]), a[1]; film = json.load(open(f'{d}/film.json')); film['_dir'] = d; fps = film.get('fps', 30); W, H = film.get('width', 1920), film.get('height', 1080); D = film['duration']; F = round(D * fps)
    out, pl = f'{d}/out', f'{d}/out/plates'; os.makedirs(pl, exist_ok=True); exe = f'{out}/scene'; src = f'{d}/scene.c'
    def build():
        if not os.path.exists(exe) or any(os.path.getmtime(p) > os.path.getmtime(exe) for p in (src, f'{HERE}/diorama.h')):
            for flags in (['-march=native', '-fopenmp'], ['-fopenmp'], []):
                r = sp.run(['gcc', '-O3', '-ffast-math', *flags, f'-I{HERE}', src, '-o', exe, '-lm'], capture_output=True, text=True)
                if r.returncode == 0: return
            raise SystemExit(r.stderr[:4000])
    def still(t, w, h):
        r = sp.run([exe, 'still', str(w), str(h), str(t), f'{out}/_s.ppm'], capture_output=True, text=True)
        if r.stderr: print(r.stderr.strip())
        return Image.open(f'{out}/_s.ppm').convert('RGB')
    if cmd in ('check', 'preview', 'render', 'all'): build()
    if cmd in ('check', 'all'):
        c = Captions(film, W, H); [print('caption:', p) for p in c.problems]
        t0 = time.time(); sp.run([exe, 'frames', str(W), str(H), str(fps), '0', '1'], stdout=sp.DEVNULL); base = time.time() - t0; ts = [int(F * x) for x in (.2, .5, .8)]; tot = 0
        for f in ts: t0 = time.time(); sp.run([exe, 'frames', str(W), str(H), str(fps), str(f), str(f + 2)], stdout=sp.DEVNULL); tot += (time.time() - t0 - base)
        print(f'ok: {F} frames, about {max(tot / 3, .05) * F / 60:.0f} min to render on this machine')
    if cmd == 'preview':
        ts = [float(x) for x in a[2:]] or [D * (i + .5) / 9 for i in range(9)]; w, h = (960, 540) if W >= H else (540, 960); c = Captions(film, w, h); cols = 3 if len(ts) > 4 else 2; rows = -(-len(ts) // cols); tw = 640 if W >= H else 360; th = tw * h // w
        S = Image.new('RGB', (cols * (tw + 6), rows * (th + 6)), 'black'); fn = ImageFont.truetype(f'{FONTS}/A800.ttf', 18)
        for i, t in enumerate(ts):
            fr = np.array(still(t, w, h)); c.draw(fr, t); im = Image.fromarray(fr); im.save(f'{out}/still_{t:05.2f}.jpg', quality=92); im = im.resize((tw, th), Image.LANCZOS); g = ImageDraw.Draw(im); g.rectangle((tw - 66, th - 28, tw, th), fill='black'); g.text((tw - 58, th - 25), f'{t:.1f}s', font=fn, fill='white'); S.paste(im, (i % cols * (tw + 6), i // cols * (th + 6)))
        S.save(f'{out}/preview.jpg', quality=90); print(f'{out}/preview.jpg')
    if cmd in ('render', 'all'):
        n = 30; g = lambda k, dv: float(a[a.index(k) + 1]) if k in a else dv; f0, f1 = int(g('--from', 0) * fps), min(F, int(np.ceil(g('--to', D) * fps))); full = f0 == 0 and f1 == F
        chunks = [(i, min(F, i + n)) for i in range(0, F, n) if i + n > f0 and i < f1]; name = lambda i: f'{pl}/{i:05d}.mp4'
        if '--resume' in a: chunks = [c for c in chunks if not os.path.exists(name(c[0]))]
        elif full: shutil.rmtree(pl); os.makedirs(pl)
        P = max(1, min(os.cpu_count() or 1, int(g('--jobs', os.cpu_count() or 1)))); run = []; done = 0; t0 = time.time(); q = list(chunks); env = dict(os.environ, OMP_NUM_THREADS='1')
        while q or run:
            while q and len(run) < P:
                i, j = q.pop(0); r = sp.Popen([exe, 'frames', str(W), str(H), str(fps), str(i), str(j)], stdout=sp.PIPE, env=env)
                e = sp.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', str(fps), '-i', '-', '-c:v', 'libx264rgb', '-crf', '6', '-preset', 'ultrafast', '-threads', '1', f'{pl}/t{i:05d}.mp4'], stdin=r.stdout); r.stdout.close(); run.append((i, r, e))
            for x in list(run):
                if x[2].poll() is not None:
                    if x[1].wait() or x[2].returncode: raise SystemExit(f'render failed near frame {x[0]}')
                    os.replace(f'{pl}/t{x[0]:05d}.mp4', name(x[0])); run.remove(x); done += 1; print(f'{done}/{len(chunks)} parts, {time.time() - t0:.0f}s', flush=True)
            time.sleep(.2)
    if cmd in ('finish', 'all'):
        parts = [f'{pl}/{i:05d}.mp4' for i in range(0, F, 30)]; miss = [p for p in parts if not os.path.exists(p)]
        if miss: raise SystemExit(f'{len(miss)} parts not rendered yet; run: render --resume')
        import sound; sound.make(film, f'{out}/sound.wav'); open(f'{pl}/list.txt', 'w').write(''.join(f"file '{p}'\n" for p in parts)); c = Captions(film, W, H)
        r = sp.Popen(['ffmpeg', '-v', 'error', '-f', 'concat', '-safe', '0', '-i', f'{pl}/list.txt', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-'], stdout=sp.PIPE); tag = ['-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709']
        e = sp.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', f'{W}x{H}', '-r', str(fps), '-i', '-', '-i', f'{out}/sound.wav', '-vf', 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p', '-c:v', 'libx264', '-crf', '16', '-preset', 'fast', *tag, '-c:a', 'aac', '-b:a', '256k', '-movflags', '+faststart', '-t', str(D), f'{out}/film.mp4'], stdin=sp.PIPE); n = W * H * 3
        for i in range(F):
            b = r.stdout.read(n)
            if len(b) < n: raise SystemExit(f'frames ran out at {i}/{F}; rerun render')
            fr = np.frombuffer(b, np.uint8).reshape(H, W, 3).copy(); c.draw(fr, i / fps); e.stdin.write(fr.tobytes())
        e.stdin.close(); r.stdout.close()
        if e.wait(): raise SystemExit('encoding failed')
        sp.run(['ffmpeg', '-v', 'error', '-y', '-i', f'{out}/film.mp4', '-vf', f"fps=2,scale={384 if W >= H else 216}:-1,tile=6x{-(-int(D * 2) // 6)}:padding=3", '-frames:v', '1', f'{out}/sheet.jpg']); print(f'{out}/film.mp4  (contact sheet: {out}/sheet.jpg)')
main()
