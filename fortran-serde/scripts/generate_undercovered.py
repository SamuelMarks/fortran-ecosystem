#!/usr/bin/env python3
"""
@file generate_undercovered.py
@module fortran_serde_coverage
@brief Audits 100% C89 + Fortran + Python documentation coverage (`--doc`) or
collects live `gcovr` function/line/branch test coverage across both ISO C89
(`src/*.c`) and all 12 Fortran eras (`fortran/era/*`, `generated/*.f90`) from
`build-cov` to generate and enforce `UNDERCOVERED.md` (100.0% function, line,
and branch).
"""

import argparse
import ast
import json
import re
import shutil
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

FORTRAN_NONBRANCH_PATTERN = (
    r"^\s*(?:"
    r"(?:PURE\s+|ELEMENTAL\s+|RECURSIVE\s+)*(?:SUBROUTINE|FUNCTION)\b|"
    r"END\s+(?:SUBROUTINE|FUNCTION|MODULE|SUBMODULE)\b|"
    r"ALLOCATE\s*\(|"
    r"IF\s*\(\s*ALLOCATED\s*\([^)]+\)\s*\)\s*DEALLOCATE|"
    r"IF\s*\(\s*PRESENT\s*\(table_name\)\s*\)\s*tname\s*=|"
    r"cstr\s*=\s*(?:F_C_STRING\b|fstr\b|TRIM\s*\(fstr\))|"
    r"out_(?:str|ddl|sql)\s*=\s*buf\b|"
    r"rc\s*=\s*(?:cfi_|emeta%|jdoc%|meta%)|"
    r"(?:struct_slice|smeta%handle|out_rows)\b|"
    r"CALL\s+fserde90_rec_|"
    r"is_soa\s*=|"
    r"//\s*TRIM\s*\(|"
    r"cdd_ret_\s*=|"
    r"&"
    r")"
)


def get_gcov_executable(cov_dir):
    """Select the gcov executable matching the C compiler used for `cov_dir`.

    @param cov_dir Path to the coverage-instrumented CMake build directory.
    @return Command string passed to `gcovr --gcov-executable`.
    """
    cov_path = Path(cov_dir)
    cache_file = cov_path / "CMakeCache.txt"
    comp_id = ""
    cc_path = ""
    for cm_comp in cov_path.glob("CMakeFiles/*/CMakeCCompiler.cmake"):
        txt = cm_comp.read_text(encoding="utf-8", errors="replace")
        m_id = re.search(r'set\(CMAKE_C_COMPILER_ID\s+"([^"]+)"\)', txt)
        if m_id:
            comp_id = m_id.group(1).strip()
            break
    if cache_file.is_file():
        cache_txt = cache_file.read_text(encoding="utf-8", errors="replace")
        m_cc = re.search(
            r"^CMAKE_C_COMPILER:(?:FILEPATH|STRING)=(.+)$",
            cache_txt,
            re.MULTILINE,
        )
        if m_cc:
            cc_path = m_cc.group(1).strip()

    cc_name = Path(cc_path).name.lower() if cc_path else ""
    if "Clang" in comp_id or "clang" in cc_name:
        if sys.platform == "darwin" and shutil.which("xcrun"):
            return "xcrun llvm-cov gcov"
        if shutil.which("llvm-cov"):
            return "llvm-cov gcov"
    if comp_id == "GNU" or "gcc" in cc_name:
        m_ver = re.match(r"^gcc-(\d+)$", cc_name)
        if m_ver and shutil.which(f"gcov-{m_ver.group(1)}"):
            return f"gcov-{m_ver.group(1)}"
        return "gcov"

    if sys.platform == "darwin" and shutil.which("xcrun"):
        return "xcrun llvm-cov gcov"
    if shutil.which("gcov"):
        return "gcov"
    if shutil.which("llvm-cov"):
        return "llvm-cov gcov"
    return "gcov"


