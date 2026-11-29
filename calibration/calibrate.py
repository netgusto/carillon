#!/usr/bin/env python3
"""Carillon strike calibration: plan strikes, play them while recording, analyse the recording.

See CALIBRATION.md for the procedure and for what every number means.

    calibrate.py plan threshold|loud|travel|chords [options] > plan.json
    calibrate.py run plan.json OUT        # writes OUT.wav and OUT.json
    calibrate.py analyse threshold|loud|travel|chords OUT

Needs Python 3 with pyserial, the strike-test firmware (striketest/) on the board, and
parecord (PipeWire or PulseAudio) for the microphone. The analysis uses only the standard
library, and reads OUT.wav or OUT.flac (FLAC is decoded with gst-launch-1.0).
"""
import argparse, array, json, math, os, re, statistics as st, subprocess, sys, tempfile, time, wave

NAMES = ['C4', 'C#4', 'D4', 'D#4', 'E4', 'F4', 'F#4', 'G4', 'G#4', 'A4', 'A#4', 'B4', 'C5']
LEVELS = ['light', 'soft', 'loud']
HERE = os.path.dirname(os.path.abspath(__file__))
FIRMWARE = os.path.join(HERE, '..', 'carillon.ino')

# Chords used by "plan chords": every three-bell chord the tunes strike that has no unwired
# bell in it (2026: D4+F4+A#4), triads spread over the range including the slow bells, and
# the pairs the tunes use most.
CHORDS = [[2, 5, 10], [0, 4, 9], [3, 6, 11], [5, 9, 12], [4, 8, 11], [0, 3, 6],
          [8, 12], [5, 8], [0, 5], [2, 11], [3, 12]]


def nominal_hz(bell):
    """The bells sound two octaves above their names in the code (C4 bell rings near C6)."""
    return 261.6256 * 4 * 2 ** (bell / 12)


# ---------------------------------------------------------------------------------------------
# Firmware calibration table
# ---------------------------------------------------------------------------------------------
def firmware_calibration(path=FIRMWARE):
    """Read the per-level table from carillon.ino: pulses, travel times, chord stretch, lag, cap."""
    src = open(path).read()
    body = src[src.index('const LevelCalibration calibration'):]
    body = body[:body.index('};')]
    levels = []
    for m in re.finditer(r'\{\s*//[^\n]*\n\s*\{([^}]*)\},\s*\{([^}]*)\},\s*([0-9.]+)f?,\s*([0-9.]+)f?,\s*(-?\d+),\s*(\d+)\s*\}', body):
        levels.append(dict(pulse=[int(v) for v in m.group(1).split(',')],
                           impact=[int(v) for v in m.group(2).split(',')],
                           stretch=float(m.group(3)), stretch2=float(m.group(4)), lag=int(m.group(5)), cap=int(m.group(6))))
    if len(levels) != len(LEVELS):
        sys.exit('could not read the calibration table in ' + path)
    return dict(zip(LEVELS, levels))


# ---------------------------------------------------------------------------------------------
# Plans: a list of strikes {"bells": [[bell, microseconds], ...], "tag": str, "gap": seconds}
# ---------------------------------------------------------------------------------------------
def shuffled_rounds(items, reps, seed, bell_of):
    """reps rounds of items, each round shuffled so the same bell is never struck twice in a row."""
    import random
    rnd = random.Random(seed); out = []
    for _ in range(reps):
        left = list(items); rnd.shuffle(left)
        while left:
            # take the first remaining strike that is not on the bell just struck, preferring
            # the bell with the most strikes left so no bell is stranded at the end
            prev = bell_of(out[-1]) if out else None
            counts = {}
            for x in left:
                counts[bell_of(x)] = counts.get(bell_of(x), 0) + 1
            fits = [i for i, x in enumerate(left) if bell_of(x) != prev]
            if not fits:  # only the previous bell is left: cannot be avoided
                fits = list(range(len(left)))
            most = max(counts[bell_of(left[i])] for i in fits)
            i = next(i for i in fits if counts[bell_of(left[i])] == most)
            out.append(left.pop(i))
    return out


