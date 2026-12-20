# Covering Design Lower-Bound Proof Bundle (`b = 11, t = 4`)

**Self-contained, 64-bit integer-certified proof package** establishing the sharp fractional covering ceiling $37/25$ for 11-block $4$-coverings ($`d_{\min} \ge 7`$), infinite exact families $C(9m, 6m, 4) = 12$ and $C(12m, 8m, 4) = 12$ ($\forall m \ge 1$), **4 brand-new exact covering numbers**, and **27 net-new lower bounds** strictly beyond LJCR (March 2026) and Gippini Requeijo (`arXiv:2610.31696`, October 2026).

## Headline Results / 核心结论

* **Exact Fractional Ceiling / 精确分数天花板**: For $`b = 11, t = 4, d_{\min} \ge 7`$, $\max (v/k) = 37/25 = 1.48$ (uniquely realized by the 66-edge $PG(2,2)$-complement hypergraph).
* **Infinite Exact Families / 无穷精确族**: $C(3n, 2n, 4) \ge 12$ ($\forall n \ge 4$), hence **$C(9m, 6m, 4) = 12$** and **$C(12m, 8m, 4) = 12$** ($\forall m \ge 1$).
* **4 New Exact Covering Numbers / 4 个全新精确最优覆盖数**:
  * `C(24, 16, 4) = 12` (`11 -> 12`)
  * `C(27, 18, 4) = 12` (`11 -> 12`)
  * `C(34, 23, 4) = 12` (`11 -> 12`)
  * `C(36, 24, 4) = 12` (`11 -> 12`)
* **23 Additional New Lower Bounds / 23 个新增下界刷新**: 3 direct (`C(30,20,4)`, `C(33,22,4)`, `C(35,23,4)` all `11 -> 12`) + 20 Schönheim upward cascades across $`t \in \{5,6,7,8\}`$ (up to `C(34,24,8): 51 -> 56 (+5)`).

## Files in This Bundle

| File | Purpose |
| :--- | :--- |
| `PROOF_THEOREM_B11_T4.md` | Full mathematical proof paper (Lemmas 1–6, Main Theorems 1–3, complete 27-cell table) |
| `prove_b11_t4.cpp` | Self-contained C++14 exact 64-bit integer-certified branch-and-bound prover (zero external libs) |
| `verify_all_proofs.py` | Independent Python auditor (Checks 1–6: Schönheim, $2^{15}$-graph $b=6$ parity lemma, survivor validity, positive-control coverings, exact HiGHS MILP exclusion, net-new cascade) |
| `survivors_1481_1000.txt` | Exact survivor output at $P/Q = 1481/1000$ (empty: 0 survivors) |
| `survivors_1478_1000.txt` | Exact survivor output at $P/Q = 1478/1000$ (only the isomorphic $PG(2,2)$-complement hypergraph) |
| `logs/run_1481_1000.log` | Complete stdout verification log of the `1481/1000` certified run |
| `logs/run_1478_1000.log` | Complete stdout verification log of the `1478/1000` certified run |
| `positive_control_C_37_25_4_b11.txt` | Reconstructed 1-based 11-block covering for `C(37, 25, 4) = 11` (all 66,045 4-subsets verified) |
| `positive_control_C_25_17_4_b11.txt` | Reconstructed 1-based 11-block covering for `C(25, 17, 4) = 11` (all 12,650 4-subsets verified) |
| `results_table.tsv` | Machine-readable TSV of all 27 net-new lower bounds & exact optima |
| `results_summary.json` | Machine-readable JSON summary for automated submission pipelines |
| `SHA256SUMS.txt` | SHA-256 integrity manifest covering all files in this proof bundle |
| `SUBMISSION_HANDOFF.md` | Handoff instructions for submitting to Cairn Commons / GitHub / Zenodo |

## Quick Verification

```bash
# Recompile & re-run (optional, ~2.5 min on 28 cores):
g++ -O3 -std=c++14 -pthread prove_b11_t4.cpp -o prove_b11_t4
./prove_b11_t4 1481 1000 28 survivors_1481_1000.txt
./prove_b11_t4 1478 1000 28 survivors_1478_1000.txt

# Run independent verification suite (~2 seconds):
python verify_all_proofs.py
```
