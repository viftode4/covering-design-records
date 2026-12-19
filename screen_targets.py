#!/usr/bin/env python3
"""Screen coveringrepository.com CSV exports to rank prime C++ local search targets."""

import argparse
import glob
import json
import math
import os
import sys


def schonheim_lb(v: int, k: int, t: int) -> int:
    b = 1
    for i in range(t):
        vi = v - (t - 1 - i)
        ki = k - (t - 1 - i)
        b = (vi * b + ki - 1) // ki
    return b


def lottery_vol_lb(v: int, k: int, t: int, m: int) -> int:
    nm = math.comb(v, m)
    cov = sum(
        math.comb(k, j) * math.comb(v - k, m - j)
        for j in range(t, min(k, m) + 1)
    )
    return (nm + cov - 1) // cov if cov > 0 else 0


def load_csvs(paths):
    best = {}
    total_rows = 0
    for p in paths:
        if not os.path.isfile(p):
            continue
        with open(p, "r", encoding="utf-8-sig") as f:
            for line in f:
                s = line.strip()
                if not s or s.startswith("#"):
                    continue
                parts = [x.strip() for x in s.split(",")]
                if len(parts) < 5:
                    continue
                try:
                    v, k, t, m, b = (int(parts[i]) for i in range(5))
                except ValueError:
                    continue
                total_rows += 1
                key = (v, k, t, m)
                if key not in best or b < best[key]:
                    best[key] = b
    return best, total_rows


def main():
    ap = argparse.ArgumentParser(description="Screen coveringrepository.com CSV exports")
    ap.add_argument("csvs", nargs="*", help="CSV files (default: cr_table*.csv, export*.csv)")
    ap.add_argument("--max-v", type=int, default=64, help="Max v for uint64_t bitmask solver")
    ap.add_argument("--max-nm", type=int, default=2_000_000, help="Max C(v,m) for RAM/L3 budget")
    ap.add_argument("--max-b", type=int, default=2_500, help="Max current block count")
    ap.add_argument("--top", type=int, default=30, help="Top N rows to display per category")
    ap.add_argument("--out-json", default="targets_wave1.json", help="Output JSON target queue")
    args = ap.parse_args()

    paths = args.csvs
    if not paths:
        paths = sorted(set(glob.glob("cr_table*.csv") + glob.glob("export*.csv")))
    if not paths:
        print("No CSV files found (expected cr_table*.csv or export*.csv).", file=sys.stderr)
        sys.exit(1)

    best, total_rows = load_csvs(paths)
    print(f"Loaded {total_rows} rows ({len(best)} unique entries) from: {', '.join(paths)}")

    wave1 = []
    wave2 = []
    other_lotto = []

    for (v, k, t, m), b in best.items():
        if v > args.max_v or b > args.max_b or b <= 2:
            continue
        if m == t + 1:
            nm = math.comb(v, m)
            nt = math.comb(v, t)
            if nm > args.max_nm:
                continue
            lb = lottery_vol_lb(v, k, t, m)
            mem_mb = (nm * 8 + nt * 4) / 1e6
            eval_ops = math.comb(k, t - 1) + math.comb(k, t)
            commit_ops = 2 * math.comb(k - 1, t - 1) * max(0, v - k - 1)
            ratio = b / lb if lb > 0 else 0.0
            wave1.append({
                "v": v, "k": k, "t": t, "m": m, "b_cur": b, "b_target": b - 1,
                "lb": lb, "ratio": round(ratio, 3), "nm": nm, "nt": nt,
                "mem_mb": round(mem_mb, 2), "eval_ops": eval_ops, "commit_ops": commit_ops,
            })
        elif m == t:
            nt = math.comb(v, t)
            if nt > args.max_nm:
                continue
            lb = schonheim_lb(v, k, t)
            if b <= lb:
                continue
            mem_mb = (nt * 8) / 1e6
            eval_ops = math.comb(k, t - 1)
            ratio = b / lb if lb > 0 else 0.0
            wave2.append({
                "v": v, "k": k, "t": t, "m": m, "b_cur": b, "b_target": b - 1,
                "lb": lb, "ratio": round(ratio, 3), "nm": nt, "nt": nt,
                "mem_mb": round(mem_mb, 2), "eval_ops": eval_ops,
            })
        elif m > t + 1:
            nm = math.comb(v, m)
            if nm <= args.max_nm:
                lb = lottery_vol_lb(v, k, t, m)
                ratio = b / lb if lb > 0 else 0.0
                other_lotto.append({
                    "v": v, "k": k, "t": t, "m": m, "b_cur": b, "b_target": b - 1,
                    "lb": lb, "ratio": round(ratio, 3), "nm": nm,
                })

    # Rank Wave 1 by high slack ratio and fast L3 footprint
    wave1.sort(key=lambda r: (-r["ratio"], r["mem_mb"], r["b_cur"]))
    wave2.sort(key=lambda r: (-r["ratio"], r["mem_mb"], r["b_cur"]))

    print(f"\n=== WAVE 1: Lottery m = t + 1 (v<={args.max_v}, C(v,m)<={args.max_nm:,}, b<={args.max_b}) [{len(wave1)} matched] ===")
    print(f"{'Param':16s} {'b_cur':>6s} {'volLB':>6s} {'Ratio':>6s} {'C(v,m)':>10s} {'MemMB':>6s} {'Eval':>5s} {'Commit':>7s}")
    for r in wave1[:args.top]:
        p = f"C({r['v']},{r['k']},{r['t']},{r['m']})"
        print(f"{p:16s} {r['b_cur']:6d} {r['lb']:6d} {r['ratio']:6.3f} {r['nm']:10,d} {r['mem_mb']:6.2f} {r['eval_ops']:5d} {r['commit_ops']:7d}")

    print(f"\n=== WAVE 2: Plain m = t (v<={args.max_v}, C(v,t)<={args.max_nm:,}, b<={args.max_b}) [{len(wave2)} matched] ===")
    print(f"{'Param':16s} {'b_cur':>6s} {'SchLB':>6s} {'Ratio':>6s} {'C(v,t)':>10s} {'MemMB':>6s} {'Eval':>5s}")
    for r in wave2[:args.top]:
        p = f"C({r['v']},{r['k']},{r['t']})"
        print(f"{p:16s} {r['b_cur']:6d} {r['lb']:6d} {r['ratio']:6.3f} {r['nm']:10,d} {r['mem_mb']:6.2f} {r['eval_ops']:5d}")

    if len(wave1) < 5 and total_rows == 500:
        print("\n[TIP] Detected 500-row default export (Latest Improvements slice on systems.aspx).")
        print("      To pull full Wave 1A/1B slices, filter systems.aspx by:")
        print("        1) K=7, T=3, M=4 -> 'v,k,t,m,b to csv' -> save as export_k7_t3_m4.csv")
        print("        2) K=8, T=3, M=4 -> 'v,k,t,m,b to csv' -> save as export_k8_t3_m4.csv")
        print("        3) K=7, T=4, M=5 -> 'v,k,t,m,b to csv' -> save as export_k7_t4_m5.csv")
        print("      Then re-run screen_targets.py to auto-merge all CSVs.")

    with open(args.out_json, "w", encoding="utf-8") as f:
        json.dump({"wave1": wave1, "wave2": wave2}, f, indent=2)
    print(f"\nSaved {len(wave1)} Wave-1 and {len(wave2)} Wave-2 targets to {args.out_json}")


if __name__ == "__main__":
    main()