def plan(args):
    cal = firmware_calibration()
    bells = args.bells if args.bells else [b for b in range(13) if b not in args.skip]
    p = []
    if args.kind in ('threshold', 'loud'):
        lo, hi, step = (args.start or (5.5 if args.kind == 'threshold' else 11)), (args.stop or (14 if args.kind == 'threshold' else 19)), (args.step or (0.5 if args.kind == 'threshold' else 1))
        span = lambda a, z: [int(round((a + i * step) * 1000)) for i in range(int(round((z - a) / step)) + 1)]
        windows = {}  # bell -> its own range, e.g. --window 0:6-8.5 to sweep finely around a known threshold
        for w in args.window or []:
            b, r = w.split(':'); a, z = r.split('-'); windows[int(b)] = span(float(a), float(z))
        reps = args.reps or (4 if args.kind == 'threshold' else 3)
        gap = args.gap or (1.0 if args.kind == 'threshold' else 1.3)
        items = [(b, us) for b in bells for us in windows.get(b, span(lo, hi))]
        for b, us in shuffled_rounds(items, reps, args.seed, lambda x: x[0]):
            p.append(dict(bells=[[b, us]], tag='', gap=gap))
    elif args.kind == 'travel':
        for r in range(args.reps or 3):
            for b in (bells if r % 2 == 0 else bells[::-1]):
                for lv in LEVELS:
                    p.append(dict(bells=[[b, cal[lv]['pulse'][b]]], tag=lv, gap=args.gap or 1.0))
    elif args.kind == 'chords':
        levels = [args.level] if args.level else LEVELS
        stretches = args.stretch if args.stretch else None
        for lv in levels:  # solo references at the same level, in the same recording
            for r in range(3):
                for b in sorted({b for c in CHORDS for b in c if b in bells}):
                    p.append(dict(bells=[[b, cal[lv]['pulse'][b]]], tag=lv, gap=1.0))
        items = []
        for lv in levels:
            for c in CHORDS:
                c = [b for b in c if b in bells]
                if len(c) < 2:
                    continue
                for s in (stretches or ['firmware']):
                    items += [(lv, tuple(c), s)] * (args.reps or 2)
        import random
        random.Random(args.seed).shuffle(items)
        # consecutive chords share no bell where possible, so a note still ringing from the
        # chord before cannot hide a lost note
        ordered = []
        while items:
            prev = set(ordered[-1][1]) if ordered else set()
            i = next((k for k, it in enumerate(items) if not prev & set(it[1])), 0)
            ordered.append(items.pop(i))
        items = ordered
        for lv, c, s in items:
            k = len(c) - 1
            f = 1 + cal[lv]['stretch'] * k + cal[lv]['stretch2'] * k * k if s == 'firmware' else 1 + s * k
            p.append(dict(bells=[[b, min(int(cal[lv]['pulse'][b] * f), cal[lv]['cap'])] for b in c], tag=f'{lv}+{s:g}' if s != 'firmware' else f'{lv}+firmware', gap=args.gap or 2.0))
    print(json.dumps(p))
    total = sum(e['gap'] for e in p)
    print(f'{len(p)} strikes, {total / 60:.1f} minutes', file=sys.stderr)


# ---------------------------------------------------------------------------------------------
# Run: strike over USB while the microphone records
# ---------------------------------------------------------------------------------------------
def run(args):
    import serial
    strikes = json.load(open(args.plan))
    src = args.source or subprocess.check_output(['pactl', 'get-default-source']).decode().strip()
    s = None
    for _ in range(40):
        try:
            s = serial.Serial(); s.port = args.port; s.baudrate = 115200; s.dtr = False; s.rts = False; s.timeout = 0.5; s.open(); break
        except Exception:
            s = None; time.sleep(0.25)
    if s is None:
        sys.exit('cannot open ' + args.port)
    time.sleep(1.0); s.reset_input_buffer()
    rec = subprocess.Popen(['parecord', f'--device={src}', '--channels=1', '--rate=48000', '--format=s16le',
                            '--file-format=wav', args.out + '.wav'])
    t0 = time.monotonic(); time.sleep(1.0)
    log = []
    for e in strikes:
        ts = time.monotonic() - t0
        bells = e['bells']
        line = f's {bells[0][0]} {bells[0][1]}' if len(bells) == 1 else 'p ' + ' '.join(f'{b} {u}' for b, u in bells)
        s.write((line + '\n').encode()); s.flush()
        reply = s.readline().decode(errors='replace').strip()
        log.append(dict(bells=bells, tag=e.get('tag', ''), t=round(ts, 4), reply=reply))
        time.sleep(max(0.0, e['gap'] - (time.monotonic() - t0 - ts)))
    time.sleep(1.5)
    rec.terminate(); rec.wait()
    json.dump(log, open(args.out + '.json', 'w'))
    bad = [l for l in log if not l['reply'].startswith('ok')]
    print(f'{len(log)} strikes, {len(bad)} without an ok from the board', file=sys.stderr)


