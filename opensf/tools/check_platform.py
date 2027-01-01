"""Prevent new OS conditionals in portable native translation units."""

import argparse
import json
from pathlib import Path
import re
import sys


ROOT = Path(__file__).resolve().parents[2]
BASELINE = Path(__file__).with_name("platform_checks.txt")
DIRECTIVE = re.compile(r"^\s*#\s*(?:if|ifdef|ifndef|elif|elifdef|elifndef)\b(.*)", re.MULTILINE)
PLATFORM = re.compile(
    r"\b(?:PLATFORM_UNIX|_?WIN32|_?WIN64|_WINDOWS|WINDOWS|__linux__|__LINUX__|"
    r"__unix__|__APPLE__|__MACH__|__FreeBSD__|LINUX_DISTRIB_\w+)\b"
)
UNIX_INCLUDE = re.compile(
    r'^\s*#\s*include\s*[<"]((?:sys|linux|arpa|netinet|net|liburing|lttng)/[^>"]+|'
    r'(?:unistd|pthread|fcntl|dirent|dlfcn|semaphore|poll|syscall|liburing|execinfo|syslog|'
    r'pwd|grp|sched|netdb|sysmacros|sysinfo|ucontext|utime|uuid/uuid)\.h)[>"]', re.MULTILINE)


def check_ktl_platform(path):
    text = path.read_text(encoding="utf-8-sig").replace("\\\n", "")
    for header in sorted(set(UNIX_INCLUDE.findall(text))):
        yield f"{path}: Unix header {header} in portable KTL; use opensf.os or a selected backend"
    for line in DIRECTIVE.findall(text):
        if match := PLATFORM.search(line.partition("//")[0]):
            yield f"{path}: OS check {match[0]} in portable KTL; use opensf.os or a selected backend"


def inventory(build):
    commands = json.loads((build / "compile_commands.json").read_text())
    sources = set()
    for entry in commands:
        if re.search(r"(?:^|\s)-D\s*_WIN64\b", entry["command"]):
            raise ValueError(f"{entry['file']}: _WIN64 makes OpenSSL select Windows headers on Linux")
        path = (Path(entry["directory"]) / entry["file"]).resolve()
        if path.is_relative_to(ROOT / "src") or path.is_relative_to(ROOT / "opensf"):
            sources.add(path.relative_to(ROOT))
    if Path("src/prod/src/Common/Environment.cpp") not in sources:
        raise ValueError("expected a configured native build, not a partial compile database")

    counts = {}
    for path in sorted(sources):
        # Only explicitly selected backends may introduce new OS conditionals.
        if path.parent in (Path("opensf/os/posix"), Path("opensf/os/windows")):
            continue
        text = (ROOT / path).read_text(encoding="utf-8-sig").replace("\\\n", "")
        count = sum(bool(PLATFORM.search(line.partition("//")[0])) for line in DIRECTIVE.findall(text))
        if count:
            counts[path.as_posix()] = count
    return counts, len(sources)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "out/build/linux-dev")
    parser.add_argument("--snapshot", action="store_true", help="print current counts instead of checking")
    args = parser.parse_args()
    try:
        counts, total = inventory(args.build_dir)
        if args.snapshot:
            for path, count in counts.items():
                print(path, count)
            return 0

        allowed = {}
        for line in BASELINE.read_text().splitlines():
            path, count = line.rsplit(" ", 1)
            allowed[path] = int(count)
        errors = []
        for path, count in counts.items():
            limit = allowed.get(path, 0)
            if count > limit:
                errors.append(f"{path}: {count} OS checks (allowed {limit}); use opensf.os or a selected backend")
        print(f"Checked {total} native sources: {sum(counts.values())} OS checks in {len(counts)} files.")
        if errors:
            print(*errors, sep="\n", file=sys.stderr)
            return 1
    except (OSError, ValueError, KeyError) as error:
        print(error, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
