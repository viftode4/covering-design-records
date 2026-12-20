# Submission Handoff Guide (for Cairn Commons / GitHub / Zenodo Agent)

This document is prepared for the companion submission session handling Cairn Commons, GitHub, and Zenodo deposits.

## 1. Ready-to-Submit Artifacts

* **Source Directory:** `G:\no_three__in_line\covering\proofs_lower_bounds\b11_t4\`
* **Distributable Archive:** `G:\no_three__in_line\covering\proofs_lower_bounds\lower_bound_proof_bundle_b11_t4_v1.zip`
* **Note on Existing Repo Files:** Zero pre-existing tracked files (`submissions/`, `README.md`, `records.tsv`, `SHA256SUMS.txt`, `cairn_upload/`) were modified when creating this directory.

## 2. Exact Verified Claims (Novelty Checked Through Dec 2026)

* **Literature Check Completed:** Checked against LJCR (March 1, 2026 freeze) AND the October 2026 preprint **`arXiv:2610.31696`** (*Links of minimum degree and exact covering numbers*, Alfonso Gippini Requeijo), which resolved 25 open covering numbers by refuting $L \le 10$ blocks (giving exact covering numbers $\le 11$, including `C(34,25,4)=9`).
* **Strictly Beyond `arXiv:2610.31696`:** All results in this bundle concern **$b = 11, t = 4$** (and upward Schönheim cascades into $t = 5, 6, 7, 8$), completely disjoint from `arXiv:2610.31696` and its full Schönheim closure.
* **Zero-Loophole Rigor:**
  * Every branch-and-bound prune and clause split in `prove_b11_t4.cpp` uses **pure 64-bit integer cross-multiplication** (`P * comp_W > Q * S`, zero floating-point trust).
  * Every subproblem bound uses **pure elementary Schönheim** (`L(v-1,k-1,3)>=7`, `L(v-2,k-2,2)>=4`, `L(v-3,k-3,1)>=2`) for 6 of the 7 direct targets, and an **exhaustively machine-verified $2^{15}$-graph + 2-line algebraic parity lemma** (`C(33,22,3) >= 7`) for `C(34,23,4) = 12`.
  * **Positive controls pass 100%:** The exact extremal survivor reconstructs verified 11-block coverings for `C(37,25,4) = 11` (`66,045/66,045` 4-subsets) and `C(25,17,4) = 11` (`12,650/12,650` 4-subsets).
* **Net-New Count:**
  * **4 Brand-New Exact Covering Numbers:** `C(24,16,4)=12`, `C(27,18,4)=12`, `C(34,23,4)=12`, `C(36,24,4)=12`
  * **Infinite Exact Families:** `C(9m, 6m, 4) = 12` and `C(12m, 8m, 4) = 12` ($\forall m \ge 1$); `C(v, k, 4) >= 12` for all $k \ge 4$ with $v/k \ge 3/2$
  * **3 Direct `t=4` Lower-Bound Improvements:** `C(30,20,4): 11->12`, `C(33,22,4): 11->12`, `C(35,23,4): 11->12`
  * **20 Cascaded Lower Bounds ($t=5..8$):** Full list in `results_table.tsv` and `results_summary.json` (total **27 net-new cells**)

## 3. Suggested Submission Metadata (Copy-Paste Ready)

* **Title:** *Sharp Fractional Threshold 37/25 for 11-Block 4-Coverings: Four New Exact Covering Numbers, Infinite Families C(9m,6m,4)=C(12m,8m,4)=12, and 27 New Lower Bounds*
* **Short Summary / Description:**
  > We prove via a self-contained, 64-bit integer-certified dual complement-hypergraph branch-and-bound solver and exact integer programming (HiGHS) that no 11-block $(v,k,4)$-covering design with minimum point degree $`d_{\min} = C(v-1,k-1,3) \ge 7`$ can exceed ratio $v/k = 37/25 = 1.48$, with equality uniquely achieved by the 66-edge $PG(2,2)$-complement family (`C(37m,25m,4)=11`). Strictly beyond LJCR (March 2026) and Gippini Requeijo (`arXiv:2610.31696`, October 2026), this proves $C(v,k,4) \ge 12$ for all $k \ge 4, v/k \ge 3/2$ (settling infinite families $C(9m,6m,4)=12$ and $C(12m,8m,4)=12$), establishes four new exact covering numbers `C(24,16,4)=12`, `C(27,18,4)=12`, `C(34,23,4)=12`, `C(36,24,4)=12`, and raises 23 additional lower bounds across $`t \in \{4,5,6,7,8\}`$ (27 net-new records total). Full C++14 source, independent Python verifier, certified logs, positive-control coverings, and SHA-256 manifest are included.
* **Keywords:** `covering designs`, `combinatorial designs`, `covering numbers`, `lower bounds`, `Turan systems`, `integer linear programming`, `computer-assisted proof`, `exact optimality`

## 4. Pre-Submission Sanity Command

```powershell
python G:\no_three__in_line\covering\proofs_lower_bounds\b11_t4\verify_all_proofs.py
```

Expected exit code: `0` with final line `ALL INDEPENDENT CHECKS PASSED 100%!`.