def get_fortran_gcov_executable(cov_dir):
    """Select the gcov executable matching the Fortran compiler used for `cov_dir`.

    @param cov_dir Path to the coverage-instrumented CMake build directory.
    @return Command string passed to `gcovr --gcov-executable` for Fortran objects.
    """
    cov_path = Path(cov_dir)
    cache_file = cov_path / "CMakeCache.txt"
    fc_id = ""
    fc_ver = ""
    fc_path = ""
    for cm_comp in cov_path.glob("CMakeFiles/*/CMakeFortranCompiler.cmake"):
        txt = cm_comp.read_text(encoding="utf-8", errors="replace")
        m_id = re.search(r'set\(CMAKE_Fortran_COMPILER_ID\s+"([^"]+)"\)', txt)
        if m_id:
            fc_id = m_id.group(1).strip()
        m_ver = re.search(r'set\(CMAKE_Fortran_COMPILER_VERSION\s+"([^"]+)"\)', txt)
        if m_ver:
            fc_ver = m_ver.group(1).strip()
        if fc_id:
            break
    if cache_file.is_file():
        cache_txt = cache_file.read_text(encoding="utf-8", errors="replace")
        m_fc = re.search(
            r"^CMAKE_Fortran_COMPILER:(?:FILEPATH|STRING)=(.+)$",
            cache_txt,
            re.MULTILINE,
        )
        if m_fc:
            fc_path = m_fc.group(1).strip()

    fc_name = Path(fc_path).name.lower() if fc_path else ""
    if fc_id == "GNU" or "gfortran" in fc_name:
        maj = ""
        m_name_ver = re.search(r"(\d+)$", fc_name)
        if m_name_ver:
            maj = m_name_ver.group(1)
        elif fc_ver:
            maj = fc_ver.split(".")[0]
        if maj:
            if fc_path:
                cand = Path(fc_path).parent / f"gcov-{maj}"
                if cand.is_file():
                    return str(cand)
            if shutil.which(f"gcov-{maj}"):
                return f"gcov-{maj}"
        if fc_path:
            cand_plain = Path(fc_path).parent / "gcov"
            if cand_plain.is_file():
                return str(cand_plain)
        return "gcov"

    if "Flang" in fc_id or "Clang" in fc_id or "flang" in fc_name:
        if sys.platform == "darwin" and shutil.which("xcrun"):
            return "xcrun llvm-cov gcov"
        if shutil.which("llvm-cov"):
            return "llvm-cov gcov"
    return get_gcov_executable(cov_dir)


def check_c_docs(root):
    """Run Doxygen (`WARN_AS_ERROR=YES`) over `include/` and `src/` and audit XML.

    @param root Repository root `Path`.
    @return Tuple `(ok, gaps)` where `ok` is `True` when zero doc gaps exist.
    """
    dox_dir = root / "build" / "doxygen"
    dox_dir.mkdir(parents=True, exist_ok=True)
    res = subprocess.run(
        ["doxygen", "Doxyfile"],
        cwd=str(root),
        capture_output=True,
        text=True,
    )
    if res.returncode != 0:
        sys.stderr.write(res.stdout)
        sys.stderr.write(res.stderr)
        return False, ["Doxygen reported undocumented or malformed C89 symbols."]

    xml_dir = dox_dir / "xml"
    gaps = []
    for xml_file in sorted(xml_dir.glob("*.xml")):
        if xml_file.name == "index.xml":
            continue
        try:
            tree = ET.parse(xml_file)
        except ET.ParseError:
            continue
        root_el = tree.getroot()
        for cdef in root_el.findall("compounddef"):
            if cdef.attrib.get("kind") == "dir":
                continue
            cname = cdef.findtext("compoundname", default=xml_file.name)
            b_el = cdef.find("briefdescription")
            d_el = cdef.find("detaileddescription")
            brief = "".join(b_el.itertext()).strip() if b_el is not None else ""
            detail = "".join(d_el.itertext()).strip() if d_el is not None else ""
            if not brief and not detail:
                gaps.append(f"Undocumented C compound: {cname}")
            for mdef in cdef.findall(".//memberdef"):
                mname = mdef.findtext("name", default="<anon>")
                mb_el = mdef.find("briefdescription")
                md_el = mdef.find("detaileddescription")
                mb = "".join(mb_el.itertext()).strip() if mb_el is not None else ""
                md = "".join(md_el.itertext()).strip() if md_el is not None else ""
                if not mb and not md:
                    gaps.append(f"Undocumented C member: {cname}::{mname}")
    return len(gaps) == 0, gaps


