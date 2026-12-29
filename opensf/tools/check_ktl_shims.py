"""Limit KTL Linux compatibility functions, their direct callers and header aliases."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
KTL = ROOT / "src/prod/ktl/src"
BACKEND = KTL / "src/ktlpal.cpp"
HEADERS = KTL / "linuxinc"
BASELINE = Path(__file__).with_name("ktl_shims.txt")


def backend_symbols(obj):
    # Ignore compiler-generated weak template instantiations, but not explicit fallbacks.
    weak = set(re.findall(r"^#pragma weak (\w+)", BACKEND.read_text(), re.MULTILINE))
    output = subprocess.check_output(["nm", "-gP", "--defined-only", obj], text=True)
    symbols = {name: kind for name, kind, *_ in map(str.split, output.splitlines()) if kind in ("T", "W")}
    if not symbols:
        raise ValueError(f"no KTL functions found in {obj}")
    names = subprocess.check_output(["c++filt", *symbols], text=True).splitlines()
    return {symbol: name.partition("(")[0] for symbol, name in zip(symbols, names, strict=True)
            if symbols[symbol] == "T" or name.partition("(")[0] in weak}


def header_shims():
    entries = set()
    for header in ("paldef.h", "KInterlocked.h"):
        text = (HEADERS / header).read_text()
        for definition in re.findall(r"^[ \t]*#\s*define\s+(.+)", text, re.MULTILINE):
            entries.add("alias " + " ".join(definition.split()))
        for name in re.findall(r"\binline\s+[\w\s*]+?\b(\w+)\s*\(", text):
            if name not in ("compare_exchange", "exchange"):  # ktl::detail implementations
                entries.add(f"inline {name}")
    return entries


def inventory(build):
    objects = {}
    backend = None
    for entry in json.loads((build / "compile_commands.json").read_text()):
        directory = Path(entry["directory"])
        source = (directory / entry["file"]).resolve()
        if not (source.is_relative_to(ROOT / "src") or source.is_relative_to(ROOT / "opensf")):
            continue
        obj = directory / entry["output"]
        if source == BACKEND:
            backend = obj
        objects[str(obj)] = source.relative_to(ROOT).as_posix()
    if backend is None:
        raise ValueError("expected a full native build including ktlpal.cpp")

    symbols = backend_symbols(backend)
    references = set()
    paths = list(objects)
    for start in range(0, len(paths), 64):
        output = subprocess.check_output(
            ["nm", "-AgP", "--undefined-only", *paths[start:start + 64]], text=True)
        for line in output.splitlines():
            obj, _, fields = line.partition(": ")
            symbol = fields.partition(" ")[0]
            if symbol in symbols:
                references.add(f"{symbols[symbol]} {objects[obj]}")
    return {f"export {name}" for name in symbols.values()} | references | header_shims(), len(objects)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "out/build/linux-dev")
    parser.add_argument("--snapshot", action="store_true", help="print exports, direct consumers and header shims")
    args = parser.parse_args()
    try:
        current, count = inventory(args.build_dir)
        if args.snapshot:
            for entry in sorted(current):
                print(entry)
            return 0
        unexpected = current - set(BASELINE.read_text().splitlines())
        for entry in sorted(unexpected):
            print(f"New KTL shim dependency: {entry}", file=sys.stderr)
        exports = sum(entry.startswith("export ") for entry in current)
        headers = sum(entry.startswith(("alias ", "inline ")) for entry in current)
        print(f"Checked {count} native objects: {exports} KTL backend functions, "
              f"{len(current) - exports - headers} source/function pairs, {headers} header shims.")
        return int(bool(unexpected))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
