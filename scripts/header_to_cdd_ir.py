#!/usr/bin/env python3
"""
@file header_to_cdd_ir.py
@module fortran_serde_codegen
@brief Parses fortran-serde ISO C89 FFI headers via libclang into cdd-c's
lossless normalized FFI IR JSON schema for consumption by
`cdd-c bind -l fortran,ir_json`.
"""

import argparse
import glob
import json
import os
import re
import shutil
import subprocess
import sys


def bootstrap_clang_module():
    """Ensure `clang.cindex` is importable across system, venv, and Homebrew Pythons.

    @return None.
    """
    try:
        import clang.cindex as _ci  # noqa: F401

        return
    except ModuleNotFoundError:
        py_ver = f"python{sys.version_info.major}.{sys.version_info.minor}"
        for pat in (
            f"/opt/homebrew/opt/llvm/lib/{py_ver}/site-packages",
            f"/opt/homebrew/Cellar/llvm*/*/lib/{py_ver}/site-packages",
            f"/usr/local/opt/llvm*/lib/{py_ver}/site-packages",
            "/opt/homebrew/opt/llvm/lib/python*/site-packages",
            "/opt/homebrew/Cellar/llvm*/*/lib/python*/site-packages",
            "/usr/local/opt/llvm*/lib/python*/site-packages",
            "/usr/lib/python3/dist-packages",
        ):
            for sp in sorted(glob.glob(pat), reverse=True):
                if os.path.isdir(os.path.join(sp, "clang")) and sp not in sys.path:
                    sys.path.append(sp)


bootstrap_clang_module()
from clang.cindex import (  # noqa: E402
    Config,
    CursorKind,
    Diagnostic,
    Index,
    LibclangError,
    TypeKind,
)

_STD_PROBE_SRC = (
    "#include <stddef.h>\n"
    "#include <stdint.h>\n"
    "typedef size_t fortran_serde_probe_size_t;\n"
    "typedef int8_t fortran_serde_probe_i8_t;\n"
    "typedef uint64_t fortran_serde_probe_u64_t;\n"
)


def configure_libclang():
    """Locate and initialize libclang across macOS, Linux, and Windows.

    @return None.
    """
    try:
        _ = Config().lib
        return
    except (LibclangError, OSError):
        pass

    patterns = []
    if os.environ.get("LIBCLANG_PATH"):
        patterns.append(os.environ["LIBCLANG_PATH"])
    patterns.extend(
        [
            "/opt/homebrew/opt/llvm/lib/libclang*.dylib",
            "/opt/homebrew/Cellar/llvm*/*/lib/libclang*.dylib",
            "/usr/local/opt/llvm*/lib/libclang*.dylib",
            "/usr/lib/llvm-*/lib/libclang.so*",
            "/usr/lib/x86_64-linux-gnu/libclang*.so*",
            "/usr/lib/aarch64-linux-gnu/libclang*.so*",
            "/Library/Developer/CommandLineTools/usr/lib/libclang*.dylib",
            "/Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/lib/libclang*.dylib",
        ]
    )
    candidates = []
    for pat in patterns:
        if os.path.isdir(pat):
            candidates.extend(sorted(glob.glob(os.path.join(pat, "libclang*"))))
        else:
            candidates.extend(sorted(glob.glob(pat), reverse=True))
    filtered = [c for c in candidates if "libclang-cpp" not in c and os.path.isfile(c)]
    for compat in (True, False):
        Config.set_compatibility_check(compat)
        for cand in filtered:
            try:
                Config.set_library_file(cand)
                _ = Config().lib
                return
            except (LibclangError, OSError):
                continue


def _can_parse_std_headers(idx, clang_args):
    """Test whether `idx` resolves `<stddef.h>` and `<stdint.h>` cleanly.

    @param idx Active `clang.cindex.Index` instance.
    @param clang_args Candidate compiler arguments.
    @return `True` when zero error/fatal diagnostics occur, `False` otherwise.
    """
    probe_file = "__fortran_serde_ir_probe.c"
    try:
        tu = idx.parse(
            probe_file,
            args=clang_args,
            unsaved_files=[(probe_file, _STD_PROBE_SRC)],
        )
    except (LibclangError, OSError):
        return False
    return not any(d.severity >= Diagnostic.Error for d in tu.diagnostics)


