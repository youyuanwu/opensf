"""Check SDK record layouts and private names used by ABI providers and generated IIDs."""

import argparse
from collections import Counter
import json
from pathlib import Path
import re
import shlex
import subprocess
import sys
import tempfile


SDK = Path(__file__).resolve().parents[1] / "compat/sdk"
DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+(\w+).*", re.MULTILINE)


def commands(build):
    for entry in json.loads((build / "compile_commands.json").read_text()):
        if str(SDK) not in entry["command"]:
            continue
        args = shlex.split(entry["command"])
        if f"-I{SDK}" not in args:
            continue
        # Preprocessing needs the real defines and include order, not BMI or object output flags.
        flags = [arg for arg in args[:args.index("-o")] if not arg.startswith("@")]
        yield Path(entry["file"]), flags


def typedef_tags(node):
    # In "typedef struct _X { ... } X", the alias, not the tag, is the SDK name.
    if "ownedTagDecl" in node:
        yield node["ownedTagDecl"]["id"]
    for child in node.get("inner", []):
        yield from typedef_tags(child)


def declarations(build, flags, headers):
    source = "".join(f"#include <{header.name}>\n" for header in headers)
    ast = json.loads(subprocess.check_output(
        [*flags, "-x", "c++", "-fsyntax-only", "-Xclang", "-ast-dump=json", "-"],
        cwd=build, input=source, text=True))
    tags = set(typedef_tags(ast))
    header = None
    for node in ast["inner"]:
        # Clang omits repeated source filenames in its JSON dump.
        header = node.get("loc", {}).get("file", header)
        if not header or Path(header).parent != SDK:
            continue
        group = node["inner"] if node["kind"] == "LinkageSpecDecl" else [node]
        for decl in group:
            if decl["kind"] in ("TypedefDecl", "TypeAliasDecl", "FunctionDecl", "VarDecl",
                                "CXXRecordDecl", "EnumDecl") and "name" in decl and decl["id"] not in tags:
                yield decl["name"], Path(header).name


def record_layouts(build, compiler, target, *flags):
    # Clang's freestanding C headers supply the target types without a cross sysroot.
    opensf = SDK.parents[1]
    output = subprocess.check_output(
        [compiler, "-target", target, "-std=c11", "-ffreestanding", "-fsyntax-only",
         "-fms-extensions", "-Wno-ignored-attributes", *flags,
         "-Xclang", "-fdump-record-layouts-complete", "-Xclang", "-fdump-record-layouts-simple",
         f"-I{SDK}", f"-I{opensf / 'include'}", "-Iopensf/sdk-imports",
         opensf / "tests/common/FabricAbi.c"], cwd=build, text=True)
    layouts = {}
    for record in output.split("*** Dumping AST Record Layout"):
        match = re.search(r"^Type: (?:struct|union) (FABRIC_\w+)$", record, re.MULTILINE)
        if not match:
            continue
        # The MS ABI omits DataSize. Compare the three common fields, in bits.
        fields = dict(re.findall(r"^ *(Size|Alignment|FieldOffsets): *(.+)$", record, re.MULTILINE))
        if len(fields) != 3:
            raise ValueError(f"{target}: incomplete Clang layout for {match[1]}")
        layouts[match[1]] = fields
    if "FABRIC_EPOCH" not in layouts:
        raise ValueError(f"{target}: missing Fabric record layouts")
    return layouts


def audit(build, scratch):
    inputs = list(commands(build))
    compiler = next((args for path, args in inputs if path.name == "scalars.cppm"), None)
    c_compiler = next((args[0] for path, args in inputs if path.name.endswith("_i.c")), None)
    if not compiler or not c_compiler:
        raise ValueError("expected native SDK providers and IID definitions in compile_commands.json")
    linux = record_layouts(build, c_compiler, "x86_64-unknown-linux-gnu", "-fshort-wchar")
    windows = record_layouts(build, c_compiler, "x86_64-pc-windows-msvc")
    for name in sorted(linux.keys() | windows.keys()):
        if linux.get(name) != windows.get(name):
            yield f"{name}: x64 layout mismatch: Linux {linux.get(name)}, Windows {windows.get(name)}"
    print(f"Compared {len(linux)} Fabric record layouts on x64 Linux and Windows.")

    headers = sorted(SDK.glob("*.h"))
    names = dict(declarations(build, compiler, headers))
    macros = {}
    for header in headers:
        text = header.read_text().replace("\\\n", "")
        macros.update((name, header.name) for name in DEFINE.findall(text))
        # This also reports empty SAL expansions and #ifdef tests, which leave no output tokens.
        marked = DEFINE.sub(r'\g<0>\n#pragma clang deprecated(\1, "opensf-sdk:\1")', text)
        (scratch / header.name).write_text(marked)

    expanded = set()
    referenced = set()
    for source, flags in inputs:
        args = [f"-I{scratch}" if arg == f"-I{SDK}" else arg for arg in flags]
        result = subprocess.run([*args, "-E", "-P", "-Wdeprecated-pragma", "-fno-caret-diagnostics", source],
                                cwd=build, capture_output=True, text=True)
        if result.returncode:
            raise ValueError(f"{source}: preprocessing failed\n{result.stderr}")
        expanded.update(re.findall(r"opensf-sdk:(\w+)", result.stderr))
        # Count within a translation unit: repeated inclusion alone is not a reference.
        code = re.sub(r'"(?:\\.|[^"\\])*"', "", result.stdout)
        code = re.sub(r"\btypedef\s+(struct|union|enum)\s+\w+\s*(?=\{)", "", code)
        tokens = Counter(re.findall(r"\b\w+\b", code))
        referenced.update(name for name in names if tokens[name] > 1)

    for name in sorted(macros.keys() - expanded):
        yield f"{macros[name]}: unused SDK macro {name}"
    for name in sorted(names.keys() - referenced):
        yield f"{names[name]}: unreferenced SDK declaration {name}"
    print(f"Checked {len(macros)} macros and {len(names)} declarations in {len(inputs)} SDK consumers.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, default=Path("out/build/linux-dev"))
    args = parser.parse_args()
    try:
        with tempfile.TemporaryDirectory() as scratch:
            errors = list(audit(args.build_dir, Path(scratch)))
    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        print(error, file=sys.stderr)
        return 1
    if errors:
        print(*errors, sep="\n", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
