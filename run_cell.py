#!/usr/bin/env python3
"""28-core portfolio orchestrator for cover_vktm.exe with independent verify_cover.exe gating
and automatic b-1 cascade shrink on verified records.
"""

import argparse
import json
import os
import queue
import re
import subprocess
import sys
import threading
import time
from datetime import datetime


RE_INIT = re.compile(r"\[INIT\].*macro_u=(\d+)")
RE_PROG = re.compile(r"\[PROG\].*min_uncov=(\d+).*rate=([0-9.]+)/s")
RE_SOLVED = re.compile(r"\[SOLVED\]")
RE_STOP = re.compile(r"\[STOP\].*min_uncov=(\d+).*rate=([0-9.]+)/s")


def make_worker_profiles(n_workers: int, has_init: bool, base_seed: int, total_sec: float):
    """Build diverse portfolio configs across Metropolis SA (+WLSM endgame), Steepest-SA, Hybrid, and Gentle-WLSM."""
    profiles = []
    # (temp_start, temp_end, cool_sec, switch_u, rand_init)
    metro_presets = [
        (10.0, 0.25, max(120.0, total_sec * 0.90), 60, True),
        (8.0,  0.20, max(90.0,  total_sec * 0.65), 60, True),
        (12.0, 0.30, max(150.0, total_sec * 0.95), 80, True),
        (6.0,  0.15, max(60.0,  total_sec * 0.45), 50, True),
        (9.0,  0.22, max(100.0, total_sec * 0.75), 60, False),  # greedy + macro -> metro
        (7.0,  0.18, max(80.0,  total_sec * 0.50), 80, False),
        (15.0, 0.35, max(180.0, total_sec * 0.95), 100, True),
        (5.0,  0.12, max(60.0,  total_sec * 0.35), 40, False),
    ]
    sa_presets = [
        # (temp_start, temp_end, cool, reheat, greedy)
        (5.0, 0.15, 0.999990, 120000, 128),
        (3.5, 0.12, 0.999985,  90000, 128),
        (6.5, 0.20, 0.999994, 180000, 256),
        (2.8, 0.10, 0.999982,  80000,  64),
    ]
    wlsm_presets = [
        # (tenure, batch, decay, greedy)
        (8,  4, 150, 128),
        (12, 4, 200, 128),
        (15, 6, 300, 128),
        (6,  3, 120,  64),
    ]

    for wid in range(n_workers):
        seed = base_seed + wid * 10007 + 1
        use_init = False
        lns_drop = 0

        if has_init:
            # 16/28 warm-start (10 direct shrink + 6 LNS drop-refill), 12/28 cold-start
            warm_n = (n_workers * 16 + 27) // 28
            direct_n = (n_workers * 10 + 27) // 28
            if wid < warm_n:
                use_init = True
                if wid >= direct_n:
                    lns_drop = 2 + (wid % 2)

        # Allocate modes across 28 cores: 16 metro (4.6M proposals/s + WLSM endgame), 6 hybrid, 4 sa, 2 wlsm
        r = wid % 14
        if r < 8:
            mode = "metro"
            ts, te, csec, sw, rinit = metro_presets[r % len(metro_presets)]
            ten, bat, dec, _ = wlsm_presets[r % len(wlsm_presets)]
            args = [
                "--mode", "metro",
                "--temp-start", str(ts),
                "--temp-end", str(te),
                "--cool-sec", f"{csec:.1f}",
                "--switch-u", str(sw),
                "--tenure", str(ten),
                "--batch", str(bat),
                "--decay", str(dec),
            ]
            if rinit and not use_init:
                args += ["--rand-init", "--no-macro"]
        elif r < 11:
            mode = "hybrid"
            ts, te, cool, reh, gr = sa_presets[(r - 8) % len(sa_presets)]
            sw = [50, 100, 160][r - 8]
            ten, bat, dec, _ = wlsm_presets[(r - 8) % len(wlsm_presets)]
            args = [
                "--mode", "hybrid",
                "--temp-start", str(ts),
                "--temp-end", str(te),
                "--cool", f"{cool:.6f}",
                "--reheat", str(reh),
                "--switch-u", str(sw),
                "--tenure", str(ten),
                "--batch", str(bat),
                "--decay", str(dec),
                "--greedy", str(gr),
            ]
        elif r < 13:
            mode = "sa"
            ts, te, cool, reh, gr = sa_presets[(r - 11) % len(sa_presets)]
            args = [
                "--mode", "sa",
                "--temp-start", str(ts),
                "--temp-end", str(te),
                "--cool", f"{cool:.6f}",
                "--reheat", str(reh),
                "--greedy", str(gr),
            ]
        else:
            mode = "wlsm"
            ten, bat, dec, gr = wlsm_presets[wid % len(wlsm_presets)]
            args = [
                "--mode", "wlsm",
                "--tenure", str(ten),
                "--batch", str(bat),
                "--decay", str(dec),
                "--greedy", str(gr),
            ]

        profiles.append({
            "wid": wid,
            "seed": seed,
            "mode": mode,
            "use_init": use_init,
            "lns_drop": lns_drop,
            "extra_args": args,
        })
    return profiles


