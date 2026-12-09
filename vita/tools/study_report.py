#!/usr/bin/env python3
"""Performance study report from tww.log (03.06).

Splits the log into its 10-second windows (each starts at a vita-frames line), labels each with
the zone (last tev-location) and, during the STUDY TOUR, with its stop and window (vita-study),
and prints:
  1. the tour: per stop, the BASE numbers, what limits the frame, and the fps of each variant
     (no shadows, 75 % resolution, GX queue 2, extra draw buffer) against BASE;
  2. every zone played outside the tour (stage/room), same numbers averaged over its windows.

usage: study_report.py tww.log [--all] [--elf switchwaker-vita]
  --all: also list every window
  --elf: the build's ELF (out/elf-XX.YY/switchwaker-vita): names the game-thread draw packets
         (vita-cpu-packets vtables) per stop, with the load offset from vita-code-addr
"""
import bisect, collections, re, subprocess, sys

KV = re.compile(r'(\w+)=(-?[\d.]+)')


def parse(path):
    # A vita-frames line ends a window: the lines after it describe the 10 s that just ended,
    # while tev-location lines are written when the zone changes (during the next window).
    windows, cur, zone = [], None, ('?', -1)
    start_zone, seen = zone, set()
    for line in open(path, errors='ignore'):
        line = line.rstrip('\n')
        m = re.match(r'tev-location stage=(\S*) room=(-?\d+)', line)
        if m:
            zone = (m.group(1) or '?', int(m.group(2)))
            seen.add(zone)
            continue
        if line.startswith('vita-frames '):
            d = dict(KV.findall(line))
            cur = {'zone': zone, 'zones': seen | {start_zone},
                   'fps': int(d['presented']) / (int(d['elapsed_ms']) / 1000.0)}
            start_zone, seen = zone, set()
            windows.append(cur)
            continue
        if cur is None:
            continue
        m = re.match(r'vita-study stop=(\d+) name=(\S+) window=(\S+)', line)
        if m:
            # Labels the window that just ended: the one before this vita-frames block.
            if len(windows) >= 1:
                windows[-1]['study'] = (int(m.group(1)), m.group(2), m.group(3))
            continue
        key = line.split(' ', 1)[0]
        d = dict(KV.findall(line))
        if key == 'vita-phase-0.1ms':
            cur['frame'] = int(d['game']) / 10
            cur['draws'] = int(d['draws'])
        elif key == 'vita-thread-cpu-0.1ms':
            cur['game_cpu'] = int(d['game_run']) / 10
            cur['worker_cpu'] = int(d['worker_run']) / 10
        elif key == 'vita-gx-thread-0.1ms':
            cur['worker_busy'] = int(d['worker']) / 10
            cur['game_wait'] = int(d['game_wait']) / 10
        elif key == 'vita-render-thread-0.1ms':
            cur['render_busy'] = int(d['busy']) / 10
        elif key == 'vita-gxm-wait-ms':
            cur['gpu_wait'] = float(d.get('staging', 0)) + float(d.get('finish', 0))
        elif key == 'vita-cpu-packets-0.01ms':
            cur['packets'] = {int(a, 16): int(us) / 100 for a, us, n in re.findall(r'([0-9a-f]{8})=(\d+)/(\d+)', line)}
        elif key == 'vita-gpu-per-frame-x10':
            cur['scenes'] = int(d['scenes']) / 10
        elif key == 'vita-worker-phase-0.1ms(us/draws/native/fallback)':
            phases = {}
            for name, us, draws, native, fb in re.findall(r'(\w+)=(\d+)/(\d+)/(\d+)/(\d+)', line):
                phases[name] = int(us) / 10
            cur['phases'] = phases
    return windows


def verdict(w):
    frame = w.get('frame') or (1000.0 / w['fps'] if w['fps'] else 0)
    if not frame:
        return '?'
    parts = []
    if w.get('gpu_wait', 0) >= 0.15 * frame:
        parts.append('GPU')
    if w.get('worker_busy', 0) >= 0.85 * frame:
        parts.append('worker GX')
    if w.get('render_busy', 0) >= 0.85 * frame:
        parts.append('render')
    if w.get('game_cpu', 0) >= 0.8 * frame:
        parts.append('game CPU')
    return '+'.join(parts) or 'mixed'


def mean(ws, key):
    vals = [w[key] for w in ws if key in w]
    return sum(vals) / len(vals) if vals else float('nan')


def top_phases(ws, n=4):
    c = collections.Counter()
    for w in ws:
        for k, v in w.get('phases', {}).items():
            c[k] += v / len(ws)
    return ', '.join(f'{k} {v:.0f}' for k, v in c.most_common(n))


