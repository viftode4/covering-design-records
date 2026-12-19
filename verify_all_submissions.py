#!/usr/bin/env python3
"""Independent format, checksum, and exact-coverage verifier for submissions/*.txt and verify_cover.cpp."""

from __future__ import annotations

import argparse
import csv
import hashlib
import math
import os
import re
import subprocess
import sys
from itertools import combinations
from pathlib import Path

LINE_RE = re.compile(r"^[1-9][0-9]*( [1-9][0-9]*)*$")


def load_sha256sums(path: Path) -> dict[str, str]:
    sums: dict[str, str] = {}
    if not path.exists():
        return sums
    for raw in path.read_text(encoding="ascii").splitlines():
        line = raw.strip()
        if not line:
            continue
        digest, rel = line.split(None, 1)
        sums[rel.strip()] = digest.strip().lower()
    return sums


def verify_one(
    repo_root: Path,
    rel_path: str,
    v: int,
    k: int,
    t: int,
    m: int,
    expect_b: int,
    expect_sha: str,
    cpp_verifier: Path | None,
) -> None:
    fpath = repo_root / rel_path
    if not fpath.is_file():
        raise AssertionError(f"Missing file: {rel_path}")

    raw = fpath.read_bytes()
    if raw.startswith(b"\xef\xbb\xbf"):
        raise AssertionError(f"{rel_path}: UTF-8 BOM not allowed")
    if b"\r" in raw:
        raise AssertionError(f"{rel_path}: CRLF/CR not allowed (must be LF)")
    if not raw.endswith(b"\n"):
        raise AssertionError(f"{rel_path}: missing trailing newline")

    digest = hashlib.sha256(raw).hexdigest()
    if expect_sha and digest != expect_sha.lower():
        raise AssertionError(f"{rel_path}: sha256 mismatch ({digest} != {expect_sha})")

    lines = raw.decode("ascii").split("\n")[:-1]
    if len(lines) != expect_b:
        raise AssertionError(f"{rel_path}: line count {len(lines)} != expected b={expect_b}")

    seen: set[tuple[int, ...]] = set()
    blocks: list[tuple[int, ...]] = []
    for idx, line in enumerate(lines, 1):
        if not LINE_RE.fullmatch(line):
            raise AssertionError(f"{rel_path}:{idx}: invalid formatting: {line!r}")
        nums = [int(x) for x in line.split(" ")]
        if len(nums) != k:
            raise AssertionError(f"{rel_path}:{idx}: block size {len(nums)} != k={k}")
        if len(set(nums)) != k:
            raise AssertionError(f"{rel_path}:{idx}: duplicate elements in block")
        if nums[0] < 1 or nums[-1] > v:
            raise AssertionError(f"{rel_path}:{idx}: elements out of 1..{v}")
        if nums != sorted(nums):
            raise AssertionError(f"{rel_path}:{idx}: block elements not strictly ascending")
        tup = tuple(nums)
        if tup in seen:
            raise AssertionError(f"{rel_path}:{idx}: duplicate block {tup}")
        seen.add(tup)
        blocks.append(tup)

    if blocks != sorted(blocks):
        raise AssertionError(f"{rel_path}: blocks are not lexicographically sorted")

    if m != t:
        raise AssertionError(f"{rel_path}: Python checker currently expects m == t (got m={m}, t={t})")

    covered: set[tuple[int, ...]] = set()
    for blk in blocks:
        covered.update(combinations(blk, t))
    total = math.comb(v, t)
    if len(covered) != total:
        raise AssertionError(f"{rel_path}: uncovered {total - len(covered)} / {total} {t}-subsets")

    cpp_status = "skipped"
    if cpp_verifier is not None:
        res = subprocess.run(
            [str(cpp_verifier), str(fpath), str(v), str(k), str(t), str(m), "--expect-b", str(expect_b)],
            capture_output=True,
            text=True,
        )
        if res.returncode != 0 or not res.stdout.strip().startswith("VALID "):
            raise AssertionError(
                f"{rel_path}: verify_cover failed (rc={res.returncode}): {res.stdout} {res.stderr}"
            )
        cpp_status = "VALID"

    print(
        f"[PASS] C({v},{k},{t}) b={expect_b:3d} | {rel_path:32s} | "
        f"C(v,t)={total:6d} (100%) | cpp={cpp_status} | sha256={digest[:12]}"
    )


def main() -> int:
    ap = argparse.ArgumentParser(description="Verify all submission-ready covering design records.")
    ap.add_argument("--manifest", default="records.tsv", help="Path to records.tsv")
    ap.add_argument("--use-cpp", action="store_true", help="Also run compiled verify_cover executable")
    ap.add_argument("--cpp-bin", default=None, help="Path to verify_cover binary")
    args = ap.parse_args()

    repo_root = Path(__file__).resolve().parent
    manifest_path = repo_root / args.manifest
    sha_map = load_sha256sums(repo_root / "SHA256SUMS.txt")

    cpp_verifier: Path | None = None
    if args.use_cpp or args.cpp_bin:
        cand = Path(args.cpp_bin) if args.cpp_bin else repo_root / ("verify_cover.exe" if os.name == "nt" else "verify_cover")
        if not cand.is_file():
            print(f"ERROR: C++ verifier binary not found at {cand}. Compile with: python build.py verify_cover", file=sys.stderr)
            return 2
        cpp_verifier = cand

    rows = list(csv.DictReader(manifest_path.open("r", encoding="utf-8", newline=""), delimiter="\t"))
    listed_files = {r["file"] for r in rows}

    # Ensure submissions/ contains no stray unlisted files
    sub_dir = repo_root / "submissions"
    actual_files = {f"submissions/{p.name}" for p in sub_dir.iterdir() if p.is_file()}
    if actual_files != listed_files:
        raise AssertionError(
            f"submissions/ mismatch with records.tsv: extra={actual_files - listed_files}, missing={listed_files - actual_files}"
        )

    for row in rows:
        rel = row["file"]
        sha = row["sha256"].strip().lower()
        if sha_map and sha_map.get(rel) != sha:
            raise AssertionError(f"SHA256SUMS.txt mismatch for {rel}")
        verify_one(
            repo_root=repo_root,
            rel_path=rel,
            v=int(row["v"]),
            k=int(row["k"]),
            t=int(row["t"]),
            m=int(row["m"]),
            expect_b=int(row["new_b"]),
            expect_sha=sha,
            cpp_verifier=cpp_verifier,
        )

    # Verify all non-submission files listed in SHA256SUMS.txt (e.g., verify_cover.cpp)
    for rel, expect_sha in sha_map.items():
        if rel in listed_files:
            continue
        fpath = repo_root / rel
        if not fpath.is_file():
            raise AssertionError(f"Missing checksummed file: {rel}")
        digest = hashlib.sha256(fpath.read_bytes()).hexdigest()
        if digest != expect_sha:
            raise AssertionError(f"{rel}: sha256 mismatch ({digest} != {expect_sha})")
        print(f"[PASS] SHA-256 verified | {rel:32s} | sha256={digest[:12]}")

    print(f"\nAll {len(rows)} submission files + SHA256SUMS.txt PASSED strict format, checksum, and 100% exact coverage checks.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
