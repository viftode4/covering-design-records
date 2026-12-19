#!/usr/bin/env python3
"""Plan instant HTTP-Range seed downloads from Zenodo 19735294 covers.json using ljcr_coverdata_2026.json.
Selects top un-swept, non-Wynand, exact b_ljcr == b_live C(v,k,t) targets with highest b_live / LB slack.
"""

import json
import math
import os


def schonheim_lb(v: int, k: int, t: int) -> int:
    b = 1
    for i in range(t):
        vi = v - (t - 1 - i)
        ki = k - (t - 1 - i)
        b = (vi * b + ki - 1) // ki
    return b


def main():
    cd = json.load(open("ljcr_coverdata_2026.json", encoding="utf-8"))
    actual_total = 4191522340

    # Load live VKT tables (min b)
    live = {}
    for p in ["CoveringRepositoryArchiveVKT.txt", "systems_T4_M4.csv", "systems_T5_M5.csv", "export.csv"]:
        if not os.path.isfile(p):
            continue
        with open(p, encoding="utf-8-sig") as f:
            for line in f:
                s = line.strip()
                if not s:
                    continue
                parts = [x.strip() for x in s.split(",")] if "," in s else s.split()
                if len(parts) < 5:
                    continue
                try:
                    v, k, t, m, b = (int(parts[i]) for i in range(5))
                except ValueError:
                    continue
                if m == t:
                    if (v, k, t) not in live or b < live[(v, k, t)]:
                        live[(v, k, t)] = b

    # Load Wynand van Staden excluded triples
    wynand = set()
    if os.path.isfile("exclude_wynand.txt"):
        with open("exclude_wynand.txt", encoding="utf-8") as f:
            for line in f:
                p = [x.strip() for x in line.strip().split(",")]
                if len(p) >= 3 and p[0].isdigit():
                    wynand.add((int(p[0]), int(p[1]), int(p[2])))

    # Compute exact file-order index & byte-offset estimates
    keys = list(cd.keys())
    raw_off = 2.0
    key_index = {}
    raw_meta = {}
    for idx, kname in enumerate(keys):
        v, k, t = (int(x) for x in kname[2:-1].split(","))
        b = int(cd[kname]["size"])
        avg_d = (min(v, 9) * 1.0 + max(0, v - 9) * 2.0) / v
        line_len = 4.0 + k * avg_d + (k - 1)
        entry_len = len(kname) + 9 + b * line_len
        key_index[kname] = idx
        raw_meta[kname] = (idx, raw_off, entry_len)
        raw_off += entry_len

    scale = actual_total / raw_off
    key_est = {kname: [idx, int(off * scale), int(elen * scale)] for kname, (idx, off, elen) in raw_meta.items()}

    # Screen top prime un-swept non-Wynand exact-match targets
    cands = []
    for kname, info in cd.items():
        v, k, t = (int(x) for x in kname[2:-1].split(","))
        if v > 64 or t < 4 or t > 7 or k <= t or k > 20:
            continue
        if (v, k, t) in wynand:
            continue
        b_live = live.get((v, k, t))
        b_ljcr = int(info["size"])
        if b_live is None or b_ljcr != b_live:
            continue
        if not (80 <= b_live <= 1200):
            continue
        nt = math.comb(v, t)
        if nt > 300_000:
            continue
        ckt1 = math.comb(k, t - 1)
        if ckt1 > 400:
            continue
        lb = max(schonheim_lb(v, k, t), int(info.get("low_bd", 0)))
        if b_live <= lb:
            continue
        imp = info["imps"][0] if info.get("imps") else [b_ljcr, "", "", ""]
        ts = str(imp[3])[:10]
        creator = str(imp[2])
        method = str(imp[1])
        idx, est_off, est_len = key_est[kname]
        cands.append({
            "key": kname, "idx": idx, "est_off": est_off, "est_len": est_len,
            "v": v, "k": k, "t": t, "b_live": b_live, "lb": lb,
            "ratio": round(b_live / lb, 4), "nt": nt, "ckt1": ckt1,
            "date": ts, "creator": creator, "method": method,
        })

    cands.sort(key=lambda r: (-r["ratio"], r["nt"]))
    top = cands[:35]

    print(f"Eligible exact non-Wynand LJCR targets: {len(cands)}; planning top {len(top)} Range downloads:")
    for i, r in enumerate(top[:20], 1):
        print(f"  {i:2d}. {r['key']:12s} b={r['b_live']:4d} LB={r['lb']:4d} ({r['ratio']:.3f}x) N_t={r['nt']:7,d} | {r['date']} | {r['method'][:24]}")

    with open("fetch_plan.json", "w", encoding="utf-8") as f:
        json.dump({"total_bytes": actual_total, "targets": top, "key_est": key_est}, f)
    print(f"Wrote fetch_plan.json ({len(top)} targets).")


if __name__ == "__main__":
    main()
