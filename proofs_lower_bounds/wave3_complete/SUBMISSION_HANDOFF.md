# Submission Handoff Notes — Wave 3 Complete Proof Bundle

This folder (`proofs_lower_bounds/wave3_complete/`) and its clean archive (`proofs_lower_bounds/lower_bound_proof_bundle_wave3_v3.zip`, gitignored local distribution bundle) are ready for archival release on GitHub, Zenodo, and Cairn Commons.

## Relationship to Prior Releases
- **Zero Modification of Prior Bundles**: `proofs_lower_bounds/b11_t4/` (v1) and `proofs_lower_bounds/wave2_complete/` (v2, 62 cells / 14 exact optima) remain completely untouched.
- **Zero Overlap**: Every single one of the **31 cells** in `results_table.tsv` is strictly new beyond the union of `LJCR (2026-03-01)`, `arXiv:2610.31696` (25 settled values refuting $`L \le 10`$ blocks / exact values $`\le 11`$ + full closure), AND `wave2_complete/`.
- **Standalone Verifiability**: `wave3_complete/` includes copies of `prove_b11_t5_exact.cpp`, `surv_b11_t5_1318.txt`, `run_b11_t5_1318.log`, and `positive_control_C_25_19_5_b11.txt` so `python verify_all_wave3.py` passes 100% even if the archive is extracted in isolation outside this repository.

## Suggested Release Title & Summary
- **Title**: Machine-Certified Lower Bounds and Exact Covering Numbers Across All Dimensions $`t \in \{3,4,5,6,7,8\}`$ (Wave 3: 31 New Records, 6 New Exact Optima; Cumulative 93 Records, 20 Exact Optima)
- **Key Highlights**:
  - **6 New Exact Optima**: $`C(33,25,5)=12`$ ($+2$ jump), $`C(27,21,6)=15`$ ($+2$ jump), $`C(21,17,7)=16`$, $`C(27,22,7)=16`$, $`C(24,20,8)=18`$, $`C(30,25,8)=18`$.
  - **First $`t=3`$ Infinite Family**: $`C(5n+2, 3n+1, 3) \ge 10`$ ($`\forall n \ge 2`$), establishing 16 new cells across $`t=3\dots 8`$.
  - **100% Self-Contained Verification**: `python verify_all_wave3.py` runs all 8 checks from first principles (exact 64-bit integer duality logs, Tutte–Berge LPs, exact 166-downset / 578-triple ILP/profile eliminations, 7 positive controls double-verified by C++ `verify_cover.exe`, LJCR+arXiv+Wave 2 novelty recomputation, and SHA-256 manifest audit).

## Hygiene Checklist
- Zero `.exe` or binary artifacts inside `wave3_complete/` or `lower_bound_proof_bundle_wave3_v3.zip`.
- All text/code/log/JSON/TSV files normalized to UTF-8 without BOM and LF line endings.
- All 7 positive control coverings strictly 1-based, uniform block size $`k`$, zero duplicate blocks, independently double-verified by Python + C++ `verify_cover.exe`.