# ---------------------------------------------------------------------------------------------
# Analysis
# ---------------------------------------------------------------------------------------------
class Recording:
    def __init__(self, out):
        path = out + '.wav' if os.path.exists(out + '.wav') else out + '.flac'
        if path.endswith('.flac'):
            tmp = tempfile.NamedTemporaryFile(suffix='.wav', delete=False).name
            subprocess.check_call(['gst-launch-1.0', '-q', 'filesrc', f'location={path}', '!', 'flacparse', '!', 'flacdec', '!',
                                   'audioconvert', '!', 'audio/x-raw,format=S16LE,channels=1', '!', 'wavenc', '!', 'filesink', f'location={tmp}'])
            path = tmp
        w = wave.open(path); self.sr = w.getframerate()
        self.x = array.array('h', w.readframes(w.getnframes()))  # raw samples; seg() scales them
        self.log = load_log(out + '.json' if os.path.exists(out + '.json') else out + '.log.json')
        self.offset = self._host_offset()

    def seg(self, t0, t1):
        return [v / 32768 for v in self.x[max(0, int(t0 * self.sr)):int(t1 * self.sr)]]

    def power_db(self, seg, f):
        """Hann-windowed Goertzel power at f, in dB."""
        n = len(seg); k = 2 * math.cos(2 * math.pi * f / self.sr); s1 = s2 = 0.0
        for i, v in enumerate(seg):
            s = v * (0.5 - 0.5 * math.cos(2 * math.pi * i / (n - 1))) + k * s1 - s2; s2 = s1; s1 = s
        return 10 * math.log10((s1 * s1 + s2 * s2 - k * s1 * s2) / (n * n) + 1e-15)

    def click(self, t, half=0.045):
        """Impact time: first sample whose jump reaches half the largest jump near t."""
        i0 = int((t - half) * self.sr); i1 = int((t + half) * self.sr)
        d = [abs(self.x[j] - self.x[j - 1]) for j in range(i0, i1)]
        m = max(d)
        return (i0 + next(i for i, v in enumerate(d) if v >= 0.5 * m)) / self.sr

    def _host_offset(self):
        """Delay between the laptop's send time and the impact in the recording (median of the first strikes)."""
        offs = []
        for e in self.log[:15]:
            offs.append(self.click(e['t'], half=0.15) - e['t'])
        return st.median(offs)

    def impact(self, e):
        return self.click(e['t'] + self.offset)

    def tone(self, t, f):
        """Level of the bell's note just after the impact, and how far it rose above what rang before."""
        lv = self.power_db(self.seg(t + 0.02, t + 0.22), f)
        return lv, lv - self.power_db(self.seg(t - 0.25, t - 0.03), f)


def load_log(path):
    """Strike logs; also reads the first format used on 2026-11-29 ([cmd, a, us, host_s, reply])."""
    raw = json.load(open(path)); out = []
    for e in raw:
        if isinstance(e, dict):
            out.append(e); continue
        cmd, a, us, ts, reply = e
        if cmd == 's':
            bells = [[a, us]]
        elif cmd == 'm':
            bells = [[b, us] for b in range(13) if a >> b & 1]
        else:
            bells = [list(x) for x in a]
        out.append(dict(bells=bells, tag=str(us) if cmd == 'p' else '', t=ts, reply=reply))
    return out


def board_s(e):
    return int(e['reply'].split()[-1]) / 1e6


