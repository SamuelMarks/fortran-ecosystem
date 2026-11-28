# Unified Error Model (`fortran_serde_error_t`)

`fortran-serde` enforces a **single canonical error enum** (`fortran_serde_error_t` in [`include/fortran_serde_error.h`](../include/fortran_serde_error.h)) across every C89 function and every Fortran era SDK.

- **Zero Panics**: Library code never calls `STOP`, `ERROR STOP`, `PAUSE`, `CALL ABORT`, `CALL EXIT`, `assert()`, `abort()`, or `exit()`.
- **No Unchecked Calls**: Every C89 function carries `FORTRAN_SERDE_NO_DISCARD` (`__attribute__((warn_unused_result))` / `_Check_return_`), and `scripts/check_enum_returns_clang.py` rejects any `(void)` cast or non-enum return.
- **1957 FORTRAN (I) Sign Convention**: In `IFSRDF` / `IS1*` external functions, handle-returning operations return `+handle` (`> 0`) on success and `-error_code` (`< 0`) on failure so 3-way arithmetic `IF (IRES) neg, zero, pos` branches cleanly.

---

## Error Code Table

| Code | C89 Enumerator | F77 `PARAMETER` | Meaning |
| :-: | :--- | :--- | :--- |
| `0` | `FORTRAN_SERDE_OK` | `FSRDOK` | Operation succeeded. |
| `1` | `FORTRAN_SERDE_ERROR_MEMORY` | `FSERRM` | Heap allocation failure (or deterministic OOM injection). |
| `2` | `FORTRAN_SERDE_ERROR_INVALID_ARGUMENT` | `FSERRA` | Invalid parameter value, mode, or negative count. |
| `3` | `FORTRAN_SERDE_ERROR_IO` | `FSERIO` | Underlying stream or file I/O failure. |
| `4` | `FORTRAN_SERDE_ERROR_SYNTAX` | `FSERSY` | Malformed JSON, JSONPath, Pointer, form, or SQL syntax. |
| `5` | `FORTRAN_SERDE_ERROR_NOT_FOUND` | `FSERNF` | Missing JSON key/path, SQL row, or registry name. |
| `6` | `FORTRAN_SERDE_ERROR_SQL_PREPARE` | `FSERPR` | SQL statement preparation error. |
| `7` | `FORTRAN_SERDE_ERROR_SQL_STEP` | `FSERSQ` | SQL execution / cursor step error. |
| `8` | `FORTRAN_SERDE_ERROR_SQL_BIND` | `FSERBD` | SQL bound-parameter error. |
| `9` | `FORTRAN_SERDE_ERROR_SQL_TYPE` | `FSERST` | Incompatible SQL column type. |
| `10` | `FORTRAN_SERDE_ERROR_SQL_CONNECT` | `FSERCN` | Database open / connection failure. |
| `11` | `FORTRAN_SERDE_ERROR_SQL_TX` | `FSERTX` | SQL transaction begin/commit/rollback failure. |
| `12` | `FORTRAN_SERDE_ERROR_DECIMAL` | `FSERDC` | Exact `DECIMAL` scale/precision error. |
| `13` | `FORTRAN_SERDE_ERROR_EBCDIC` | `FSEREB` | Mainframe EBCDIC transcoding error. |
| `14` | `FORTRAN_SERDE_ERROR_NOT_SUPPORTED` | `FSERNS` | Unsupported driver or runtime capability. |
| `15` | `FORTRAN_SERDE_ERROR_TYPE_MISMATCH` | `FSERTM` | JSON or struct field type mismatch. |
| `16` | `FORTRAN_SERDE_ERROR_OUT_OF_RANGE` | `FSEROR` | Array index, rank, or offset out of bounds. |
| `17` | `FORTRAN_SERDE_ERROR_NUMERIC_OVERFLOW` | `FSEROV` | Narrowing integer/float range overflow. |
| `18` | `FORTRAN_SERDE_ERROR_UNKNOWN_ENUM_VARIANT` | `FSERUE` | Unrecognized enum code or wire token without `@serde(other)`. |
| `19` | `FORTRAN_SERDE_ERROR_MISSING_REQUIRED_FIELD` | `FSERMR` | Required struct field absent during deserialization. |
| `20` | `FORTRAN_SERDE_ERROR_VALIDATION_FAILED` | `FSERVL` | Unknown field under `deny_unknown_fields` or constraint failure. |
| `21` | `FORTRAN_SERDE_ERROR_SCHEMA_INVALID` | `FSERSC` | Draft 2020-12 / OpenAPI 3.2 JSON Schema validation failed. |
| `22` | `FORTRAN_SERDE_ERROR_PATCH_TEST_FAILED` | `FSERPT` | RFC 6902 JSON Patch `test` operation failed. |
| `23` | `FORTRAN_SERDE_ERROR_COLUMN_MISMATCH` | `FSERCM` | SQL result column count/name mismatch. |
| `24` | `FORTRAN_SERDE_ERROR_ROW_COUNT_EXCEEDED` | `FSERRC` | Query returned more rows than fixed target capacity in strict mode. |
| `25` | `FORTRAN_SERDE_ERROR_BUFFER_TOO_SMALL` | `FSERBS` | Destination buffer smaller than required payload size. |
| `26` | `FORTRAN_SERDE_ERROR_TRUNCATION` | `FSERTR` | Fixed-length Fortran `CHARACTER`/`Hollerith` output truncated. |
| `27` | `FORTRAN_SERDE_ERROR_NULL_POINTER` | `FSERNP` | Unexpected `NULL` / `C_NULL_PTR` argument. |
| `28` | `FORTRAN_SERDE_ERROR_INVALID_HANDLE` | `FSERIH` | Out-of-range or unallocated 31-bit handle (`<= 0`). |
| `29` | `FORTRAN_SERDE_ERROR_STALE_HANDLE` | `FSERSH` | Use-after-free detected via 15-bit generation counter mismatch. |
| `30` | `FORTRAN_SERDE_ERROR_HANDLE_TYPE_MISMATCH` | `FSERHD` | Handle tag does not match expected resource kind. |
| `31` | `FORTRAN_SERDE_ERROR_HANDLE_TABLE_FULL` | `FSERHF` | Handle or F77/legacy DB slot table at maximum capacity. |
| `32` | `FORTRAN_SERDE_ERROR_DESCRIPTOR_RANK` | `FSERDR` | Invalid TS 29113 `CFI_cdesc_t` rank (`< 0` or `> 15`). |
| `33` | `FORTRAN_SERDE_ERROR_DESCRIPTOR_TYPE` | `FSERDT` | Unsupported TS 29113 `CFI_cdesc_t` element type or attribute. |
| `34` | `FORTRAN_SERDE_ERROR_OWNERSHIP_VIOLATION` | `FSEROW` | Attempted `detach_raw` on a borrowed non-owning handle. |
