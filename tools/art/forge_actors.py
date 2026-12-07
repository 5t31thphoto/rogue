#!/usr/bin/env python3
"""Rogue Mantis art forge: SD-card art packs for the cast.

The firmware paints every character itself at boot (src/actorgen.cpp), so the binary carries no sprite sheets. A pack on
the SD card at /rogue/art/actors.rma replaces any frame by id: that's how the cast is modded.

    python3 tools/art/forge_actors.py export          # the painted cast -> tools/art/cast/NN_NAME.png (edit these)
    python3 tools/art/forge_actors.py wizard          # Orrin's frames cut from assets/wizard/wizard_sheet.jpeg into cast/
    python3 tools/art/forge_actors.py pack [OUT]      # every PNG in cast/ -> OUT (default sdcard_pack/rogue/art/actors.rma)
    python3 tools/art/forge_actors.py preview [PACK]  # the firmware's own preview of the cast with a pack applied

PNG rules: transparent (alpha < 128) or pure magenta (255,0,255) is clear; up to 96x96; the feet on the bottom row.
Colours are free: the engine matches each to its lit character palette (and ordered dithers) when it loads the pack.
Frame ids are in src/actor_frames.h; a file's id is the number before the first underscore.

Pack format (little endian, all bytes):
    'R','M','A','1', u8 nColours, nColours x (r,g,b), u8 nFrames,
    then per frame: u8 id, u8 w, u8 h, u8 pixelsPerMetre*4, w*h bytes (0 clear, else 1-based colour index)
"""
import os, re, sys, glob, subprocess
from PIL import Image

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
CAST = os.path.join(ROOT, 'tools', 'art', 'cast')
HOST = os.path.join(ROOT, 'tools', 'host')
SHEET = os.path.join(ROOT, 'assets', 'wizard', 'wizard_sheet.jpeg')

def frame_names():
    src = open(os.path.join(ROOT, 'src', 'actor_frames.h')).read()
    body = src[src.index('enum'):src.index('AFR_N')]
    return re.findall(r'AFR_(\w+)', body)

def ppm_for(name):
    if name.startswith('THORNWOLF'): return 30.0
    if name.startswith(('MOTHWRAITH', 'MIREKNIGHT', 'PALESTAG')): return 24.0
    return 26.0

def export():
    os.makedirs(CAST, exist_ok=True)
    exe = '/tmp/rm_actorsheet'
    srcs = [os.path.join(HOST, 'actorsheet.cpp'), os.path.join(ROOT, 'src', 'actorgen.cpp')]
    subprocess.check_call(['g++', '-std=gnu++11', '-O2', '-DHOST', '-I', os.path.join(HOST, 'stubs'), '-include', os.path.join(HOST, 'stubs', 'Arduino.h'),
                           '-I', os.path.join(ROOT, 'src')] + srcs + ['-o', exe])
    subprocess.check_call([exe], cwd=HOST)
    names = frame_names()
    for i, n in enumerate(names):
        ppm = os.path.join(ROOT, 'tools', 'art', 'cast', '%02d.ppm' % i)
        im = Image.open(ppm).convert('RGBA')
        px = im.load()
        for y in range(im.size[1]):
            for x in range(im.size[0]):
                if px[x, y][:3] == (255, 0, 255): px[x, y] = (0, 0, 0, 0)
        im.save(os.path.join(CAST, '%02d_%s.png' % (i, n)))
        os.remove(ppm)
    print('exported %d frames to %s' % (len(names), CAST))

