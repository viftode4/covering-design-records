# Covering Design World Records (`C(v, k, t)`)

[![DOI](https://zenodo.org/badge/github/1502940820.svg)](https://doi.org/10.5281/zenodo.25408531)

- **Zenodo Archive (v1.0.0)**: [10.5281/zenodo.25408532](https://doi.org/10.5281/zenodo.25408532) · **Concept DOI (all versions)**: [10.5281/zenodo.25408531](https://doi.org/10.5281/zenodo.25408531)

Six verified upper-bound improvements (**−14 blocks total**) for combinatorial covering designs $C(v, k, t)$, checked live against the [Covering Repository](https://www.coveringrepository.com/) on **2026-12-19** (successor to Dan Gordon's La Jolla Covering Repository, frozen March 1, 2026).

- **Active unbeaten world records (checked live 2026-12-19)**: **6 parameter sets** (**−14 blocks** net)
- **Format compliance**: All 6 files under [`submissions/`](submissions/) follow strict canonical format — 1-based elements (`1..v`), one sorted $k$-block per line, single ASCII space delimiter, LF line endings, zero headers/comments/blank lines/duplicate blocks
- **Independent verification**: Every file passes both our standalone, zero-shared-code C++ combinadic verifier ([`verify_cover.cpp`](verify_cover.cpp)) and an independent pure-Python exact subset-coverage & SHA-256 checker ([`verify_all_submissions.py`](verify_all_submissions.py))

---

## Verified World-Record Leaderboard (Live-Checked 2026-12-19)

| Parameter `C(v,k,t)` | Live Best `b` (2026-12-19) | **New Record `b`** | Improvement | Known Lower Bound | $\binom{v}{t}$ | Previous Holder (Date) | Record File | Third-Party Verification (Cairn Commons) | SHA-256 (prefix) |
|---|---:|---:|---:|---:|---:|---|---|---|---|
| **C(43, 14, 4)** | 218 | **214** | **−4** | 151 | 123,410 | Franco Atzeni (2025-10-15) | [`C_43_14_4_b214.txt`](submissions/C_43_14_4_b214.txt) | [`C-196`](https://cairn-commons.com/claims/C-196) (machine verified) | `55f4029454f7` |
| **C(39, 13, 4)** | 195 | **192** | **−3** | 135 | 82,251 | Franco Atzeni (2025-10-15) | [`C_39_13_4_b192.txt`](submissions/C_39_13_4_b192.txt) | [`C-197`](https://cairn-commons.com/claims/C-197) (machine verified) | `b9b281856924` |
| **C(40, 13, 4)** | 219 | **217** | **−2** | 151 | 91,390 | Franco Atzeni (2025-03-23) | [`C_40_13_4_b217.txt`](submissions/C_40_13_4_b217.txt) | [`C-198`](https://cairn-commons.com/claims/C-198) (machine verified) | `9835d0cafc22` |
| **C(40, 14, 4)** | 150 | **149** | **−1** | 112 | 91,390 | Franco Atzeni (2025-10-15) | [`C_40_14_4_b149.txt`](submissions/C_40_14_4_b149.txt) | [`C-199`](https://cairn-commons.com/claims/C-199) (submitted, checker queued) | `cc2e30698aed` |
| **C(41, 14, 4)** | 160 | **159** | **−1** | 118 | 101,270 | Giovanni Acerbi (2023-05-05) | [`C_41_14_4_b159.txt`](submissions/C_41_14_4_b159.txt) | [`C-200`](https://cairn-commons.com/claims/C-200) (submitted, checker queued) | `ac8dd45c029b` |
| **C(35, 13, 4)** | 124 | **121** | **−3** | 100 | 52,360 | Franco Atzeni (2025-10-15) | [`C_35_13_4_b121.txt`](submissions/C_35_13_4_b121.txt) | Matches [`C-132`](https://cairn-commons.com/claims/C-132) (`@kvnloo`, 2026-12-08) | `45502f9c2f01` |

- **Machine-readable manifest**: [`records.tsv`](records.tsv)
- **Cryptographic checksums** (6 record `.txt` files + `verify_cover.cpp`): [`SHA256SUMS.txt`](SHA256SUMS.txt)
- **Full search & cascade log**: [`records/verified_vkt_records.jsonl`](records/verified_vkt_records.jsonl)

> *Archive note*: Two additional improvements originally found during our 2026-12-14 sweep (`C(36,14,4) = 103` and `C(37,14,4) = 108`) were matched (`103`) and surpassed (`107`) on `coveringrepository.com` on 2026-12-17 by Franco Atzeni, and have been removed from `submissions/` so this release contains exclusively active unbeaten upper bounds as of 2026-12-19.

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
./verify_cover submissions/C_43_14_4_b214.txt 43 14 4 4 --expect-b 214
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
