#!/usr/bin/env python3
"""28-core strict CSV-reconciled warm-start / cold-start batch sweeper for cover_vkt.exe.

Enforces:
  1) Strict anti-fake-record reconciliation against live CSV tables (systems_*.csv, export*.csv, CoveringRepositoryArchiveVKT.txt).
     - Priority 1: Local seed files with b_seed == b_live (exact warm-start).
     - Stale seeds (b_seed > b_live): NEVER target b_seed - 1; either skip (default max_lag=0) or force b_target = b_live - 1.
     - Optional author/triple exclusion list (e.g. Wynand van Staden cells).
     - Hard filter: v <= 64, C(v,t) <= 300,000, b_live in [80, 1200], b_live > Schonheim LB, ranked by b_live / LB desc.
  2) Anti-homogenization 28-core warm-start:
     - 14 cores: diverse 1-block drop (topk pool / inverse-unique probability) + varied WLSM hyperparams.
     - 14 cores: LNS (drop 2-3 blocks, guided greedy refill) + varied WLSM/Metro/SA hyperparams.
  3) Hard stop-loss (default 6 min/cell) + 3-min early-abort if stuck at high min_uncov.
  4) Mandatory independent verify_cover.exe gate -> save to records/ -> seamless warm-start cascade shrink (b - 1).
"""

import argparse
import glob
import json
import math
import os
import queue
import re
import subprocess
import sys
import threading
import time
from datetime import datetime


RE_INIT = re.compile(r"\[INIT\].*init_u=(\d+)")
RE_PROG = re.compile(r"\[PROG\].*min_uncov=(\d+).*rate=([0-9.]+)/s")
RE_SOLVED = re.compile(r"\[SOLVED\]")
RE_STOP = re.compile(r"\[STOP\].*min_uncov=(\d+).*rate=([0-9.]+)/s")
RE_SEED_NAME = re.compile(r"(?:^|[^0-9])(\d+)[_\-,](\d+)[_\-,](\d+)(?:[^0-9]|$)")


def schonheim_lb(v: int, k: int, t: int) -> int:
    b = 1
    for i in range(t):
        vi = v - (t - 1 - i)
        ki = k - (t - 1 - i)
        b = (vi * b + ki - 1) // ki
    return b


def load_live_vkt_table(csv_patterns):
    """Merge all live CSV / VKT archive tables, keeping the minimum (most up-to-date) b per (v,k,t)."""
    live = {}
    sources = []
    paths = []
    for pat in csv_patterns:
        paths.extend(glob.glob(pat))
    for p in sorted(set(paths)):
        if not os.path.isfile(p):
            continue
        sources.append(p)
        with open(p, "r", encoding="utf-8-sig") as f:
            for line in f:
                s = line.strip()
                if not s or s.startswith("#"):
                    continue
                if "," in s:
                    parts = [x.strip() for x in s.split(",")]
                else:
                    parts = s.split()
                if len(parts) < 5:
                    continue
                try:
                    v, k, t, m, b = (int(parts[i]) for i in range(5))
                except ValueError:
                    continue
                if m != t:
                    continue
                key = (v, k, t)
                if key not in live or b < live[key]:
                    live[key] = b
    return live, sources


def load_exclude_triples(exclude_path: str, exclude_author: str):
    """Load optional excluded (v,k,t) triples from text/CSV (supports author filtering if column exists)."""
    excl = set()
    if not exclude_path or not os.path.isfile(exclude_path):
        return excl
    auth_low = exclude_author.lower().strip()
    with open(exclude_path, "r", encoding="utf-8-sig") as f:
        for line in f:
            s = line.strip()
            if not s or s.startswith("#"):
                continue
            if auth_low and ("," in s or "\t" in s):
                # If metadata line has author name, exclude only matching author (or plain v,k,t lines)
                parts = [x.strip() for x in (s.split("\t") if "\t" in s else s.split(","))]
                if len(parts) >= 3:
                    try:
                        v, k, t = int(parts[0]), int(parts[1]), int(parts[2])
                        if len(parts) == 3 or (auth_low in s.lower()):
                            excl.add((v, k, t))
                    except ValueError:
                        continue
            else:
                parts = re.split(r"[,\s]+", s)
                if len(parts) >= 3:
                    try:
                        excl.add((int(parts[0]), int(parts[1]), int(parts[2])))
                    except ValueError:
                        continue
    return excl