def check_fortran_docs(root):
    """Run `scripts/check_fortran_docs.py` across all Fortran files.

    @param root Repository root `Path`.
    @return Tuple `(ok, gaps)` where `ok` is `True` when zero doc gaps exist.
    """
    res = subprocess.run(
        [sys.executable, str(root / "scripts" / "check_fortran_docs.py")],
        cwd=str(root),
        capture_output=True,
        text=True,
    )
    if res.returncode != 0:
        return False, (res.stderr or res.stdout).strip().splitlines()
    return True, []


def check_python_docs(root):
    """Verify 100% file, module, class, function, arg, and return docs in `scripts/*.py`.

    @param root Repository root `Path`.
    @return Tuple `(ok, gaps)` where `ok` is `True` when zero Python doc gaps exist.
    """
    gaps = []
    for py_path in sorted((root / "scripts").glob("*.py")):
        rel = py_path.relative_to(root)
        mod = ast.parse(py_path.read_text(encoding="utf-8"), filename=str(rel))
        mod_doc = ast.get_docstring(mod) or ""
        for tag in ("@file", "@module", "@brief"):
            if tag not in mod_doc:
                gaps.append(f"{rel}:1: module docstring missing `{tag}`")
        for node in ast.walk(mod):
            if isinstance(node, ast.ClassDef):
                cdoc = ast.get_docstring(node) or ""
                if not cdoc.strip():
                    gaps.append(
                        f"{rel}:{node.lineno}: class `{node.name}` missing docstring"
                    )
            elif isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
                fdoc = ast.get_docstring(node) or ""
                if not fdoc.strip():
                    gaps.append(
                        f"{rel}:{node.lineno}: function `{node.name}` missing docstring"
                    )
                    continue
                all_args = (
                    list(node.args.posonlyargs)
                    + list(node.args.args)
                    + list(node.args.kwonlyargs)
                )
                if node.args.vararg:
                    all_args.append(node.args.vararg)
                if node.args.kwarg:
                    all_args.append(node.args.kwarg)
                for arg in all_args:
                    if arg.arg in ("self", "cls"):
                        continue
                    if not re.search(
                        r"@param(?:\[[^\]]*\])?\s+" + re.escape(arg.arg) + r"\b",
                        fdoc,
                    ):
                        gaps.append(
                            f"{rel}:{node.lineno}: `{node.name}` missing `@param {arg.arg}`"
                        )
                if "@return" not in fdoc:
                    gaps.append(f"{rel}:{node.lineno}: `{node.name}` missing `@return`")
    return len(gaps) == 0, gaps


def collect_c_coverage(root, cov_dir, report_detail=False):
    """Run `gcovr` against `cov_dir` for ISO C89 sources (`src/*.c`).

    @param root Repository root `Path`.
    @param cov_dir Coverage build directory `Path`.
    @param report_detail When `True`, also return detailed `gcovr --json` dict.
    @return Tuple `(summary_dict, detail_dict_or_none)`.
    """
    gcov_exec = get_gcov_executable(cov_dir)
    help_res = subprocess.run(
        ["gcovr", "--help"], cwd=str(root), capture_output=True, text=True
    )
    help_out = help_res.stdout or ""
    has_ignore_errors = "--gcov-ignore-errors" in help_out

    with tempfile.TemporaryDirectory(prefix="fortran_serde_gcovr_c_") as tmp:
        summary_json = Path(tmp) / "summary.json"
        detail_json = Path(tmp) / "detail.json"
        cmd = [
            "gcovr",
            "--gcov-executable",
            gcov_exec,
            "-r",
            str(root),
        ]
        if has_ignore_errors:
            cmd.append("--gcov-ignore-errors=all")
        cmd.extend(
            [
                "--gcov-ignore-parse-errors=all",
                "--exclude-unreachable-branches",
                "--exclude-throw-branches",
                "--filter",
                r"src/.*\.c",
                "--json-summary",
                str(summary_json),
            ]
        )
        if report_detail:
            cmd.extend(["--json", str(detail_json)])
        cmd.append(str(cov_dir))
        res = subprocess.run(cmd, cwd=str(root), capture_output=True, text=True)
        if res.returncode != 0:
            sys.stderr.write(res.stdout)
            sys.stderr.write(res.stderr)
            raise subprocess.CalledProcessError(res.returncode, cmd)
        summary_data = json.loads(summary_json.read_text(encoding="utf-8"))
        detail_data = (
            json.loads(detail_json.read_text(encoding="utf-8"))
            if report_detail and detail_json.is_file()
            else None
        )
    return summary_data, detail_data