def wizard():
    """Cut Orrin's idle and casting frames from the reference sheet (its art pixel is ~3 sheet pixels)."""
    os.makedirs(CAST, exist_ok=True)
    im = Image.open(SHEET).convert('RGB'); px = im.load()
    bg = (189, 201, 215)
    isbg = lambda c: abs(c[0] - bg[0]) + abs(c[1] - bg[1]) + abs(c[2] - bg[2]) < 70
    boxes = {0: (694, 779, 25, 190), 1: (176, 280, 380, 555)}           # IDLE_FRONT, SPELL_CASTING
    names = frame_names()
    for fid, (x0, x1, y0, y1) in boxes.items():
        rows = [y for y in range(y0, y1) if any(not isbg(px[x, y]) for x in range(x0, x1))]
        cols = [x for x in range(x0, x1) if any(not isbg(px[x, y]) for y in range(y0, y1))]
        ya, yb, xa, xb = rows[0], rows[-1] + 1, cols[0], cols[-1] + 1
        k = 3.0
        w, h = int((xb - xa + k - 1) // k), int((yb - ya + k - 1) // k)
        out = Image.new('RGBA', (w, h), (0, 0, 0, 0)); q = out.load()
        for j in range(h):
            for i in range(w):
                samp = [px[int(xa + i * k + dx), int(ya + j * k + dy)] for dy in range(3) for dx in range(3)
                        if xa + i * k + dx < xb and ya + j * k + dy < yb]
                fg = [c for c in samp if not isbg(c)]
                if len(fg) * 2 < len(samp): continue
                fg.sort(key=lambda c: c[0] * 0.3 + c[1] * 0.59 + c[2] * 0.11)
                c = fg[len(fg) // 2]
                q[i, j] = (c[0], c[1], c[2], 255)
        for old in glob.glob(os.path.join(CAST, '%02d_*.png' % fid)): os.remove(old)
        out.save(os.path.join(CAST, '%02d_%s.png' % (fid, names[fid])))
    print('cut Orrin from the sheet into', CAST)

def pack(out):
    names = frame_names()
    files = sorted(glob.glob(os.path.join(CAST, '*.png')))
    if not files: sys.exit('nothing in %s: run export (and/or wizard) first' % CAST)
    frames = []
    for f in files:
        m = re.match(r'(\d+)_', os.path.basename(f))
        if not m: continue
        fid = int(m.group(1))
        if fid >= len(names): print('skip', f, '(no such frame id)'); continue
        im = Image.open(f).convert('RGBA')
        if im.size[0] > 96 or im.size[1] > 96: sys.exit('%s is bigger than 96x96' % f)
        frames.append((fid, im))
    # one colour table for the whole pack (<= 255): quantise everything together if there are more
    opaque = [(im.getpixel((x, y))[:3]) for _, im in frames for y in range(im.size[1]) for x in range(im.size[0])
              if im.getpixel((x, y))[3] >= 128 and im.getpixel((x, y))[:3] != (255, 0, 255)]
    colours = sorted(set(opaque))
    remap = {c: c for c in colours}
    if len(colours) > 255:
        strip = Image.new('RGB', (len(opaque), 1)); strip.putdata(opaque)
        pal = strip.quantize(colors=255, method=Image.Quantize.MEDIANCUT)
        lut = pal.getpalette()[:255 * 3]
        table = [tuple(lut[i * 3:i * 3 + 3]) for i in range(255)]
        qd = list(pal.getdata())
        for c, qi in zip(opaque, qd): remap[c] = table[qi]
        colours = sorted(set(remap.values()))
    index = {c: i + 1 for i, c in enumerate(colours)}
    data = bytearray(b'RMA1')
    data.append(len(colours))
    for c in colours: data += bytes(c)
    data.append(len(frames))
    for fid, im in frames:
        w, h = im.size
        data += bytes([fid, w, h, int(ppm_for(names[fid]) * 4)])
        for y in range(h):
            for x in range(w):
                r, g, b, a = im.getpixel((x, y))
                data.append(0 if a < 128 or (r, g, b) == (255, 0, 255) else index[remap[(r, g, b)]])
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'wb').write(data)
    print('packed %d frames, %d colours, %d bytes -> %s' % (len(frames), len(colours), len(data), out))
    print('copy it to the SD card as /rogue/art/actors.rma')

def preview(packfile):
    exe = '/tmp/rm_actorsheet'
    if not os.path.exists(exe): export()
    subprocess.check_call([exe] + ([os.path.abspath(packfile)] if packfile else []), cwd=HOST)
    Image.open(os.path.join(HOST, 'snaps', 'actors.ppm')).save(os.path.join(ROOT, 'tools', 'art', 'cast_preview.png'))
    for f in glob.glob(os.path.join(ROOT, 'tools', 'art', 'cast', '*.ppm')): os.remove(f)
    print('preview -> tools/art/cast_preview.png')

if __name__ == '__main__':
    cmd = sys.argv[1] if len(sys.argv) > 1 else 'help'
    if cmd == 'export': export()
    elif cmd == 'wizard': wizard()
    elif cmd == 'pack': pack(sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, 'sdcard_pack', 'rogue', 'art', 'actors.rma'))
    elif cmd == 'preview': preview(sys.argv[2] if len(sys.argv) > 2 else None)
    else: print(__doc__)