def count_blocks_and_k(txt_path: str):
    """Count exact valid blocks and block size k in a 1-based .txt cover file."""
    b_cnt = 0
    k_val = -1
    with open(txt_path, "r", encoding="utf-8-sig") as f:
        for line in f:
            s = line.strip()
            if not s or s.startswith("#") or s.startswith("//"):
                continue
            s = s.replace(",", " ").replace(";", " ").replace("\t", " ")
            toks = s.split()
            if not toks:
                continue
            try:
                _ = [int(x) for x in toks]
            except ValueError:
                continue
            if k_val < 0:
                k_val = len(toks)
            elif len(toks) != k_val:
                return -1, -1
            b_cnt += 1
    return b_cnt, k_val


def scan_seed_dir(seeds_dir: str):
    """Scan seeds_dir for local .txt covers and map (v,k,t) -> best (b_seed, path)."""
    seeds = {}
    if not seeds_dir or not os.path.isdir(seeds_dir):
        return seeds
    for root, _, files in os.walk(seeds_dir):
        for fn in files:
            if not fn.lower().endswith(".txt"):
                continue
            m = RE_SEED_NAME.search(fn)
            if not m:
                continue
            v, k, t = int(m.group(1)), int(m.group(2)), int(m.group(3))
            full = os.path.join(root, fn)
            b_seed, k_file = count_blocks_and_k(full)
            if b_seed <= 0 or k_file != k:
                continue
            key = (v, k, t)
            if key not in seeds or b_seed < seeds[key][0]:
                seeds[key] = (b_seed, full)
    return seeds


