# Covering Design World Records (`C(v, k, t)`)

[![DOI](https://zenodo.org/badge/github/1502940820.svg)](https://doi.org/10.5281/zenodo.25408531)

- **Concept DOI (all versions)**: [10.5281/zenodo.25408531](https://doi.org/10.5281/zenodo.25408531) · **v1.1.0 Archive (14 records, −158 blocks vs live 2026-12-19)**: [10.5281/zenodo.25413933](https://doi.org/10.5281/zenodo.25413933) · **v1.0.0 Archive**: [10.5281/zenodo.25408532](https://doi.org/10.5281/zenodo.25408532)

Fourteen verified upper-bound improvements (**−158 blocks cumulative** against live 2026-12-19 standings) for combinatorial covering designs $C(v, k, t)$ across $t = 4$ and $t = 5$, live-checked against the [Covering Repository](https://www.coveringrepository.com/) (successor to Dan Gordon's La Jolla Covering Repository, frozen March 1, 2026) and [Cairn Commons](https://cairn-commons.com/problems/covering-designs) on **2026-12-19**.

- **Cumulative verified records (Waves 1–3, all live-checked 2026-12-19)**: **14 parameter sets** (**−158 blocks** net vs live board: **8 new records / −144 blocks in Wave 3**, **6 records / −14 blocks in Waves 1–2**)
- **Independent third-party verification**: **6 records** (`C-196`–`C-201`, including Wave 3's headline **−60** record `C(29,11,5) <= 484`) are independently server-side machine-verified on Cairn Commons; the remaining 7 Wave 3 records are confirmed zero-collision on Cairn Commons and queued for subsequent claim windows
- **Format compliance**: All 14 files under [`submissions/`](submissions/) follow strict canonical format — 1-based elements (`1..v`), one sorted $k$-block per line, single ASCII space delimiter, LF line endings, zero headers/comments/blank lines/duplicate blocks
- **Local independent double verification**: Every file passes both our standalone, zero-shared-code C++ combinadic verifier ([`verify_cover.cpp`](verify_cover.cpp)) and our pure-Python exact subset-coverage & SHA-256 checker ([`verify_all_submissions.py`](verify_all_submissions.py))

---

## Wave 3 New Records (8 Records / −144 Blocks — Live-Checked 2026-12-19)

| Parameter `C(v,k,t)` | Live Best `b` (2026-12-19) | **New Record `b`** | Improvement | Known Lower Bound | $\binom{v}{t}$ | Previous Holder (Date) | Record File | Cairn Commons Status | SHA-256 (prefix) |
|---|---:|---:|---:|---:|---:|---|---|---|---|
| **C(29, 11, 5)** | 544 | **484** | **−60** | 291 | 118,755 | Jan de Heer & Steve Muir (2016-10-14) | [`C_29_11_5_b484.txt`](submissions/C_29_11_5_b484.txt) | [`C-201`](https://cairn-commons.com/claims/C-201) (machine verified) | `3f38190ccc23` |
| **C(27, 10, 5)** | 607 | **575** | **−32** | 422 | 80,730 | Giovanni Acerbi (2024-02-08) | [`C_27_10_5_b575.txt`](submissions/C_27_10_5_b575.txt) | Unclaimed (ready to submit) | `66a7efd9680e` |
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
- **Cryptographic checksums** (14 record `.txt` files + `verify_cover.cpp`): [`SHA256SUMS.txt`](SHA256SUMS.txt)
- **Full search & cascade log**: [`records/verified_vkt_records.jsonl`](records/verified_vkt_records.jsonl)

> *Archive note*: Two additional designs originally found during our 2026-12-14 sweep (`C(36,14,4) = 103` and `C(37,14,4) = 108`) were matched (`103`) and surpassed (`107`) on `coveringrepository.com` on 2026-12-17 by Franco Atzeni, and were excluded from `submissions/`.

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
./verify_cover submissions/C_29_11_5_b484.txt 29 11 5 5 --expect-b 484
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