def bell_freqs(rec, strikes):
    """Each bell's actual note frequency, searched within 2% of nominal on its loudest strikes."""
    out = {}
    for b in sorted({e['bells'][0][0] for e in strikes}):
        f0 = nominal_hz(b); best = (-1e9, f0)
        for e in [e for e in strikes if e['bells'][0][0] == b][:12]:
            t = rec.impact(e); sg = rec.seg(t + 0.02, t + 0.25)
            for k in range(-20, 21, 2):
                p = rec.power_db(sg, f0 * (1 + k / 1000))
                if p > best[0]:
                    best = (p, f0 * (1 + k / 1000))
        out[b] = best[1]
    return out


def clock_fit(pairs):
    """Straight line from board seconds to recording seconds; the residual is the travel time."""
    n = len(pairs); mx = sum(p[0] for p in pairs) / n; my = sum(p[1] for p in pairs) / n
    b = sum((p[0] - mx) * (p[1] - my) for p in pairs) / sum((p[0] - mx) ** 2 for p in pairs)
    return lambda tb, t: (t - (my - b * mx + b * tb)) * 1000


def rang(lv, rise, top):
    """A strike rang if its note is within 40 dB of the bell's loudest and rose above what was
    ringing before it. 3 dB, not more: when the same bell was struck a second or two earlier its
    note is still sounding, and a real strike then adds only 4 to 20 dB, while a miss adds
    nothing (the earlier note decays). Plans should still keep strikes of one bell apart."""
    return rise > 3 and lv > top - 40


def analyse(args):
    rec = Recording(args.out)
    solo = [e for e in rec.log if len(e['bells']) == 1 and e['reply'].startswith('ok')]
    freqs = bell_freqs(rec, solo)
    rows = []
    for e in solo:
        b, us = e['bells'][0]; t = rec.impact(e); lv, rise = rec.tone(t, freqs[b])
        rows.append(dict(bell=b, us=us, tag=e['tag'], tb=board_s(e), t=t, lv=lv, rise=rise, e=e))
    top = {b: max(r['lv'] for r in rows if r['bell'] == b) for b in freqs}
    if args.kind == 'threshold':
        full = None
        if args.full:  # full tone from another recording made in the same place (same microphone level)
            other = Recording(args.full)
            os_ = [e for e in other.log if len(e['bells']) == 1 and e['reply'].startswith('ok')]
            of = bell_freqs(other, os_); full = {}
            for e in os_:
                b, us = e['bells'][0]
                if us >= 12000:
                    full.setdefault((b, us), []).append(other.tone(other.impact(e), of[b])[0])
            full = {b: max(st.median(v) for (bb, _), v in full.items() if bb == b) for b in of}
        analyse_threshold(rows, top, args, full)
    elif args.kind == 'loud':
        analyse_loud(rec, rows, freqs, top)
    elif args.kind == 'travel':
        analyse_travel(rows)
    elif args.kind == 'chords':
        analyse_chords(rec, rows, freqs, top)


def table(rows, value):
    """One line per bell, one column per pulse length; value(strikes) gives a number or a string."""
    pulses = sorted({r['us'] for r in rows})
    print('      ' + ''.join(f'{u / 1000:>7.1f}' for u in pulses))
    for b in sorted({r['bell'] for r in rows}):
        cells = []
        for u in pulses:
            v = [r for r in rows if r['bell'] == b and r['us'] == u]
            x = value(v) if v else '-'
            cells.append(f'{x:7.1f}' if isinstance(x, float) else f'{x:>7}')
        print(f'{NAMES[b]:5s} ' + ''.join(cells))


def analyse_threshold(rows, top, args, full_from=None):
    print('strikes that rang, per pulse length (ms)')
    table(rows, lambda v: f"{sum(rang(r['lv'], r['rise'], top[v[0]['bell']]) for r in v)}/{len(v)}")
    print('\nmedian note level (dB)')
    table(rows, lambda v: float(st.median(r['lv'] for r in v)))
    print('\nLIGHT: the lowest pulse that rang on every strike there and at every longer pulse.')
    print('SOFT suggestion: shortest pulse that rang on every strike there and at every longer pulse,'
          f' at least {args.margin} ms past the threshold, within {args.within} dB of the full tone'
          ' (median level at 12 ms and above, or the loudest measured)')
    for b in sorted(top):
        v = [r for r in rows if r['bell'] == b]; pulses = sorted({r['us'] for r in v})
        ok = [all(rang(r['lv'], r['rise'], top[b]) for r in v if r['us'] == u) for u in pulses]
        thr = next((pulses[i] for i in range(len(pulses)) if all(ok[i:])), None)
        med = {u: st.median(r['lv'] for r in v if r['us'] == u) for u in pulses}
        full = full_from[b] if full_from and b in full_from else max([med[u] for u in pulses if u >= 12000] or [max(med.values())])
        pick = None
        if thr is not None:
            pick = next((u for u in pulses if u >= thr + args.margin * 1000 and med[u] >= full - args.within), None)
        print(f'  {NAMES[b]:4s} rings every time from {thr / 1000 if thr else float("nan"):5.2f} ms (= LIGHT)'
              f' -> soft {pick / 1000 if pick else float("nan"):5.2f} ms')