def make_vkt_profiles(n_workers: int, has_init: bool, base_seed: int, total_sec: float):
    """Build 28-core anti-homogenization portfolio for cover_vkt.exe.
    When has_init=True:
      - First half (14/28): diverse 1-block drop (topk / inverse-unique prob) + varied WLSM hyperparams.
      - Second half (14/28): LNS (drop 2-3 blocks, guided greedy refill) + varied WLSM/Metro/SA hyperparams.
    When has_init=False (cold start):
      - 18 WLSM + 6 Metro(SA->WLSM) + 4 SA with diverse hyperparams.
    """
    profiles = []
    wlsm_grid = [
        # (tenure, decay, sideways, batch, greedy, bump_every)
        # Note: high decay (20000-50000 or 0) avoids premature weight wiping!
        (7,  0,     3, 1, 128, True),
        (9,  50000, 4, 1, 128, True),
        (11, 30000, 5, 2, 128, True),
        (6,  0,     3, 1, 128, True),
        (14, 50000, 6, 2, 256, False),
        (8,  20000, 4, 1,  64, True),
        (12, 0,     5, 2, 128, False),
    ]
    drop_direct_grid = [
        # (drop_mode, drop_pool, drop_alpha)
        ("topk", 4,  2.0),
        ("topk", 8,  2.0),
        ("topk", 12, 2.0),
        ("topk", 20, 2.0),
        ("prob", 8,  1.5),
        ("prob", 8,  2.5),
        ("prob", 8,  4.0),
    ]

    half = n_workers // 2
    for wid in range(n_workers):
        seed = base_seed + wid * 10007 + 1
        ten, dec, sw, bat, gr, be = wlsm_grid[wid % len(wlsm_grid)]
        be_flag = ["--bump-every"] if be else []

        if has_init:
            if wid < half:
                # 14 cores: diverse 1-block direct drop (topk / prob) + RWLS/WLSM
                dm, dp, da = drop_direct_grid[wid % len(drop_direct_grid)]
                mode = "wlsm"
                tag = f"drop1:{dm}" + (":rwls" if be else "")
                args = [
                    "--mode", "wlsm",
                    "--tenure", str(ten),
                    "--decay", str(dec),
                    "--sideways", str(sw),
                    "--batch", str(bat),
                    "--drop-mode", dm,
                    "--drop-pool", str(dp),
                    "--drop-alpha", f"{da:.1f}",
                    "--lns-drop", "0",
                ] + be_flag
            else:
                # 14 cores: LNS (drop 2-3 blocks, guided greedy refill)
                j = wid - half
                lns_d = 2 if (j % 3 != 2) else 3
                dm = "prob" if (j % 2 == 0) else "topk"
                dp = [6, 10, 16, 24][j % 4]
                da = [1.5, 2.0, 3.0][j % 3]
                if j < 10:
                    mode = "wlsm"
                    tag = f"lns{lns_d}:wlsm" + (":rwls" if be else "")
                    args = [
                        "--mode", "wlsm",
                        "--tenure", str(ten),
                        "--decay", str(dec),
                        "--sideways", str(sw),
                        "--batch", str(bat),
                        "--greedy", str(gr),
                        "--lns-drop", str(lns_d),
                        "--drop-mode", dm,
                        "--drop-pool", str(dp),
                        "--drop-alpha", f"{da:.1f}",
                    ] + be_flag
                elif j < 13:
                    mode = "metro"
                    tag = f"lns{lns_d}:metro"
                    args = [
                        "--mode", "metro",
                        "--temp-start", str([3.0, 4.5, 6.0][j - 10]),
                        "--temp-end", "0.15",
                        "--cool-sec", f"{max(45.0, total_sec * 0.5):.1f}",
                        "--switch-u", str([30, 50, 80][j - 10]),
                        "--tenure", str(ten),
                        "--decay", str(dec),
                        "--greedy", str(gr),
                        "--lns-drop", str(lns_d),
                        "--drop-mode", dm,
                        "--drop-pool", str(dp),
                        "--drop-alpha", f"{da:.1f}",
                    ] + be_flag
                else:
                    mode = "sa"
                    tag = f"lns{lns_d}:sa"
                    args = [
                        "--mode", "sa",
                        "--temp-start", "3.5",
                        "--temp-end", "0.12",
                        "--cool-sec", f"{max(60.0, total_sec * 0.6):.1f}",
                        "--greedy", str(gr),
                        "--lns-drop", str(lns_d),
                        "--drop-mode", dm,
                        "--drop-pool", str(dp),
                        "--drop-alpha", f"{da:.1f}",
                    ]
        else:
            # Cold-start portfolio: 18 WLSM/RWLS + 6 Metro(->RWLS) + 4 SA
            r = wid % 14
            if r < 9:
                mode = "wlsm"
                tag = "cold:rwls" if be else "cold:wlsm"
                args = [
                    "--mode", "wlsm",
                    "--tenure", str(ten),
                    "--decay", str(dec),
                    "--sideways", str(sw),
                    "--batch", str(bat),
                    "--greedy", str(gr),
                ] + be_flag
            elif r < 12:
                mode = "metro"
                tag = "cold:metro"
                ts = [4.0, 6.0, 8.0][r - 9]
                args = [
                    "--mode", "metro",
                    "--temp-start", str(ts),
                    "--temp-end", "0.15",
                    "--cool-sec", f"{max(60.0, total_sec * 0.65):.1f}",
                    "--switch-u", str([40, 70, 100][r - 9]),
                    "--tenure", str(ten),
                    "--decay", str(dec),
                    "--greedy", str(gr),
                ] + be_flag
            else:
                mode = "sa"
                tag = "cold:sa"
                ts = [3.5, 5.0][r - 12]
                args = [
                    "--mode", "sa",
                    "--temp-start", str(ts),
                    "--temp-end", "0.12",
                    "--cool-sec", f"{max(60.0, total_sec * 0.7):.1f}",
                    "--greedy", str(gr),
                ]

        profiles.append({
            "wid": wid,
            "seed": seed,
            "mode": mode,
            "tag": tag,
            "use_init": has_init,
            "extra_args": args,
        })
    return profiles


