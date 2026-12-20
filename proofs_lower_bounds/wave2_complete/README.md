# Covering Design Lower-Bound Proof Bundle — Wave 2 Complete (`t = 4, 5, 6, 7, 8`)

**Self-contained, 64-bit integer-certified proof package** establishing **14 brand-new exact covering numbers** spanning all five strengths $`t \in \{4, 5, 6, 7, 8\}`$, **48 additional improved lower bounds** (**62 net-new world records total**), and new **infinite exact families**, strictly beyond the La Jolla Covering Repository (LJCR, March 1, 2026 freeze) and Alfonso Gippini Requeijo (`arXiv:2610.31696`, October 2026, 25 settled values refuting $`L \le 10`$ blocks / exact values $`\le 11`$) together with its full Schönheim/monotonicity closure.

## Headline Achievements / 核心战果

| Theorem | Regime | Brand-New Exact Optima (14 Total) | Net-New Cells (62 Total) | Sharp Positive Control |
| :--- | :--- | :--- | :--- | :--- |
| **Theorem 1** | $`b=11, t=4`$ (`1466/1000`) | `C(22,15,4)=12` *(1996 30-year open)*, `C(24,16,4)=12`, `C(27,18,4)=12`, `C(28,19,4)=12`, `C(34,23,4)=12`, `C(36,24,4)=12` + infinite families $`C(9m,6m,4)=C(12m,8m,4)=12`$ | **37** (6 exact + 31 LBs) | `C(37,25,4)=11` ($`37/25`$), `C(25,17,4)=11` |
| **Theorem 2** | $`b=11, t=5`$ (`1333` & `1318/1000`) | `C(24,18,5)=12`, `C(28,21,5)=12`, `C(29,22,5)=12`, `C(32,24,5)=12` + infinite families $`C(16m,12m,5)=C(20m,15m,5)=12`$, $`C(4n,3n,5)\ge 12`$ | **17** (4 exact + 13 LBs) | `C(25,19,5)=11` ($`25/19`$) |
| **Theorem 3** | $`b=13, t=6`$ (`1272` & `1263/1000`) | `C(24,19,6)=14`, `C(28,22,6)=14` (first $`t=6`$ exact optima) | **6** (2 exact + 4 LBs) | `C(15,12,6)=13` ($`5/4`$) |
| **Theorem 4** | $`b=14, t=7 \to t=8`$ | `C(22,18,7)=15` $`\implies`$ `C(23,19,8)=19` (first $`t=7, 8`$ exact optima) | **2** (2 exact) | `C(30,25,7)=14`, `C(34,28,7)=14` ($`17/14`$) |

## Bundle Directory Layout

```text
wave2_complete/
├── README.md                              # Overview and reproduction commands
├── PROOF_THEOREMS_WAVE2.md                # Full self-contained mathematical paper (Theorems 1–4 & Lemmas)
├── SUBMISSION_HANDOFF.md                  # Copy-paste metadata & handoff checklist for Cairn Commons / GitHub / Zenodo
├── verify_all_wave2.py                    # One-click independent Python verification suite (Checks 1–6, ~5s)
├── results_table.tsv                      # Complete machine-readable table of all 62 net-new world records
├── results_summary.json                   # Structured JSON summary for submission automation
├── SHA256SUMS.txt                         # SHA-256 manifest covering every file in the bundle
├── src/                                   # Zero-dependency C++11/14 64-bit integer-certified provers (5 files)
│   ├── prove_b11_t4_5orb.cpp
│   ├── prove_b11_t5_exact.cpp
│   ├── prove_b13_t6_orbits.cpp
│   ├── prove_b14_t7_exact.cpp
│   └── prove_b14_t7_T2.cpp
├── logs/                                  # Complete UTF-8 LF certified run logs (8 files)
│   ├── run_b11_t4_1481.log
│   ├── run_b11_t4_1466.log
│   ├── run_b11_t5_1333.log
│   ├── run_b11_t5_1318.log
│   ├── run_b13_t6_1272.log
│   ├── run_b13_t6_1263.log
│   ├── run_b14_t7_case2_T4.log
│   └── run_b14_t7_T2.log
├── survivors/                             # Exact survivor outputs audited by HiGHS LP/MILP (6 files)
│   ├── surv_b11_t4_1481.txt
│   ├── surv_b11_t4_1466.txt
│   ├── surv_b11_t5_1333.txt
│   ├── surv_b11_t5_1318.txt
│   ├── surv_b13_t6_1272.txt
│   └── surv_b13_t6_1263.txt
└── positive_controls/                     # Explicit 1-based coverings verified 100% by Python + verify_cover.exe (6 files)
    ├── positive_control_C_37_25_4_b11.txt
    ├── positive_control_C_25_17_4_b11.txt
    ├── positive_control_C_25_19_5_b11.txt
    ├── positive_control_C_15_12_6_b13.txt
    ├── positive_control_C_30_25_7_b14.txt
    └── positive_control_C_34_28_7_b14.txt
```

## One-Click Independent Verification

```bash
python verify_all_wave2.py
```

Expected result: exit code `0` with final banner `ALL 6 INDEPENDENT WAVE-2 VERIFICATION CHECKS PASSED 100%!`.