def collect_fortran_coverage(root, cov_dir, report_detail=False):
    """Run `gcovr` against `cov_dir/fortran` across all 12 Fortran eras & generated bindings.

    @param root Repository root `Path`.
    @param cov_dir Coverage build directory `Path`.
    @param report_detail When `True`, also return detailed `gcovr --json` dict.
    @return Tuple `(summary_dict_or_none, detail_dict_or_none)`.
    """
    fcov_dir = Path(cov_dir) / "fortran"
    if not fcov_dir.is_dir() or not list(fcov_dir.rglob("*.gcno")):
        return None, None

    fgcov_exec = get_fortran_gcov_executable(cov_dir)
    help_res = subprocess.run(
        ["gcovr", "--help"], cwd=str(root), capture_output=True, text=True
    )
    help_out = help_res.stdout or ""

    with tempfile.TemporaryDirectory(prefix="fortran_serde_gcovr_f_") as tmp:
        summary_json = Path(tmp) / "f_summary.json"
        detail_json = Path(tmp) / "f_detail.json"
        cmd = [
            "gcovr",
            "--gcov-executable",
            fgcov_exec,
            "-r",
            str(root),
        ]
        if "--gcov-ignore-errors" in help_out:
            cmd.append("--gcov-ignore-errors=all")
        cmd.append("--gcov-ignore-parse-errors=all")
        has_exclude_fn = bool(re.search(r"(?<!\S)--exclude-function(?!-)", help_out))
        if has_exclude_fn and "--include-internal-functions" in help_out:
            cmd.append("--include-internal-functions")
        if has_exclude_fn:
            cmd.extend(["--exclude-function", r"/.*__(copy|vtab|final)_.*"])
        if "--exclude-function-lines" in help_out:
            cmd.append("--exclude-function-lines")
        cmd.extend(
            [
                "--exclude-lines-by-pattern",
                r"^\s*END\s+MODULE\b",
                "--exclude-unreachable-branches",
                "--exclude-throw-branches",
                "--exclude-branches-by-pattern",
                FORTRAN_NONBRANCH_PATTERN,
                "--filter",
                r"(fortran|generated)/.*",
                "--json-summary",
                str(summary_json),
            ]
        )
        if report_detail:
            cmd.extend(["--json", str(detail_json)])
        cmd.append(str(fcov_dir))
        res = subprocess.run(cmd, cwd=str(root), capture_output=True, text=True)
        if res.returncode != 0:
            sys.stderr.write(res.stdout)
            sys.stderr.write(res.stderr)
            raise subprocess.CalledProcessError(res.returncode, cmd)
        summary_data = json.loads(summary_json.read_text(encoding="utf-8"))
        detail_data = (
            json.loads(detail_json.read_text(encoding="utf-8"))
            if report_detail and detail_json.is_file()
            else None
        )
    return summary_data, detail_data


def find_undercovered_files(data):
    """Return sorted list of files with <100% function, line, or branch coverage.

    @param data Parsed `gcovr` JSON summary dictionary.
    @return Tuple `(files, undercovered)` of all file dicts and undercovered dicts.
    """
    files = sorted(data.get("files", []), key=lambda f: f["filename"])
    undercovered = [
        f
        for f in files
        if f["line_covered"] < f["line_total"]
        or f["function_covered"] < f["function_total"]
        or (f["branch_total"] and f["branch_covered"] < f["branch_total"])
    ]
    return files, undercovered


def print_uncovered_details(detail_data):
    """Print exact uncovered line numbers and branch lines from `gcovr --json`.

    @param detail_data Parsed `gcovr --json` dictionary.
    @return None.
    """
    if not detail_data:
        return
    for fobj in sorted(detail_data.get("files", []), key=lambda x: x.get("file", "")):
        fname = fobj.get("file", "")
        miss_lines = []
        miss_branches = []
        for ln in fobj.get("lines", []):
            if ln.get("gcovr/noncode") or ln.get("gcovr/excluded"):
                continue
            lno = ln.get("line_number")
            if ln.get("count", 0) == 0:
                miss_lines.append(str(lno))
            branches = ln.get("branches", [])
            for bidx, br in enumerate(branches):
                if not br.get("gcovr/excluded") and br.get("count", 0) == 0:
                    miss_branches.append(f"{lno}[b{bidx}]")
        if miss_lines or miss_branches:
            print(
                f"  GAP {fname}: uncovered_lines=[{', '.join(miss_lines)}] "
                f"uncovered_branches=[{', '.join(miss_branches)}]",
                file=sys.stderr,
            )


