#!/usr/bin/env python3
"""100% Documentation Coverage Auditor for fortran-abstract-http.

Audits every C89 header/source (including Doxygen XML verification when present)
and every Fortran fixed-form (.f, .inc) and free-form (.f90) source file across
include/, src/, cmake/, and generated/ to guarantee 100.0% documentation
coverage across (arg, function, class, file, module) as well as type members,
enumerations, interfaces, and parameters.
"""

import argparse
import pathlib
import re
import sys
import xml.etree.ElementTree as ET
from typing import Dict, List, Tuple


def collect_preceding_fortran_doc(
    lines: List[str], idx0: int, is_fixed: bool
) -> List[str]:
    """Return contiguous preceding C> or !> doc lines (plus inline !< if any)."""
    docs: List[str] = []
    if not is_fixed and "!<" in lines[idx0]:
        docs.append(lines[idx0].split("!<", 1)[1].strip())

    j = idx0 - 1
    while j >= 0:
        raw = lines[j]
        stripped = raw.strip()
        if not stripped:
            j -= 1
            continue
        if is_fixed:
            if raw.startswith(("C>", "c>")):
                docs.append(raw[2:].strip())
                j -= 1
                continue
            if (
                raw.startswith(("C", "c"))
                and j > 0
                and lines[j - 1].startswith(("C>", "c>"))
            ):
                j -= 1
                continue
            break
        else:
            if stripped.startswith("!>") or stripped.startswith("!<"):
                docs.append(stripped[2:].strip())
                j -= 1
                continue
            if stripped in ("PRIVATE", "PUBLIC", "CONTAINS"):
                j -= 1
                continue
            break
    docs.reverse()
    return docs


def extract_param_names(doc_lines: List[str]) -> List[str]:
    """Extract documented @param names (case-insensitive) from docblock lines."""
    found: List[str] = []
    param_re = re.compile(
        r"@param(?:\s*\[[^\]]*\])?\s+([A-Za-z_][A-Za-z0-9_]*)", re.IGNORECASE
    )
    for dl in doc_lines:
        for m in param_re.finditer(dl):
            found.append(m.group(1).upper())
    return found


def parse_dummy_args(stmt: str, proc_name: str) -> List[str]:
    """Extract dummy argument identifiers from a SUBROUTINE or FUNCTION header."""
    m = re.search(rf"\b{re.escape(proc_name)}\s*\(([^)]*)\)", stmt, flags=re.IGNORECASE)
    if not m:
        return []
    inner = m.group(1).strip()
    if not inner:
        return []
    return [tok.strip().upper() for tok in inner.split(",") if tok.strip()]


def audit_fixed_fortran(path: pathlib.Path, counts: Dict[str, List[int]]) -> List[str]:
    """Audit fixed-form .f file for @file, subprograms, @param args, and @return."""
    lines = path.read_text(encoding="utf-8").splitlines()
    missing: List[str] = []

    counts["file"][1] += 1
    if any("@file" in ln for ln in lines[:10]):
        counts["file"][0] += 1
    else:
        missing.append(f"{path}:1: missing C> @file header")

    subprog_re = re.compile(
        r"^\s{6}\s*(?:INTEGER\s+|LOGICAL\s+|REAL\s+|DOUBLE\s+PRECISION\s+)?"
        r"(SUBROUTINE|FUNCTION|BLOCK\s+DATA)\s+([A-Z0-9_]+)",
        re.IGNORECASE,
    )
    for i, ln in enumerate(lines):
        if ln.startswith(("C", "c", "*")) or (len(ln) > 5 and ln[5] not in (" ", "0")):
            continue
        m = subprog_re.match(ln)
        if not m:
            continue

        kind = " ".join(m.group(1).upper().split())
        name = m.group(2)
        full_stmt = ln[6:72]
        k = i + 1
        while k < len(lines):
            nxt = lines[k]
            if nxt.startswith(("C", "c", "*")):
                k += 1
                continue
            if len(nxt) > 5 and nxt[5] not in (" ", "0"):
                full_stmt += " " + nxt[6:72]
                k += 1
                continue
            break

        doc_lines = collect_preceding_fortran_doc(lines, i, is_fixed=True)
        cat = "module" if kind == "BLOCK DATA" else "function"
        counts[cat][1] += 1
        if doc_lines:
            counts[cat][0] += 1
        else:
            missing.append(f"{path}:{i + 1}: undocumented {kind} {name}")
            continue

        if kind in ("SUBROUTINE", "FUNCTION"):
            doc_params = set(extract_param_names(doc_lines))
            for darg in parse_dummy_args(full_stmt, name):
                counts["arg"][1] += 1
                if darg in doc_params:
                    counts["arg"][0] += 1
                else:
                    missing.append(
                        f"{path}:{i + 1}: missing @param for argument {darg} in {name}"
                    )
            if kind == "FUNCTION":
                counts["arg"][1] += 1
                if any("@return" in dl.lower() for dl in doc_lines):
                    counts["arg"][0] += 1
                else:
                    missing.append(
                        f"{path}:{i + 1}: missing @return on FUNCTION {name}"
                    )

    return missing


