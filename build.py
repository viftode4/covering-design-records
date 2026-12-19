#!/usr/bin/env python3
"""Cross-platform C++ builder for Covering Designs solvers & verifiers.
Supports modern g++/clang++/ziglang (C++20) and local TDM-GCC MinGW64 4.9.2 (C++14 + POPCNT/BMI/AVX2).
"""

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile

TARGETS = [
    "verify_cover",
    "cover_vktm",
    "cover_vkt",
]

KNOWN_WINDOWS_COMPILERS = [
    r"G:\Dev-Cpp\MinGW64\bin\g++.exe",
]


def detect_compiler():
    if os.environ.get("CXX"):
        return [os.environ["CXX"]]
    for cand in ("g++", "clang++"):
        path = shutil.which(cand)
        if path:
            return [path]
    if os.name == "nt":
        for path in KNOWN_WINDOWS_COMPILERS:
            if os.path.isfile(path):
                return [path]
    try:
        import ziglang  # noqa: F401
        return [sys.executable, "-m", "ziglang", "c++"]
    except ImportError:
        pass
    raise RuntimeError(
        "No C++ compiler found (CXX, g++, clang++, MinGW64, or python-ziglang)."
    )


def detect_gcc_major(cc):
    try:
        out = subprocess.check_output(cc + ["--version"], stderr=subprocess.STDOUT, text=True)
        first = out.splitlines()[0] if out else ""
        if "clang" in first.lower() or "zig" in first.lower():
            return 99
        m = re.search(r"(\d+)\.(\d+)\.(\d+)", first)
        if m:
            return int(m.group(1))
    except Exception:
        pass
    return 10


def build_targets(targets, debug=False):
    cc = detect_compiler()
    is_win = os.name == "nt"
    is_zig = len(cc) >= 3 and cc[2] == "ziglang"
    gcc_major = detect_gcc_major(cc)

    env = os.environ.copy()
    if is_zig:
        import ziglang
        zig_lib = os.path.join(os.path.dirname(ziglang.__file__), "lib")
        env.setdefault("ZIG_LIB_DIR", zig_lib)
        cache_dir = os.path.join(tempfile.gettempdir(), "covering_zig_cache")
        os.makedirs(cache_dir, exist_ok=True)
        env.setdefault("ZIG_GLOBAL_CACHE_DIR", cache_dir)
        env.setdefault("ZIG_LOCAL_CACHE_DIR", cache_dir)

    if gcc_major < 10:
        # TDM-GCC 4.9.2 / older MinGW64: C++14 + explicit ISA flags (avoids 2014 -march=native issues)
        std_flags = ["-std=c++14", "-mpopcnt", "-mbmi", "-mavx2"]
    else:
        std_flags = ["-std=c++20", "-march=native"]

    opt_flags = (
        ["-O2", "-g", "-DDEBUG_VERIFY_EVERY_STEP"]
        if debug
        else ["-O3", "-DNDEBUG"]
    )
    suffix = "_debug" if debug else ""

    print(f"Using compiler: {' '.join(cc)} (gcc_major={gcc_major}, debug={debug})", flush=True)
    for name in targets:
        src = f"{name}.cpp"
        if not os.path.exists(src):
            print(f"  Skipping {src} (not found)", flush=True)
            continue
        out = f"{name}{suffix}.exe" if is_win else f"{name}{suffix}"
        flags = opt_flags + std_flags + ["-Wall", "-Wextra", "-pthread"]
        cmd = cc + flags + [src, "-o", out]
        print(f"  Compiling {src} -> {out} ...", flush=True)
        subprocess.run(cmd, check=True, env=env)
    print("Build complete!", flush=True)


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description="Build covering design C++ binaries")
    ap.add_argument("targets", nargs="*", help="Target names without .cpp")
    ap.add_argument("--debug", action="store_true", help="Build with -DDEBUG_VERIFY_EVERY_STEP")
    args = ap.parse_args()
    req = args.targets if args.targets else TARGETS
    build_targets(req, debug=args.debug)