def resolve_resource_dir_args(idx, base_args):
    """Ensure `<stddef.h>` and `<stdint.h>` resolve cleanly via `-resource-dir`.

    @param idx Active `clang.cindex.Index` instance.
    @param base_args Base compiler arguments prior to resource-dir fallback.
    @return Validated list of compiler arguments for `Index.parse`.
    """
    if _can_parse_std_headers(idx, base_args):
        return base_args

    raw = []
    clang_bin = shutil.which("clang")
    if clang_bin:
        try:
            res_dir = subprocess.check_output(
                [clang_bin, "-print-resource-dir"],
                text=True,
                stderr=subprocess.DEVNULL,
            ).strip()
            if res_dir:
                raw.append(res_dir)
        except (subprocess.SubprocessError, OSError):
            pass

    glob_hits = []
    for pat in (
        "/usr/lib/llvm-*/lib/clang/*",
        "/usr/lib/clang/*",
        "/opt/homebrew/opt/llvm/lib/clang/*",
        "/opt/homebrew/Cellar/llvm*/*/lib/clang/*",
        "/usr/local/opt/llvm*/lib/clang/*",
        "/Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/lib/clang/*",
        "/Library/Developer/CommandLineTools/usr/lib/clang/*",
    ):
        glob_hits.extend(glob.glob(pat))
    raw.extend(
        sorted(
            glob_hits,
            key=lambda s: ([int(x) for x in re.findall(r"\d+", s)], s),
            reverse=True,
        )
    )

    seen = set()
    for cand in raw:
        norm = os.path.abspath(cand)
        if norm in seen or not os.path.isfile(
            os.path.join(norm, "include", "stddef.h")
        ):
            continue
        seen.add(norm)
        trial = base_args + [f"-resource-dir={norm}"]
        if _can_parse_std_headers(idx, trial):
            return trial
    return base_args


# cdd_ffi_node_kind_t
NODE_STRUCT = 0
NODE_UNION = 1
NODE_ENUM = 2
NODE_FUNCTION = 3
NODE_TYPEDEF = 4
NODE_MACRO = 5

# cdd_ffi_primitive_kind_t
KIND_VOID = 0
KIND_BOOL = 1
KIND_INT8 = 2
KIND_UINT8 = 3
KIND_INT16 = 4
KIND_UINT16 = 5
KIND_INT32 = 6
KIND_UINT32 = 7
KIND_INT64 = 8
KIND_UINT64 = 9
KIND_FLOAT32 = 10
KIND_FLOAT64 = 11
KIND_STRUCT_REF = 12
KIND_ENUM_REF = 14
KIND_TYPEDEF_REF = 15
KIND_OPAQUE_PTR = 16

# cdd_ffi_param_intent_t
INTENT_UNKNOWN = 0
INTENT_IN = 1
INTENT_OUT = 2
INTENT_INOUT = 3

# cdd_ffi_macro_type_t
MACRO_INT = 1
MACRO_STRING = 3

# Contiguous array / nullable pointer parameters mapped to `TYPE(C_PTR), VALUE`
RAW_ARRAY_PARAMS = {
    ("fortran_serde_a1_to_cstr", "a1_codes"),
    ("fortran_serde_cstr_to_a1", "out_a1"),
    ("fortran_serde_a4_to_cstr", "a4_words"),
    ("fortran_serde_cstr_to_a4", "out_words"),
    ("fortran_serde_json_free_cstr", "cstr"),
    ("fortran_serde_json_from_vec_f64", "vec"),
    ("fortran_serde_json_to_vec_f64", "out_vec"),
    ("fortran_serde_json_from_matrix_f64", "mat"),
    ("fortran_serde_json_to_matrix_f64", "out_mat"),
    ("fortran_serde_json_from_tensor_f64", "data"),
    ("fortran_serde_json_from_tensor_f64", "shape"),
    ("fortran_serde_json_to_tensor_f64", "out_data"),
    ("fortran_serde_json_to_tensor_f64", "out_shape"),
    ("fortran_serde_enum_to_a1", "out_a1"),
    ("fortran_serde_enum_from_a1", "a1_codes"),
    ("fortran_serde_enum_to_a4", "out_words"),
    ("fortran_serde_enum_from_a4", "a4_words"),
    ("fortran_serde_enum_vec_to_str_arr", "int_vals"),
    ("fortran_serde_enum_vec_from_str_arr", "out_int_vals"),
    ("fortran_serde_record_bind_slot", "null_flag_ptr"),
    ("fortran_serde_record_bind_slot", "count_ptr"),
    ("fortran_serde_sql_ebcdic_fstr_codec", "io_ebcdic"),
    ("fortran_serde_sql_insert_vec", "null_flags"),
    ("fortran_serde_sql_query_vec", "out_nulls"),
    ("fortran_serde_sql_vec_f64_column_codec", "io_vec"),
    ("fortran_serde_sql_matrix_f64", "io_mat"),
}