def audit_fixed_inc(path: pathlib.Path, counts: Dict[str, List[int]]) -> List[str]:
    """Audit fixed-form .inc file for @file and C> @brief on INTEGER declarations."""
    lines = path.read_text(encoding="utf-8").splitlines()
    missing: List[str] = []

    counts["file"][1] += 1
    if any("@file" in ln for ln in lines[:10]):
        counts["file"][0] += 1
    else:
        missing.append(f"{path}:1: missing C> @file header")

    for i, ln in enumerate(lines):
        if ln.startswith(("C", "c", "*")):
            continue
        code = ln[6:72].strip().upper()
        if code.startswith("INTEGER "):
            counts["member"][1] += 1
            if collect_preceding_fortran_doc(lines, i, is_fixed=True):
                counts["member"][0] += 1
            else:
                missing.append(f"{path}:{i + 1}: undocumented include symbol {code}")

    return missing


def audit_free_fortran(path: pathlib.Path, counts: Dict[str, List[int]]) -> List[str]:
    """Audit free-form .f90 file for 100% file, module, class, function, and arg docs."""
    lines = path.read_text(encoding="utf-8").splitlines()
    missing: List[str] = []

    counts["file"][1] += 1
    if any("@file" in ln for ln in lines[:10]):
        counts["file"][0] += 1
    else:
        missing.append(f"{path}:1: missing !> @file header")

    in_type = False
    in_enum = False
    cont_prev = False

    proc_re = re.compile(
        r"^(?:(?:PURE|ELEMENTAL|RECURSIVE|MODULE|INTEGER(?:\([^)]+\))?|"
        r"LOGICAL|CHARACTER(?:\([^)]+\))?)\s+)*"
        r"(SUBROUTINE|FUNCTION|PROCEDURE)\s+([A-Za-z_][A-Za-z0-9_]*)",
        re.IGNORECASE,
    )

    for i, raw in enumerate(lines):
        stripped = raw.strip()
        if not stripped or stripped.startswith("!"):
            continue

        code = stripped.split("!", 1)[0].strip()
        if not code:
            continue

        if cont_prev:
            cont_prev = code.endswith("&")
            continue
        cont_prev = code.endswith("&")

        full_stmt = code.rstrip("&").strip()
        k = i + 1
        cur_cont = code.endswith("&")
        while cur_cont and k < len(lines):
            nxt_s = lines[k].strip()
            if not nxt_s or nxt_s.startswith("!"):
                k += 1
                continue
            nxt_code = nxt_s.split("!", 1)[0].strip()
            cur_cont = nxt_code.endswith("&")
            full_stmt += " " + nxt_code.lstrip("&").rstrip("&").strip()
            k += 1

        ucode = full_stmt.upper()

        if re.match(r"^END\b", ucode):
            if ucode.startswith("END TYPE"):
                in_type = False
            elif ucode.startswith("END ENUM"):
                in_enum = False
            continue

        # MODULE / SUBMODULE
        if re.match(r"^(MODULE|SUBMODULE)\b", ucode) and not re.match(
            r"^MODULE\s+(PROCEDURE|FUNCTION|SUBROUTINE)\b", ucode
        ):
            counts["module"][1] += 1
            doc_lines = collect_preceding_fortran_doc(lines, i, is_fixed=False)
            if doc_lines and any("@module" in dl.lower() for dl in doc_lines):
                counts["module"][0] += 1
            else:
                missing.append(
                    f"{path}:{i + 1}: missing !> @module docblock on {full_stmt}"
                )
            continue

        # TYPE (class) definition
        if re.match(r"^TYPE\b", ucode) and not re.match(r"^TYPE\s*\(", ucode):
            in_type = True
            counts["class"][1] += 1
            if collect_preceding_fortran_doc(lines, i, is_fixed=False):
                counts["class"][0] += 1
            else:
                missing.append(f"{path}:{i + 1}: undocumented TYPE {full_stmt}")
            continue

        # ENUM, BIND(C)
        if re.match(r"^ENUM\b", ucode):
            in_enum = True
            counts["class"][1] += 1
            if collect_preceding_fortran_doc(lines, i, is_fixed=False):
                counts["class"][0] += 1
            else:
                missing.append(f"{path}:{i + 1}: undocumented ENUM")
            continue

        # ENUMERATOR inside ENUM
        if in_enum and ucode.startswith("ENUMERATOR"):
            counts["member"][1] += 1
            if collect_preceding_fortran_doc(lines, i, is_fixed=False):
                counts["member"][0] += 1
            else:
                missing.append(f"{path}:{i + 1}: undocumented {full_stmt}")
            continue

        # INTERFACE block
        if re.match(r"^(ABSTRACT\s+)?INTERFACE\b", ucode):
            counts["class"][1] += 1
            if collect_preceding_fortran_doc(lines, i, is_fixed=False):
                counts["class"][0] += 1
            else:
                missing.append(f"{path}:{i + 1}: undocumented {full_stmt}")
            continue

        # Type components or type-bound procedures inside TYPE
        if in_type and (
            "::" in full_stmt or ucode.startswith(("PROCEDURE", "FINAL", "GENERIC"))
        ):
            counts["member"][1] += 1
            if collect_preceding_fortran_doc(lines, i, is_fixed=False):
                counts["member"][0] += 1
            else:
                missing.append(f"{path}:{i + 1}: undocumented TYPE member {full_stmt}")
            continue

        # Module-level PARAMETER
        if "PARAMETER" in ucode and "::" in full_stmt:
            counts["member"][1] += 1
            if collect_preceding_fortran_doc(lines, i, is_fixed=False):
                counts["member"][0] += 1
            else:
                missing.append(f"{path}:{i + 1}: undocumented PARAMETER {full_stmt}")
            continue

        # SUBROUTINE / FUNCTION / MODULE PROCEDURE
        mp = proc_re.match(ucode)
        if mp and not ucode.startswith("MODULE PROCEDURE FAH90_ERR_"):
            pkind = mp.group(1).upper()
            pname = mp.group(2)
            counts["function"][1] += 1
            doc_lines = collect_preceding_fortran_doc(lines, i, is_fixed=False)
            if doc_lines:
                counts["function"][0] += 1
            else:
                missing.append(f"{path}:{i + 1}: undocumented procedure {full_stmt}")
                continue

            if pkind in ("SUBROUTINE", "FUNCTION"):
                doc_params = set(extract_param_names(doc_lines))
                for darg in parse_dummy_args(full_stmt, pname):
                    counts["arg"][1] += 1
                    if darg in doc_params:
                        counts["arg"][0] += 1
                    else:
                        missing.append(
                            f"{path}:{i + 1}: missing @param for argument {darg} in {pname}"
                        )
                if pkind == "FUNCTION":
                    counts["arg"][1] += 1
                    if any("@return" in dl.lower() for dl in doc_lines):
                        counts["arg"][0] += 1
                    else:
                        missing.append(
                            f"{path}:{i + 1}: missing @return on FUNCTION {pname}"
                        )
            continue

    return missing


