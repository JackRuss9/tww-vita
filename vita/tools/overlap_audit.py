#!/usr/bin/env python3
"""What the actors' execute code and the painter both touch (03.93 DRAW OVERLAP).

    overlap_audit.py <switchwaker-vita ELF linked with -q>

Walks the direct calls (and function addresses taken) from every actor's execute method and from
mDoGph_Painter plus every packet draw method, and lists the writable globals both sides refer to,
the GX entry points the execute side reaches, and a call path to each. Virtual and table calls are
not followed: a list to read, not a proof.
"""
import bisect, collections, re, struct, subprocess, sys
from elftools.elf.elffile import ELFFile

path = sys.argv[1]
elf = ELFFile(open(path, 'rb'))
symtab = elf.get_section_by_name('.symtab')
secs = [(s['sh_addr'], s['sh_addr'] + s['sh_size'], s.name, s.data() if s['sh_type'] != 'SHT_NOBITS' else b'') for s in elf.iter_sections() if s['sh_flags'] & 2]
text = next(s for s in secs if s[2] == '.text')
funcs, objs = {}, {}
for s in symtab.iter_symbols():
    t, v = s['st_info']['type'], s['st_value']
    if t == 'STT_FUNC' and s['st_size']:
        funcs.setdefault(v & ~1, (s['st_size'], s.name))
    elif t == 'STT_OBJECT' and s['st_size']:
        objs.setdefault(v, (s['st_size'], s.name))
names = sorted({n for _, n in list(funcs.values()) + list(objs.values())})
dem = dict(zip(names, subprocess.run(['c++filt'], input='\n'.join(names), capture_output=True, text=True).stdout.split('\n')))
fa, oa = sorted(funcs), sorted(objs)

def func_at(a):
    i = bisect.bisect_right(fa, a) - 1
    return fa[i] if i >= 0 and a < fa[i] + funcs[fa[i]][0] else None

def obj_at(a):
    i = bisect.bisect_right(oa, a) - 1
    return oa[i] if i >= 0 and a < oa[i] + objs[oa[i]][0] else None

def h(a):
    return struct.unpack_from('<H', text[3], a - text[0])[0]

calls, refs = collections.defaultdict(set), collections.defaultdict(set)
half = {}
rel = elf.get_section_by_name('.rel.text')
for r in rel.iter_relocations():
    a, t = r['r_offset'], r['r_info_type']
    f = func_at(a)
    if f is None:
        continue
    if t in (10, 30):
        x, y = h(a), h(a + 2)
        s = x >> 10 & 1
        i1, i2 = 1 - ((y >> 13 & 1) ^ s), 1 - ((y >> 11 & 1) ^ s)
        off = (s << 24 | i1 << 23 | i2 << 22 | (x & 0x3ff) << 12 | (y & 0x7ff) << 1) - (s << 25)
        g = func_at(a + 4 + off)
        if g is not None and g != f:
            calls[f].add(g)
        continue
    if t in (47, 48):
        x, y = h(a), h(a + 2)
        imm = (x & 0xf) << 12 | (x >> 10 & 1) << 11 | (y >> 12 & 7) << 8 | (y & 0xff)
        reg = y >> 8 & 0xf
        if t == 47:
            half[f, reg] = imm
            continue
        if (f, reg) not in half:
            continue
        v = imm << 16 | half[f, reg]
    elif t == 2:
        v = struct.unpack_from('<I', text[3], a - text[0])[0]
    else:
        continue
    g = func_at(v & ~1) if v & 1 else None
    if g is not None:
        if g != f:
            calls[f].add(g)
    else:
        o = obj_at(v)
        if o is not None:
            refs[f].add(o)

def walk(roots):
    parent, todo = {r: None for r in roots}, list(roots)
    while todo:
        f = todo.pop(0)
        for g in calls[f]:
            if g not in parent:
                parent[g] = f
                todo.append(g)
    return parent

def nm(f):
    return re.sub(r'\(.*', '', dem.get(funcs[f][1], funcs[f][1]))

def route(parent, f, n=6):
    out = []
    while f is not None and len(out) < n:
        out.append(nm(f)); f = parent[f]
    return ' < '.join(out)

def is_exec(f):
    n = nm(f)
    return bool(re.search(r'(^da\w+_?Execute$|^\w+_Execute$|::_execute$|::execute$|^\w+_execute$)', n)) and not re.search(r'^(fapGm|fpc|fop|dScn|dKy|dMs|dMsg|dMeter|JPA|camera|dMenu|dComIfGp|dOvlp|dEvt|mDo|d(Grass|Tree|Wood|Flower))', n)

DRAW = re.compile(r'(packet\w*|Packet\w*|blur_c|shape|dDlst\w*|d2D\w*|_c)::draw$|^mDoGph_Painter$|^mDoGph_\w+|^drawAlphaBuffer|^dKyw?r?_draw\w*|^JPADraw\w*::exec\w*')
ex = walk([f for f in fa if is_exec(f)])
dr = walk([f for f in fa if DRAW.search(nm(f))])
wr = [(s[0], s[1]) for s in secs if s[2] in ('.data', '.bss')]
def writable(o):
    n = dem.get(objs[o][1], '')
    return any(a <= o < b for a, b in wr) and not re.match(r'(vtable|typeinfo|guard variable)', n)
if __name__ == '__main__':
    print('execute side', len(ex), 'functions; draw side', len(dr))
    by = collections.defaultdict(lambda: ([], []))
    for i, side in enumerate((ex, dr)):
        for f in side:
            for o in refs[f]:
                if writable(o):
                    by[o][i].append(f)
    both = {o: v for o, v in by.items() if v[0] and v[1]}
    print('shared writable globals', len(both))
    for o, (e, d) in sorted(both.items(), key=lambda kv: -len(kv[1][0])):
        print('%-60s %5d  exec %d (%s)  draw %d (%s)' % (dem.get(objs[o][1], objs[o][1])[:60], objs[o][0], len(e), ', '.join(sorted({nm(f) for f in e})[:3]), len(d), ', '.join(sorted({nm(f) for f in d})[:3])))
    print('\nGX reached from execute')
    for f in sorted(ex, key=nm):
        if re.match(r'^(GX(?!Init|Get|Peek)\w+|GD\w+|GXVita\w+|aurora_vita\w+)$', nm(f)):
            print('  ', route(ex, f))
