#!/usr/bin/env python3
"""
@file check_no_panics.py
@module fortran_serde_no_panics
@brief Verifies that library code (`include/`, `src/`, `fortran/`) contains
zero process-terminating statements (`STOP`, `ERROR STOP`, `PAUSE`,
`CALL ABORT`, `CALL EXIT`, `assert()`, `abort()`, `exit()`, `_Exit()`).
"""

import re
import sys
from pathlib import Path


def strip_c_comments_and_strings(text):
    """Remove C block/line comments and string/char literals from `text`.

    @param text Raw C header or source file content.
    @return Sanitized C source preserving newline positions.
    """
    pattern = re.compile(
        r'//.*?$|/\*.*?\*/|\'(?:\\.|[^\\\'])*\'|"(?:\\.|[^\\"])*"',
        re.DOTALL | re.MULTILINE,
    )
    return pattern.sub(
        lambda m: (
            "\n" * m.group(0).count("\n") if m.group(0).startswith(("/", "*")) else '""'
        ),
        text,
    )


def scan_c_file(path):
    """Scan a C header/source file for forbidden abort/assert/exit calls.

    @param path `Path` to `.c` or `.h` library file.
    @return List of violation strings.
    """
    violations = []
    clean = strip_c_comments_and_strings(path.read_text(encoding="utf-8"))
    bad_re = re.compile(r"\b(assert|abort|exit|_Exit)\s*\(")
    for lno, line in enumerate(clean.splitlines(), start=1):
        m = bad_re.search(line)
        if m:
            violations.append(
                f"{path}:{lno}: forbidden C panic call `{m.group(1)}(...)`"
            )
    return violations


def scan_fortran_file(path):
    """Scan a fixed-form or free-form Fortran library file for `STOP`/`PAUSE`/`ABORT`.

    @param path `Path` to `.f`, `.inc`, `.f90`, or `.f95` library file.
    @return List of violation strings.
    """
    violations = []
    is_fixed = path.suffix.lower() in (".f", ".inc")
    stop_re = re.compile(
        r"(?:^|[;)\s])(?:ERROR\s+STOP|STOP|PAUSE)\b|\bCALL\s+(?:ABORT|EXIT)\b",
        re.IGNORECASE,
    )
    for lno, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), start=1):
        if raw.startswith("#"):
            continue
        if is_fixed:
            if not raw or raw[0] in ("C", "c", "*"):
                continue
            code = raw[6:72]
        else:
            code = raw.split("!")[0]
        code = re.sub(r"'[^']*'|\"[^\"]*\"", "''", code)
        m = stop_re.search(code)
        if m:
            violations.append(
                f"{path}:{lno}: forbidden Fortran termination `{m.group(0).strip()}`"
            )
    return violations


def main():
    """CLI entry point verifying zero panics/aborts across C89 and Fortran SDKs.

    @return Process exit status (`0` when clean, `1` if any violation is found).
    """
    violations = []
    for sub in ("include", "src"):
        for cfile in sorted(Path(sub).rglob("*")):
            if cfile.is_file() and cfile.suffix in (".h", ".c"):
                violations.extend(scan_c_file(cfile))

    for sub in ("include/fortran", "fortran"):
        p = Path(sub)
        if not p.exists():
            continue
        for ffile in sorted(p.rglob("*")):
            if ffile.is_file() and ffile.suffix in (".f", ".inc", ".f90", ".f95"):
                violations.extend(scan_fortran_file(ffile))

    if violations:
        for v in violations:
            print(f"PANIC CHECK ERROR: {v}", file=sys.stderr)
        return 1

    print(
        "OK: Zero panics (`STOP`/`PAUSE`/`ABORT`/`assert`/`exit`) in library sources."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
