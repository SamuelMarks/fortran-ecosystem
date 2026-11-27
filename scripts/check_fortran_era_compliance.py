#!/usr/bin/env python3
"""
@file check_fortran_era_compliance.py
@module fortran_serde_era_linter
@brief Enforces authentic historical dialect rules across all 12 FORTRAN /
Fortran standards (1957 FORTRAN I through ISO Fortran 2023) so pre-standard and
early ANSI files never accidentally use modern extensions permitted by
`-std=legacy`.
"""

import os
import re
import sys

ERA_RULES = [
    {
        "era": "FORTRAN (I) (1957)",
        "files": [
            "fortran/era/f57/fsrd57.f",
            "tests/fortran/test_era_01_fortran_i.f",
        ],
        "optional_files": [
            "examples/f57_1957_reactor_serde.f",
        ],
        "fixed72": True,
        "max_ident": 6,
        "forbid_underscore": True,
        "forbid_keywords": [
            "SUBROUTINE",
            "CALL",
            "COMMON",
            "BLOCK",
            "DATA",
            "LOGICAL",
            "CHARACTER",
            "PARAMETER",
            "IMPLICIT",
            "MODULE",
            "THEN",
            "ENDIF",
        ],
    },
    {
        "era": "FORTRAN II (1958)",
        "files": [
            "fortran/era/f58/fsrd58.f",
            "tests/fortran/test_era_02_fortran_ii.f",
        ],
        "optional_files": [],
        "fixed72": True,
        "max_ident": 6,
        "forbid_underscore": True,
        "forbid_keywords": [
            "LOGICAL",
            "DATA",
            "CHARACTER",
            "PARAMETER",
            "IMPLICIT",
            "MODULE",
            "THEN",
            "ENDIF",
        ],
    },
    {
        "era": "FORTRAN III (1958-61)",
        "files": [
            "fortran/era/f60/fsrd60.f",
            "tests/fortran/test_era_03_fortran_iii.f",
        ],
        "optional_files": [],
        "fixed72": True,
        "max_ident": 6,
        "forbid_underscore": True,
        "forbid_keywords": [
            "LOGICAL",
            "CHARACTER",
            "PARAMETER",
            "IMPLICIT",
            "MODULE",
            "THEN",
            "ENDIF",
        ],
    },
    {
        "era": "FORTRAN IV (1962)",
        "files": [
            "fortran/era/f62/fsrd62.f",
            "tests/fortran/test_era_04_fortran_iv.f",
        ],
        "optional_files": [],
        "fixed72": True,
        "max_ident": 6,
        "forbid_underscore": True,
        "forbid_keywords": [
            "CHARACTER",
            "PARAMETER",
            "IMPLICIT",
            "MODULE",
            "THEN",
            "ENDIF",
        ],
    },
    {
        "era": "FORTRAN 66 (ANSI X3.9-1966)",
        "files": [
            "fortran/era/f66/fsrd66.f",
            "tests/fortran/test_era_05_fortran_66.f",
        ],
        "optional_files": [
            "examples/f66_steam_catalog_serde.f",
        ],
        "fixed72": True,
        "max_ident": 6,
        "forbid_underscore": True,
        "forbid_keywords": [
            "CHARACTER",
            "PARAMETER",
            "IMPLICIT",
            "SAVE",
            "INCLUDE",
            "MODULE",
            "THEN",
            "ENDIF",
        ],
    },
    {
        "era": "FORTRAN 77 (ANSI X3.9-1978)",
        "files": [
            "include/fortran/fortran_serde_f77.inc",
            "fortran/era/f77/fsrd77.f",
            "tests/fortran/test_era_06_fortran_77.f",
        ],
        "optional_files": [
            "examples/f77_weather_soa_sql_json.f",
        ],
        "fixed72": True,
        "max_ident": 6,
        "forbid_underscore": True,
        "forbid_keywords": [
            "MODULE",
            "CONTAINS",
            "ALLOCATABLE",
            "POINTER",
            "INTENT",
            "INTERFACE",
            "USE",
        ],
    },
    {
        "era": "Fortran 90 (ISO/IEC 1539:1991)",
        "files": [
            "fortran/era/f90/fortran_serde_f90.f90",
            "tests/fortran/test_era_07_fortran_90.f90",
        ],
        "optional_files": [],
        "fixed72": False,
        "max_ident": 31,
        "forbid_underscore": False,
        "forbid_keywords": [
            "PURE",
            "ELEMENTAL",
            "FORALL",
            "ISO_C_BINDING",
            "CLASS",
            "SUBMODULE",
        ],
    },
    {
        "era": "Fortran 95 (ISO/IEC 1539-1:1997)",
        "files": [
            "fortran/era/f95/fortran_serde_f95.f95",
            "tests/fortran/test_era_08_fortran_95.f95",
        ],
        "optional_files": [],
        "fixed72": False,
        "max_ident": 31,
        "forbid_underscore": False,
        "forbid_keywords": [
            "ISO_C_BINDING",
            "CLASS",
            "FINAL",
            "SUBMODULE",
            "CONTIGUOUS",
        ],
    },
]


