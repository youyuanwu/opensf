"""Check private Linux SDK names against the active ABI providers and generated IIDs."""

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


def audit(build, scratch):
    inputs = list(commands(build))
    compiler = next((args for path, args in inputs if path.name == "scalars.cppm"), None)
    if not compiler or not any(path.name.endswith("_i.c") for path, _ in inputs):
        raise ValueError("expected native SDK providers and IID definitions in compile_commands.json")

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
