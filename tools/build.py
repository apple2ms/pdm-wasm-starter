#!/usr/bin/env python3
"""Build one freestanding C script, or every bundled C example."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def tool(env, name):
    candidate = os.environ.get(env) or shutil.which(name)
    if not candidate and sys.platform == "darwin" and shutil.which("brew"):
        package = "llvm" if name == "clang" else "lld"
        prefix = subprocess.check_output(["brew", "--prefix", package], text=True).strip()
        candidate = str(Path(prefix) / "bin" / name)
    if not candidate:
        raise SystemExit(f"Missing {name}; see README. Set {env} to its path.")
    return candidate

p = argparse.ArgumentParser(description=__doc__)
p.add_argument("source", nargs="?", type=Path)
p.add_argument("--all", action="store_true")
p.add_argument("-o", "--output", type=Path)
a = p.parse_args()
if a.all == bool(a.source) or (a.all and a.output):
    p.error("choose SOURCE [-o OUTPUT] or --all")
cc, ld = tool("CLANG", "clang"), tool("WASM_LD", "wasm-ld")
# Apple's system clang does not have the wasm backend. Prefer Homebrew on macOS.
if sys.platform == "darwin" and not os.environ.get("CLANG") and shutil.which("brew"):
    prefix = subprocess.check_output(["brew", "--prefix", "llvm"], text=True).strip()
    cc = str(Path(prefix) / "bin/clang")
for src in sorted((ROOT / "examples").glob("*.c")) if a.all else [a.source.resolve()]:
    out = a.output.resolve() if a.output else ROOT / "build" / (src.stem + ".wasm")
    out.parent.mkdir(parents=True, exist_ok=True)
    obj = out.with_suffix(".o")
    subprocess.run([cc, "--target=wasm32", "-std=c11", "-Oz", "-nostdlib",
                    "-mno-bulk-memory", "-Wall", "-Wextra", "-Werror",
                    "-I", str(ROOT / "include"), "-c", str(src), "-o", str(obj)], check=True)
    subprocess.run([ld, "--no-entry", "--export=on_tick", "--strip-all",
                    "-z", "stack-size=8192", "--initial-memory=65536",
                    "--max-memory=131072", str(obj), "-o", str(out)], check=True)
    data = out.read_bytes()
    if data[:8] != b"\0asm\1\0\0\0" or len(data) > 16384:
        raise SystemExit(f"Invalid or oversized WASM: {out} ({len(data)} bytes)")
    if shutil.which("wasm-validate"):
        subprocess.run(["wasm-validate", str(out)], check=True)
    print(f"{out}: {len(data)} / 16384 bytes")