def clean_doc(raw_comment):
    """Strip C Doxygen comment delimiters into clean multi-line prose.

    @param raw_comment Raw Doxygen comment text attached to a libclang cursor.
    @return Cleaned multi-line comment string, or `None` if empty.
    """
    if not raw_comment:
        return None
    lines = []
    for line in raw_comment.splitlines():
        s = line.strip()
        if s.startswith("/**<"):
            s = s[4:]
        elif s.startswith("/**"):
            s = s[3:]
        elif s.startswith("/*"):
            s = s[2:]
        if s.endswith("*/"):
            s = s[:-2]
        s = s.lstrip("*").strip()
        if s:
            lines.append(s)
    return "\n".join(lines) if lines else None


def map_clang_type(ctype, known_structs, known_enums):
    """Map a libclang `Type` into a `cdd_ffi_type_t` dictionary.

    @param ctype Source `clang.cindex.Type` object.
    @param known_structs Set of concrete POD struct names defined in `include/`.
    @param known_enums Set of enum names defined in `include/`.
    @return Normalized `cdd_ffi_type_t` dictionary.
    """
    pointer_depth = 0
    array_size = 0
    is_const = 0

    t = ctype
    if t.kind == TypeKind.CONSTANTARRAY:
        array_size = int(t.element_count)
        t = t.element_type

    while t.kind == TypeKind.POINTER:
        pointer_depth += 1
        t = t.get_pointee()

    if t.is_const_qualified():
        is_const = 1

    canon = t.get_canonical()
    decl_name = t.get_declaration().spelling if t.get_declaration() else ""

    # Map `char **` / `const char **` and function pointers to `TYPE(C_PTR)`
    if (
        canon.kind in (TypeKind.CHAR_S, TypeKind.SCHAR, TypeKind.CHAR_U)
        and pointer_depth >= 2
    ):
        return {
            "kind": KIND_VOID,
            "is_const": 0,
            "pointer_depth": pointer_depth,
            "array_size": 0,
        }

    if canon.kind in (TypeKind.FUNCTIONPROTO, TypeKind.FUNCTIONNOPROTO):
        return {
            "kind": KIND_VOID,
            "is_const": 0,
            "pointer_depth": max(pointer_depth, 1),
            "array_size": 0,
        }

    if canon.kind == TypeKind.ENUM:
        enum_name = decl_name or canon.get_declaration().spelling
        return {
            "kind": KIND_ENUM_REF if enum_name in known_enums else KIND_INT32,
            "is_const": is_const,
            "pointer_depth": pointer_depth,
            "ref_name": enum_name if enum_name in known_enums else None,
            "array_size": array_size,
        }

    if canon.kind == TypeKind.RECORD:
        rec_name = canon.get_declaration().spelling or decl_name
        if rec_name in known_structs:
            return {
                "kind": KIND_STRUCT_REF,
                "is_const": is_const,
                "pointer_depth": pointer_depth,
                "ref_name": rec_name,
                "array_size": array_size,
            }
        return {
            "kind": KIND_OPAQUE_PTR,
            "is_const": is_const,
            "pointer_depth": max(pointer_depth, 1),
            "array_size": array_size,
        }

    kind_map = {
        TypeKind.VOID: KIND_VOID,
        TypeKind.BOOL: KIND_BOOL,
        TypeKind.CHAR_S: KIND_INT8,
        TypeKind.SCHAR: KIND_INT8,
        TypeKind.CHAR_U: KIND_UINT8,
        TypeKind.UCHAR: KIND_UINT8,
        TypeKind.SHORT: KIND_INT16,
        TypeKind.USHORT: KIND_UINT16,
        TypeKind.INT: KIND_INT32,
        TypeKind.UINT: KIND_UINT32,
        TypeKind.LONG: KIND_INT64 if canon.get_size() == 8 else KIND_INT32,
        TypeKind.ULONG: KIND_UINT64 if canon.get_size() == 8 else KIND_UINT32,
        TypeKind.LONGLONG: KIND_INT64,
        TypeKind.ULONGLONG: KIND_UINT64,
        TypeKind.FLOAT: KIND_FLOAT32,
        TypeKind.DOUBLE: KIND_FLOAT64,
    }
    ffi_kind = kind_map.get(canon.kind, KIND_OPAQUE_PTR)

    return {
        "kind": ffi_kind,
        "is_const": is_const,
        "pointer_depth": pointer_depth,
        "array_size": array_size,
    }


