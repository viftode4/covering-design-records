# Covering Design Lower Bounds & Exact Covering Numbers — Wave 3 Complete Proof Bundle

Self-contained, machine-certified proof package establishing **31 net-new world-record lower bounds and exact covering numbers** strictly beyond:
- La Jolla Covering Repository (frozen March 1, 2026: `ljcr_coverdata_2026.json`),
- `arXiv:2610.31696` (Alfonso Gippini Requeijo, Oct 2026: 25 settled values refuting $`L \le 10`$ blocks / exact values $`\le 11`$ + full Schönheim/monotonicity closure), and
- Our prior **Wave 2 Complete Bundle** (`../wave2_complete/`, 62 net-new cells, 14 exact optima).

## Headline Achievements

- **Wave 3 Net-New Records**: **31 cells** across **all six dimensions** $`t \in \{3, 4, 5, 6, 7, 8\}`$ (`t=3: 3, t=4: 4, t=5: 5, t=6: 5, t=7: 7, t=8: 7`)
- **6 Brand-New Exact Covering Numbers** (including two $+2$ double-level jumps!):
  1. **$`C(33, 25, 5) = 12`$** (was $`10 \dots 12`$, $+2$ jump, 18-year-old open parameter!)
  2. **$`C(27, 21, 6) = 15`$** (was $`13 \dots 15`$, $+2$ jump; cascades $`C(28, 22, 7): 17 \to 20`$ and $`C(29, 23, 8): 22 \to 26`$)
  3. **$`C(21, 17, 7) = 16`$** (was $`15 \dots 16`$)
  4. **$`C(27, 22, 7) = 16`$** (was $`15 \dots 16`$; cascades $`C(28, 23, 8): 19 \to 20`$)
  5. **$`C(24, 20, 8) = 18`$** (was $`17 \dots 18`$)
  6. **$`C(30, 25, 8) = 18`$** (was $`17 \dots 18`$)
- **First $`t = 3`$ Infinite Family Breakthrough**: $`C(5n+2, 3n+1, 3) \ge 10`$ ($`\forall n \ge 2`$) and $`C(5n, 3n, 3) \ge 10`$ ($`\forall n \ge 2`$), unlocking 16 net-new cells across $`t = 3\dots 8`$ while independently re-proving all 12 $`t=3`$ exact values of `arXiv:2610.31696` in `0.87s`.
- **Cumulative Wave 2 + Wave 3 Grand Total**: **93 net-new world records**, including **20 brand-new exact covering numbers** across $`t \in \{3, 4, 5, 6, 7, 8\}`$.

## One-Click Independent Verification

Requires Python 3.9+ with `numpy` and `scipy`:

```bash
python verify_all_wave3.py
```

`verify_all_wave3.py` executes **8 independent end-to-end verification checks** from first principles:
1. **Theorem W3-1** ($`b=9, t=3`$): Sublemma $`b=4, t=2`$, certified logs at `1666/1000` & `1651/1000`, sharp positive control $`C(41,25,3)=9`$.
2. **Theorem W3-2** ($`C(31,21,4)\ge 11`$): Tutte–Berge $`n=6, \nu\le 2`$, exact zero-slack $`K_3+K_3`$ proof, positive control $`C(13,9,4)=10`$.
3. **Theorem W3-3** ($`C(33,25,5)=12`$): 15-survivor LP/MILP audit (`max LP=1.3117 < 33/25`, `max MILP=32 < 33`), exact 166-downset / 578-triple zero-slack elimination on $`K_3+K_3+K_1`$ (`0` survivors), bonus `b=10,t=5` log, positive controls $`C(26,20,5)=10`$ & $`C(25,19,5)=11`$.
4. **Theorem W3-4** ($`C(27,21,6)=15`$): Self-contained subproblems $`C(25,19,4)\ge 7, C(26,20,5)\ge 10`$, 7/7 Case-1 TB LPs, Case $`4{+}3{+}3`$ `(5,5,5)` infeasibility, Case $`4{+}3`$ Subcase B (`0` surv) + Subcase A unique `(4,4,4)` + 166-downset `(5,5,5,5)` (`0` surv), positive control $`C(55,43,6)=14`$.
5. **Theorem W3-5** ($`b=15, t=7`$): Self-contained subproblems ($`C(25,20,5)\ge 9`$ parity), certified `3K3` log (`0.267s, 0 surv`), exact `K3+3K1` proofs for $`C(21,17,7)=16`$, $`C(27,22,7)=16`$ (incl. bin-packing & $`Q+E_1`$ 7-pt cover `0` surv), and $`C(31,25,7)\ge 16`$, positive control $`C(33,27,7)=15`$.
6. **Theorem W3-6** ($`b=17, t=8`$): TB-seeded $`C(23,19,7)\ge 14`$ certified log (`0 surv`), 4-step subproblem chain for $`C(29,24,7)\ge 14`$, Type A (all 7 4-regular multigraphs on $`K_5`$, `12 > 10`), Type B (`0` surv), `T2` exact eliminations for both $`C(24,20,8)`$ and $`C(30,25,8)`$, `Case 4-disj` eliminations for both, positive control $`C(19,16,8)=17`$.
7. **Strict Novelty & Cascade Audit**: Full recomputation from `ljcr_coverdata_2026.json` + `arXiv:2610.31696` + Wave 2 verifying exact match on all 31 Wave 3 cells and 93 cumulative cells.
8. **SHA-256 Manifest Verification**: Byte-for-byte integrity check of every file in this bundle.

## Recompiling the Certified C++11 Provers (Optional)

Total wall-clock runtime of all 4 new Wave 3 provers combined is **~24 seconds** on a 24-thread CPU:

```bash
g++ -O3 -std=c++14 -pthread src/prove_b9_t3_exact.cpp  -o prove_b9_t3_exact  && ./prove_b9_t3_exact 1651 1000 surv_b9_t3_1651.txt
g++ -O3 -std=c++14          src/prove_b10_t5_exact.cpp -o prove_b10_t5_exact && ./prove_b10_t5_exact 1319 1000 surv_b10_t5_1319.txt
g++ -O3 -std=c++14 -pthread src/prove_b15_t7_exact.cpp -o prove_b15_t7_exact && ./prove_b15_t7_exact 1227 1000 surv_b15_t7_1227_3k3.txt 3K3
g++ -O3 -std=c++14 -pthread src/prove_b13_t7_tb.cpp    -o prove_b13_t7_tb    && ./prove_b13_t7_tb
```

## Directory Manifest

- `PROOF_THEOREMS_WAVE3.md` — Complete publication-grade proof manuscript for Theorems W3-1 through W3-6
- `verify_all_wave3.py` — Standalone 8-check independent verifier
- `results_table.tsv` / `results_summary.json` — Complete machine-readable tables of all 31 net-new Wave 3 records (+ cumulative 93-record stats)
- `SUBMISSION_HANDOFF.md` — Submission metadata for Cairn Commons / GitHub / Zenodo
- `src/` — 5 clean C++11/14 certified provers (zero binaries)
- `logs/` — 6 pristine UTF-8 LF execution logs
- `survivors/` — 5 exact survivor lists (4 empty `0`-survivor certificates + 15-family audited list for `b=11,t=5`)
- `positive_controls/` — 7 double-verified 1-based covering designs matching the sharp mathematical ceilings
- `SHA256SUMS.txt` — SHA-256 checksum manifest
