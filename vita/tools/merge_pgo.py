#!/usr/bin/env python3
"""Merge an old PGO profile into a new one, function by function (03.92).

    merge_pgo.py <new dir> <old dir> <out dir>

Both hold .gcda files (GCC 15, arc counters only) for the same objects. The result has the
functions of the new build. A function whose id and both checksums are the same in the old
profile adds the old counts, scaled so the busiest old arc is no busier than the newest one;
the rest of the old profile belongs to code that has changed and is dropped.
"""
import os, struct, sys
OBJECT, FUNCTION, ARCS = 0xA1000000, 0x01000000, 0x01A10000

def read(path):
    data = open(path, 'rb').read()
    words = lambda at, n: struct.unpack_from('<%dI' % n, data, at)
    head, at = data[:16], 16
    assert head[:4] == b'adcg', path
    summary, functions, current = None, [], None
    while at + 8 <= len(data):
        tag, length = struct.unpack_from('<Ii', data, at)
        if tag == 0:
            break
        at += 8
        if tag == OBJECT:
            summary = words(at, 2)
        elif tag == FUNCTION:
            if length:
                current = [words(at, 3), None]
                functions.append(current)
        elif tag == ARCS:
            n = abs(length) // 8
            current[1] = [0] * n if length < 0 else list(struct.unpack_from('<%dq' % n, data, at))
        else:
            raise SystemExit('%s: unknown tag %08x' % (path, tag))
        at += max(length, 0)
    return head, summary, functions

def write(path, head, summary, functions):
    out = [head, struct.pack('<IiII', OBJECT, 8, *summary)]
    for key, arcs in functions:
        out.append(struct.pack('<Ii3I', FUNCTION, 12, *key))
        if arcs is not None:
            if any(arcs):
                out.append(struct.pack('<Ii%dq' % len(arcs), ARCS, 8 * len(arcs), *arcs))
            else:
                out.append(struct.pack('<Ii', ARCS, -8 * len(arcs)))
    out.append(struct.pack('<I', 0))
    open(path, 'wb').write(b''.join(out))

def main(new, old, out):
    os.makedirs(out, exist_ok=True)
    files = {n: read(os.path.join(new, n)) for n in sorted(os.listdir(new)) if n.endswith('.gcda')}
    before = {n: read(os.path.join(old, n)) for n in files if os.path.exists(os.path.join(old, n))}
    peak = lambda s: max(max(a) for _, _, fs in s.values() for _, a in fs if a)
    scale = min(1.0, peak(files) / peak(before))
    stats = dict(functions=0, trained_new=0, trained_old=0, only_old=0, old_dropped=0)
    for name, (head, summary, functions) in files.items():
        previous = {k: a for k, a in before[name][2]} if name in before else {}
        for f in functions:
            key, arcs = f
            stats['functions'] += 1
            was = previous.pop(key, None)
            fresh = bool(arcs and any(arcs))
            stats['trained_new'] += fresh
            if was and any(was) and arcs is not None and len(was) == len(arcs):
                stats['trained_old'] += 1
                stats['only_old'] += not fresh
                # rounded up: an arc that ran must not look as if it never did
                f[1] = [a + (max(1, int(b * scale)) if b else 0) for a, b in zip(arcs, was)]
        stats['old_dropped'] += sum(1 for a in previous.values() if a and any(a))
        write(os.path.join(out, name), head, summary, functions)
    print('%d files, %d with an old profile, old scale %.3f' % (len(files), len(before), scale), stats)

if __name__ == '__main__':
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