def run_verifier(verifier_exe, sol_path, v, k, t, b):
    cmd = [verifier_exe, sol_path, str(v), str(k), str(t), "--expect-b", str(b)]
    res = subprocess.run(cmd, capture_output=True, text=True)
    out = (res.stdout + "\n" + res.stderr).strip()
    return res.returncode == 0, out


def hunt_vkt_single_b(
    solver_exe: str,
    verifier_exe: str,
    v: int, k: int, t: int, b_target: int, b_live: int,
    workers: int,
    hard_sec: float,
    early_sec: float,
    early_max_u: int,
    init_path: str,
    work_dir: str,
    records_dir: str,
    base_seed: int,
    report_sec: float = 15.0,
):
    os.makedirs(work_dir, exist_ok=True)
    os.makedirs(records_dir, exist_ok=True)
    has_init = bool(init_path and os.path.isfile(init_path))
    profiles = make_vkt_profiles(workers, has_init, base_seed, hard_sec)

    procs = []
    ev_q = queue.Queue()
    worker_state = {}

    def reader_thread(wid, proc):
        try:
            for line in iter(proc.stdout.readline, ""):
                ev_q.put((wid, line.rstrip()))
        finally:
            ev_q.put((wid, None))

    tag = f"C_{v}_{k}_{t}_b{b_target}"
    print(f"\n======================================================================", flush=True)
    print(f"[LAUNCH] C({v},{k},{t}) live={b_live} -> target={b_target} | workers={workers} | "
          f"hard={hard_sec/60:.1f}m early={early_sec/60:.1f}m (cut>{early_max_u}) | "
          f"init={'WARM:'+os.path.basename(init_path) if has_init else 'COLD'}", flush=True)
    print(f"======================================================================", flush=True)

    t0 = time.time()
    best_history = []  # list of (elapsed, best_u) for stagnation detection

    try:
        for prof in profiles:
            wid = prof["wid"]
            out_file = os.path.join(work_dir, f"{tag}_w{wid:02d}.txt")
            if os.path.exists(out_file):
                try:
                    os.remove(out_file)
                except OSError:
                    pass
            cmd = [
                solver_exe, str(v), str(k), str(t), str(b_target),
                "--seed", str(prof["seed"]),
                "--time", str(int(hard_sec + 20)),
                "--report-sec", "5",
                "--out", out_file,
            ] + prof["extra_args"]
            if prof["use_init"]:
                cmd += ["--init", init_path]

            p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, bufsize=1)
            procs.append((wid, p, out_file, prof))
            worker_state[wid] = {
                "min_u": 10**9,
                "rate": 0.0,
                "tag": prof["tag"],
                "alive": True,
                "out_file": out_file,
                "prof": prof,
            }
            threading.Thread(target=reader_thread, args=(wid, p), daemon=True).start()

        solved_info = None
        last_dash = t0
        deadline = t0 + hard_sec

        while True:
            now = time.time()
            try:
                while True:
                    wid, line = ev_q.get_nowait()
                    st = worker_state[wid]
                    if line is None:
                        st["alive"] = False
                        continue
                    if RE_SOLVED.search(line):
                        st["min_u"] = 0
                        print(f"  [HIT w{wid:02d}:{st['tag']}] {line}", flush=True)
                        solved_info = (wid, st["out_file"], st["prof"], line)
                        break
                    m_prog = RE_PROG.search(line)
                    if m_prog:
                        st["min_u"] = min(st["min_u"], int(m_prog.group(1)))
                        st["rate"] = float(m_prog.group(2))
                    else:
                        m_init = RE_INIT.search(line)
                        if m_init:
                            st["min_u"] = min(st["min_u"], int(m_init.group(1)))
                        else:
                            m_stop = RE_STOP.search(line)
                            if m_stop:
                                st["min_u"] = min(st["min_u"], int(m_stop.group(1)))
                                st["rate"] = float(m_stop.group(2))
            except queue.Empty:
                pass

            if solved_info is not None:
                break

            alive_cnt = sum(1 for st in worker_state.values() if st["alive"])
            if alive_cnt == 0:
                break

            elapsed = now - t0
            if now - last_dash >= report_sec:
                ranked = sorted([(st["min_u"], wid, st["tag"]) for wid, st in worker_state.items() if st["min_u"] < 10**9])
                agg_rate = sum(st["rate"] for st in worker_state.values() if st["alive"])
                if ranked:
                    best_u, best_w, best_tag = ranked[0]
                    top5 = [x[0] for x in ranked[:5]]
                    best_history.append((elapsed, best_u))
                    print(f"[t={elapsed:5.1f}s] C({v},{k},{t}) b={b_target} | alive={alive_cnt:2d} | "
                          f"best_u={best_u} (w{best_w:02d}:{best_tag}) | top5={top5} | agg_rate={agg_rate/1e6:.2f}M/s",
                          flush=True)
                last_dash = now

                # 3-min Early-Abort check: if stuck above early_max_u with < 8% drop in last 90s
                if early_sec > 0 and elapsed >= early_sec and best_history:
                    cur_best = best_history[-1][1]
                    if cur_best > early_max_u:
                        ref_u = None
                        for t_prev, u_prev in best_history:
                            if elapsed - t_prev >= 90.0:
                                ref_u = u_prev
                        if ref_u is not None and cur_best >= ref_u * 0.92:
                            print(f"[EARLY-ABORT] t={elapsed:.1f}s: best_u={cur_best} > {early_max_u} "
                                  f"and <8% drop over last 90s (from {ref_u}). Cutting losses.", flush=True)
                            break

            if now >= deadline:
                print(f"[STOP-LOSS] Reached hard deadline ({elapsed/60:.1f}m) without solve.", flush=True)
                break

            time.sleep(0.1)

        # Terminate all workers immediately
        for _, p, _, _ in procs:
            if p.poll() is None:
                try:
                    p.terminate()
                except OSError:
                    pass
        t_kill = time.time() + 3.0
        for _, p, _, _ in procs:
            try:
                p.wait(timeout=max(0.1, t_kill - time.time()))
            except subprocess.TimeoutExpired:
                try:
                    p.kill()
                except OSError:
                    pass

        if solved_info is not None:
            wid, out_file, prof, solve_line = solved_info
            elapsed = time.time() - t0
            print(f"[VERIFY] Running independent verify_cover.exe on {out_file} ...", flush=True)
            ok, v_out = run_verifier(verifier_exe, out_file, v, k, t, b_target)
            print(f"[VERIFY] {v_out}", flush=True)
            if not ok:
                print(f"[CRITICAL] Independent verifier REJECTED {out_file}!", flush=True)
                return None

            rec_file = os.path.join(records_dir, f"C_{v}_{k}_{t}_b{b_target}.txt")
            with open(out_file, "r", encoding="utf-8") as src, open(rec_file, "w", encoding="utf-8") as dst:
                dst.write(src.read())

            entry = {
                "timestamp": datetime.now().isoformat(timespec="seconds"),
                "v": v, "k": k, "t": t, "m": t,
                "b_live_before": b_live,
                "b_new": b_target,
                "improvement": b_live - b_target,
                "file": rec_file,
                "seed_init": init_path if has_init else None,
                "worker": wid,
                "tag": prof["tag"],
                "seed": prof["seed"],
                "elapsed_sec": round(elapsed, 2),
                "verifier": v_out,
                "solver_line": solve_line,
            }
            with open(os.path.join(records_dir, "verified_vkt_records.jsonl"), "a", encoding="utf-8") as lf:
                lf.write(json.dumps(entry, ensure_ascii=False) + "\n")

            print(f"*** VERIFIED WORLD RECORD SAVED: {rec_file} (live={b_live} -> new={b_target}, -{b_live-b_target}, t={elapsed:.1f}s) ***", flush=True)
            return rec_file

        ranked = sorted([st["min_u"] for st in worker_state.values() if st["min_u"] < 10**9])
        print(f"[SUMMARY] C({v},{k},{t}) b={b_target} NOT solved in {(time.time()-t0)/60:.1f}m | top5={ranked[:5]}", flush=True)
        return None
    finally:
        for _, p, _, _ in procs:
            if p.poll() is None:
                try:
                    p.kill()
                except OSError:
                    pass