def row(name, ws):
    f = lambda k, fmt='{:.0f}': ('-' if mean(ws, k) != mean(ws, k) else fmt.format(mean(ws, k)))
    v = collections.Counter(verdict(w) for w in ws).most_common(1)[0][0]
    return (f"| {name} | {f('fps', '{:.1f}')} | {f('frame')} | {f('game_cpu')} | {f('game_wait')} | {f('worker_busy')} | "
            f"{f('worker_cpu')} | {f('render_busy')} | {f('gpu_wait')} | {f('scenes', '{:.1f}')} | {v} | {top_phases(ws)} |")


HEADER = ("| zone | fps | frame ms | game CPU | game waits | worker busy | worker CPU | render busy | GPU waits | "
          "scenes | limit | worker phases (ms) |\n|" + "---|" * 12)


def vtable_namer(elf, log):
    """Returns addr -> class name for the vtables in vita-cpu-packets, or None."""
    m = re.search(r'vita-code-addr tww_vita_study_tick=0x([0-9a-f]+)', open(log, errors='ignore').read())
    if not m:
        return None
    nm = subprocess.run(['arm-vita-eabi-nm', elf], capture_output=True, text=True).stdout.splitlines()
    tick = [int(l.split()[0], 16) for l in nm if l.endswith(' tww_vita_study_tick')]
    if not tick:
        return None
    offset = (int(m.group(1), 16) & ~1) - (tick[0] & ~1)
    vt = sorted((int(l.split()[0], 16), l.split()[2]) for l in nm if ' _ZTV' in l)
    keys = [a for a, _ in vt]
    cache = {}

    def name(addr):
        if addr not in cache:
            i = bisect.bisect_right(keys, addr - offset) - 1
            raw = vt[i][1] if i >= 0 else hex(addr)
            out = subprocess.run(['c++filt', raw], capture_output=True, text=True).stdout.strip()
            cache[addr] = out.replace('vtable for ', '') or raw
        return cache[addr]
    return name


def main(argv):
    path = argv[0]
    windows = parse(path)
    namer = vtable_namer(argv[argv.index('--elf') + 1], path) if '--elf' in argv else None
    tour = collections.defaultdict(lambda: collections.defaultdict(list))
    names = {}
    free = collections.defaultdict(list)
    for w in windows:
        if 'study' in w:
            stop, name, kind = w['study']
            names[stop] = name
            if len(w['zones']) == 1:
                tour[stop][kind].append(w)
        elif len(w['zones']) == 1 and w['zone'][0] not in ('?', 'Name', 'sea_T'):
            free[w['zone']].append(w)

    if tour:
        print('## Study tour: BASE\n')
        print(HEADER)
        for stop in sorted(tour):
            base = tour[stop].get('base', [])
            if base:
                zone = base[0]['zone']
                print(row(f'{names[stop]} ({zone[0]} r{zone[1]})', base))
        print('\n## Study tour: fps of each change against BASE\n')
        kinds = ('no_profile', 'no_shadows', 'res75', 'queue2', 'extra_buffer')
        kinds = tuple(k for k in kinds if any(k in tour[s] for s in tour))
        labels = {'no_profile': 'no CPU profile', 'no_shadows': 'no shadows', 'res75': 'res 75 %',
                  'queue2': 'GX queue 2', 'extra_buffer': 'extra draw buffer'}
        print('| zone | base | ' + ' | '.join(labels[k] for k in kinds) + ' |\n|' + '---|' * (len(kinds) + 2))
        for stop in sorted(tour):
            base = tour[stop].get('base', [])
            if not base:
                continue
            b = mean(base, 'fps')
            cells = []
            for kind in kinds:
                ws = tour[stop].get(kind, [])
                cells.append(f'{mean(ws, "fps"):.1f} ({mean(ws, "fps") - b:+.1f})' if ws else '-')
            print(f'| {names[stop]} | {b:.1f} | ' + ' | '.join(cells) + ' |')

    if tour and namer:
        print('\n## Study tour: game-thread draw packets (ms per frame, BASE)\n')
        for stop in sorted(tour):
            base = tour[stop].get('base', [])
            c = collections.Counter()
            for w in base:
                for a, ms in w.get('packets', {}).items():
                    c[namer(a)] += ms / len(base)
            print(f'- {names[stop]}: ' + ', '.join(f'{k} {v:.1f}' for k, v in c.most_common(6)))

    if free:
        print('\n## Zones played (outside the tour)\n')
        print(HEADER)
        for zone in sorted(free, key=lambda z: -len(free[z])):
            print(row(f'{zone[0]} r{zone[1]} ({len(free[zone])}x10 s)', free[zone]))

    if '--all' in argv:
        print('\n## Every window\n')
        for i, w in enumerate(windows):
            print(i, w.get('study', ''), w['zone'], f"fps={w['fps']:.1f}", verdict(w))


if __name__ == '__main__':
    main(sys.argv[1:])
