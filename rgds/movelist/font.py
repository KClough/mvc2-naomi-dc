#!/usr/bin/env python3
"""font.py: the letters' outlines out of the two free fonts in font/ -> ports/port/sdl/movelist_font.inc. Only needed again when a font is changed.
Each letter: its advance, its number of outlines, and for each of those its number of points and the points: x * 2 + (1 on the line), y."""
import os, struct
H = os.path.dirname(os.path.abspath(__file__))
CHARS = [chr(c) for c in range(32, 127)] + ['α', 'β', 'γ']

class Font:
    def __init__(s, name):
        s.b = b = open(f'{H}/font/{name}', 'rb').read()
        s.t = {b[12+16*i:16+16*i].decode(): struct.unpack('>I', b[20+16*i:24+16*i])[0] for i in range(s.u16(4))}
        s.long = s.u16(s.t['head'] + 50); s.nh = s.u16(s.t['hhea'] + 34); s.cmap = {}
        for i in range(s.u16(s.t['cmap'] + 2)):
            o = s.t['cmap'] + struct.unpack('>I', b[s.t['cmap']+8+8*i:s.t['cmap']+12+8*i])[0]
            if s.u16(o) != 4: continue
            n = s.u16(o + 6) // 2
            for k in range(n):
                end, start, d, r = (s.u16(o + 14 + 2*k + x) for x in (0, 2*n + 2, 4*n + 2, 6*n + 2))
                for c in range(start, min(end, 0xFFFE) + 1):
                    g = (c + d) & 0xFFFF if r == 0 else s.u16(o + 16 + 6*n + 2*k + r + 2*(c - start))
                    if g: s.cmap[c] = g if r == 0 else (g + d) & 0xFFFF
    def u16(s, o): return struct.unpack('>H', s.b[o:o+2])[0]
    def s16(s, o): return struct.unpack('>h', s.b[o:o+2])[0]
    def advance(s, g): return s.u16(s.t['hmtx'] + 4*min(g, s.nh - 1))
    def outlines(s, g):
        l = s.t['loca']
        a, e = ((struct.unpack('>I', s.b[l+4*k:l+4*k+4])[0] if s.long else 2*s.u16(l + 2*k)) for k in (g, g + 1))
        if a == e: return []
        o = s.t['glyf'] + a; n = s.s16(o); out = []
        if n < 0:                       # made of other letters
            o += 10
            while True:
                fl, g2 = s.u16(o), s.u16(o + 2); o += 4
                if fl & 1: dx, dy = s.s16(o), s.s16(o + 2); o += 4
                else: dx, dy = struct.unpack('bb', s.b[o:o+2]); o += 2
                assert fl & 2 and not fl & 0xC8, 'a part that is turned or scaled'
                out += [[(x + dx, y + dy, on) for x, y, on in c] for c in s.outlines(g2)]
                if not fl & 0x20: return out
        ends = [s.u16(o + 10 + 2*i) for i in range(n)]; p = o + 10 + 2*n; p += 2 + s.u16(p); m = ends[-1] + 1; fl = []
        while len(fl) < m:
            f = s.b[p]; p += 1; fl.append(f)
            if f & 8: fl += [f] * s.b[p]; p += 1
        co = []
        for short, same in ((2, 16), (4, 32)):
            v, r = 0, []
            for f in fl:
                if f & short: v += s.b[p] if f & same else -s.b[p]; p += 1
                elif not f & same: v += s.s16(p); p += 2
                r.append(v)
            co.append(r)
        k = 0
        for e in ends: out.append([(co[0][i], co[1][i], fl[i] & 1) for i in range(k, e + 1)]); k = e + 1
        return out

def table(out, name, ttf, other=None):
    f = Font(ttf); data = []; at = []
    for c in CHARS:
        q, sx, sy = f, 1, 1
        if ord(c) not in f.cmap: q, sx, sy = other
        g = q.cmap[ord(c)]; o = q.outlines(g)
        at.append(len(data)); data += [round(q.advance(g) * sx), len(o)]
        for l in o:
            data.append(len(l))
            for x, y, on in l: data += [round(x * sx) * 2 + on, round(y * sy)]
    assert max(map(abs, data)) < 32768 and len(data) < 65536
    out.write(f'static const unsigned short {name.split("_")[0]}_at[98] = {{ {",".join(map(str, at))} }};\nstatic const short {name}[] = {{\n')
    for i in range(0, len(data), 40): out.write(','.join(map(str, data[i:i+40])) + ',\n')
    out.write('};\n')

with open(f'{H}/../../ports/port/sdl/movelist_font.inc', 'w') as out:
    out.write('/* made by rgds/movelist/font.py: letter outlines, 2048 to the em, of Anton (Copyright 2020 The Anton Project Authors) and\n'
              ' * Liberation Sans Bold (Copyright 2010 Google Corporation, 2012 Red Hat, Inc.). Both under the SIL Open Font License 1.1:\n'
              ' * rgds/movelist/font/Anton-OFL.txt and LiberationSans-OFL.txt */\n')
    table(out, 'anton', 'Anton-Regular.ttf', (Font('LiberationSans-Bold.ttf'), 0.92, 1.1))     # Anton has no Greek
    table(out, 'sans_data', 'LiberationSans-Bold.ttf')