def analyse_loud(rec, rows, freqs, top):
    for r in rows:
        t = r['t']; f = freqs[r['bell']]
        r['decay'] = r['lv'] - rec.power_db(rec.seg(t + 0.70, t + 1.00), f)
        x = rec.x
        hf = lambda a, b: 10 * math.log10(sum((x[j] - 2 * x[j - 1] + x[j - 2]) ** 2
                                              for j in range(int(a * rec.sr), int(b * rec.sr))) / ((b - a) * rec.sr * 32768 ** 2) + 1e-15)
        first = hf(t, t + 0.004)
        r['clack'] = r['lv'] - first
        r['second'] = max(hf(t + 0.006 + k * 0.002, t + 0.008 + k * 0.002) for k in range(37)) - first
    med = lambda key: (lambda v: float(st.median(r[key] for r in v)))
    print('note level (dB)'); table(rows, med('lv'))
    print('\ndies away: drop from 0.1 s to 0.85 s (dB). Larger than at shorter pulses = the striker damps the bell')
    table(rows, med('decay'))
    print('\nnote over clack (dB). Smaller = harsher'); table(rows, med('clack'))
    print('\nlater clack burst vs the impact (dB). Near 0 or above = a second hit or a rattle'); table(rows, med('second'))
    to_ms = clock_fit([(r['tb'], r['t']) for r in rows])
    for r in rows:
        r['travel'] = to_ms(r['tb'], r['t'])
    print('\nimpact time (ms, relative). Stops changing once the pulse outlasts the travel'); table(rows, med('travel'))
    print('\nLOUD suggestion: shortest pulse within 0.5 dB of the loudest, one step back if the next step drops more than 3 dB')
    for b in sorted(top):
        v = [r for r in rows if r['bell'] == b]; pulses = sorted({r['us'] for r in v})
        m = {u: st.median(r['lv'] for r in v if r['us'] == u) for u in pulses}
        peak = max(m.values()); i = next(i for i, u in enumerate(pulses) if m[u] >= peak - 0.5)
        if i + 1 < len(pulses) and m[pulses[i + 1]] < m[pulses[i]] - 3 and i > 0:
            i -= 1
        print(f'  {NAMES[b]:4s} loud {pulses[i] / 1000:4.1f} ms ({m[pulses[i]]:.1f} dB, peak {peak:.1f} dB)')


def analyse_travel(rows):
    to_ms = clock_fit([(r['tb'], r['t']) for r in rows])
    trav = {}
    for r in rows:
        trav.setdefault((r['bell'], r['tag']), []).append(to_ms(r['tb'], r['t']))
    lv_of = {(r['bell'], r['tag']): [] for r in rows}
    for r in rows:
        lv_of[(r['bell'], r['tag'])].append(r['lv'])
    med = {k: st.median(v) for k, v in trav.items()}
    base = min(med.values())
    print('impact time per level: ms after the fastest bell (spread over the strikes), and note level (dB)')
    for b in sorted({k[0] for k in med}):
        cells = []
        for lv in LEVELS:
            if (b, lv) in med:
                v = trav[(b, lv)]
                cells.append(f'{lv} {med[(b, lv)] - base:4.1f} ms (±{(max(v) - min(v)) / 2:.1f}) {st.median(lv_of[(b, lv)]):6.1f} dB')
        print(f'  {NAMES[b]:4s} ' + '   '.join(cells))
    print('\nimpactUs rows for carillon.ino (bells not measured: median of the level):')
    for lv in LEVELS:
        vals = {b: med[(b, lv)] - base for b in range(13) if (b, lv) in med}
        if not vals:
            continue  # this recording has no strikes at that level
        fill = st.median(vals.values())
        print(f'  {lv}: {{ ' + ', '.join(f'{int(round(vals.get(b, fill) * 10)) * 100:5d}' for b in range(13)) + ' },')