def run_verifier(verifier_exe, sol_path, v, k, t, m, b):
    cmd = [verifier_exe, sol_path, str(v), str(k), str(t), str(m), "--expect-b", str(b)]
    res = subprocess.run(cmd, capture_output=True, text=True)
    out = (res.stdout + "\n" + res.stderr).strip()
    return res.returncode == 0, out


def hunt_single_b(
    solver_exe: str,
    verifier_exe: str,
    v: int, k: int, t: int, m: int, b: int,
    workers: int,
    probe_sec: float,
    deep_sec: float,
    extend_thresh: int,
    init_path: str,
    work_dir: str,
    records_dir: str,
    base_seed: int,
    report_sec: float = 10.0,
):
    os.makedirs(work_dir, exist_ok=True)
    os.makedirs(records_dir, exist_ok=True)
    has_init = bool(init_path and os.path.isfile(init_path))
    profiles = make_worker_profiles(workers, has_init, base_seed, probe_sec)
    max_total_sec = probe_sec + deep_sec

    procs = []
    ev_q = queue.Queue()
    worker_state = {}

    def reader_thread(wid, proc):
        try:
            for line in iter(proc.stdout.readline, ""):
                ev_q.put((wid, line.rstrip()))
        finally:
            ev_q.put((wid, None))

    tag = f"C_{v}_{k}_{t}_{m}_b{b}"
    print(f"\n======================================================================", flush=True)
    print(f"[LAUNCH] C({v},{k},{t},{m}) target b={b} | workers={workers} | "
          f"probe={probe_sec/60:.1f}m (+deep={deep_sec/60:.1f}m if >=2 workers <= {extend_thresh}) | "
          f"init={'YES:'+os.path.basename(init_path) if has_init else 'COLD'}", flush=True)
    print(f"======================================================================", flush=True)

    t0 = time.time()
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
                solver_exe, str(v), str(k), str(t), str(m), str(b),
                "--seed", str(prof["seed"]),
                "--time", str(int(max_total_sec + 30)),
                "--report-sec", "5",
                "--out", out_file,
            ] + prof["extra_args"]
            if prof["use_init"]:
                cmd += ["--init", init_path]
                if prof["lns_drop"] > 0:
                    cmd += ["--lns-drop", str(prof["lns_drop"])]

            p = subprocess.Popen(
                cmd,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                bufsize=1,
            )
            procs.append((wid, p, out_file, prof))
            worker_state[wid] = {
                "min_u": 10**9,
                "rate": 0.0,
                "mode": prof["mode"] + ("+warm" if prof["use_init"] else ""),
                "alive": True,
                "solved": False,
                "out_file": out_file,
                "prof": prof,
            }
            th = threading.Thread(target=reader_thread, args=(wid, p), daemon=True)
            th.start()

        solved_info = None
        extended = False
        deadline = t0 + probe_sec
        last_dash = t0

        while True:
            now = time.time()
            # Drain event queue
            try:
                while True:
                    wid, line = ev_q.get_nowait()
                    st = worker_state[wid]
                    if line is None:
                        st["alive"] = False
                        continue
                    if RE_SOLVED.search(line):
                        st["solved"] = True
                        st["min_u"] = 0
                        print(f"  [HIT w{wid:02d}] {line}", flush=True)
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

            if now - last_dash >= report_sec:
                elapsed = now - t0
                ranked = sorted(
                    [(st["min_u"], wid, st["mode"]) for wid, st in worker_state.items() if st["min_u"] < 10**9]
                )
                agg_rate = sum(st["rate"] for st in worker_state.values() if st["alive"])
                if ranked:
                    best_u, best_w, best_m = ranked[0]
                    top5 = [x[0] for x in ranked[:5]]
                    print(f"[t={elapsed:6.1f}s] C({v},{k},{t},{m}) b={b} | alive={alive_cnt:2d} | "
                          f"best_u={best_u} (w{best_w:02d}:{best_m}) | top5={top5} | agg_rate={agg_rate/1e6:.2f}M/s",
                          flush=True)
                last_dash = now

            if now >= deadline:
                if not extended and deep_sec > 0:
                    near_cnt = sum(1 for st in worker_state.values() if st["min_u"] <= extend_thresh)
                    if near_cnt >= 2:
                        extended = True
                        deadline = t0 + max_total_sec
                        print(f"[EXTEND] {near_cnt} workers reached min_u <= {extend_thresh}! "
                              f"Extending deep hunt by +{deep_sec/60:.1f}m.", flush=True)
                        continue
                print(f"[STOP-LOSS] Reached deadline ({(now - t0)/60:.1f}m) without solve.", flush=True)
                break

            time.sleep(0.1)

        # Terminate all workers immediately
        for wid, p, _, _ in procs:
            if p.poll() is None:
                try:
                    p.terminate()
                except OSError:
                    pass
        t_kill = time.time() + 3.0
        for wid, p, _, _ in procs:
            rem = max(0.1, t_kill - time.time())
            try:
                p.wait(timeout=rem)
            except subprocess.TimeoutExpired:
                try:
                    p.kill()
                except OSError:
                    pass

        if solved_info is not None:
            wid, out_file, prof, solve_line = solved_info
            elapsed = time.time() - t0
            print(f"[VERIFY] Running independent verifier on {out_file} ...", flush=True)
            ok, v_out = run_verifier(verifier_exe, out_file, v, k, t, m, b)
            print(f"[VERIFY] {v_out}", flush=True)
            if not ok:
                print(f"[CRITICAL] Independent verifier REJECTED {out_file}!", flush=True)
                return None

            rec_file = os.path.join(records_dir, f"C_{v}_{k}_{t}_{m}_b{b}.txt")
            with open(out_file, "r", encoding="utf-8") as src, open(rec_file, "w", encoding="utf-8") as dst:
                dst.write(src.read())

            rec_entry = {
                "timestamp": datetime.now().isoformat(timespec="seconds"),
                "v": v, "k": k, "t": t, "m": m, "b": b,
                "file": rec_file,
                "worker": wid,
                "seed": prof["seed"],
                "mode": prof["mode"],
                "warm_start": prof["use_init"],
                "elapsed_sec": round(elapsed, 2),
                "verifier": v_out,
                "solver_line": solve_line,
            }
            log_path = os.path.join(records_dir, "verified_records.jsonl")
            with open(log_path, "a", encoding="utf-8") as lf:
                lf.write(json.dumps(rec_entry, ensure_ascii=False) + "\n")

            print(f"*** VERIFIED RECORD SAVED: {rec_file} (time={elapsed:.1f}s) ***", flush=True)
            return rec_file

        ranked = sorted([st["min_u"] for st in worker_state.values() if st["min_u"] < 10**9])
        print(f"[SUMMARY] C({v},{k},{t},{m}) b={b} NOT solved in {(time.time()-t0)/60:.1f}m | "
              f"best_top5={ranked[:5]}", flush=True)
        return None
    finally:
        for _, p, _, _ in procs:
            if p.poll() is None:
                try:
                    p.kill()
                except OSError:
                    pass


