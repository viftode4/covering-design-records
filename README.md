# Covering Design World Records (`C(v, k, t)`)

[![DOI](https://zenodo.org/badge/github/1502940820.svg)](https://doi.org/10.5281/zenodo.25408531)

- **Concept DOI (all versions)**: [10.5281/zenodo.25408531](https://doi.org/10.5281/zenodo.25408531) · **v2.0.0 Archive (Waves 2–3: 93 New Lower Bounds / 20 New Exact Optima Across `t=3..8` + 29 Upper-Bound Records)**: [10.5281/zenodo.25445448](https://doi.org/10.5281/zenodo.25445448) · **v1.4.0 (`b=11, t=4` Wave 1)**: [10.5281/zenodo.25430379](https://doi.org/10.5281/zenodo.25430379) · **v1.3.0**: [10.5281/zenodo.25424984](https://doi.org/10.5281/zenodo.25424984) · **v1.2.0**: [10.5281/zenodo.25420648](https://doi.org/10.5281/zenodo.25420648) · **v1.1.0**: [10.5281/zenodo.25413933](https://doi.org/10.5281/zenodo.25413933) · **v1.0.0**: [10.5281/zenodo.25408532](https://doi.org/10.5281/zenodo.25408532)

Twenty-nine verified upper-bound improvements (**−224 blocks cumulative** against live standings) for combinatorial covering designs $C(v, k, t)$ across $t = 4$, $t = 5$, and $t = 6$, all live-checked against the [Covering Repository](https://www.coveringrepository.com/) (successor to Dan Gordon's La Jolla Covering Repository, frozen March 1, 2026) and [Cairn Commons](https://cairn-commons.com/problems/covering-designs) on **2026-12-19 – 2026-12-20**.

- **Cumulative verified records (Waves 1–5, all 29 live-checked)**: **29 parameter sets** (**−224 blocks** net vs live board: **5 new records / −13 blocks in Wave 5**, **10 records / −53 blocks in Wave 4**, **8 records / −144 blocks in Wave 3**, **6 records / −14 blocks in Waves 1–2**)
- **Independent third-party verification**: **7 records** (`C-196`–`C-202`, including Wave 3's headline **−60** record `C(29,11,5) <= 484` and **−32** record `C(27,10,5) <= 575`) are already independently server-side machine-verified on Cairn Commons; all 21 remaining active records strictly beat both live Covering Repository and Cairn Commons (including `C(29,12,5) <= 287`, beating Cairn Commons `C-114` `291` by 4 blocks) and are queued for subsequent claim windows
- **Format compliance**: All 29 files under [`submissions/`](submissions/) follow strict canonical format — 1-based elements (`1..v`), one sorted $k$-block per line, single ASCII space delimiter, LF line endings, zero headers/comments/blank lines/duplicate blocks
- **Local independent double verification**: Every file passes both our standalone, zero-shared-code C++ combinadic verifier ([`verify_cover.cpp`](verify_cover.cpp)) and our pure-Python exact subset-coverage & SHA-256 checker ([`verify_all_submissions.py`](verify_all_submissions.py))

---

## Exact Lower-Bound Proofs & Twenty New Exact Covering Numbers (`t = 3, 4, 5, 6, 7, 8`)

**Cumulative Lower-Bound Breakthrough (Wave 2 + Wave 3 — Zenodo `v2.0.0` DOI [10.5281/zenodo.25445448](https://doi.org/10.5281/zenodo.25445448) · Cairn Commons [`C-206`](https://cairn-commons.com/claims/C-206))**: **93 net-new world-record lower bounds**, including **20 brand-new exact covering numbers** spanning **all six dimensions** $`t \in \{3, 4, 5, 6, 7, 8\}`$ and **six infinite families**, strictly beyond both the March 1, 2026 frozen LJCR table and Alfonso Gippini Requeijo (`arXiv:2610.31696`, October 2026; 25 settled values refuting $`L \le 10`$ blocks / exact values $`\le 11`$) together with its complete Schönheim/monotonicity closure.

### Wave 3 Complete (`proofs_lower_bounds/wave3_complete/`) — +31 Net-New Records & +6 Exact Optima (All Six Dimensions $`t = 3 \dots 8`$)

[`proofs_lower_bounds/wave3_complete/`](proofs_lower_bounds/wave3_complete/) adds **31 strictly disjoint net-new world records** beyond Wave 2, including **6 brand-new exact covering numbers** (two jumping $+2$ levels above LJCR) and the first $`t = 3`$ infinite family $`C(5n+2, 3n+1, 3) \ge 10`$ ($`\forall n \ge 2`$):

| Theorem | Regime | Brand-New Exact Optima (6 Total) | Net-New Cells (31 Total) | Sharp Positive Control |
| :--- | :--- | :--- | :--- | :--- |
| **W3-1** | $`b=9, t=3`$ (`1651/1000`) | Infinite families $`C(5n+2,3n+1,3) \ge 10`$, $`C(5n,3n,3) \ge 10`$ ($`n \ge 2`$) | **16** (3 direct + 13 cascade across $`t=3\dots 8`$) | `C(41,25,3)=9` ($`41/25`$) |
| **W3-2** | $`b=10, t=4`$ (pure algebra) | `C(31,21,4) >= 11` (zero-slack $`K_3+K_3`$) | **5** (1 direct + 4 cascade) | `C(13,9,4)=10` ($`13/9`$) |
| **W3-3** | $`b=11, t=5`$ (`1318/1000` + downsets) | **`C(33,25,5)=12`** ($+2$ jump, 18-year open) | **1** (exact) | `C(26,20,5)=10`, `C(25,19,5)=11` |
| **W3-4** | $`b=14, t=6`$ (structural + 166-downset) | **`C(27,21,6)=15`** ($+2$ jump) | **3** (1 exact + 2 cascade) | `C(55,43,6)=14` (28.99M 6-sets) |
| **W3-5** | $`b=15, t=7`$ (`3K3` + `K3+3K1`) | **`C(21,17,7)=16`**, **`C(27,22,7)=16`** | **4** (2 exact + 1 direct + 1 cascade) | `C(33,27,7)=15` (4.27M 7-sets) |
| **W3-6** | $`b=17, t=8`$ (TB-seeded `C(23,19,7)>=14`) | **`C(24,20,8)=18`**, **`C(30,25,8)=18`** | **2** (2 exact at $`t=8`$) | `C(19,16,8)=17` (75,582 8-sets) |

- **Independent Verification (8/8 PASS + Bit-for-Bit C++ Reproduction in ~25s)**: All 4 new C++14 provers reproduce node-for-node; all 7 explicit 1-based positive controls pass 100% coverage in both `verify_all_wave3.py` and standalone C++ `verify_cover.cpp`.
- Full paper: [`PROOF_THEOREMS_WAVE3.md`](proofs_lower_bounds/wave3_complete/PROOF_THEOREMS_WAVE3.md) · Overview: [`wave3_complete/README.md`](proofs_lower_bounds/wave3_complete/README.md) · One-click verifier (8 checks): [`verify_all_wave3.py`](proofs_lower_bounds/wave3_complete/verify_all_wave3.py) · 31-cell table: [`results_table.tsv`](proofs_lower_bounds/wave3_complete/results_table.tsv) · Source provers (5 C++14 files): [`src/`](proofs_lower_bounds/wave3_complete/src/) · Checksums: [`wave3_complete/SHA256SUMS.txt`](proofs_lower_bounds/wave3_complete/SHA256SUMS.txt)

### Wave 2 Complete (`proofs_lower_bounds/wave2_complete/`) — 14 Exact Optima & 62 Net-New World Records

[`proofs_lower_bounds/wave2_complete/`](proofs_lower_bounds/wave2_complete/) provides a **complete, self-contained, 64-bit integer-certified lower-bound proof package** (a strict superset of v1 `b11_t4/`), establishing **14 brand-new exact covering numbers** spanning all five strengths $`t \in \{4, 5, 6, 7, 8\}`$, **48 additional improved lower bounds** (**62 net-new world records total**), and four **infinite exact covering families**, strictly beyond both the March 1, 2026 frozen LJCR table and Alfonso Gippini Requeijo (`arXiv:2610.31696`, October 2026; 25 settled values refuting $`L \le 10`$ blocks / exact values $`\le 11`$) together with its complete Schönheim/monotonicity closure:

| Theorem | Regime | Sharp Fractional Ceiling (Positive Control) | Brand-New Exact Covering Numbers (14 Total) | Net-New Cells (62 Total) |
| :--- | :--- | :--- | :--- | :--- |
| **Theorem 1** | $`b=11, t=4, d_{\min} \ge 7`$ | $`37/25 = 1.48`$ (`C(37,25,4)=11`) | **6**: `C(22,15,4)=12` *(1996 30-year open)*, `C(24,16,4)=12`, `C(27,18,4)=12`, `C(28,19,4)=12`, `C(34,23,4)=12`, `C(36,24,4)=12` + infinite $`C(9m,6m,4)=C(12m,8m,4)=12`$ | **37** (9 direct + 28 cascade) |
| **Theorem 2** | $`b=11, t=5, d_{\min} \ge 8`$ | $`25/19 \approx 1.3158`$ (`C(25,19,5)=11`) | **4**: `C(24,18,5)=12`, `C(28,21,5)=12`, `C(29,22,5)=12`, `C(32,24,5)=12` + infinite $`C(16m,12m,5)=C(20m,15m,5)=12`$ | **17** (5 direct + 12 cascade) |
| **Theorem 3** | $`b=13, t=6`$ | $`5/4 = 1.25`$ (`C(15,12,6)=13`, $`\max \lvert E \rvert \le 3`$) | **2**: `C(24,19,6)=14`, `C(28,22,6)=14` (first $`t=6`$ exact optima) | **6** (2 direct + 4 cascade) |
| **Theorem 4** | $`b=14, t=7 \to t=8`$ | $`17/14 \approx 1.2143`$ (`C(34,28,7)=14`) | **2**: `C(22,18,7)=15`, `C(23,19,8)=19` (first $`t=7, 8`$ exact optima) | **2** (1 direct + 1 cascade) |

- **Proof Rigor & Independent Verification**:
  - Unified dual complement-hypergraph framework combining Tutte–Berge maximal matching classification, complementary slackness, Fano-line parity, **pure 64-bit integer Weak LP Duality clause branching** (`P * comp_W > Q * S`, zero floating-point trust), exact rational dual verification of every MWU false positive, and HiGHS exact MILP.
  - All 6 explicit 1-based positive-control coverings (`C(37,25,4)=11`, `C(25,17,4)=11`, `C(25,19,5)=11`, `C(15,12,6)=13`, `C(30,25,7)=14`, `C(34,28,7)=14`) pass 100% coverage in both `verify_all_wave2.py` and standalone C++ `verify_cover.cpp`.
  - Full paper: [`PROOF_THEOREMS_WAVE2.md`](proofs_lower_bounds/wave2_complete/PROOF_THEOREMS_WAVE2.md) · Overview: [`wave2_complete/README.md`](proofs_lower_bounds/wave2_complete/README.md) · One-click verifier (~5s): [`verify_all_wave2.py`](proofs_lower_bounds/wave2_complete/verify_all_wave2.py) · 62-cell table: [`results_table.tsv`](proofs_lower_bounds/wave2_complete/results_table.tsv) · Source provers (5 C++14 files): [`src/`](proofs_lower_bounds/wave2_complete/src/) · Checksums: [`wave2_complete/SHA256SUMS.txt`](proofs_lower_bounds/wave2_complete/SHA256SUMS.txt)

### Wave 1 Archive (`proofs_lower_bounds/b11_t4/` — Zenodo `v1.4.0` & Cairn Commons `C-205`)

The initial `b = 11, t = 4` package (27 net-new cells, 4 exact optima `C(24,16,4)=12`, `C(27,18,4)=12`, `C(34,23,4)=12`, `C(36,24,4)=12`, superseded by Wave 2 Theorem 1 above) is preserved unchanged under [`proofs_lower_bounds/b11_t4/`](proofs_lower_bounds/b11_t4/):
- Full paper: [`PROOF_THEOREM_B11_T4.md`](proofs_lower_bounds/b11_t4/PROOF_THEOREM_B11_T4.md) · Exact C++14 prover: [`prove_b11_t4.cpp`](proofs_lower_bounds/b11_t4/prove_b11_t4.cpp) · Independent Python auditor: [`verify_all_proofs.py`](proofs_lower_bounds/b11_t4/verify_all_proofs.py) · 27-cell table: [`results_table.tsv`](proofs_lower_bounds/b11_t4/results_table.tsv) · Checksums: [`b11_t4/SHA256SUMS.txt`](proofs_lower_bounds/b11_t4/SHA256SUMS.txt) · Permanent Zenodo DOI (`v1.4.0`): [10.5281/zenodo.25430379](https://doi.org/10.5281/zenodo.25430379) · Cairn Commons claim: [`C-205`](https://cairn-commons.com/claims/C-205)

---

## Wave 5 New Records (5 Records / −13 Blocks — Live-Checked 2026-12-20)

| Parameter `C(v,k,t)` | Live Best `b` (2026-12-20) | **New Record `b`** | Improvement | Known Lower Bound | $\binom{v}{t}$ | Previous Holder (Date) | Record File | Cairn Commons Status | SHA-256 (prefix) |
|---|---:|---:|---:|---:|---:|---|---|---|---|
| **C(39, 9, 4)** | 926 | **918** | **−8** | 681 | 82,251 | Jan de Heer & Steve Muir (2026-02-28) | [`C_39_9_4_b918.txt`](submissions/C_39_9_4_b918.txt) | Unclaimed (ready to submit) | `100e8b4f227e` |
| **C(31, 9, 4)** | 385 | **383** | **−2** | 286 | 31,465 | Anastasios Tampakis (2018-12-14) | [`C_31_9_4_b383.txt`](submissions/C_31_9_4_b383.txt) | Unclaimed (ready to submit) | `57a9c3851a02` |
| **C(30, 9, 4)** | 345 | **344** | **−1** | 257 | 27,405 | Anastasios Tampakis (2019-10-05) | [`C_30_9_4_b344.txt`](submissions/C_30_9_4_b344.txt) | Unclaimed (ready to submit) | `dd2f33816706` |
| **C(19, 10, 6)** | 230 | **229** | **−1** | 187 | 27,132 | Jan de Heer & Steve Muir (2005-12-12) | [`C_19_10_6_b229.txt`](submissions/C_19_10_6_b229.txt) | Unclaimed (ready to submit) | `418edff76bd2` |
| **C(17, 10, 6)** | 118 | **117** | **−1** | 89 | 12,376 | Jan de Heer & Steve Muir (2007-11-30) | [`C_17_10_6_b117.txt`](submissions/C_17_10_6_b117.txt) | Unclaimed (ready to submit) | `cc5c8c1dec08` |

---

## Wave 4 Records (10 Records / −53 Blocks — Live-Checked 2026-12-19)

| Parameter `C(v,k,t)` | Live Best `b` (2026-12-19) | **New Record `b`** | Improvement | Known Lower Bound | $\binom{v}{t}$ | Previous Holder (Date) | Record File | Cairn Commons Status | SHA-256 (prefix) |
|---|---:|---:|---:|---:|---:|---|---|---|---|
| **C(22, 11, 6)** | 342 | **324** | **−18** | 228 | 74,613 | Jan de Heer & Steve Muir (2008-09-26) | [`C_22_11_6_b324.txt`](submissions/C_22_11_6_b324.txt) | Unclaimed (ready to submit) | `ac1852942b24` |
| **C(30, 12, 5)** | 349 | **335** | **−14** | 225 | 142,506 | kleszek (2016-11-09) | [`C_30_12_5_b335.txt`](submissions/C_30_12_5_b335.txt) | Unclaimed (ready to submit) | `66ae42f65cec` |
| **C(29, 12, 5)** | 295 | **287** | **−8** | 203 | 118,755 | kleszek (2019-04-25) | [`C_29_12_5_b287.txt`](submissions/C_29_12_5_b287.txt) | Beats [`C-114`](https://cairn-commons.com/claims/C-114) (`291` → `287`, −4) | `db45cd3e07c5` |
| **C(46, 15, 4)** | 211 | **208** | **−3** | 138 | 163,185 | Franco Atzeni (2025-03-23) | [`C_46_15_4_b208.txt`](submissions/C_46_15_4_b208.txt) | Unclaimed (ready to submit) | `0afdb974d1c9` |
| **C(23, 11, 5)** | 131 | **128** | **−3** | 99 | 33,649 | Jan de Heer & Steve Muir (2005-07-25) | [`C_23_11_5_b128.txt`](submissions/C_23_11_5_b128.txt) | Unclaimed (ready to submit) | `5563107741a6` |
| **C(21, 10, 5)** | 145 | **143** | **−2** | 114 | 20,349 | Jan de Heer & Steve Muir (2006-02-24) | [`C_21_10_5_b143.txt`](submissions/C_21_10_5_b143.txt) | Unclaimed (ready to submit) | `713a6a410ab9` |
| **C(25, 12, 5)** | 133 | **131** | **−2** | 96 | 53,130 | Jan de Heer & Steve Muir (2009-09-25) | [`C_25_12_5_b131.txt`](submissions/C_25_12_5_b131.txt) | Unclaimed (ready to submit) | `b79aa5f693a4` |
| **C(37, 15, 4)** | 93 | **92** | **−1** | 72 | 66,045 | Franco Atzeni (2024-10-09) | [`C_37_15_4_b92.txt`](submissions/C_37_15_4_b92.txt) | Unclaimed (ready to submit) | `8c33c203b9b9` |
| **C(22, 11, 5)** | 108 | **107** | **−1** | 84 | 26,334 | Jan de Heer & Steve Muir (2017-09-10) | [`C_22_11_5_b107.txt`](submissions/C_22_11_5_b107.txt) | Unclaimed (ready to submit) | `15811db0d51d` |
| **C(20, 11, 6)** | 172 | **171** | **−1** | 119 | 38,760 | Jan de Heer & Steve Muir (2006-06-26) | [`C_20_11_6_b171.txt`](submissions/C_20_11_6_b171.txt) | Unclaimed (ready to submit) | `13a1e7abb0fd` |

---

## Wave 3 Records (8 Records / −144 Blocks — Live-Checked 2026-12-19)

| Parameter `C(v,k,t)` | Live Best `b` (2026-12-19) | **New Record `b`** | Improvement | Known Lower Bound | $\binom{v}{t}$ | Previous Holder (Date) | Record File | Cairn Commons Status | SHA-256 (prefix) |
|---|---:|---:|---:|---:|---:|---|---|---|---|
| **C(29, 11, 5)** | 544 | **484** | **−60** | 291 | 118,755 | Jan de Heer & Steve Muir (2016-10-14) | [`C_29_11_5_b484.txt`](submissions/C_29_11_5_b484.txt) | [`C-201`](https://cairn-commons.com/claims/C-201) (machine verified) | `3f38190ccc23` |
| **C(27, 10, 5)** | 607 | **575** | **−32** | 422 | 80,730 | Giovanni Acerbi (2024-02-08) | [`C_27_10_5_b575.txt`](submissions/C_27_10_5_b575.txt) | [`C-202`](https://cairn-commons.com/claims/C-202) (machine verified) | `66a7efd9680e` |
| **C(26, 12, 5)** | 172 | **153** | **−19** | 120 | 65,780 | CR DP construction (2026-12-18) | [`C_26_12_5_b153.txt`](submissions/C_26_12_5_b153.txt) | Unclaimed (ready to submit) | `25b045851593` |
| **C(28, 12, 5)** | 253 | **236** | **−17** | 168 | 98,280 | Jan de Heer & Steve Muir (2026-02-28) | [`C_28_12_5_b236.txt`](submissions/C_28_12_5_b236.txt) | Unclaimed (ready to submit) | `ff1eb55e5b64` |
| **C(31, 11, 5)** | 654 | **649** | **−5** | 465 | 169,911 | Jan de Heer & Steve Muir (2026-02-28) | [`C_31_11_5_b649.txt`](submissions/C_31_11_5_b649.txt) | Unclaimed (ready to submit) | `2c53d67fb24e` |
| **C(49, 15, 4)** | 275 | **270** | **−5** | 203 | 211,876 | Franco Atzeni (2025-12-16) | [`C_49_15_4_b270.txt`](submissions/C_49_15_4_b270.txt) | Unclaimed (ready to submit) | `f6c2593bd4c2` |
| **C(31, 12, 5)** | 429 | **426** | **−3** | 290 | 169,911 | Jan de Heer & Steve Muir (2006-06-26) | [`C_31_12_5_b426.txt`](submissions/C_31_12_5_b426.txt) | Unclaimed (ready to submit) | `191f9fbaa67e` |
| **C(32, 12, 5)** | 543 | **540** | **−3** | 318 | 201,376 | Sveta Marjanovic (2019-05-29) | [`C_32_12_5_b540.txt`](submissions/C_32_12_5_b540.txt) | Unclaimed (ready to submit) | `be7581841515` |

---

## Waves 1–2 Records (6 Records / −14 Blocks — Live-Checked 2026-12-19)

| Parameter `C(v,k,t)` | Live Best `b` (2026-12-19) | **New Record `b`** | Improvement | Known Lower Bound | $\binom{v}{t}$ | Previous Holder (Date) | Record File | Third-Party Verification (Cairn Commons) | SHA-256 (prefix) |
|---|---:|---:|---:|---:|---:|---|---|---|---|
| **C(43, 14, 4)** | 218 | **214** | **−4** | 151 | 123,410 | Franco Atzeni (2025-10-15) | [`C_43_14_4_b214.txt`](submissions/C_43_14_4_b214.txt) | [`C-196`](https://cairn-commons.com/claims/C-196) (machine verified) | `55f4029454f7` |
| **C(39, 13, 4)** | 195 | **192** | **−3** | 135 | 82,251 | Franco Atzeni (2025-10-15) | [`C_39_13_4_b192.txt`](submissions/C_39_13_4_b192.txt) | [`C-197`](https://cairn-commons.com/claims/C-197) (machine verified) | `b9b281856924` |
| **C(40, 13, 4)** | 219 | **217** | **−2** | 151 | 91,390 | Franco Atzeni (2025-03-23) | [`C_40_13_4_b217.txt`](submissions/C_40_13_4_b217.txt) | [`C-198`](https://cairn-commons.com/claims/C-198) (machine verified) | `9835d0cafc22` |
| **C(40, 14, 4)** | 150 | **149** | **−1** | 112 | 91,390 | Franco Atzeni (2025-10-15) | [`C_40_14_4_b149.txt`](submissions/C_40_14_4_b149.txt) | [`C-199`](https://cairn-commons.com/claims/C-199) (machine verified) | `cc2e30698aed` |
| **C(41, 14, 4)** | 160 | **159** | **−1** | 118 | 101,270 | Giovanni Acerbi (2023-05-05) | [`C_41_14_4_b159.txt`](submissions/C_41_14_4_b159.txt) | [`C-200`](https://cairn-commons.com/claims/C-200) (machine verified) | `ac8dd45c029b` |
| **C(35, 13, 4)** | 124 | **121** | **−3** | 100 | 52,360 | Franco Atzeni (2025-10-15) | [`C_35_13_4_b121.txt`](submissions/C_35_13_4_b121.txt) | Matches [`C-132`](https://cairn-commons.com/claims/C-132) (`@kvnloo`, 2026-12-08) | `45502f9c2f01` |

- **Machine-readable manifest**: [`records.tsv`](records.tsv)
- **Cryptographic checksums** (29 record `.txt` files + `verify_cover.cpp`): [`SHA256SUMS.txt`](SHA256SUMS.txt)
- **Full search & cascade log**: [`records/verified_vkt_records.jsonl`](records/verified_vkt_records.jsonl)

> *Archive note*: Five additional improvements found against our 2026-12-14 CSV snapshot were excluded from `submissions/` after live checks on 2026-12-19 showed newer Covering Repository records from Dec 16–18: `C(36,14,4)=103` (matched 12-17), `C(37,14,4)=108` (surpassed to 107 on 12-17), `C(24,10,4)=86` (matched 12-18 by Adam Faust), `C(28,10,4)=149` (surpassed to 147 on 12-16 by Luciano R. & Giovanni Acerbi), and `C(22,10,6)=707` (surpassed to 701 on 12-16 by Bluskov & Sidorenko).

---

## File Format Specification

Every file in [`submissions/`](submissions/) strictly satisfies:

- **1-based element indexing**: integers in `1..v`
- **One $k$-block per line**: exactly $k$ distinct integers in ascending order, separated by a single ASCII space (`" "`)
- **Zero extraneous content**: no headers, no comments, no blank lines, no UTF-8 BOM, LF (`\n`) line endings
- **No duplicate blocks**: all $b$ blocks are unique and lexicographically sorted
- **Exact full coverage**: 0 uncovered $t$-subsets out of $\binom{v}{t}$ (100.000000%)

---

## Independent Verification

### 1. Pure-Python Format + SHA-256 + Exact Coverage Check

```bash
python verify_all_submissions.py
```

### 2. Compile & Run Standalone C++ Verifier (`verify_cover.cpp`)

```bash
python build.py verify_cover
python verify_all_submissions.py --use-cpp
```

Or verify any single file directly (zero dependencies, C++14+):

```bash
g++ -O3 -std=c++14 verify_cover.cpp -o verify_cover
./verify_cover submissions/C_22_11_6_b324.txt 22 11 6 6 --expect-b 324
```

### 3. Verify SHA-256 Checksums

```bash
sha256sum -c SHA256SUMS.txt
```

---

## Solver & Orchestration Overview

- **`verify_cover.cpp`**: Standalone, zero-shared-code verifier for both $C(v, k, t)$ and extended lottery coverings $C(v, k, t, m)$ ($v \le 128$).
- **`cover_vkt.cpp`**: Incremental local-search solver for $C(v, k, t)$ ($v \le 64, k \le 24, t \le 8$) maintaining exact `cov_t`, `owner_xor`, `block_unique_cnt`, $O(1)$ `block_break[b][e]`, single-pass shared `make_w` neighborhood evaluation, `weighted_list` zero-drift weight decay, `MaskHashSet` duplicate-block interception, and RWLS with 95%-heaviest-of-4 uncovered selection. Verified via 10,000-step `-DDEBUG_VERIFY_EVERY_STEP` brute-force invariant checks across warm-start drop + LNS + weighting + decay.
- **`cover_vktm.cpp`**: Dual-layer incremental local-search solver for extended/lottery coverings $C(v, k, t, t+1)$.
- **`run_vkt_batch.py`**: 28-core anti-homogenization portfolio orchestrator (14 workers diverse 1-block drop via `topk`/`prob` + 14 workers LNS drop 2–3 with guided greedy refill), hard stop-loss, mandatory independent verification, and automatic `b - 1` cascade shrinking.
- **`build.py`**: Cross-compiler build helper (GCC/MinGW, Clang, Zig).

---

## License

Released under the [MIT License](LICENSE) for open verification, citation, and reuse by the combinatorial design community.
