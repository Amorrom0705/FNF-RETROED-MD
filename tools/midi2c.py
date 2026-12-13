#!/usr/bin/env python3
"""Convierte assets/dad_battle.mid en src/song_data.c (PSG + chart).
Sin dependencias. Uso: python3 tools/midi2c.py assets/dad_battle.mid src/song_data.c"""
import struct, sys, math

def parse(path):
    d = open(path, 'rb').read()
    _, n, ppq = struct.unpack('>HHH', d[8:14])
    p, tempo, tracks = 14, 500000, []
    for _ in range(n):
        L = struct.unpack('>I', d[p+4:p+8])[0]
        tr = d[p+8:p+8+L]; p += 8 + L
        i = tick = rs = 0; name = ''; on = {}; notes = []
        while i < len(tr):
            v = 0
            while True:
                b = tr[i]; i += 1; v = (v << 7) | (b & 127)
                if not b & 128: break
            tick += v; s = tr[i]
            if s == 0xFF:
                ty, l = tr[i+1], tr[i+2]; dat = tr[i+3:i+3+l]; i += 3 + l
                if ty == 3: name = dat.decode('latin1')
                if ty == 0x51 and tick == 0: tempo = int.from_bytes(dat, 'big')
            elif s in (0xF0, 0xF7):
                l = tr[i+1]; i += 2 + l
            else:
                if s & 128: rs = s; i += 1
                else: s = rs
                k = s >> 4
                if k in (8, 9, 0xA, 0xB, 0xE):
                    a, b = tr[i], tr[i+1]; i += 2
                    if k == 9 and b > 0: on.setdefault(a, []).append(tick)
                    elif k == 8 or (k == 9 and b == 0):
                        if on.get(a): notes.append((on[a].pop(0), tick, a))
                else: i += 1
        tracks.append((name, sorted(notes)))
    ms = lambda t: int(round(t * tempo / ppq / 1000))
    return [(n, [(ms(a), ms(b), p) for a, b, p in nt]) for n, nt in tracks]

def mono(notes, lo=None):
    """Monofónico: nota más aguda por inicio; corta al empezar la siguiente."""
    best = {}
    for s, e, p in notes:
        if s not in best or p > best[s][1]: best[s] = (e, p)
    st = sorted(best)
    ev = []
    for i, s in enumerate(st):
        e, p = best[s]
        nxt = st[i+1] if i+1 < len(st) else None
        if nxt is not None and e > nxt: e = nxt
        if lo:
            while p < lo: p += 12
        ev.append((s, e, p))
    return ev

def events(mn):
    out = []
    for i, (s, e, p) in enumerate(mn):
        out.append((s, p))
        nxt = mn[i+1][0] if i+1 < len(mn) else None
        if nxt is None or e < nxt: out.append((e, 0))
    return out

def main(src, dst):
    T = dict(parse(src))
    lead = mono(T['8-Bit Square'])
    mid = mono(T['8-Bit Triangle'] + T['8-Bit Sawtooth'], 53)
    bass = mono(T['8-Bit Sine'], 46)
    drums = []
    for s, e, p in T['8-Bit Drum Kit']:
        kind = 0 if p <= 36 else (1 if p in (37, 38, 39, 40) else 2)
        drums.append((s, kind))
    drums.sort()
    # chart: melodía principal + (intro) acordes del canal medio
    first = lead[0][0]
    times = [s for s, _, _ in lead] + [s for s, _, _ in mid if s < first - 500]
    pitch = {}
    for s, _, p in lead: pitch[s] = p
    for s, _, p in mid:
        if s < first - 500: pitch[s] = p
    times = sorted(set(times))
    # carril por cuantiles de notas (reparto parejo; misma altura = mismo carril)
    allp = sorted(pitch[t] for t in times)
    lane_of = {}
    for p in sorted(set(allp)):
        lo, hi = allp.index(p), len(allp) - 1 - allp[::-1].index(p)
        lane_of[p] = min(3, ((lo + hi) // 2) * 4 // len(allp))
    chart = [(t, lane_of[pitch[t]]) for t in times]
    end_ms = max(e for _, e, _ in lead + mid + bass) + 1500
    def table(clk):
        t = []
        for m in range(128):
            f = 440.0 * 2 ** ((m - 69) / 12)
            t.append(max(1, min(1023, int(round(clk / (32 * f))))))
        return t
    o = ['/* GENERADO por tools/midi2c.py - no editar */', '#include "song_data.h"', '']
    for nm, tb in (('psg_div_ntsc', table(3579545)), ('psg_div_pal', table(3546895))):
        o.append('const u16 %s[128] = {%s};' % (nm, ','.join(map(str, tb))))
    for nm, ev in (('ch_lead', events(lead)), ('ch_mid', events(mid)), ('ch_bass', events(bass))):
        o.append('const SongEv %s[] = {%s};' % (nm, ','.join('{%d,%d}' % e for e in ev)))
        o.append('const u16 %s_len = %d;' % (nm, len(ev)))
    o.append('const SongEv ch_drum[] = {%s};' % ','.join('{%d,%d}' % e for e in drums))
    o.append('const u16 ch_drum_len = %d;' % len(drums))
    o.append('const SongEv chart[] = {%s};' % ','.join('{%d,%d}' % e for e in chart))
    o.append('const u16 chart_len = %d;' % len(chart))
    o.append('const u32 song_end_ms = %d;' % end_ms)
    open(dst, 'w').write('\n'.join(o) + '\n')
    print('chart', len(chart), 'notes; drums', len(drums), '; end', end_ms, 'ms')

main(sys.argv[1], sys.argv[2])