def analyse_chords(rec, rows, freqs, top):
    to_ms = clock_fit([(r['tb'], r['t']) for r in rows])
    alone = {}; trav = {}
    for r in rows:
        alone.setdefault((r['bell'], r['tag']), []).append(r['lv'])
        trav.setdefault((r['bell'], r['tag']), []).append(to_ms(r['tb'], r['t']))
    alone = {k: st.median(v) for k, v in alone.items()}; trav = {k: st.median(v) for k, v in trav.items()}
    groups = {}
    for e in rec.log:
        if len(e['bells']) < 2 or not e['reply'].startswith('ok'):
            continue
        lv, s = e['tag'].split('+') if '+' in e['tag'] else (e['tag'], '?')
        t = rec.impact(e); diffs = []
        for b, _ in e['bells']:
            l, _r = rec.tone(t, freqs[b]); diffs.append((b, l - alone[(b, lv)]))
        lag = to_ms(board_s(e), t) - min(trav[(b, lv)] for b, _ in e['bells'])
        groups.setdefault((lv, s, len(e['bells'])), []).append((tuple(b for b, _ in e['bells']), diffs, lag))
    print('chords: each bell against itself struck alone at that level (lost = more than 10 dB down),'
          ' and the first impact against the fastest of its bells alone')
    for (lv, s, n), v in sorted(groups.items()):
        d = [x for _, diffs, _ in v for _, x in diffs]
        lags = [lag for _, _, lag in v]
        print(f'  {lv} {n} bells, stretch {s}: median {st.median(d):+5.1f} dB, worst {min(d):+5.1f} dB, lost {sum(x < -10 for x in d)}/{len(d)},'
              f' first impact later by {st.median(lags):+4.1f} ms = {st.median(lags) / (n - 1):.1f} ms per extra bell')
    print('\nper chord (median over repeats, dB against alone):')
    per = {}
    for (lv, s, n), v in groups.items():
        for c, diffs, _ in v:
            per.setdefault((lv, c, s), []).append(diffs)
    for (lv, c, s), v in sorted(per.items()):
        cells = [f'{NAMES[b]} {st.median(d[i][1] for d in v):+5.1f}' for i, b in enumerate(c)]
        print(f'  {lv} stretch {s:5s} ' + '   '.join(cells))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('plan'); p.add_argument('kind', choices=['threshold', 'loud', 'travel', 'chords'])
    p.add_argument('--bells', type=int, nargs='*', help='bell numbers 0..12 (default: all but --skip)')
    p.add_argument('--skip', type=int, nargs='*', default=[], help='bells to leave out (not wired, broken)')
    p.add_argument('--start', type=float); p.add_argument('--stop', type=float); p.add_argument('--step', type=float)
    p.add_argument('--window', nargs='*', help='threshold/loud: per-bell range BELL:FROM-TO in ms, e.g. 0:6-8.5')
    p.add_argument('--reps', type=int); p.add_argument('--gap', type=float); p.add_argument('--seed', type=int, default=7)
    p.add_argument('--level', choices=LEVELS, help='chords: one level only')
    p.add_argument('--stretch', type=float, nargs='*', help='chords: stretches to compare (default: the firmware value)')
    r = sub.add_parser('run'); r.add_argument('plan'); r.add_argument('out')
    r.add_argument('--port', default='/dev/ttyACM0'); r.add_argument('--source', help='recording source (default: pactl default)')
    a = sub.add_parser('analyse'); a.add_argument('kind', choices=['threshold', 'loud', 'travel', 'chords']); a.add_argument('out')
    a.add_argument('--margin', type=float, default=1.5, help='threshold: ms past the threshold for SOFT')
    a.add_argument('--within', type=float, default=6.0, help='threshold: dB under the full tone for SOFT')
    a.add_argument('--full', help='threshold: take the full tone (12 ms and up) from this other recording')
    args = ap.parse_args()
    {'plan': plan, 'run': run, 'analyse': analyse}[args.cmd](args)


if __name__ == '__main__':
    main()
