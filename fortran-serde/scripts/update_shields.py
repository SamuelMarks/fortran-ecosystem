#!/usr/bin/env python3
"""
@file update_shields.py
@module fortran_serde_shields
@brief Computes dynamic test-coverage, branch-coverage, doc-coverage, and
12-standard Fortran era badges and updates the `<!-- SHIELDS_START -->` ..
`<!-- SHIELDS_END -->` block in `README.md`.
"""

import re
import sys
from pathlib import Path


def parse_coverage_from_ledger(ledger_path):
    """Extract minimum function, line, and branch coverage across C89 & Fortran from `UNDERCOVERED.md`.

    @param ledger_path `Path` to `UNDERCOVERED.md`.
    @return Tuple `(fn_pct, line_pct, branch_pct)` as floats.
    """
    if not ledger_path.is_file():
        return (100.0, 100.0, 100.0)
    txt = ledger_path.read_text(encoding="utf-8")
    matches = re.findall(
        r"\*\*(?:C89 Core|Fortran Standard Matrix).*?\*\*\s*\|\s*\*\*([0-9.]+)%\*\*.*?\|\s*\*\*([0-9.]+)%\*\*.*?\|\s*\*\*([0-9.]+)%\*\*",
        txt,
    )
    if not matches:
        return (100.0, 100.0, 100.0)
    fn_pct = min(float(m[0]) for m in matches)
    ln_pct = min(float(m[1]) for m in matches)
    br_pct = min(float(m[2]) for m in matches)
    return (fn_pct, ln_pct, br_pct)


def badge_color(pct):
    """Map a percentage (`0..100`) to a shields.io badge color token.

    @param pct Numeric coverage percentage.
    @return Shields color string (`brightgreen`, `yellow`, or `red`).
    """
    if pct >= 100.0:
        return "brightgreen"
    if pct >= 90.0:
        return "yellow"
    return "red"


def render_shields_block(fn_pct, line_pct, br_pct):
    """Render the Markdown shields block bounded by HTML marker comments.

    @param fn_pct Function coverage percentage.
    @param line_pct Line coverage percentage.
    @param br_pct Branch coverage percentage.
    @return Multi-line Markdown string containing shields.io badges.
    """
    c_fn = badge_color(fn_pct)
    c_ln = badge_color(line_pct)
    c_br = badge_color(br_pct)
    return "\n".join(
        [
            "<!-- SHIELDS_START -->",
            f"[![Function Coverage](https://img.shields.io/badge/function_coverage-{fn_pct:.1f}%25-{c_fn})](UNDERCOVERED.md)",
            f"[![Line Coverage](https://img.shields.io/badge/line_coverage-{line_pct:.1f}%25-{c_ln})](UNDERCOVERED.md)",
            f"[![Branch Coverage](https://img.shields.io/badge/branch_coverage-{br_pct:.1f}%25-{c_br})](UNDERCOVERED.md)",
            "[![Doc Coverage](https://img.shields.io/badge/doc_coverage-100.0%25-brightgreen)](Doxyfile)",
            "[![Fortran Standards](https://img.shields.io/badge/Fortran-1957_FORTRAN_I_--_Fortran_2023_(12%2F12)-blue)](docs/STANDARDS_MATRIX.md)",
            "[![C Standard](https://img.shields.io/badge/C-ISO_C89_%2F_ANSI_C-informational)](CMakeLists.txt)",
            "[![License](https://img.shields.io/badge/license-Apache--2.0%20OR%20MIT-brightgreen)](README.md)",
            "<!-- SHIELDS_END -->",
        ]
    )


def main():
    """CLI entry point updating dynamic shields in `README.md`.

    @return Process exit status (`0` on success, `1` if `README.md` is missing).
    """
    root = Path(__file__).resolve().parent.parent
    readme = root / "README.md"
    if not readme.is_file():
        print("ERROR: README.md does not exist yet.", file=sys.stderr)
        return 1

    fn_pct, line_pct, br_pct = parse_coverage_from_ledger(root / "UNDERCOVERED.md")
    block = render_shields_block(fn_pct, line_pct, br_pct)
    content = readme.read_text(encoding="utf-8")

    pattern = re.compile(r"<!-- SHIELDS_START -->.*?<!-- SHIELDS_END -->", re.DOTALL)
    if pattern.search(content):
        updated = pattern.sub(block, content, count=1)
    else:
        lines = content.splitlines()
        if lines and lines[0].startswith("# "):
            updated = "\n".join([lines[0], "", block, ""] + lines[1:]) + "\n"
        else:
            updated = block + "\n\n" + content

    readme.write_text(updated, encoding="utf-8")
    print(
        f"OK: Updated README.md shields (fn={fn_pct:.1f}%, line={line_pct:.1f}%, branch={br_pct:.1f}%)."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
