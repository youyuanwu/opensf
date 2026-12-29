"""Reject retired KTL Linux shims and limit the remaining inline helpers."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
KTL = ROOT / "src/prod/ktl/src"
HEADERS = KTL / "linuxinc"
BASELINE = Path(__file__).with_name("ktl_shims.txt")
RETIRED = """
CreateIoCompletionPort GetQueuedCompletionStatus PostQueuedCompletionStatus
KtlAttachThread TlsGetKxmHandle KtlCloseHandle KtlGetLastError KtlSetLastError
KtlExpandEnvironmentStringsA KtlExpandEnvironmentStringsW KtlGetEnvironmentVariableA
KtlGetEnvironmentVariableW KtlGetModuleFileNameW KtlGetCurrentProcess KtlInitUnicodeString
KtlCaptureStackBackTrace KtlSymFromAddr KtlSymGetLineFromAddr64 KtlSymInitialize
KtlVirtualProtect KtlEventRegister KtlEventEnabled KtlEventDataDescCreate KtlEventWrite
KtlDbgPrintEx KtlDebugBreak KtlRtlRandomEx KtlUuidCreate InterlockedAdd64 RtlNtStatusToDosError
""".split()
# Match C names and Itanium global functions without demangling unrelated templates.
MANGLED = [f"_Z{len(name)}{name}" for name in RETIRED]
MANGLED += ["_ZN13IHandleObjectC", "_ZN13IHandleObjectD", "_ZN10IocpHandleC", "_ZN10IocpHandleD"]
SYMBOL = re.compile(r": (" + "|".join(RETIRED) + r"|(?:" + "|".join(MANGLED) + r")\S*) ")


def header_shims():
    entries = set()
    text = (HEADERS / "KInterlocked.h").read_text()
    for definition in re.findall(r"^[ \t]*#\s*define\s+(.+)", text, re.MULTILINE):
        entries.add("alias " + " ".join(definition.split()))
    for name in re.findall(r"\binline\s+[\w\s*]+?\b(\w+)\s*\(", text):
        if name not in ("compare_exchange", "exchange"):  # ktl::detail implementations
            entries.add(f"inline {name}")
    return entries


def inventory(build):
    objects = {}
    for entry in json.loads((build / "compile_commands.json").read_text()):
        directory = Path(entry["directory"])
        source = (directory / entry["file"]).resolve()
        if not (source.is_relative_to(ROOT / "src") or source.is_relative_to(ROOT / "opensf")):
            continue
        obj = directory / entry["output"]
        if source.name in ("ktlpal.cpp", "KtlEnvironment.cpp"):
            raise ValueError(f"retired KTL backend in build: {source}")
        objects[str(obj)] = source.relative_to(ROOT).as_posix()
    if "src/prod/ktl/src/src/kxm/user/KXMApi.cpp" not in objects.values():
        raise ValueError("expected a full native build including KXM")

    references = set()
    paths = list(objects)
    # Check both definitions (including weak fallbacks) and undefined references.
    for start in range(0, len(paths), 16):
        output = subprocess.check_output(["nm", "-AgP", *paths[start:start + 16]], text=True)
        for match in SYMBOL.finditer(output):
            begin = output.rfind("\n", 0, match.start()) + 1
            obj = output[begin:match.start()]
            references.add(f"{match[1]} {objects[obj]}")
    return references | header_shims(), len(objects)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "out/build/linux-dev")
    parser.add_argument("--snapshot", action="store_true", help="print retired symbols and header shims")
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
        headers = sum(entry.startswith(("alias ", "inline ")) for entry in current)
        print(f"Checked {count} native objects: {len(current) - headers} retired symbol/source pairs, "
              f"{headers} header shims.")
        return int(bool(unexpected))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