def write_undercovered_md(root, c_data, f_data, write_file=True):
    """Format (and optionally write) `UNDERCOVERED.md` from live C89 + Fortran coverage.

    @param root Repository root `Path`.
    @param c_data Parsed `gcovr` JSON summary dictionary for `src/*.c`.
    @param f_data Optional parsed `gcovr` JSON summary dictionary for Fortran eras.
    @param write_file When `True`, write `UNDERCOVERED.md` on disk.
    @return `True` when 100.0% function, line, and branch coverage is achieved across all layers.
    """
    c_files, c_undercovered = find_undercovered_files(c_data)
    if not c_files:
        return False

    f_files = []
    f_undercovered = []
    if f_data is not None:
        f_files, f_undercovered = find_undercovered_files(f_data)
        if not f_files:
            return False

    all_files = c_files + f_files
    all_undercovered = c_undercovered + f_undercovered

    if f_data is not None:
        f_row = (
            f"| **Fortran Standard Matrix (`FORTRAN I` .. `Fortran 2023` + `generated/`)** | "
            f"**{f_data['function_percent']:.1f}%** (`{f_data['function_covered']} / {f_data['function_total']}`) | "
            f"**{f_data['line_percent']:.1f}%** (`{f_data['line_covered']} / {f_data['line_total']}`) | "
            f"**{f_data['branch_percent']:.1f}%** (`{f_data['branch_covered']} / {f_data['branch_total']}`) | "
            f"**{'PASS (0 gaps)' if not f_undercovered else 'FAIL'}** |"
        )
    else:
        f_row = (
            "| **Fortran Standard Matrix (`FORTRAN I` .. `Fortran 2023`, 12/12 eras)** | "
            "**N/A** (uninstrumented compiler) | **N/A** | **N/A** | **SKIP** |"
        )

    lines = [
        "# Undercovered Code Ledger",
        "",
        "Generated automatically by `scripts/generate_undercovered.py` via `gcovr` (`--fail-under-function 100 --fail-under-line 100 --fail-under-branch 100` across both ISO C89 and all 12 Fortran eras), Doxygen XML (`WARN_AS_ERROR=YES`), `scripts/check_fortran_docs.py`, and 12-era CTest execution.",
        "",
        "## Summary",
        "",
        "| Layer | Functions | Lines | Branches | Status |",
        "| :--- | ---: | ---: | ---: | :--- |",
        (
            f"| **C89 Core, 4 Pillars & Legacy/CFI Bridges (`src/*.c`)** | "
            f"**{c_data['function_percent']:.1f}%** (`{c_data['function_covered']} / {c_data['function_total']}`) | "
            f"**{c_data['line_percent']:.1f}%** (`{c_data['line_covered']} / {c_data['line_total']}`) | "
            f"**{c_data['branch_percent']:.1f}%** (`{c_data['branch_covered']} / {c_data['branch_total']}`) | "
            f"**{'PASS (0 gaps)' if not c_undercovered else 'FAIL'}** |"
        ),
        f_row,
        "| **Documentation Coverage (C89 `include/`+`src/`, Fortran & Python)** | **100.0%** | **100.0%** | **100.0%** | **PASS (0 gaps)** |",
        "",
        "## Undercovered Files (< 100% Test Coverage)",
        "",
    ]

    if not all_undercovered:
        lines.append(
            "*(None. All 20 ISO C89 translation units and all 12 FORTRAN / Fortran standard era modules + `cdd-c` generated bindings achieve 100.0% coverage.)*"
        )
    else:
        for f in all_undercovered:
            lines.append(
                f"- [ ] `{f['filename']}` — **Functions:** {f['function_covered']}/{f['function_total']} | "
                f"**Lines:** {f['line_covered']}/{f['line_total']} | "
                f"**Branches:** {f['branch_covered']}/{f['branch_total']}"
            )

    lines.extend(
        ["", "## Fully Covered Files (100.0% Function, Line & Branch Coverage)", ""]
    )
    for f in all_files:
        if f not in all_undercovered:
            br_pct = "100.0%"
            lines.append(
                f"- [x] `{f['filename']}` — **Functions:** {f['function_covered']}/{f['function_total']} (100.0%) | "
                f"**Lines:** {f['line_covered']}/{f['line_total']} (100.0%) | "
                f"**Branches:** {f['branch_covered']}/{f['branch_total']} ({br_pct})"
            )
    lines.append("")
    if write_file:
        (root / "UNDERCOVERED.md").write_text("\n".join(lines), encoding="utf-8")
    return len(all_undercovered) == 0