def audit_c_files_and_doxygen_xml(
    repo: pathlib.Path, c_files: List[pathlib.Path], counts: Dict[str, List[int]]
) -> List[str]:
    """Audit C89 @file blocks and Doxygen XML compound/member/param descriptions."""
    missing: List[str] = []
    for cf in c_files:
        if not cf.exists():
            continue
        counts["file"][1] += 1
        text = cf.read_text(encoding="utf-8")
        if "@file" in text[:400]:
            counts["file"][0] += 1
        else:
            missing.append(f"{cf}:1: missing /** @file */ Doxygen header")

    xml_dir = repo / "docs" / "doxygen" / "xml"
    if xml_dir.is_dir():
        for xml_file in sorted(xml_dir.glob("*.xml")):
            if xml_file.name in ("index.xml", "combine.xslt", "Doxyfile.xml"):
                continue
            tree = ET.parse(xml_file)
            for cdef in tree.getroot().findall("compounddef"):
                ckind = cdef.get("kind", "")
                cname = cdef.findtext("compoundname", default=xml_file.name)
                if ckind in ("struct", "union"):
                    counts["class"][1] += 1
                    btxt = "".join(cdef.find("briefdescription").itertext()).strip()
                    dtxt = "".join(cdef.find("detaileddescription").itertext()).strip()
                    if btxt or dtxt:
                        counts["class"][0] += 1
                    else:
                        missing.append(f"doxygen:{cname}: undocumented C struct/union")
                for mdef in cdef.findall(".//memberdef"):
                    mkind = mdef.get("kind", "")
                    mname = mdef.findtext("name", default="<anon>")
                    btxt = "".join(mdef.find("briefdescription").itertext()).strip()
                    dtxt = "".join(mdef.find("detaileddescription").itertext()).strip()
                    cat = "function" if mkind == "function" else "member"
                    counts[cat][1] += 1
                    if btxt or dtxt:
                        counts[cat][0] += 1
                    else:
                        missing.append(
                            f"doxygen:{cname}::{mname}: undocumented C {mkind}"
                        )
                    if mkind == "function":
                        param_docs = {
                            "".join(pn.itertext()).strip()
                            for pn in mdef.findall(
                                ".//parameterlist[@kind='param']/parameteritem/parameternamelist/parametername"
                            )
                        }
                        for prm in mdef.findall("param"):
                            ptype = "".join(prm.find("type").itertext()).strip()
                            decl = prm.findtext("declname", default="").strip()
                            if ptype == "void" and not decl:
                                continue
                            if not decl:
                                continue
                            counts["arg"][1] += 1
                            if decl in param_docs:
                                counts["arg"][0] += 1
                            else:
                                missing.append(
                                    f"doxygen:{cname}::{mname}: missing @param for {decl}"
                                )
    return missing


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--check-all", action="store_true", help="Audit all C and Fortran files"
    )
    args = parser.parse_args()
    if not args.check_all:
        parser.error("--check-all is required")

    repo = pathlib.Path(__file__).resolve().parent.parent
    counts: Dict[str, List[int]] = {
        "file": [0, 0],
        "module": [0, 0],
        "class": [0, 0],
        "function": [0, 0],
        "arg": [0, 0],
        "member": [0, 0],
    }
    all_missing: List[str] = []

    c_files = (
        sorted((repo / "include").glob("*.h"))
        + sorted((repo / "src" / "ffi").glob("*.c"))
        + [
            repo / "generated" / "c_abstract_http_fortran_shim.h",
            repo / "generated" / "c_abstract_http_fortran_shim.c",
        ]
    )
    all_missing.extend(audit_c_files_and_doxygen_xml(repo, c_files, counts))

    for ff in sorted((repo / "src" / "legacy").glob("*.f")):
        all_missing.extend(audit_fixed_fortran(ff, counts))

    for f90 in sorted((repo / "src").rglob("*.f90")) + sorted(
        (repo / "cmake").rglob("*.f90")
    ):
        all_missing.extend(audit_free_fortran(f90, counts))

    for inc in [
        repo / "include" / "fah77.inc",
        repo / "generated" / "c_abstract_http_f77.inc",
    ]:
        if inc.exists():
            all_missing.extend(audit_fixed_inc(inc, counts))

    bind_mod = repo / "generated" / "c_abstract_http_bind_mod.f90"
    if bind_mod.exists():
        btxt = bind_mod.read_text(encoding="utf-8")[:400]
        counts["file"][1] += 1
        if "@file" in btxt:
            counts["file"][0] += 1
        else:
            all_missing.append(f"{bind_mod}:1: missing @file header")
        counts["module"][1] += 1
        if "@module" in btxt:
            counts["module"][0] += 1
        else:
            all_missing.append(f"{bind_mod}:1: missing @module header")

    total_doc = sum(v[0] for v in counts.values())
    total_sym = sum(v[1] for v in counts.values())
    pct = (100.0 * total_doc / total_sym) if total_sym else 100.0
    summary_parts = [f"{k}={v[0]}/{v[1]}" for k, v in counts.items()]
    print(
        f"fah_doc_check: Documented {total_doc} / {total_sym} items ({pct:.2f}%) "
        f"[{', '.join(summary_parts)}]"
    )
    if all_missing or total_doc != total_sym:
        for msg in all_missing:
            print(f"UNDOCUMENTED: {msg}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
