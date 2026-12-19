# Covering Design World Records (`C(v, k, t)`)

Verified upper-bound improvements for combinatorial covering designs $C(v, k, t)$ against the live [Covering Repository](https://www.coveringrepository.com/) (successor to Dan Gordon's La Jolla Covering Repository, frozen March 1, 2026).

- **Verified new world records**: **8 distinct parameter sets** (`-16` blocks cumulative across 16 record-breaking improvements; 8/14 = **57.1%** hit rate across Waves 1–2)
- **Format compliance**: All 8 files under [`submissions/`](submissions/) follow strict submission format (1-based elements `1..v`, one sorted $k$-subset per line, single space delimiter, ASCII LF, zero headers/comments/blank lines/duplicate blocks) — directly compatible with WSV 2.0.8 and standard LJCR/CR verifiers
- **Independent verification**: Every file passes both our zero-shared-code C++ combinadic verifier ([`verify_cover.cpp`](verify_cover.cpp)) and an independent pure-Python exact subset-coverage & formatting checker ([`verify_all_submissions.py`](verify_all_submissions.py))

---

## Leaderboard (8 Verified Records / −16 Blocks)

| Parameter `C(v,k,t)` | Previous Best `b` | New Record `b` | Improvement | Known Lower Bound | $\binom{v}{t}$ | Previous Holder (Date) | Submission File | SHA-256 (prefix) |
|---|---:|---:|---:|---:|---:|---|---|---|
| **C(43, 14, 4)** | 218 | **214** | **−4** | 151 | 123,410 | Franco Atzeni (2025-10-15) | [`C_43_14_4_b214.txt`](submissions/C_43_14_4_b214.txt) | `55f4029454f7` |
| **C(35, 13, 4)** | 124 | **121** | **−3** | 100 | 52,360 | Franco Atzeni (2025-10-15) | [`C_35_13_4_b121.txt`](submissions/C_35_13_4_b121.txt) | `45502f9c2f01` |
| **C(39, 13, 4)** | 195 | **192** | **−3** | 135 | 82,251 | Franco Atzeni (2025-10-15) | [`C_39_13_4_b192.txt`](submissions/C_39_13_4_b192.txt) | `b9b281856924` |
| **C(40, 13, 4)** | 219 | **217** | **−2** | 151 | 91,390 | Franco Atzeni (2025-03-23) | [`C_40_13_4_b217.txt`](submissions/C_40_13_4_b217.txt) | `9835d0cafc22` |
| **C(36, 14, 4)** | 104 | **103** | **−1** | 85 | 58,905 | Franco Atzeni (2025-10-15) | [`C_36_14_4_b103.txt`](submissions/C_36_14_4_b103.txt) | `ce46663c7042` |
| **C(37, 14, 4)** | 109 | **108** | **−1** | 90 | 66,045 | Franco Atzeni (2025-10-15) | [`C_37_14_4_b108.txt`](submissions/C_37_14_4_b108.txt) | `996587733d8a` |
| **C(40, 14, 4)** | 150 | **149** | **−1** | 112 | 91,390 | Franco Atzeni (2025-10-15) | [`C_40_14_4_b149.txt`](submissions/C_40_14_4_b149.txt) | `cc2e30698aed` |
| **C(41, 14, 4)** | 160 | **159** | **−1** | 118 | 101,270 | Giovanni Acerbi (2023-05-05) | [`C_41_14_4_b159.txt`](submissions/C_41_14_4_b159.txt) | `ac8dd45c029b` |

Machine-readable manifest: [`records.tsv`](records.tsv) · Checksums: [`SHA256SUMS.txt`](SHA256SUMS.txt) · Discovery log (all 16 cascade steps): [`records/verified_vkt_records.jsonl`](records/verified_vkt_records.jsonl).

---

## Submission File Format Specification

Every file in [`submissions/`](submissions/) strictly satisfies:

- **1-based element indexing**: integers in `1..v`
- **One $k$-block per line**: exactly $k$ distinct integers in ascending order, separated by a single ASCII space (`" "`)
- **Zero extraneous content**: no headers, no comments, no blank lines, no UTF-8 BOM, LF (`\n`) line endings
- **No duplicate blocks**: all $b$ blocks are unique and lexicographically sorted
- **Exact full coverage**: 0 uncovered $t$-subsets out of $\binom{v}{t}$ (100.000000%)

---

## Independent Verification

### 1. Pure-Python Format + Checksum + Exact Coverage Check

```bash
python verify_all_submissions.py
```

### 2. Compile & Run Independent C++ Verifier (`verify_cover.cpp`)

```bash
python build.py verify_cover
python verify_all_submissions.py --use-cpp
```

Or check a single file directly:

```bash
./verify_cover submissions/C_43_14_4_b214.txt 43 14 4 4 --expect-b 214
```

---

## Solver & Orchestration Overview

- **`cover_vkt.cpp`**: Incremental local-search solver for $C(v, k, t)$ ($v \le 64, k \le 24, t \le 8$) maintaining exact `cov_t`, `owner_xor`, `block_unique_cnt`, $O(1)$ `block_break[b][e]`, single-pass shared `make_w` neighborhood evaluation, `weighted_list` zero-drift weight decay, `MaskHashSet` duplicate-block interception, and RWLS (Record-Weighted Local Search) with 95%-heaviest-of-4 uncovered selection. Verified via 10,000-step `-DDEBUG_VERIFY_EVERY_STEP` brute-force invariant checks across warm-start drop + LNS + weighting + decay.
- **`cover_vktm.cpp`**: Dual-layer incremental local-search solver for extended/lottery coverings $C(v, k, t, t+1)$.
- **`verify_cover.cpp`**: Standalone, zero-shared-code verifier for both $C(v, k, t)$ and $C(v, k, t, m)$ ($v \le 128$).
- **`run_vkt_batch.py`**: 28-core anti-homogenization portfolio runner reconciled against live exports (14 workers diverse 1-block drop via `topk`/`prob` + 14 workers LNS drop 2–3 with guided greedy refill), hard stop-loss & early abort, mandatory independent verification, and automatic `b - 1` cascade shrinking.
- **`build.py`**: Cross-compiler build helper (supports GCC/MinGW, Clang, Zig).

---

## License

Source code and newly discovered covering designs in [`submissions/`](submissions/) are released for public verification and submission to the Covering Repository / combinatorial design community.