def strip_strings_and_hollerith(code):
    """Replace string and Hollerith literals with placeholders so lexical checks inspect tokens.

    @param code Fortran statement text with comments already removed.
    @return Sanitized statement text with character/Hollerith literals masked.
    """
    out = re.sub(r"'[^']*'|\"[^\"]*\"", "''", code)
    idx = 0
    res = []
    while idx < len(out):
        prev_is_ident = idx > 0 and (out[idx - 1].isalnum() or out[idx - 1] == "_")
        m = None if prev_is_ident else re.match(r"(\d+)[Hh]", out[idx:])
        if m:
            n_chars = int(m.group(1))
            skip = len(m.group(0)) + n_chars
            res.append("0")
            idx += skip
        else:
            res.append(out[idx])
            idx += 1
    return "".join(res)


def check_rule(rule):
    """Validate all files registered under a single historical era rule entry.

    @param rule Era rule dictionary specifying files, column limit, and forbidden tokens.
    @return List of dialect compliance violation strings.
    """
    errors = []
    target_files = list(rule["files"])
    for opt_path in rule.get("optional_files", []):
        if os.path.isfile(opt_path):
            target_files.append(opt_path)

    std_kw = {
        "INTEGER",
        "LOGICAL",
        "PROGRAM",
        "INCLUDE",
        "COMPLEX",
        "EQUIVALENCE",
        "SUBROUTINE",
        "FUNCTION",
        "DIMENSION",
        "CONTINUE",
        "PRECISION",
        "CHARACTER",
        "PARAMETER",
        "EXTERNAL",
        "IMPLICIT",
        "ALLOCATABLE",
        "INTERFACE",
        "PROCEDURE",
        "OPTIONAL",
        "CONTAINS",
        "ELEMENTAL",
        "STRUCTURE",
    }

    for rel_path in target_files:
        if not os.path.isfile(rel_path):
            errors.append(f"[{rule['era']}] missing required file: {rel_path}")
            continue
        with open(rel_path, "r", encoding="utf-8") as fp:
            lines = [ln.rstrip("\r\n") for ln in fp]

        for lno, raw in enumerate(lines, start=1):
            if raw.startswith("#"):
                continue
            if rule["fixed72"]:
                if raw and raw[0] in ("C", "c", "*"):
                    continue
                if raw.strip() == "":
                    continue
                if len(raw) > 72:
                    errors.append(
                        f"[{rule['era']}] {rel_path}:{lno}: line exceeds column 72 ({len(raw)} cols)"
                    )
                if "\t" in raw:
                    errors.append(
                        f"[{rule['era']}] {rel_path}:{lno}: tab character forbidden in fixed-form card"
                    )
                code_part = strip_strings_and_hollerith(raw[6:72])
                label_part = raw[:5].strip()
                if label_part and not label_part.isdigit():
                    errors.append(
                        f"[{rule['era']}] {rel_path}:{lno}: non-numeric statement label `{label_part}`"
                    )
            else:
                code_only = raw.split("!")[0]
                code_part = strip_strings_and_hollerith(code_only)

            tokens = re.findall(r"\b[A-Za-z][A-Za-z0-9_]*\b", code_part)
            for tok in tokens:
                utok = tok.upper()
                if utok in rule["forbid_keywords"]:
                    errors.append(
                        f"[{rule['era']}] {rel_path}:{lno}: forbidden post-era keyword `{utok}`"
                    )
                if rule["forbid_underscore"] and "_" in tok:
                    errors.append(
                        f"[{rule['era']}] {rel_path}:{lno}: underscore forbidden in `{tok}`"
                    )
                if utok not in std_kw and len(tok) > rule["max_ident"]:
                    errors.append(
                        f"[{rule['era']}] {rel_path}:{lno}: identifier `{tok}` ({len(tok)} chars) exceeds {rule['max_ident']}-char limit"
                    )
    return errors


def main():
    """CLI entry point for 12-era FORTRAN / Fortran compliance verifier.

    @return Process exit status (`0` when all 12 eras comply, `1` otherwise).
    """
    all_errors = []
    for rule in ERA_RULES:
        all_errors.extend(check_rule(rule))

    modern_files = [
        "generated/fortran_serde_c.f90",
        "generated/fortran_serde_c_test.f90",
        "fortran/era/f2003/fortran_serde_f2003.f90",
        "fortran/era/f2008/fortran_serde_f2008.f90",
        "fortran/era/f2008/fortran_serde_f2008_smod.f90",
        "fortran/era/f2018/fortran_serde_f2018.f90",
        "fortran/era/f2023/fortran_serde_f2023.f90",
        "fortran/fortran_serde.f90",
        "tests/fortran/test_era_09_fortran_2003.f90",
        "tests/fortran/test_era_10_fortran_2008.f90",
        "tests/fortran/test_era_11_fortran_2018.f90",
        "tests/fortran/test_era_12_fortran_2023.f90",
    ]
    for mf in modern_files:
        if not os.path.isfile(mf):
            all_errors.append(f"[Modern Fortran] missing required file: {mf}")

    if all_errors:
        for err in all_errors:
            print(f"ERA COMPLIANCE ERROR: {err}", file=sys.stderr)
        return 1

    print(
        "OK: All 12 FORTRAN / Fortran standard eras (1957 FORTRAN I .. ISO Fortran 2023) passed dialect compliance checks."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
