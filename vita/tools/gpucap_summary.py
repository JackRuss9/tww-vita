#!/usr/bin/env python3
"""Sum several gpucap-N.csv captures (analyze_gpucap.py --json) into pass and draw-group shares.

usage: gpucap_summary.py "Name" 1-6 "Other" 7-9 ... [--dir DIR]
"""
import collections, json, os, subprocess, sys

def analyze(path):
    tool = os.path.join(os.path.dirname(os.path.abspath(__file__)), "analyze_gpucap.py")
    out = subprocess.run([sys.executable, tool, "--json", path], capture_output=True, text=True).stdout
    return json.loads(out) if out.strip() else None

def main(argv):
    directory = "."
    if "--dir" in argv:
        i = argv.index("--dir"); directory = argv[i + 1]; del argv[i:i + 2]
    for name, span in zip(argv[0::2], argv[1::2]):
        a, _, b = span.partition("-")
        passes, groups = collections.Counter(), collections.Counter()
        total = timed = draws = 0
        for n in range(int(a), int(b or a) + 1):
            d = analyze(os.path.join(directory, f"gpucap-{n}.csv"))
            if not d or not d.get("passes"):
                print(f"{name}: capture {n} has no timing"); continue
            names = {s["id"]: s["name"] for s in d["fragment_shaders"]}
            for p in d["passes"]:
                passes[p["name"]] += p["estimated_fragment_ms"] or 0
            for g in d["draw_groups"]:
                groups[(g["pass_name"], g["name"], names.get(g["fragment_shader_id"], ""))] += g["estimated_fragment_ms"] or 0
            total += d["summary"]["attributed_fragment_ms"] or 0
            timed += d["coverage"]["timed_draws"]; draws += d["capture"]["draws"]
        if not total:
            continue
        print(f"\n== {name} (captures {span}, timed draws {timed}/{draws})")
        print("  passes: " + ", ".join(f"{k} {100 * v / total:.0f}%" for k, v in passes.most_common() if v))
        for (p, g, s), v in groups.most_common(10):
            print(f"  {100 * v / total:5.1f}%  {p}/{g}  {s}")

if __name__ == "__main__":
    main(sys.argv[1:])
