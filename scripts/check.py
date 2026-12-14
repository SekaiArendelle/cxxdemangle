#!/usr/bin/env python3
"""Run project formatting or clang-tidy using the actual CMake compile database."""

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent


def require_tool(name):
    executable = shutil.which(name)
    if executable is None:
        raise RuntimeError(f"Required tool not found: {name}")
    return executable


def cpp_sources():
    sources = []
    for directory in (ROOT / "include", ROOT / "tests"):
        for source in directory.rglob("*"):
            if "vendor" not in source.relative_to(ROOT).parts and source.suffix in {
                ".hpp", ".h", ".hh", ".cpp", ".cc"
            }:
                sources.append(source)
    return sorted(sources)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    actions = parser.add_subparsers(dest="action", required=True)
    formatting = actions.add_parser("format", help="Format owned C++ files")
    formatting.add_argument("--check", action="store_true", help="Check without editing")
    formatting.add_argument("--tool", default="clang-format")
    tidy = actions.add_parser("tidy", help="Check library headers through test translation units")
    tidy.add_argument("--build-dir", type=Path, default=ROOT / "build")
    tidy.add_argument("--tool", default="clang-tidy")
    arguments = parser.parse_args()
    executable = require_tool(arguments.tool)
    if arguments.action == "format":
        sources = cpp_sources()
        if not sources:
            return 0
        flags = ["--dry-run", "--Werror"] if arguments.check else ["-i"]
        return subprocess.run([executable, *flags, *map(str, sources)], cwd=ROOT).returncode

    build_dir = arguments.build_dir.resolve()
    database = build_dir / "compile_commands.json"
    if not database.is_file():
        raise RuntimeError(f"Missing {database}; configure CMake with Ninja first")
    entries = json.loads(database.read_text(encoding="utf-8"))
    sources = set()
    for entry in entries:
        source = Path(entry["file"])
        if not source.is_absolute():
            source = Path(entry["directory"]) / source
        source = source.resolve()
        if source.is_relative_to(ROOT / "tests"):
            sources.add(source)
    if not sources:
        raise RuntimeError("No library test translation units found in compile database")
    # HeaderFilterRegex alone always allows diagnostics in the main test file.
    # --line-filter matches suffixes. HeaderFilterRegex limits .hpp files to the library.
    line_filter = '--line-filter=[{"name":".hpp"}]'
    result = 0
    for source in sorted(sources):
        completed = subprocess.run(
            [executable, str(source), "-p", str(build_dir), line_filter],
            cwd=ROOT,
        )
        if completed.returncode != 0:
            result = 1
    return result


if __name__ == "__main__":
    try:
        sys.exit(main())
    except (OSError, RuntimeError, ValueError) as error:
        print(f"error: {error}", file=sys.stderr)
        sys.exit(1)
