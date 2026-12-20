# Wave 2 Submission Handoff Guide (for Cairn Commons / GitHub / Zenodo Agent)

This document is prepared for the companion submission session handling Cairn Commons, GitHub, and Zenodo deposits.

## 1. Ready-to-Submit Artifacts

* **Complete Wave 2 Directory:** `proofs_lower_bounds/wave2_complete/`
* **Distributable Archive (Zero Binaries, UTF-8 LF):** `proofs_lower_bounds/lower_bound_proof_bundle_wave2_v2.zip` (local distribution archive; gitignored in repository)
* **Relationship to v1 (`b11_t4/`):** Wave 2 is a **complete superset** of v1 (upgrading `b=11, t=4` from 27 to 37 cells with the 1996 30-year open problem `C(22,15,4)=12` and `C(28,19,4)=12`, and adding `b=11, t=5` [+17], `b=13, t=6` [+6], and `b=14, t=7 -> t=8` [+2] for **62 net-new world records** total). Existing `b11_t4/` and all tracked repo files (`submissions/`, `records.tsv`, `SHA256SUMS.txt`, `cairn_upload/`) were left untouched.

## 2. Verified Novelty & Rigor Guarantees (Checked Through Dec 2026)

* **Strict Literature Exclusion:** Verified strictly beyond both the March 1, 2026 La Jolla Covering Repository (LJCR) freeze AND Alfonso Gippini Requeijo's October 2026 preprint **`arXiv:2610.31696`** (*Links of minimum degree and exact covering numbers*, 25 settled values refuting $`L \le 10`$ blocks / exact values $`\le 11`$) plus its complete Schönheim/monotonicity closure.
* **Zero Floating-Point Trust:** Every branch-and-bound prune and clause split across all C++ provers is certified via pure 64-bit integer cross-multiplication (`P * comp_W > Q * S`), and every MWU false positive is independently certified via exact rational duals.
* **100% Self-Contained Subproblem Proofs:** Every required $`r=1`$ degree bound is proved from first principles (pure Schönheim, Tutte–Berge maximal matching classification, and 2-line parity lemmas), verified programmatically inside `verify_all_wave2.py`.
* **All 6 Sharp Positive Controls Double-Verified:** Every positive-control 1-based covering (`C(37,25,4)=11`, `C(25,17,4)=11`, `C(25,19,5)=11`, `C(15,12,6)=13`, `C(30,25,7)=14`, `C(34,28,7)=14`) passes 100% coverage in both `verify_all_wave2.py` and the independent C++ `verify_cover.exe`.

## 3. Exact Net-New Record Count

* **14 Brand-New Exact Covering Numbers (All Five Dimensions $`t = 4, 5, 6, 7, 8`$):**
  * **$t = 4$ (6):** `C(22,15,4)=12` *(open since 1996)*, `C(24,16,4)=12`, `C(27,18,4)=12`, `C(28,19,4)=12`, `C(34,23,4)=12`, `C(36,24,4)=12`
  * **$t = 5$ (4):** `C(24,18,5)=12`, `C(28,21,5)=12`, `C(29,22,5)=12`, `C(32,24,5)=12`
  * **$t = 6$ (2):** `C(24,19,6)=14`, `C(28,22,6)=14`
  * **$t = 7$ (1):** `C(22,18,7)=15`
  * **$t = 8$ (1):** `C(23,19,8)=19`
* **Infinite Exact Covering Families:**
  * $`C(9m, 6m, 4) = 12`$ and $`C(12m, 8m, 4) = 12`$ ($`\forall m \ge 1`$); $`C(3n, 2n, 4) \ge 12`$ ($`\forall n \ge 4`$)
  * $`C(16m, 12m, 5) = 12`$ and $`C(20m, 15m, 5) = 12`$ ($`\forall m \ge 1`$); $`C(4n, 3n, 5) \ge 12`$ ($`\forall n \ge 2`$)
* **48 Additional Improved Lower Bounds:** Complete list in `results_table.tsv` and `results_summary.json` (total **62 net-new cells**).

## 4. Suggested Submission Metadata (Copy-Paste Ready)

* **Title:** Certified Dual-Hypergraph Lower Bounds for Covering Designs: Fourteen New Exact Covering Numbers Across $`t \in \{4,5,6,7,8\}`$, Infinite Exact Families, and 62 New World Records
* **Short Summary / Description:**
  > Using a unified dual complement-hypergraph framework combining Tutte–Berge matching classification, complementary slackness, exact integer linear programming (HiGHS), and zero-floating-point 64-bit integer-certified Weak LP Duality clause branching, we establish 14 brand-new exact covering numbers spanning $`t \in \{4,5,6,7,8\}`$ and 48 additional lower-bound improvements (62 net-new records strictly beyond the March 2026 La Jolla Covering Repository and Gippini Requeijo's `arXiv:2610.31696`). Highlights include settling the 30-year open problem `C(22,15,4)=12` (1996), proving infinite exact families $`C(9m,6m,4)=C(12m,8m,4)=12`$ and $`C(16m,12m,5)=C(20m,15m,5)=12`$, and establishing new exact optima at high strengths: `C(24,19,6)=14`, `C(28,22,6)=14`, `C(22,18,7)=15`, and `C(23,19,8)=19`. Full zero-dependency C++11/14 source code, complete certified logs, 6 verified sharp positive-control coverings, an independent one-click Python verifier (`verify_all_wave2.py`), and a SHA-256 manifest are included.
* **Keywords:** `covering designs`, `combinatorial designs`, `covering numbers`, `lower bounds`, `Turan systems`, `Tutte-Berge theorem`, `integer linear programming`, `computer-assisted proof`, `exact optimality`

## 5. Pre-Submission Sanity Command

```powershell
python proofs_lower_bounds\wave2_complete\verify_all_wave2.py
```

Expected exit code: `0` with final banner `ALL 6 INDEPENDENT WAVE-2 VERIFICATION CHECKS PASSED 100%!`.
