"""Reject retired KTL Linux compatibility symbols in native objects."""

import argparse
import json
from pathlib import Path
import re
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[2]
KTL_SRC = ROOT / "src/prod/ktl/src/src"
LEGACY_DIRS = (KTL_SRC.parent / "legacy", ROOT / "src/prod/src/ktllogger/sys/legacy")
RETIRED_SOURCES = {
    "ktlpal.cpp", "KtlEnvironment.cpp", "knt.cpp", "ksemaphore.cpp", "kthread.cpp", "kspinlock.cpp",
    "KDomPipe.cpp", "kresourcelock.cpp", "ktask.cpp", "knetworkendpoint.cpp", "kserial.cpp", "ValidateLinuxLog.cpp",
    "kbitmap.cpp", "KTextFile.cpp", "KtlLogMarshal.cpp", "KtlLogMarshalUser.cpp", "KtlLogMarshalKernel.cpp",
    "ManagerShimUser.cpp", "ContainerShimUser.cpp", "StreamShimUser.cpp", "InProcDevIoCtl.cpp",
    "kcachedblockfile.cpp", "kreadcache.cpp", "krangelock.cpp", "palerr.cpp",
}
RETIRED = Path(__file__).with_name("ktl_shims.txt").read_text().split()
# Match C names and Itanium global functions without demangling unrelated templates.
MANGLED = [f"_Z{len(name)}{name}" for name in RETIRED]
MANGLED += ["_ZN13IHandleObjectC", "_ZN13IHandleObjectD", "_ZN10IocpHandleC", "_ZN10IocpHandleD"]
RETIRED_CLASSES = ("KNt", "KSemaphore", "KThread", "KSpinLock", "KInStackSpinLock",
                   "KGlobalSpinLockStorage", "KReaderWriterSpinLock", "KCoQuotaGate",
                   "KSharedAsyncLock", "KAsyncContextInterceptor", "KSPtrBrokerBase", "KAdaptiveTimerRoot")
MANGLED += [f"_ZN{qualifier}{len(name)}{name}" for name in RETIRED_CLASSES for qualifier in ("", "K")]
SYMBOL = re.compile(r": (" + "|".join(RETIRED) + r"|(?:" + "|".join(MANGLED) + r")\S*) ")


def inventory(build):
    objects = {}
    for entry in json.loads((build / "compile_commands.json").read_text()):
        directory = Path(entry["directory"])
        source = (directory / entry["file"]).resolve()
        if not (source.is_relative_to(ROOT / "src") or source.is_relative_to(ROOT / "opensf")):
            continue
        obj = directory / entry["output"]
        if obj.suffix == ".bmi":
            continue
        if (any(source.is_relative_to(directory) for directory in LEGACY_DIRS)
                or source.name in RETIRED_SOURCES or source.is_relative_to(KTL_SRC / "kxm")
                or (source.parent == KTL_SRC and source.name.startswith("kawipc"))):
            raise ValueError(f"retired KTL backend in build: {source}")
        objects[str(obj)] = source.relative_to(ROOT).as_posix()
    if "src/prod/ktl/src/src/kblockfile.cpp" not in objects.values():
        raise ValueError("expected a full native build including KBlockFile")

    references = set()
    paths = list(objects)
    # Check both definitions (including weak fallbacks) and undefined references.
    for start in range(0, len(paths), 16):
        output = subprocess.check_output(["nm", "-AgP", *paths[start:start + 16]], text=True)
        for match in SYMBOL.finditer(output):
            begin = output.rfind("\n", 0, match.start()) + 1
            obj = output[begin:match.start()]
            references.add(f"{match[1]} {objects[obj]}")
    return references, len(objects)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=ROOT / "out/build/linux-dev")
    parser.add_argument("--snapshot", action="store_true", help="print retired symbols and their sources")
    args = parser.parse_args()
    try:
        current, count = inventory(args.build_dir)
        if args.snapshot:
            for entry in sorted(current):
                print(entry)
            return 0
        for entry in sorted(current):
            print(f"New KTL shim dependency: {entry}", file=sys.stderr)
        print(f"Checked {count} native objects: {len(current)} retired KTL symbol/source pairs.")
        return int(bool(current))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