def extract_param_intents(raw_doc):
    """Parse `@param[in|out|in,out]` annotations from a function docstring.

    @param raw_doc Raw Doxygen comment string on the C function declaration.
    @return Mapping from parameter name to `INTENT_IN`/`INTENT_OUT`/`INTENT_INOUT`.
    """
    intents = {}
    if not raw_doc:
        return intents
    for m in re.finditer(
        r"@param\[(in|out|in,out)\]\s+([A-Za-z_][A-Za-z0-9_]*)", raw_doc
    ):
        mode, pname = m.group(1), m.group(2)
        if mode == "in":
            intents[pname] = INTENT_IN
        elif mode == "out":
            intents[pname] = INTENT_OUT
        else:
            intents[pname] = INTENT_INOUT
    return intents


def extract_ir(header_path, include_dir):
    """Extract normalized `cdd-c` FFI IR dictionary from `fortran-serde` headers.

    @param header_path Path to the umbrella C89 header (`fortran_serde_ffi.h`).
    @param include_dir Public header directory path (`include`).
    @return Dictionary conforming to `cdd-c` normalized FFI IR JSON schema.
    """
    configure_libclang()
    idx = Index.create()
    clang_args = ["-std=c90", "-x", "c", f"-I{include_dir}", "-fparse-all-comments"]
    if sys.platform == "darwin":
        try:
            sdk = subprocess.check_output(
                ["xcrun", "--show-sdk-path"], text=True
            ).strip()
            if sdk and os.path.exists(sdk):
                clang_args.extend(["-isysroot", sdk])
        except (subprocess.SubprocessError, OSError):
            pass

    clang_args = resolve_resource_dir_args(idx, clang_args)
    tu = idx.parse(header_path, args=clang_args)
    parse_errs = [
        str(diag) for diag in tu.diagnostics if diag.severity >= Diagnostic.Error
    ]
    if parse_errs:
        for msg in parse_errs:
            print(f"{header_path}: clang parse error: {msg}", file=sys.stderr)
        raise RuntimeError(f"libclang failed to parse {header_path}")

    inc_abs = os.path.abspath(include_dir)

    nodes = []
    known_structs = set()
    known_enums = set()
    seen_funcs = set()
    seen_structs = set()
    seen_enums = set()

    macro_defs = [
        (
            "FORTRAN_SERDE_DECIMAL_MAX_DIGITS",
            MACRO_INT,
            "38",
            "Maximum base-10 digits in fortran_serde_decimal_t.",
        ),
        (
            "FORTRAN_SERDE_HANDLE_CAP",
            MACRO_INT,
            "256",
            "Maximum active 31-bit tagged handle slots.",
        ),
        (
            "FORTRAN_SERDE_CFI_MAX_RANK",
            MACRO_INT,
            "15",
            "Maximum Fortran array rank in ISO/IEC TS 29113.",
        ),
        (
            "FORTRAN_SERDE_VERSION_STR",
            MACRO_STRING,
            '"0.1.0"',
            "Semantic version string of the fortran-serde library.",
        ),
    ]
    for mname, mtype, mval, mdoc in macro_defs:
        nodes.append(
            {
                "kind": NODE_MACRO,
                "name": mname,
                "doc": mdoc,
                "inferred_type": mtype,
                "evaluated_value": mval,
                "variants": [{"name": mname, "value": mval}],
            }
        )

    # Pass 1: collect enums and concrete POD structs defined in include_dir
    for cur in tu.cursor.get_children():
        if not cur.location.file:
            continue
        fpath = os.path.abspath(cur.location.file.name)
        if not fpath.startswith(inc_abs):
            continue

        if cur.kind == CursorKind.ENUM_DECL and cur.is_definition():
            ename = cur.spelling
            if not ename or ename in seen_enums:
                continue
            seen_enums.add(ename)
            known_enums.add(ename)
            variants = []
            for child in cur.get_children():
                if child.kind == CursorKind.ENUM_CONSTANT_DECL:
                    if child.spelling == "FORTRAN_SERDE_ERROR_FORCE_SIGNED":
                        continue
                    vstr = str(child.enum_value)
                    variants.append(
                        {
                            "name": child.spelling,
                            "value": vstr,
                            "doc": clean_doc(child.raw_comment),
                            "raw_spelling": vstr,
                        }
                    )
            nodes.append(
                {
                    "kind": NODE_ENUM,
                    "name": ename,
                    "doc": clean_doc(cur.raw_comment),
                    "variants": variants,
                }
            )

        elif cur.kind == CursorKind.STRUCT_DECL and cur.is_definition():
            sname = cur.spelling
            if not sname or sname in seen_structs:
                continue
            # Keep `fortran_serde_cfi_*` opaque to F2003 (F2018 uses native CFI)
            if sname.startswith("fortran_serde_cfi_"):
                continue
            seen_structs.add(sname)
            known_structs.add(sname)
            fields = []
            for fld in cur.get_children():
                if fld.kind == CursorKind.FIELD_DECL:
                    fields.append(
                        {
                            "name": fld.spelling,
                            "doc": clean_doc(fld.raw_comment),
                            "type": map_clang_type(
                                fld.type, known_structs, known_enums
                            ),
                            "intent": INTENT_UNKNOWN,
                        }
                    )
            nodes.append(
                {
                    "kind": NODE_STRUCT,
                    "name": sname,
                    "doc": clean_doc(cur.raw_comment),
                    "size_bytes": int(cur.type.get_size()),
                    "align_bytes": int(cur.type.get_align()),
                    "fields": fields,
                }
            )

    # Pass 2: collect all public exported fortran_serde_* functions
    for cur in tu.cursor.get_children():
        if not cur.location.file:
            continue
        fpath = os.path.abspath(cur.location.file.name)
        if not fpath.startswith(inc_abs):
            continue

        if cur.kind == CursorKind.FUNCTION_DECL:
            fname = cur.spelling
            if not fname.startswith("fortran_serde_") or fname in seen_funcs:
                continue
            seen_funcs.add(fname)
            intents = extract_param_intents(cur.raw_comment)
            params = []
            for arg in cur.get_arguments():
                aname = arg.spelling or f"arg_{len(params)}"
                atype = map_clang_type(arg.type, known_structs, known_enums)
                pintent = intents.get(aname, INTENT_UNKNOWN)
                if (fname, aname) in RAW_ARRAY_PARAMS or atype[
                    "kind"
                ] == KIND_OPAQUE_PTR:
                    atype = {
                        "kind": KIND_VOID,
                        "is_const": 0,
                        "pointer_depth": 1,
                        "array_size": 0,
                    }
                    pintent = INTENT_UNKNOWN
                params.append(
                    {
                        "name": aname,
                        "type": atype,
                        "intent": pintent,
                    }
                )
            nodes.append(
                {
                    "kind": NODE_FUNCTION,
                    "name": fname,
                    "doc": clean_doc(cur.raw_comment),
                    "return_or_base_type": map_clang_type(
                        cur.result_type, known_structs, known_enums
                    ),
                    "fields": params,
                }
            )

    return {"nodes": nodes}


def main():
    """CLI entry point for `header_to_cdd_ir.py`.

    @return Process exit code (`0` on success).
    """
    parser = argparse.ArgumentParser(
        description="Extract cdd-c FFI IR JSON from fortran-serde C89 headers."
    )
    parser.add_argument("-i", "--input", required=True, help="Umbrella C header path")
    parser.add_argument(
        "-I", "--include-dir", required=True, help="Header include directory"
    )
    parser.add_argument("-o", "--output", required=True, help="Output IR JSON file")
    args = parser.parse_args()

    ir = extract_ir(args.input, args.include_dir)
    os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
    with open(args.output, "w", encoding="utf-8") as fp:
        json.dump(ir, fp, indent=2)
        fp.write("\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
