"""Measure warm OpenSF C++ compilations without changing Ninja's outputs."""

import argparse
import json
from pathlib import Path
import shlex
from statistics import median
import subprocess
import sys
import tempfile
import time


def elapsed_ms(command, directory):
    start = time.perf_counter()
    result = subprocess.run(command, cwd=directory, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    if result.returncode:
        sys.stderr.buffer.write(result.stderr)
        raise SystemExit(result.returncode)
    return (time.perf_counter() - start) * 1000


def measure(entry, output, runs):
    directory = Path(entry["directory"])
    command = shlex.split(entry["command"])
    command[command.index("-o") + 1] = str(output)
    scan = None
    maps = [arg for arg in command if arg.startswith("@") and arg.endswith(".modmap")]
    if maps:
        cache = (directory / "CMakeCache.txt").read_text().splitlines()
        scanner = next((line.split("=", 1)[1] for line in cache
                        if line.startswith("CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS:FILEPATH=")), None)
        if not scanner:
            raise SystemExit(f"No C++ dependency scanner configured in {directory}")
        for arg in maps:
            if not (directory / arg[1:]).is_file():
                raise SystemExit(f"Build {entry['file']} first to generate {arg[1:]}")
        scan = [scanner, "-format=p1689", "--", *[arg for arg in command if arg not in maps]]

    samples = []
    for _ in range(runs):
        scan_ms = elapsed_ms(scan, directory) if scan else 0
        compile_ms = elapsed_ms(command, directory)
        samples.append((scan_ms, compile_ms, scan_ms + compile_ms))
    return [median(column) for column in zip(*samples)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=Path("out/build/linux-dev"))
    parser.add_argument("--runs", type=int, default=3)
    parser.add_argument("sources", type=Path, nargs="+")
    args = parser.parse_args()
    if args.runs < 1:
        parser.error("--runs must be positive")
    database = args.build_dir / "compile_commands.json"
    if not database.is_file():
        parser.error(f"{database} not found; configure the linux-dev preset first")
    entries = json.loads(database.read_text())
    print("Median ms:  scan  compile    total  source")
    with tempfile.TemporaryDirectory(dir=args.build_dir.resolve()) as scratch:
        for source in args.sources:
            path = source.resolve()
            matches = [entry for entry in entries if Path(entry["file"]) == path]
            if source.suffix != ".cpp":
                parser.error(f"expected a .cpp source, got {source}")
            if len(matches) != 1:
                parser.error(f"expected one compile command for {source}, found {len(matches)}")
            scan, compile_ms, total = measure(matches[0], Path(scratch) / "sample.o", args.runs)
            print(f"           {scan:5.0f}  {compile_ms:7.0f}  {total:7.0f}  {source}", flush=True)


if __name__ == "__main__":
    main()
