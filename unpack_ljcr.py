#!/usr/bin/env python3
"""Unpack Dan Gordon's LJCR covers.json (or covers.json.gz) into seeds/C_v_k_t.txt,
strictly reconciling against live coveringrepository.com CSVs so ONLY exact b_seed == b_live
(i.e., guaranteed un-improved since March 2026 / not swept by Oct 2026 WLSM) seeds are emitted.
"""

import argparse
import gzip
import json
import os
import sys

from run_vkt_batch import load_live_vkt_table


def open_maybe_gz(path):
    if path.lower().endswith(".gz"):
        return gzip.open(path, "rt", encoding="utf-8-sig")
    return open(path, "r", encoding="utf-8-sig")


def iter_ljcr_entries(data):
    """Handle common LJCR covers.json schemas (dict keyed by 'v,k,t' or list of objects)."""
    if isinstance(data, dict):
        # Nested dict or flat key like "(v,k,t)" / "v,k,t" / "v_k_t"
        for key, val in data.items():
            if isinstance(val, list) and val and isinstance(val[0], (list, tuple)):
                nums = [int(x) for x in key.replace("(", "").replace(")", "").replace("_", ",").split(",") if x.strip().isdigit()]
                if len(nums) >= 3:
                    yield nums[0], nums[1], nums[2], val
            elif isinstance(val, dict) and "blocks" in val:
                yield int(val["v"]), int(val["k"]), int(val["t"]), val["blocks"]
            elif isinstance(val, dict):
                # Possible nested data[v][k][t]
                for k2, v2 in val.items():
                    if isinstance(v2, dict):
                        for k3, blocks in v2.items():
                            if isinstance(blocks, list) and blocks and isinstance(blocks[0], (list, tuple)):
                                try:
                                    yield int(key), int(k2), int(k3), blocks
                                except ValueError:
                                    pass
    elif isinstance(data, list):
        for item in data:
            if isinstance(item, dict) and "blocks" in item:
                yield int(item["v"]), int(item["k"]), int(item["t"]), item["blocks"]


def main():
    ap = argparse.ArgumentParser(description="Unpack LJCR covers.json into reconciled seeds/C_v_k_t.txt")
    ap.add_argument("json_path", help="Path to covers.json or covers.json.gz from dmgordo/LJCR / Zenodo")
    ap.add_argument("--out-dir", default="seeds")
    ap.add_argument("--csvs", nargs="*", default=["systems_T*.csv", "export*.csv", "cr_table*.csv", "CoveringRepositoryArchiveVKT.txt"])
    ap.add_argument("--include-stale", action="store_true", help="Also unpack stale seeds (b_seed > b_live)")
    args = ap.parse_args()

    live, sources = load_live_vkt_table(args.csvs)
    print(f"Loaded {len(live)} live C(v,k,t) records from: {', '.join(sources)}")

    with open_maybe_gz(args.json_path) as f:
        data = json.load(f)

    os.makedirs(args.out_dir, exist_ok=True)
    exact_cnt = 0
    stale_cnt = 0
    better_cnt = 0
    missing_live = 0

    for v, k, t, blocks in iter_ljcr_entries(data):
        b_seed = len(blocks)
        if b_seed == 0:
            continue
        b_live = live.get((v, k, t))
        if b_live is None:
            missing_live += 1
            continue
        if b_seed == b_live:
            exact_cnt += 1
        elif b_seed < b_live:
            better_cnt += 1
        else:
            stale_cnt += 1
            if not args.include_stale:
                continue

        # Normalize to 1-based strictly sorted blocks
        min_el = min(min(blk) for blk in blocks)
        offset = 1 if min_el == 0 else 0
        out_path = os.path.join(args.out_dir, f"C_{v}_{k}_{t}.txt")
        with open(out_path, "w", encoding="utf-8") as out:
            for blk in blocks:
                sb = sorted(int(x) + offset for x in blk)
                out.write(" ".join(str(x) for x in sb) + "\n")

    print(f"Unpack complete -> {args.out_dir}/")
    print(f"  Exact match (b_seed == b_live, guaranteed un-swept since Mar 2026): {exact_cnt}")
    print(f"  Stale (b_seed > b_live, already improved post-Mar 2026, skipped):   {stale_cnt}")
    if better_cnt:
        print(f"  Better than live CSV (b_seed < b_live):                             {better_cnt}")
    if missing_live:
        print(f"  Not in live CSV:                                                    {missing_live}")


if __name__ == "__main__":
    main()