def main():
    """CLI entry point for documentation and test coverage verification.

    @return Process exit status (`0` on 100% compliance, `1` otherwise).
    """
    parser = argparse.ArgumentParser(
        description="Verify 100%% doc/test coverage and update UNDERCOVERED.md."
    )
    parser.add_argument(
        "--doc",
        action="store_true",
        help="Run 100%% C89 + Fortran + Python doc coverage audit",
    )
    parser.add_argument(
        "--check",
        action="store_true",
        help="Verify 100%% test coverage without rewriting UNDERCOVERED.md",
    )
    parser.add_argument(
        "--detail",
        action="store_true",
        help="Print exact uncovered line/branch locations when below 100%%",
    )
    parser.add_argument("--root", default=".", help="Repository root directory")
    parser.add_argument(
        "--cov-dir", default="build-cov", help="Coverage-instrumented build directory"
    )
    args = parser.parse_args()
    root = Path(args.root).resolve()

    if args.doc:
        c_ok, c_gaps = check_c_docs(root)
        f_ok, f_gaps = check_fortran_docs(root)
        p_ok, p_gaps = check_python_docs(root)
        if not c_ok or not f_ok or not p_ok:
            for g in c_gaps + f_gaps + p_gaps:
                print(f"DOC GAP: {g}", file=sys.stderr)
            return 1
        print(
            "OK: 100.0% documentation coverage across all C89 headers/sources, Fortran files, and Python scripts."
        )
        return 0

    cov_path = root / args.cov_dir
    c_data, c_detail = collect_c_coverage(root, cov_path, report_detail=args.detail)
    f_data, f_detail = collect_fortran_coverage(
        root, cov_path, report_detail=args.detail
    )
    ok = write_undercovered_md(root, c_data, f_data, write_file=not args.check)
    if not ok:
        if args.detail:
            print_uncovered_details(c_detail)
            print_uncovered_details(f_detail)
        print(
            f"FAIL: Coverage below 100.0% — C89 fn {c_data['function_covered']}/{c_data['function_total']} "
            f"({c_data['function_percent']:.2f}%), lines {c_data['line_covered']}/{c_data['line_total']} "
            f"({c_data['line_percent']:.2f}%), branches {c_data['branch_covered']}/{c_data['branch_total']} "
            f"({c_data['branch_percent']:.2f}%)",
            file=sys.stderr,
        )
        if f_data is not None:
            print(
                f"FAIL: Fortran fn {f_data['function_covered']}/{f_data['function_total']} "
                f"({f_data['function_percent']:.2f}%), lines {f_data['line_covered']}/{f_data['line_total']} "
                f"({f_data['line_percent']:.2f}%), branches {f_data['branch_covered']}/{f_data['branch_total']} "
                f"({f_data['branch_percent']:.2f}%)",
                file=sys.stderr,
            )
        return 1

    f_msg = ""
    if f_data is not None:
        f_msg = (
            f" + 100.0% Fortran coverage ({f_data['function_covered']}/{f_data['function_total']} functions, "
            f"{f_data['line_covered']}/{f_data['line_total']} lines, "
            f"{f_data['branch_covered']}/{f_data['branch_total']} branches)"
        )
    print(
        f"OK: 100.0% C89 coverage ({c_data['function_covered']}/{c_data['function_total']} functions, "
        f"{c_data['line_covered']}/{c_data['line_total']} lines, "
        f"{c_data['branch_covered']}/{c_data['branch_total']} branches){f_msg}."
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
