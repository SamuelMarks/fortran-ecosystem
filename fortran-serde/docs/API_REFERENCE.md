# Public API Reference

All public C89 declarations are aggregated in [`include/fortran_serde_ffi.h`](../include/fortran_serde_ffi.h) and mirrored in `generated/fortran_serde_c.f90` (`MODULE fortran_serde_c`).

---

## Header Index (`include/`)

| Header | Summary |
| :--- | :--- |
| [`fortran_serde_export.h`](../include/fortran_serde_export.h) | Symbol visibility (`FORTRAN_SERDE_EXPORT`), `FORTRAN_SERDE_NO_DISCARD`, fixed-width C89 integer typedefs, `fortran_charlen_t`, complex & `i128` POD structs. |
| [`fortran_serde_error.h`](../include/fortran_serde_error.h) | Single canonical `fortran_serde_error_t` enum (`0..32`), `fortran_serde_error_name`, `fortran_serde_error_message`, `cdd-c` & `c-orm` status translators. |
| [`fortran_serde_alloc.h`](../include/fortran_serde_alloc.h) | Unified allocator (`malloc`/`calloc`/`realloc`/`free`) and deterministic OOM countdown hooks (`fortran_serde_fault_inject_after`). |
| [`fortran_serde_handles.h`](../include/fortran_serde_handles.h) | 31-bit signed-positive generational handle registry (`register_owned`, `register_borrowed`, `resolve`, `detach`, `release`, `reset_all`). |
| [`fortran_serde_strings.h`](../include/fortran_serde_strings.h) | Fixed-length Fortran `CHARACTER`, unpacked `A1`, packed `A4` Hollerith, and `CddSerdeCaseRule` string conversion utilities. |
| [`fortran_serde_cfi_c89.h`](../include/fortran_serde_cfi_c89.h) | Pure ISO C89 ABI-compatible mirror of TS 29113 `CFI_cdesc_t` (`fortran_serde_cfi_cdesc_t`) and element address/validation helpers. |
| [`fortran_serde_json.h`](../include/fortran_serde_json.h) | Pillar 1 JSON DOM, push parser, NDJSON, exact `i64`/`u64`/`i128`/complex/`NUL` strings, Pointer, JSONPath, Merge/JSON Patch, JCS, Schema, 1D/2D/tensor codecs, raw `JSON_Value *` handoff. |
| [`fortran_serde_enum.h`](../include/fortran_serde_enum.h) | Pillar 3 Enum `<->` String descriptors, case rules, aliases, `@serde(other)`, batch vector codecs, JSON & OpenAPI `enum` schema helpers. |
| [`fortran_serde_struct.h`](../include/fortran_serde_struct.h) | Pillar 2 Offset & Slot/SOA struct reflection, single & array JSON serde, RFC 6902/7396 struct patch, `x-www-form-urlencoded`, OpenAPI schema, `abstract_struct`. |
| [`fortran_serde_sql.h`](../include/fortran_serde_sql.h) | Pillar 4 5-dialect SQL DDL/DML rendering and live `c-orm`/`fortran-orm` execution & hydration across scalars, vectors/matrices, structs, and struct arrays. |
| [`fortran_serde_ffi.h`](../include/fortran_serde_ffi.h) | Umbrella FFI header plus TS 29113 `fortran_serde_cfi_*` entry points parsed by `scripts/header_to_cdd_ir.py`. |

---

## Fortran SDK Module Index (`fortran/`)

- **Umbrella**: `MODULE fortran_serde` (`fortran/fortran_serde.f90`)
- **Modern ISO (`2003–2023`)**: `fortran_serde_c`, `fortran_serde_f2003`, `fortran_serde_f2008` (+ `fortran_serde_f2008_smod`), `fortran_serde_f2018`, `fortran_serde_f2023`
- **Free-Form (`90–95`)**: `fortran_serde_f90`, `fortran_serde_f95`
- **Fixed-Form (`1957–1978`)**: `fsrd57.f` (`IS1*`), `fsrd58.f` (`FS2*`), `fsrd60.f` (`FS3*`), `fsrd62.f` (`FS4*` + `FSR4BD`), `fsrd66.f` (`FS6*`), `fsrd77.f` (`FS77*` + `fortran_serde_f77.inc`)