def main():
    ap = argparse.ArgumentParser(description="Strict live-CSV reconciled 28-core batch sweeper for C(v,k,t)")
    ap.add_argument("--csvs", nargs="*", default=["systems_T*.csv", "export*.csv", "cr_table*.csv", "CoveringRepositoryArchiveVKT.txt"])
    ap.add_argument("--seeds-dir", default="seeds", help="Directory containing 1-based .txt seed covers")
    ap.add_argument("--exclude-file", default="", help="Optional CSV/txt listing excluded (v,k,t) or author metadata")
    ap.add_argument("--exclude-author", default="Wynand van Staden", help="Author substring to exclude if in exclude-file")
    ap.add_argument("--min-t", type=int, default=4)
    ap.add_argument("--max-t", type=int, default=7)
    ap.add_argument("--max-v", type=int, default=64)
    ap.add_argument("--max-nt", type=int, default=300_000)
    ap.add_argument("--max-ckt1", type=int, default=400, help="Max C(k, t-1) for fast single-pass evaluation")
    ap.add_argument("--min-b", type=int, default=80)
    ap.add_argument("--max-b", type=int, default=1200)
    ap.add_argument("--max-lag", type=int, default=0, help="Max allowed (b_seed - b_live) to use a stale seed (0 = exact match only)")
    ap.add_argument("--only-warm", action="store_true", help="Only run cells with verified local seed files")
    ap.add_argument("--workers", type=int, default=28)
    ap.add_argument("--probe-min", type=float, default=6.0, help="Hard stop-loss minutes per cell (5-8 min recommended)")
    ap.add_argument("--early-min", type=float, default=3.0, help="Early-abort check time in minutes (default 3)")
    ap.add_argument("--early-max-u", type=int, default=40, help="Early-abort threshold on min_uncov")
    ap.add_argument("--cascade-min", type=float, default=6.0, help="Minutes per b-1 cascade shrink after a hit")
    ap.add_argument("--limit", type=int, default=30, help="Max cells to sweep in this batch")
    ap.add_argument("--dry-run", action="store_true", help="Print reconciled target table only, do not launch")
    ap.add_argument("--seed", type=int, default=5000)
    ap.add_argument("--solver", default=os.path.join(".", "cover_vkt.exe"))
    ap.add_argument("--verifier", default=os.path.join(".", "verify_cover.exe"))
    ap.add_argument("--work-dir", default="runs_vkt")
    ap.add_argument("--records-dir", default="records")
    args = ap.parse_args()

    live, sources = load_live_vkt_table(args.csvs)
    if not live:
        print("ERROR: No live C(v,k,t) records loaded from CSVs.", file=sys.stderr)
        sys.exit(1)
    excl = load_exclude_triples(args.exclude_file, args.exclude_author)
    seeds = scan_seed_dir(args.seeds_dir)

    print(f"Loaded {len(live)} live C(v,k,t) entries from: {', '.join(sources)}")
    print(f"Scanned seeds dir '{args.seeds_dir}': found {len(seeds)} valid .txt seed files; excluded triples: {len(excl)}")

    targets = []
    stale_skipped = 0
    for (v, k, t), b_live in live.items():
        if (v, k, t) in excl:
            continue
        if v > args.max_v or t < args.min_t or t > args.max_t or k <= t or k > 24:
            continue
        if b_live < args.min_b or b_live > args.max_b:
            continue
        nt = math.comb(v, t)
        if nt > args.max_nt:
            continue
        ckt1 = math.comb(k, t - 1)
        if ckt1 > args.max_ckt1:
            continue
        lb = schonheim_lb(v, k, t)
        if b_live <= lb:
            continue

        seed_path = ""
        seed_status = "COLD"
        tier = 2  # 0=exact warm, 1=lagged warm, 2=cold
        if (v, k, t) in seeds:
            b_seed, sp = seeds[(v, k, t)]
            if b_seed == b_live:
                seed_path = sp
                seed_status = f"WARM(exact={b_seed})"
                tier = 0
            elif b_seed < b_live:
                # Local file already beats live CSV! Verify before trusting, treat as exact warm from b_seed
                seed_path = sp
                seed_status = f"WARM(better={b_seed}<live={b_live})"
                tier = 0
            else:
                lag = b_seed - b_live
                if lag <= args.max_lag:
                    seed_path = sp
                    seed_status = f"WARM(lag+{lag}->target={b_live-1})"
                    tier = 1
                else:
                    stale_skipped += 1
                    if args.only_warm:
                        continue
                    seed_status = f"COLD(seed_stale+{lag})"

        if args.only_warm and not seed_path:
            continue

        targets.append({
            "tier": tier,
            "ratio": b_live / lb,
            "v": v, "k": k, "t": t,
            "b_live": b_live,
            "b_target": b_live - 1,
            "lb": lb,
            "nt": nt,
            "ckt1": ckt1,
            "seed_path": seed_path,
            "seed_status": seed_status,
        })

    # Rank: exact warm seeds first, then highest b_live / Schonheim_LB slack, then smaller C(v,t)
    targets.sort(key=lambda r: (r["tier"], -r["ratio"], r["nt"]))

    print(f"\n=== RECONCILED C(v,k,t) TARGET QUEUE ({len(targets)} eligible, {stale_skipped} stale seeds rejected) ===")
    print(f"{'#':>3s} {'Param':12s} {'b_live':>6s} {'target':>6s} {'SchLB':>6s} {'Ratio':>6s} {'C(v,t)':>8s} {'C(k,t-1)':>8s} {'SeedStatus'}")
    for idx, r in enumerate(targets[:args.limit], 1):
        p = f"C({r['v']},{r['k']},{r['t']})"
        print(f"{idx:3d} {p:12s} {r['b_live']:6d} {r['b_target']:6d} {r['lb']:6d} {r['ratio']:6.3f} {r['nt']:8,d} {r['ckt1']:8d} {r['seed_status']}")

    with open("targets_vkt_reconciled.json", "w", encoding="utf-8") as f:
        json.dump(targets[:max(args.limit, 50)], f, indent=2)

    if args.dry_run:
        return

    if not os.path.isfile(args.solver) or not os.path.isfile(args.verifier):
        print(f"ERROR: Missing {args.solver} or {args.verifier}. Run build.py first.", file=sys.stderr)
        sys.exit(2)

    seed_cursor = args.seed
    for idx, r in enumerate(targets[:args.limit], 1):
        v, k, t = r["v"], r["k"], r["t"]
        b_live = r["b_live"]
        cur_b = r["b_target"]
        cur_init = r["seed_path"]
        is_cascade = False

        print(f"\n>>> BATCH [{idx}/{min(len(targets), args.limit)}] C({v},{k},{t}) b_live={b_live} -> target={cur_b} ({r['seed_status']}) <<<", flush=True)
        while cur_b > r["lb"]:
            hard_sec = (args.cascade_min if is_cascade else args.probe_min) * 60.0
            early_sec = args.early_min * 60.0
            early_u = args.early_max_u if cur_init else max(args.early_max_u, 80)
            rec = hunt_vkt_single_b(
                solver_exe=args.solver,
                verifier_exe=args.verifier,
                v=v, k=k, t=t, b_target=cur_b, b_live=b_live,
                workers=args.workers,
                hard_sec=hard_sec,
                early_sec=early_sec,
                early_max_u=early_u,
                init_path=cur_init,
                work_dir=args.work_dir,
                records_dir=args.records_dir,
                base_seed=seed_cursor,
            )
            seed_cursor += 1000003
            if rec is None:
                break
            # Seamless warm-start cascade shrink to b - 1!
            cur_init = rec
            cur_b -= 1
            is_cascade = True


if __name__ == "__main__":
    main()