def run_cell_with_cascade(args, v, k, t, m, b_start, init_path):
    cur_b = b_start
    cur_init = init_path
    seed_offset = args.seed
    solved_any = []

    while cur_b >= 2:
        is_cascade = len(solved_any) > 0
        probe_sec = (args.cascade_min if is_cascade else args.probe_min) * 60.0
        deep_sec = (0.0 if is_cascade else args.deep_min) * 60.0
        rec_file = hunt_single_b(
            solver_exe=args.solver,
            verifier_exe=args.verifier,
            v=v, k=k, t=t, m=m, b=cur_b,
            workers=args.workers,
            probe_sec=probe_sec,
            deep_sec=deep_sec,
            extend_thresh=args.extend_thresh,
            init_path=cur_init,
            work_dir=args.work_dir,
            records_dir=args.records_dir,
            base_seed=seed_offset,
            report_sec=args.report_sec,
        )
        if rec_file is None:
            break
        solved_any.append((cur_b, rec_file))
        cur_init = rec_file
        cur_b -= 1
        seed_offset += 1000003

    return solved_any


def main():
    ap = argparse.ArgumentParser(description="28-core orchestrator for cover_vktm.exe")
    ap.add_argument("params", nargs="*", type=int, help="v k t m b_target (omit if using --queue)")
    ap.add_argument("--queue", default="", help="JSON target queue from screen_targets.py")
    ap.add_argument("--workers", type=int, default=28, help="Concurrent worker processes (default 28)")
    ap.add_argument("--probe-min", type=float, default=15.0, help="Stage 1 probe minutes per cell (default 15)")
    ap.add_argument("--deep-min", type=float, default=45.0, help="Stage 2 extra deep-hunt minutes (default 45)")
    ap.add_argument("--cascade-min", type=float, default=20.0, help="Stage 3 minutes per b-1 cascade step (default 20)")
    ap.add_argument("--extend-thresh", type=int, default=15, help="Extend to deep hunt if >=2 workers reach min_u <= thresh")
    ap.add_argument("--init", default="", help="Optional initial 1-based .txt cover for warm start")
    ap.add_argument("--seed", type=int, default=1000, help="Base seed")
    ap.add_argument("--report-sec", type=float, default=10.0, help="Dashboard print interval")
    ap.add_argument("--solver", default=os.path.join(".", "cover_vktm.exe"))
    ap.add_argument("--verifier", default=os.path.join(".", "verify_cover.exe"))
    ap.add_argument("--work-dir", default="runs")
    ap.add_argument("--records-dir", default="records")
    args = ap.parse_args()

    if not os.path.isfile(args.solver):
        print(f"Solver binary not found: {args.solver}. Run build.py first.", file=sys.stderr)
        sys.exit(2)
    if not os.path.isfile(args.verifier):
        print(f"Verifier binary not found: {args.verifier}. Run build.py first.", file=sys.stderr)
        sys.exit(2)

    if args.queue:
        with open(args.queue, "r", encoding="utf-8") as f:
            qdata = json.load(f)
        targets = qdata.get("wave1", [])
        if not targets:
            print("No wave1 targets found in queue.", file=sys.stderr)
            sys.exit(1)
        for idx, item in enumerate(targets, 1):
            print(f"\n>>> QUEUE [{idx}/{len(targets)}] C({item['v']},{item['k']},{item['t']},{item['m']}) "
                  f"b_cur={item['b_cur']} -> target={item['b_target']} <<<", flush=True)
            run_cell_with_cascade(
                args, item["v"], item["k"], item["t"], item["m"], item["b_target"], ""
            )
    else:
        if len(args.params) != 5:
            ap.error("Provide exactly 5 integers: v k t m b_target (or pass --queue targets_wave1.json)")
        v, k, t, m, b = args.params
        res = run_cell_with_cascade(args, v, k, t, m, b, args.init)
        if res:
            print(f"\nDONE! Verified records achieved: {[(x[0], x[1]) for x in res]}")
        else:
            print(f"\nDONE! No record broken for C({v},{k},{t},{m}) b={b}.")


if __name__ == "__main__":
    main()
